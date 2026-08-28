/*
 * msdk_port_esp32.c - msdk_io_t binding for ESP-IDF's new i2c_master driver
 * (idf.py >= v5.x). Not built by this repo's CMake - drop into an ESP-IDF
 * component alongside msdk.c and the include/ tree.
 *
 * Usage (bus + device setup is standard ESP-IDF, done by the caller):
 *   i2c_master_bus_handle_t bus;         // i2c_new_master_bus(...)
 *   i2c_master_dev_handle_t dev_handle;  // i2c_master_bus_add_device(...)
 *   msdk_io_t io;
 *   msdk_port_esp32_bind(&io, dev_handle);
 *   msdk_t dev;
 *   msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY);
 */
#include "msdk_port_esp32.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MSDK_ESP32_I2C_TIMEOUT_MS 50

static int esp32_write(void *ctx, uint8_t addr7, uint8_t reg, const uint8_t *data, size_t len) {
    (void)addr7; /* address is bound into the dev_handle at add_device() time */
    i2c_master_dev_handle_t dev_handle = (i2c_master_dev_handle_t)ctx;

    /* ESP-IDF has no register-addressed write primitive: prefix the register
     * address onto the payload. Fine for the small (<=6 byte) writes this
     * SDK performs; a larger payload would want a heap/DMA buffer instead. */
    uint8_t buf[1 + 16];
    if (len > sizeof(buf) - 1) {
        return MSDK_PORT_EIO;
    }
    buf[0] = reg;
    for (size_t i = 0; i < len; ++i) {
        buf[1 + i] = data[i];
    }

    esp_err_t err = i2c_master_transmit(dev_handle, buf, (int)(len + 1),
                                        MSDK_ESP32_I2C_TIMEOUT_MS);
    if (err == ESP_ERR_TIMEOUT) {
        return MSDK_PORT_ETIMEDOUT;
    }
    return (err == ESP_OK) ? MSDK_PORT_OK : MSDK_PORT_EIO;
}

static int esp32_read(void *ctx, uint8_t addr7, uint8_t reg, uint8_t *data, size_t len) {
    (void)addr7;
    i2c_master_dev_handle_t dev_handle = (i2c_master_dev_handle_t)ctx;

    esp_err_t err = i2c_master_transmit_receive(dev_handle, &reg, 1, data, len,
                                                MSDK_ESP32_I2C_TIMEOUT_MS);
    if (err == ESP_ERR_TIMEOUT) {
        return MSDK_PORT_ETIMEDOUT;
    }
    return (err == ESP_OK) ? MSDK_PORT_OK : MSDK_PORT_EIO;
}

static void esp32_delay_ms(void *ctx, uint32_t ms) {
    (void)ctx;
    vTaskDelay(pdMS_TO_TICKS(ms));
}

void msdk_port_esp32_bind(msdk_io_t *io, i2c_master_dev_handle_t dev_handle) {
    io->write = esp32_write;
    io->read = esp32_read;
    io->delay_ms = esp32_delay_ms;
    io->ctx = dev_handle;
}
