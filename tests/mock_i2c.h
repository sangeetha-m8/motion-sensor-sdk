/*
 * mock_i2c.h - In-memory I2C register file used to unit-test msdk.c on the
 * host with no real hardware. Implements the msdk_io_t contract.
 */
#ifndef MOCK_I2C_H
#define MOCK_I2C_H

#include <stddef.h>
#include <stdint.h>

#include "msdk/msdk_port.h"

#define MOCK_I2C_REG_COUNT 256

typedef struct {
    uint8_t regs[MOCK_I2C_REG_COUNT];
    uint8_t device_addr; /* address the mock responds to */

    int write_call_count;
    int read_call_count;

    /* Fault injection: when >0, the Nth remaining call fails and the
     * counter is not decremented further (stays "armed" until it fires). */
    int fail_writes_in;    /* 0 = disabled, 1 = fail on next write */
    int fail_reads_in;     /* 0 = disabled, 1 = fail on next read  */
    int injected_rc;       /* MSDK_PORT_EIO or MSDK_PORT_ETIMEDOUT */

    uint32_t delay_ms_total; /* accumulates every delay_ms() call */
} mock_i2c_t;

void mock_i2c_init(mock_i2c_t *m, uint8_t device_addr);

/* msdk_io_t-compatible callbacks; ctx must be a mock_i2c_t*. */
int mock_i2c_write(void *ctx, uint8_t addr7, uint8_t reg, const uint8_t *data, size_t len);
int mock_i2c_read(void *ctx, uint8_t addr7, uint8_t reg, uint8_t *data, size_t len);
void mock_i2c_delay_ms(void *ctx, uint32_t ms);

#endif /* MOCK_I2C_H */
