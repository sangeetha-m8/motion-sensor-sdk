/*
 * test_msdk.c - Unit tests for the core SDK against the mock I2C bus.
 *
 * Zero-dependency harness (no Unity/CMocka) so the suite builds anywhere a
 * C99 compiler exists. Swap in Unity/CMocka for a production SDK if the
 * team already standardizes on one - the tests themselves would not change.
 */
#include <stdio.h>
#include <string.h>

#include "msdk/msdk.h"
#include "mock_i2c.h"
#include "msdk_regs.h" /* white-box: tests may reach into internal register defs */

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        g_checks++;                                                         \
        if (!(cond)) {                                                       \
            g_failures++;                                                   \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
        }                                                                    \
    } while (0)

#define CHECK_EQ_INT(a, b) CHECK((a) == (b))

static void make_io(mock_i2c_t *mock, msdk_io_t *io) {
    io->write = mock_i2c_write;
    io->read = mock_i2c_read;
    io->delay_ms = mock_i2c_delay_ms;
    io->ctx = mock;
}

static void test_init_rejects_null(void) {
    msdk_io_t io;
    mock_i2c_t mock;
    mock_i2c_init(&mock, MSDK_I2C_ADDR_PRIMARY);
    make_io(&mock, &io);

    CHECK_EQ_INT(msdk_init(NULL, &io, MSDK_I2C_ADDR_PRIMARY), MSDK_ERR_NULL_ARG);

    msdk_t dev;
    CHECK_EQ_INT(msdk_init(&dev, NULL, MSDK_I2C_ADDR_PRIMARY), MSDK_ERR_NULL_ARG);
}

static void test_init_rejects_bad_address(void) {
    msdk_io_t io;
    mock_i2c_t mock;
    mock_i2c_init(&mock, MSDK_I2C_ADDR_PRIMARY);
    make_io(&mock, &io);

    msdk_t dev;
    CHECK_EQ_INT(msdk_init(&dev, &io, 0x10), MSDK_ERR_INVALID_ARG);
}

static void test_init_rejects_bad_who_am_i(void) {
    msdk_io_t io;
    mock_i2c_t mock;
    mock_i2c_init(&mock, MSDK_I2C_ADDR_PRIMARY);
    mock.regs[0x75] = 0x00; /* wrong device id */
    make_io(&mock, &io);

    msdk_t dev;
    CHECK_EQ_INT(msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY), MSDK_ERR_BAD_DEVICE_ID);
}

static void test_init_success_wakes_device_and_configures(void) {
    msdk_io_t io;
    mock_i2c_t mock;
    mock_i2c_init(&mock, MSDK_I2C_ADDR_PRIMARY);
    make_io(&mock, &io);

    msdk_t dev;
    CHECK_EQ_INT(msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY), MSDK_OK);

    /* PWR_MGMT_1 (0x6B) must select the PLL clock, sleep bit clear. */
    CHECK_EQ_INT(mock.regs[0x6B], 0x01);
    /* Default config: 4g -> AFS_SEL=1 (bits[4:3]), 500dps -> FS_SEL=1. */
    CHECK_EQ_INT(mock.regs[0x1C], (1 << 3));
    CHECK_EQ_INT(mock.regs[0x1B], (1 << 3));
    CHECK(mock.delay_ms_total >= 10);
}

static void test_configure_updates_scale_and_registers(void) {
    msdk_io_t io;
    mock_i2c_t mock;
    mock_i2c_init(&mock, MSDK_I2C_ADDR_PRIMARY);
    make_io(&mock, &io);

    msdk_t dev;
    CHECK_EQ_INT(msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY), MSDK_OK);

    msdk_config_t cfg;
    msdk_config_init_defaults(&cfg);
    cfg.accel_fs = MSDK_ACCEL_FS_16G;
    cfg.gyro_fs = MSDK_GYRO_FS_2000DPS;
    cfg.dlpf = MSDK_DLPF_5HZ;
    cfg.sample_rate_div = 9;

    CHECK_EQ_INT(msdk_configure(&dev, &cfg), MSDK_OK);
    CHECK_EQ_INT(mock.regs[0x1C], (3 << 3)); /* AFS_SEL = 3 (16g)   */
    CHECK_EQ_INT(mock.regs[0x1B], (3 << 3)); /* FS_SEL  = 3 (2000dps)*/
    CHECK_EQ_INT(mock.regs[0x1A], 6);        /* DLPF_CFG = 6        */
    CHECK_EQ_INT(mock.regs[0x19], 9);        /* SMPLRT_DIV           */

    CHECK_EQ_INT(msdk_configure(&dev, NULL), MSDK_ERR_NULL_ARG);
}

static void test_configure_rejects_invalid_enum(void) {
    msdk_io_t io;
    mock_i2c_t mock;
    mock_i2c_init(&mock, MSDK_I2C_ADDR_PRIMARY);
    make_io(&mock, &io);

    msdk_t dev;
    msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY);

    msdk_config_t cfg;
    msdk_config_init_defaults(&cfg);
    cfg.accel_fs = (msdk_accel_fs_t)99;
    CHECK_EQ_INT(msdk_configure(&dev, &cfg), MSDK_ERR_INVALID_ARG);
}

