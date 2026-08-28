/*
 * msdk.c - Core implementation. Platform-agnostic: only msdk_port.h
 * callbacks touch the bus. No malloc, no stdio.
 */
#include "msdk/msdk.h"

#include <string.h>

#include "msdk_regs.h"

/* -------------------------------------------------------------------------- */
/* Logging (optional, injected)                                              */
/* -------------------------------------------------------------------------- */

static msdk_log_fn g_log_fn = NULL;
static void *g_log_ctx = NULL;

void msdk_set_logger(msdk_log_fn fn, void *ctx) {
    g_log_fn = fn;
    g_log_ctx = ctx;
}

static void log_msg(msdk_log_level_t level, const char *msg) {
    if (g_log_fn != NULL) {
        g_log_fn(level, msg, g_log_ctx);
    }
}

/* -------------------------------------------------------------------------- */
/* Status strings                                                            */
/* -------------------------------------------------------------------------- */

const char *msdk_status_str(msdk_status_t status) {
    switch (status) {
        case MSDK_OK: return "OK";
        case MSDK_ERR_NULL_ARG: return "NULL argument";
        case MSDK_ERR_INVALID_ARG: return "invalid argument";
        case MSDK_ERR_NOT_INITIALIZED: return "device not initialized";
        case MSDK_ERR_IO: return "I2C transport error";
        case MSDK_ERR_TIMEOUT: return "I2C transport timeout";
        case MSDK_ERR_BAD_DEVICE_ID: return "WHO_AM_I mismatch";
        case MSDK_ERR_NOT_READY: return "no data ready";
        case MSDK_ERR_BUFFER_TOO_SMALL: return "caller buffer too small";
        default: return "unknown status";
    }
}

/* -------------------------------------------------------------------------- */
/* Bus helpers - translate msdk_port_t return codes to msdk_status_t         */
/* -------------------------------------------------------------------------- */

static msdk_status_t port_rc_to_status(int rc) {
    if (rc == MSDK_PORT_OK) {
        return MSDK_OK;
    }
    if (rc == MSDK_PORT_ETIMEDOUT) {
        return MSDK_ERR_TIMEOUT;
    }
    return MSDK_ERR_IO;
}

static msdk_status_t reg_write(msdk_t *dev, uint8_t reg, const uint8_t *data, size_t len) {
    int rc = dev->io.write(dev->io.ctx, dev->i2c_addr, reg, data, len);
    if (rc != MSDK_PORT_OK) {
        log_msg(MSDK_LOG_ERROR, "I2C write failed");
    }
    return port_rc_to_status(rc);
}

static msdk_status_t reg_read(msdk_t *dev, uint8_t reg, uint8_t *data, size_t len) {
    int rc = dev->io.read(dev->io.ctx, dev->i2c_addr, reg, data, len);
    if (rc != MSDK_PORT_OK) {
        log_msg(MSDK_LOG_ERROR, "I2C read failed");
    }
    return port_rc_to_status(rc);
}

static msdk_status_t reg_write8(msdk_t *dev, uint8_t reg, uint8_t value) {
    return reg_write(dev, reg, &value, 1);
}

static msdk_status_t reg_read8(msdk_t *dev, uint8_t reg, uint8_t *out) {
    return reg_read(dev, reg, out, 1);
}

