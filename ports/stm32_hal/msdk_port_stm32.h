#ifndef MSDK_PORT_STM32_H
#define MSDK_PORT_STM32_H

#include "msdk/msdk_port.h"
#include "stm32xxxx_hal.h" /* substitute the HAL header for your STM32 family */

#ifdef __cplusplus
extern "C" {
#endif

/** Fill `io` with callbacks bound to an already-configured HAL I2C handle. */
void msdk_port_stm32_bind(msdk_io_t *io, I2C_HandleTypeDef *hi2c);

#ifdef __cplusplus
}
#endif

#endif /* MSDK_PORT_STM32_H */
