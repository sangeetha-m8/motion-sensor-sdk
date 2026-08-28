/*
 * msdk_port_stm32.c - msdk_io_t binding for STM32Cube HAL.
 *
 * Not built by this repo's CMake (no STM32 toolchain available on a host
 * build) - drop this file plus msdk.c and the include/ tree into a
 * CubeIDE / CubeMX project that already configures an I2C peripheral.
 *
 * Usage:
 *   I2C_HandleTypeDef hi2c1;   // configured by CubeMX
 *   msdk_io_t io;
 *   msdk_port_stm32_bind(&io, &hi2c1);
 *   msdk_t dev;
 *   msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY);
 */
#include "msdk_port_stm32.h"

#include "stm32xxxx_hal.h" /* substitute the HAL header for your STM32 family */

#define MSDK_STM32_I2C_TIMEOUT_MS 50u

static int stm32_write(void *ctx, uint8_t addr7, uint8_t reg, const uint8_t *data, size_t len) {
    I2C_HandleTypeDef *hi2c = (I2C_HandleTypeDef *)ctx;
    HAL_StatusTypeDef rc = HAL_I2C_Mem_Write(
        hi2c, (uint16_t)(addr7 << 1), reg, I2C_MEMADD_SIZE_8BIT,
        (uint8_t *)data, (uint16_t)len, MSDK_STM32_I2C_TIMEOUT_MS);

    if (rc == HAL_TIMEOUT) {
        return MSDK_PORT_ETIMEDOUT;
    }
    return (rc == HAL_OK) ? MSDK_PORT_OK : MSDK_PORT_EIO;
}

static int stm32_read(void *ctx, uint8_t addr7, uint8_t reg, uint8_t *data, size_t len) {
    I2C_HandleTypeDef *hi2c = (I2C_HandleTypeDef *)ctx;
    HAL_StatusTypeDef rc = HAL_I2C_Mem_Read(
        hi2c, (uint16_t)(addr7 << 1), reg, I2C_MEMADD_SIZE_8BIT,
        data, (uint16_t)len, MSDK_STM32_I2C_TIMEOUT_MS);

    if (rc == HAL_TIMEOUT) {
        return MSDK_PORT_ETIMEDOUT;
    }
    return (rc == HAL_OK) ? MSDK_PORT_OK : MSDK_PORT_EIO;
}

static void stm32_delay_ms(void *ctx, uint32_t ms) {
    (void)ctx;
    HAL_Delay(ms);
}

void msdk_port_stm32_bind(msdk_io_t *io, I2C_HandleTypeDef *hi2c) {
    io->write = stm32_write;
    io->read = stm32_read;
    io->delay_ms = stm32_delay_ms;
    io->ctx = hi2c;
}