static int16_t be16_to_i16(const uint8_t *p) {
    uint16_t u = (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
    return (int16_t)u;
}

/* -------------------------------------------------------------------------- */
/* Argument-checking macros - keep every entry point's guard clause uniform  */
/* -------------------------------------------------------------------------- */

#define MSDK_CHECK_NOT_NULL(ptr)          \
    do {                                  \
        if ((ptr) == NULL) {              \
            return MSDK_ERR_NULL_ARG;     \
        }                                 \
    } while (0)

#define MSDK_CHECK_INITIALIZED(dev)             \
    do {                                        \
        if (!(dev)->initialized) {               \
            return MSDK_ERR_NOT_INITIALIZED;    \
        }                                       \
    } while (0)

/* -------------------------------------------------------------------------- */
/* Lifecycle                                                                 */
/* -------------------------------------------------------------------------- */

msdk_status_t msdk_init(msdk_t *dev, const msdk_io_t *io, uint8_t i2c_addr) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_NOT_NULL(io);
    MSDK_CHECK_NOT_NULL(io->write);
    MSDK_CHECK_NOT_NULL(io->read);
    MSDK_CHECK_NOT_NULL(io->delay_ms);

    if (i2c_addr != MSDK_I2C_ADDR_PRIMARY && i2c_addr != MSDK_I2C_ADDR_SECONDARY) {
        return MSDK_ERR_INVALID_ARG;
    }

    memset(dev, 0, sizeof(*dev));
    dev->io = *io;
    dev->i2c_addr = i2c_addr;
    dev->initialized = false;

    uint8_t who = 0;
    msdk_status_t st = reg_read8(dev, MSDK_REG_WHO_AM_I, &who);
    if (st != MSDK_OK) {
        return st;
    }
    if (who != MSDK_WHO_AM_I_VALUE) {
        log_msg(MSDK_LOG_ERROR, "WHO_AM_I mismatch");
        return MSDK_ERR_BAD_DEVICE_ID;
    }

    /* Wake the device and lock to the gyro-X PLL for a stable clock. */
    st = reg_write8(dev, MSDK_REG_PWR_MGMT_1, MSDK_PWR1_CLKSEL_PLL_XGYRO);
    if (st != MSDK_OK) {
        return st;
    }
    dev->io.delay_ms(dev->io.ctx, 10);

    dev->initialized = true;

    msdk_config_t defaults;
    (void)msdk_config_init_defaults(&defaults);
    st = msdk_configure(dev, &defaults);
    if (st != MSDK_OK) {
        dev->initialized = false;
        return st;
    }

    log_msg(MSDK_LOG_INFO, "msdk_init complete");
    return MSDK_OK;
}

msdk_status_t msdk_deinit(msdk_t *dev) {
    MSDK_CHECK_NOT_NULL(dev);
    if (!dev->initialized) {
        return MSDK_OK; /* idempotent */
    }
    msdk_status_t st = reg_write8(dev, MSDK_REG_PWR_MGMT_1, MSDK_PWR1_SLEEP);
    dev->initialized = false;
    return st;
}

msdk_status_t msdk_config_init_defaults(msdk_config_t *cfg) {
    MSDK_CHECK_NOT_NULL(cfg);
    cfg->accel_fs = MSDK_ACCEL_FS_4G;
    cfg->gyro_fs = MSDK_GYRO_FS_500DPS;
    cfg->dlpf = MSDK_DLPF_44HZ;
    cfg->sample_rate_div = 4; /* 1 kHz / (1+4) = 200 Hz */
    return MSDK_OK;
}

static float accel_lsb_per_g(msdk_accel_fs_t fs) {
    switch (fs) {
        case MSDK_ACCEL_FS_2G: return 16384.0f;
        case MSDK_ACCEL_FS_4G: return 8192.0f;
        case MSDK_ACCEL_FS_8G: return 4096.0f;
        case MSDK_ACCEL_FS_16G: return 2048.0f;
        default: return 8192.0f;
    }
}

static float gyro_lsb_per_dps(msdk_gyro_fs_t fs) {
    switch (fs) {
        case MSDK_GYRO_FS_250DPS: return 131.0f;
        case MSDK_GYRO_FS_500DPS: return 65.5f;
        case MSDK_GYRO_FS_1000DPS: return 32.8f;
        case MSDK_GYRO_FS_2000DPS: return 16.4f;
        default: return 65.5f;
    }
}

msdk_status_t msdk_configure(msdk_t *dev, const msdk_config_t *cfg) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_NOT_NULL(cfg);
    MSDK_CHECK_INITIALIZED(dev);

    if (cfg->accel_fs > MSDK_ACCEL_FS_16G || cfg->gyro_fs > MSDK_GYRO_FS_2000DPS ||
        cfg->dlpf > MSDK_DLPF_5HZ) {
        return MSDK_ERR_INVALID_ARG;
    }

    msdk_status_t st;
    st = reg_write8(dev, MSDK_REG_SMPLRT_DIV, cfg->sample_rate_div);
    if (st != MSDK_OK) return st;

    st = reg_write8(dev, MSDK_REG_CONFIG, (uint8_t)cfg->dlpf);
    if (st != MSDK_OK) return st;

    st = reg_write8(dev, MSDK_REG_GYRO_CONFIG, (uint8_t)(cfg->gyro_fs << 3));
    if (st != MSDK_OK) return st;

    st = reg_write8(dev, MSDK_REG_ACCEL_CONFIG, (uint8_t)(cfg->accel_fs << 3));
    if (st != MSDK_OK) return st;

    dev->accel_lsb_per_g = accel_lsb_per_g(cfg->accel_fs);
    dev->gyro_lsb_per_dps = gyro_lsb_per_dps(cfg->gyro_fs);
    return MSDK_OK;
}

