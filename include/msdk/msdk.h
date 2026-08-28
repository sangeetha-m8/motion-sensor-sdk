/*
 * msdk.h - Public API for the Motion Sensor SDK (reference implementation).
 *
 * Target device: a generic 6-axis I2C IMU whose register layout matches the
 * widely documented InvenSense MPU-6050 (WHO_AM_I 0x75 -> 0x68). The public
 * datasheet is used deliberately so this SDK can be shared without an NDA.
 *
 * Design principles (see docs/API.md for the rationale):
 *   1. Every entry point returns msdk_status_t. No silent failure.
 *   2. No dynamic allocation. The caller owns the msdk_t handle storage.
 *   3. No platform code in the core - all bus access via msdk_io_t (msdk_port.h).
 *   4. Consistent naming: msdk_<noun>_<verb>() / msdk_<verb>().
 *   5. NULL / range checks on every argument that crosses the boundary.
 */
#ifndef MSDK_H
#define MSDK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "msdk_port.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MSDK_VERSION_MAJOR 0
#define MSDK_VERSION_MINOR 1
#define MSDK_VERSION_PATCH 0
#define MSDK_VERSION_STR "0.1.0"

/** 7-bit I2C addresses selected by the AD0 / SDO strap pin. */
#define MSDK_I2C_ADDR_PRIMARY 0x68u
#define MSDK_I2C_ADDR_SECONDARY 0x69u

/* -------------------------------------------------------------------------- */
/* Status codes                                                              */
/* -------------------------------------------------------------------------- */

typedef enum {
    MSDK_OK = 0,
    MSDK_ERR_NULL_ARG,         /**< a required pointer argument was NULL       */
    MSDK_ERR_INVALID_ARG,      /**< value out of range / unsupported enum      */
    MSDK_ERR_NOT_INITIALIZED,  /**< handle used before a successful msdk_init  */
    MSDK_ERR_IO,               /**< transport callback reported a bus error    */
    MSDK_ERR_TIMEOUT,          /**< transport callback reported a timeout      */
    MSDK_ERR_BAD_DEVICE_ID,    /**< WHO_AM_I did not match the expected value  */
    MSDK_ERR_NOT_READY,        /**< no fresh sample available                  */
    MSDK_ERR_BUFFER_TOO_SMALL, /**< caller buffer cannot hold the result       */
    MSDK_STATUS_COUNT          /**< sentinel, not a real status                */
} msdk_status_t;

/** Human-readable name for a status code. Never returns NULL. */
const char *msdk_status_str(msdk_status_t status);

/* -------------------------------------------------------------------------- */
/* Configuration                                                             */
/* -------------------------------------------------------------------------- */

typedef enum {
    MSDK_ACCEL_FS_2G = 0,
    MSDK_ACCEL_FS_4G = 1,
    MSDK_ACCEL_FS_8G = 2,
    MSDK_ACCEL_FS_16G = 3
} msdk_accel_fs_t;

typedef enum {
    MSDK_GYRO_FS_250DPS = 0,
    MSDK_GYRO_FS_500DPS = 1,
    MSDK_GYRO_FS_1000DPS = 2,
    MSDK_GYRO_FS_2000DPS = 3
} msdk_gyro_fs_t;

/** Digital low-pass filter setting (shared accel/gyro bandwidth). */
typedef enum {
    MSDK_DLPF_260HZ = 0,
    MSDK_DLPF_184HZ = 1,
    MSDK_DLPF_94HZ = 2,
    MSDK_DLPF_44HZ = 3,
    MSDK_DLPF_21HZ = 4,
    MSDK_DLPF_10HZ = 5,
    MSDK_DLPF_5HZ = 6
} msdk_dlpf_t;

typedef struct {
    msdk_accel_fs_t accel_fs;
    msdk_gyro_fs_t gyro_fs;
    msdk_dlpf_t dlpf;
    uint8_t sample_rate_div; /**< output rate = base_rate / (1 + div) */
} msdk_config_t;

/**
 * Populate `cfg` with a sane default (4 g, 500 dps, 44 Hz DLPF, ~200 Hz ODR).
 * Prefer this over a struct literal so new fields stay forward-compatible.
 */
msdk_status_t msdk_config_init_defaults(msdk_config_t *cfg);

/* -------------------------------------------------------------------------- */
/* Samples                                                                   */
/* -------------------------------------------------------------------------- */

