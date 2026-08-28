/*
 * msdk_port.h - Portability contract for the Motion Sensor SDK.
 *
 * The core library (src/msdk.c) contains NO vendor HAL includes and NO
 * platform #ifdefs. All bus access goes through the three function pointers
 * declared here. Each supported platform provides its own implementation
 * under ports/<platform>/ and hands an msdk_io_t to msdk_init().
 *
 * Contract:
 *   - All callbacks receive the user-supplied `ctx` pointer verbatim.
 *   - Callbacks return 0 (MSDK_PORT_OK) on success, negative on failure.
 *   - Returning MSDK_PORT_ETIMEDOUT lets the core surface MSDK_ERR_TIMEOUT
 *     distinctly from a generic bus error (MSDK_ERR_IO).
 *   - `addr7` is a 7-bit I2C address (not pre-shifted).
 *   - `reg` is the device register / sub-address for an 8-bit-addressed
 *     register file. Implementations typically do: write(addr, reg) then
 *     repeated-START read(addr, data,len).
 */
#ifndef MSDK_PORT_H
#define MSDK_PORT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MSDK_PORT_OK 0
#define MSDK_PORT_EIO (-1)
#define MSDK_PORT_ETIMEDOUT (-2)

/** Write `len` bytes to `reg` and following registers of device `addr7`. */
typedef int (*msdk_i2c_write_fn)(void *ctx, uint8_t addr7, uint8_t reg,
                                 const uint8_t *data, size_t len);

/** Read `len` bytes starting at `reg` of device `addr7`. */
typedef int (*msdk_i2c_read_fn)(void *ctx, uint8_t addr7, uint8_t reg,
                                uint8_t *data, size_t len);

/** Block for at least `ms` milliseconds. */
typedef void (*msdk_delay_ms_fn)(void *ctx, uint32_t ms);

/**
 * Transport binding passed to msdk_init(). Copied into the handle, so the
 * struct itself may be stack-allocated by the caller.
 */
typedef struct {
    msdk_i2c_write_fn write;
    msdk_i2c_read_fn read;
    msdk_delay_ms_fn delay_ms;
    void *ctx;
} msdk_io_t;

#ifdef __cplusplus
}
#endif

#endif /* MSDK_PORT_H */
