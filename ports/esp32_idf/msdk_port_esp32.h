#ifndef MSDK_PORT_ESP32_H
#define MSDK_PORT_ESP32_H

#include "driver/i2c_master.h"
#include "msdk/msdk_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Fill `io` with callbacks bound to an ESP-IDF new-style I2C master device
 * handle (i2c_master_bus_add_device()). The caller owns `dev_handle` and is
 * responsible for removing it after msdk_deinit().
 */
void msdk_port_esp32_bind(msdk_io_t *io, i2c_master_dev_handle_t dev_handle);

#ifdef __cplusplus
}
#endif

#endif /* MSDK_PORT_ESP32_H */