/* -------------------------------------------------------------------------- */
/* Data path                                                                 */
/* -------------------------------------------------------------------------- */

msdk_status_t msdk_read_device_id(msdk_t *dev, uint8_t *out_id) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_NOT_NULL(out_id);
    return reg_read8(dev, MSDK_REG_WHO_AM_I, out_id);
}

msdk_status_t msdk_data_ready(msdk_t *dev, bool *out_ready) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_NOT_NULL(out_ready);
    MSDK_CHECK_INITIALIZED(dev);

    uint8_t status = 0;
    msdk_status_t st = reg_read8(dev, MSDK_REG_INT_STATUS, &status);
    if (st != MSDK_OK) {
        return st;
    }
    *out_ready = (status & MSDK_INT_BIT_DATA_RDY) != 0;
    return MSDK_OK;
}

msdk_status_t msdk_read_raw(msdk_t *dev, msdk_raw_sample_t *out) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_NOT_NULL(out);
    MSDK_CHECK_INITIALIZED(dev);

    uint8_t buf[MSDK_BURST_BYTES];
    msdk_status_t st = reg_read(dev, MSDK_REG_ACCEL_XOUT_H, buf, sizeof(buf));
    if (st != MSDK_OK) {
        return st;
    }

    out->accel[0] = be16_to_i16(&buf[0]);
    out->accel[1] = be16_to_i16(&buf[2]);
    out->accel[2] = be16_to_i16(&buf[4]);
    out->temp_raw = be16_to_i16(&buf[6]);
    out->gyro[0] = be16_to_i16(&buf[8]);
    out->gyro[1] = be16_to_i16(&buf[10]);
    out->gyro[2] = be16_to_i16(&buf[12]);
    return MSDK_OK;
}

msdk_status_t msdk_read_sample(msdk_t *dev, msdk_sample_t *out) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_NOT_NULL(out);
    MSDK_CHECK_INITIALIZED(dev);

    msdk_raw_sample_t raw;
    msdk_status_t st = msdk_read_raw(dev, &raw);
    if (st != MSDK_OK) {
        return st;
    }

    for (int i = 0; i < 3; ++i) {
        out->accel_g[i] = (float)raw.accel[i] / dev->accel_lsb_per_g;
        out->gyro_dps[i] = (float)raw.gyro[i] / dev->gyro_lsb_per_dps;
    }
    /* Datasheet temperature transfer function. */
    out->temp_c = ((float)raw.temp_raw / 340.0f) + 36.53f;
    return MSDK_OK;
}

/* -------------------------------------------------------------------------- */
/* FIFO                                                                      */
/* -------------------------------------------------------------------------- */

msdk_status_t msdk_fifo_enable(msdk_t *dev, bool enable) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_INITIALIZED(dev);

    msdk_status_t st = reg_write8(dev, MSDK_REG_FIFO_EN,
                                  enable ? MSDK_FIFO_EN_ACCEL_GYRO : 0x00u);
    if (st != MSDK_OK) return st;

    uint8_t user_ctrl = 0;
    st = reg_read8(dev, MSDK_REG_USER_CTRL, &user_ctrl);
    if (st != MSDK_OK) return st;

    if (enable) {
        user_ctrl |= MSDK_USERCTRL_FIFO_EN;
    } else {
        user_ctrl &= (uint8_t)~MSDK_USERCTRL_FIFO_EN;
    }
    return reg_write8(dev, MSDK_REG_USER_CTRL, user_ctrl);
}