/** Raw device counts, byte order already resolved to host. */
typedef struct {
    int16_t accel[3]; /**< X, Y, Z */
    int16_t gyro[3];  /**< X, Y, Z */
    int16_t temp_raw;
} msdk_raw_sample_t;

/** Converted units: g, degrees/second, degrees Celsius. */
typedef struct {
    float accel_g[3];
    float gyro_dps[3];
    float temp_c;
} msdk_sample_t;

/* -------------------------------------------------------------------------- */
/* Handle                                                                    */
/* -------------------------------------------------------------------------- */

/**
 * Device handle. Allocate one per physical sensor. The fields are exposed so
 * the handle can live in static storage; treat them as private - only the
 * msdk_* functions may touch them.
 */
typedef struct {
    msdk_io_t io;
    uint8_t i2c_addr;
    bool initialized;
    float accel_lsb_per_g;
    float gyro_lsb_per_dps;
} msdk_t;

/* -------------------------------------------------------------------------- */
/* Lifecycle                                                                 */
/* -------------------------------------------------------------------------- */

/**
 * Bind a transport, verify WHO_AM_I, wake the device and select a stable
 * clock. On any failure the handle is left un-initialized.
 *
 * @param dev       caller-owned handle storage (need not be zeroed)
 * @param io        transport callbacks; copied into the handle
 * @param i2c_addr  7-bit address, e.g. MSDK_I2C_ADDR_PRIMARY
 */
msdk_status_t msdk_init(msdk_t *dev, const msdk_io_t *io, uint8_t i2c_addr);

/** Put the device back to sleep and mark the handle un-initialized. */
msdk_status_t msdk_deinit(msdk_t *dev);

/** Apply a full-scale / bandwidth / rate configuration. */
msdk_status_t msdk_configure(msdk_t *dev, const msdk_config_t *cfg);

/* -------------------------------------------------------------------------- */
/* Data path                                                                 */
/* -------------------------------------------------------------------------- */

/** Read the WHO_AM_I register. */
msdk_status_t msdk_read_device_id(msdk_t *dev, uint8_t *out_id);

/** True if a new sample is waiting (DATA_RDY interrupt-status bit). */
msdk_status_t msdk_data_ready(msdk_t *dev, bool *out_ready);

/** One burst read of accel + temp + gyro as raw counts. */
msdk_status_t msdk_read_raw(msdk_t *dev, msdk_raw_sample_t *out);

/** As msdk_read_raw(), converted to g / dps / degC using the active scale. */
msdk_status_t msdk_read_sample(msdk_t *dev, msdk_sample_t *out);

/* -------------------------------------------------------------------------- */
/* FIFO                                                                      */
/* -------------------------------------------------------------------------- */

msdk_status_t msdk_fifo_enable(msdk_t *dev, bool enable);
msdk_status_t msdk_fifo_reset(msdk_t *dev);
msdk_status_t msdk_fifo_count(msdk_t *dev, uint16_t *out_bytes);

/**
 * Drain up to `max_samples` frames from the FIFO into `out`.
 * @param out_count  number of frames actually written (may be 0)
 */
msdk_status_t msdk_fifo_read(msdk_t *dev, msdk_raw_sample_t *out,
                             size_t max_samples, size_t *out_count);

/* -------------------------------------------------------------------------- */
/* Interrupts                                                                */
/* -------------------------------------------------------------------------- */

typedef enum {
    MSDK_INT_DATA_READY = 1u << 0,
    MSDK_INT_FIFO_OVERFLOW = 1u << 4
} msdk_int_flag_t;

/** Enable the OR of msdk_int_flag_t bits on the INT pin. */
msdk_status_t msdk_int_enable(msdk_t *dev, uint32_t flags);

/** Read-and-clear the interrupt status register into `out_flags`. */
msdk_status_t msdk_int_status(msdk_t *dev, uint32_t *out_flags);

/* -------------------------------------------------------------------------- */
/* Diagnostics                                                               */
/* -------------------------------------------------------------------------- */

typedef enum {
    MSDK_LOG_ERROR = 0,
    MSDK_LOG_WARN = 1,
    MSDK_LOG_INFO = 2,
    MSDK_LOG_DEBUG = 3
} msdk_log_level_t;

typedef void (*msdk_log_fn)(msdk_log_level_t level, const char *msg, void *ctx);

/**
 * Install a process-wide log sink (or NULL to disable). The SDK only ever
 * passes static strings - no formatting, no stdio dependency pulled in.
 */
void msdk_set_logger(msdk_log_fn fn, void *ctx);

#ifdef __cplusplus
}
#endif

#endif /* MSDK_H */
