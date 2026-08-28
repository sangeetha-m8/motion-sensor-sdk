#include "mock_i2c.h"

#include <string.h>

void mock_i2c_init(mock_i2c_t *m, uint8_t device_addr) {
    memset(m, 0, sizeof(*m));
    m->device_addr = device_addr;
    m->regs[0x75] = 0x68; /* WHO_AM_I default */
}

int mock_i2c_write(void *ctx, uint8_t addr7, uint8_t reg, const uint8_t *data, size_t len) {
    mock_i2c_t *m = (mock_i2c_t *)ctx;
    m->write_call_count++;

    if (addr7 != m->device_addr) {
        return MSDK_PORT_EIO;
    }
    if (m->fail_writes_in > 0) {
        m->fail_writes_in = 0;
        return m->injected_rc;
    }
    for (size_t i = 0; i < len; ++i) {
        m->regs[(uint8_t)(reg + i)] = data[i];
    }
    return MSDK_PORT_OK;
}

int mock_i2c_read(void *ctx, uint8_t addr7, uint8_t reg, uint8_t *data, size_t len) {
    mock_i2c_t *m = (mock_i2c_t *)ctx;
    m->read_call_count++;

    if (addr7 != m->device_addr) {
        return MSDK_PORT_EIO;
    }
    if (m->fail_reads_in > 0) {
        m->fail_reads_in = 0;
        return m->injected_rc;
    }
    for (size_t i = 0; i < len; ++i) {
        data[i] = m->regs[(uint8_t)(reg + i)];
    }
    return MSDK_PORT_OK;
}

void mock_i2c_delay_ms(void *ctx, uint32_t ms) {
    mock_i2c_t *m = (mock_i2c_t *)ctx;
    m->delay_ms_total += ms;
}
