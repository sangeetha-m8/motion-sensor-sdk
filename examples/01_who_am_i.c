/*
 * 01_who_am_i.c - The "hello world" of a new port: bind a transport, run
 * msdk_init(), print the device ID. If this doesn't work, nothing else
 * will - start here when bringing up a new board.
 *
 * This file is transport-agnostic reference code; #include the right
 * ports/<platform>/msdk_port_<platform>.h and swap `make_io()` for your
 * board before building.
 */
#include <stdio.h>

#include "msdk/msdk.h"

/* Replace with e.g. ports/linux_i2cdev/msdk_port_linux.h on your target. */
extern int msdk_port_linux_open(msdk_io_t *io, int bus_number);

int main(void) {
    msdk_io_t io;
    if (msdk_port_linux_open(&io, 1) != 0) { /* /dev/i2c-1 */
        fprintf(stderr, "failed to open I2C bus\n");
        return 1;
    }

    msdk_t dev;
    msdk_status_t st = msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY);
    if (st != MSDK_OK) {
        fprintf(stderr, "msdk_init failed: %s\n", msdk_status_str(st));
        return 1;
    }

    uint8_t id = 0;
    st = msdk_read_device_id(&dev, &id);
    if (st != MSDK_OK) {
        fprintf(stderr, "msdk_read_device_id failed: %s\n", msdk_status_str(st));
        return 1;
    }

    /* msdk_init() already validated this against the expected WHO_AM_I
     * value internally - if we got here, it matched. */
    printf("device id: 0x%02X\n", id);
    msdk_deinit(&dev);
    return 0;
}