static void test_read_raw_assembles_big_endian(void) {
    msdk_io_t io;
    mock_i2c_t mock;
    mock_i2c_init(&mock, MSDK_I2C_ADDR_PRIMARY);
    make_io(&mock, &io);

    msdk_t dev;
    CHECK_EQ_INT(msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY), MSDK_OK);

    /* ACCEL_XOUT_H..GYRO_ZOUT_L starts at 0x3B, 14 bytes. */
    uint8_t frame[14] = {
        0x40, 0x00, /* accel X =  16384 -> 2.0g at 8192 lsb/g default */
        0xC0, 0x00, /* accel Y = -16384 -> -2.0g */
        0x01, 0x00, /* accel Z = 256 */
        0x01, 0x90, /* temp raw = 400 */
        0x00, 0x0A, /* gyro X = 10 */
        0xFF, 0xF6, /* gyro Y = -10 */
        0x00, 0x00, /* gyro Z = 0 */
    };
    memcpy(&mock.regs[0x3B], frame, sizeof(frame));

    msdk_raw_sample_t raw;
    CHECK_EQ_INT(msdk_read_raw(&dev, &raw), MSDK_OK);
    CHECK_EQ_INT(raw.accel[0], 16384);
    CHECK_EQ_INT(raw.accel[1], -16384);
    CHECK_EQ_INT(raw.accel[2], 256);
    CHECK_EQ_INT(raw.temp_raw, 400);
    CHECK_EQ_INT(raw.gyro[0], 10);
    CHECK_EQ_INT(raw.gyro[1], -10);
    CHECK_EQ_INT(raw.gyro[2], 0);

    msdk_sample_t sample;
    CHECK_EQ_INT(msdk_read_sample(&dev, &sample), MSDK_OK);
    CHECK(sample.accel_g[0] > 1.99f && sample.accel_g[0] < 2.01f);
    CHECK(sample.accel_g[1] > -2.01f && sample.accel_g[1] < -1.99f);
}

static void test_io_error_propagates(void) {
    msdk_io_t io;
    mock_i2c_t mock;
    mock_i2c_init(&mock, MSDK_I2C_ADDR_PRIMARY);
    make_io(&mock, &io);

    msdk_t dev;
    CHECK_EQ_INT(msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY), MSDK_OK);

    mock.fail_reads_in = 1;
    mock.injected_rc = MSDK_PORT_EIO;
    uint8_t id;
    CHECK_EQ_INT(msdk_read_device_id(&dev, &id), MSDK_ERR_IO);
}

static void test_timeout_propagates(void) {
    msdk_io_t io;
    mock_i2c_t mock;
    mock_i2c_init(&mock, MSDK_I2C_ADDR_PRIMARY);
    make_io(&mock, &io);

    msdk_t dev;
    CHECK_EQ_INT(msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY), MSDK_OK);

    mock.fail_reads_in = 1;
    mock.injected_rc = MSDK_PORT_ETIMEDOUT;
    msdk_raw_sample_t raw;
    CHECK_EQ_INT(msdk_read_raw(&dev, &raw), MSDK_ERR_TIMEOUT);
}

static void test_use_before_init_is_rejected(void) {
    msdk_t dev;
    memset(&dev, 0, sizeof(dev));
    msdk_raw_sample_t raw;
    CHECK_EQ_INT(msdk_read_raw(&dev, &raw), MSDK_ERR_NOT_INITIALIZED);
}

static void test_fifo_round_trip(void) {
    msdk_io_t io;
    mock_i2c_t mock;
    mock_i2c_init(&mock, MSDK_I2C_ADDR_PRIMARY);
    make_io(&mock, &io);

    msdk_t dev;
    CHECK_EQ_INT(msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY), MSDK_OK);
    CHECK_EQ_INT(msdk_fifo_enable(&dev, true), MSDK_OK);
    CHECK((mock.regs[0x6A] & MSDK_USERCTRL_FIFO_EN) != 0);

    /* Pretend 2 frames (24 bytes) are queued; the mock's FIFO_R_W register
     * is fixed, but msdk_fifo_read only cares that it can read 12 bytes at
     * a time and count down - verify count/behavior, not real queue draining. */
    mock.regs[0x72] = 0x00;
    mock.regs[0x73] = 24;

    msdk_raw_sample_t samples[4];
    size_t count = 0;
    CHECK_EQ_INT(msdk_fifo_read(&dev, samples, 4, &count), MSDK_OK);
    CHECK_EQ_INT((int)count, 2);

    CHECK_EQ_INT(msdk_fifo_reset(&dev), MSDK_OK);
}

static void test_status_str_covers_every_code(void) {
    for (int i = 0; i < MSDK_STATUS_COUNT; ++i) {
        const char *s = msdk_status_str((msdk_status_t)i);
        CHECK(s != NULL);
        CHECK(strlen(s) > 0);
    }
}

int main(void) {
    test_init_rejects_null();
    test_init_rejects_bad_address();
    test_init_rejects_bad_who_am_i();
    test_init_success_wakes_device_and_configures();
    test_configure_updates_scale_and_registers();
    test_configure_rejects_invalid_enum();
    test_read_raw_assembles_big_endian();
    test_io_error_propagates();
    test_timeout_propagates();
    test_use_before_init_is_rejected();
    test_fifo_round_trip();
    test_status_str_covers_every_code();

    printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