msdk_status_t msdk_fifo_reset(msdk_t *dev) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_INITIALIZED(dev);

    uint8_t user_ctrl = 0;
    msdk_status_t st = reg_read8(dev, MSDK_REG_USER_CTRL, &user_ctrl);
    if (st != MSDK_OK) return st;

    user_ctrl |= MSDK_USERCTRL_FIFO_RESET;
    return reg_write8(dev, MSDK_REG_USER_CTRL, user_ctrl);
}

msdk_status_t msdk_fifo_count(msdk_t *dev, uint16_t *out_bytes) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_NOT_NULL(out_bytes);
    MSDK_CHECK_INITIALIZED(dev);

    uint8_t buf[2];
    msdk_status_t st = reg_read(dev, MSDK_REG_FIFO_COUNT_H, buf, sizeof(buf));
    if (st != MSDK_OK) return st;

    *out_bytes = (uint16_t)(((uint16_t)buf[0] << 8) | (uint16_t)buf[1]);
    return MSDK_OK;
}

msdk_status_t msdk_fifo_read(msdk_t *dev, msdk_raw_sample_t *out, size_t max_samples,
                             size_t *out_count) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_NOT_NULL(out);
    MSDK_CHECK_NOT_NULL(out_count);
    MSDK_CHECK_INITIALIZED(dev);

    *out_count = 0;
    if (max_samples == 0) {
        return MSDK_OK;
    }

    uint16_t avail_bytes = 0;
    msdk_status_t st = msdk_fifo_count(dev, &avail_bytes);
    if (st != MSDK_OK) {
        return st;
    }

    size_t avail_samples = (size_t)avail_bytes / MSDK_FIFO_FRAME_BYTES;
    size_t to_read = (avail_samples < max_samples) ? avail_samples : max_samples;

    for (size_t i = 0; i < to_read; ++i) {
        uint8_t frame[MSDK_FIFO_FRAME_BYTES];
        st = reg_read(dev, MSDK_REG_FIFO_R_W, frame, sizeof(frame));
        if (st != MSDK_OK) {
            return st; /* *out_count already reflects samples read so far */
        }
        out[i].accel[0] = be16_to_i16(&frame[0]);
        out[i].accel[1] = be16_to_i16(&frame[2]);
        out[i].accel[2] = be16_to_i16(&frame[4]);
        out[i].gyro[0] = be16_to_i16(&frame[6]);
        out[i].gyro[1] = be16_to_i16(&frame[8]);
        out[i].gyro[2] = be16_to_i16(&frame[10]);
        out[i].temp_raw = 0; /* not present in this FIFO frame layout */
        *out_count += 1;
    }
    return MSDK_OK;
}

/* -------------------------------------------------------------------------- */
/* Interrupts                                                                */
/* -------------------------------------------------------------------------- */

msdk_status_t msdk_int_enable(msdk_t *dev, uint32_t flags) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_INITIALIZED(dev);

    uint32_t known = (uint32_t)MSDK_INT_DATA_READY | (uint32_t)MSDK_INT_FIFO_OVERFLOW;
    if ((flags & ~known) != 0) {
        return MSDK_ERR_INVALID_ARG;
    }

    uint8_t reg_val = 0;
    if (flags & MSDK_INT_DATA_READY) reg_val |= MSDK_INT_BIT_DATA_RDY;
    if (flags & MSDK_INT_FIFO_OVERFLOW) reg_val |= MSDK_INT_BIT_FIFO_OFLOW;

    return reg_write8(dev, MSDK_REG_INT_ENABLE, reg_val);
}

msdk_status_t msdk_int_status(msdk_t *dev, uint32_t *out_flags) {
    MSDK_CHECK_NOT_NULL(dev);
    MSDK_CHECK_NOT_NULL(out_flags);
    MSDK_CHECK_INITIALIZED(dev);

    uint8_t reg_val = 0;
    msdk_status_t st = reg_read8(dev, MSDK_REG_INT_STATUS, &reg_val);
    if (st != MSDK_OK) return st;

    uint32_t flags = 0;
    if (reg_val & MSDK_INT_BIT_DATA_RDY) flags |= (uint32_t)MSDK_INT_DATA_READY;
    if (reg_val & MSDK_INT_BIT_FIFO_OFLOW) flags |= (uint32_t)MSDK_INT_FIFO_OVERFLOW;
    *out_flags = flags;
    return MSDK_OK;
}
