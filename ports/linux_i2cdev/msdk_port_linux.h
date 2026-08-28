#ifndef MSDK_PORT_LINUX_H
#define MSDK_PORT_LINUX_H

#include "msdk/msdk_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Open /dev/i2c-<bus_number> and fill `io` with callbacks bound to it via
 * Linux's i2c-dev + SMBus ioctl interface. Returns MSDK_PORT_OK, or
 * MSDK_PORT_EIO if the device node can't be opened.
 *
 * This is the port used to run the real msdk_init()/msdk_read_sample() path
 * against physical hardware from a Raspberry Pi (or any Linux SBC) in CI,
 * as a complement to the host-only mock-bus unit tests.
 */
int msdk_port_linux_open(msdk_io_t *io, int bus_number);

/** Close the file descriptor opened by msdk_port_linux_open(). */
void msdk_port_linux_close(msdk_io_t *io);

#ifdef __cplusplus
}
#endif

#endif /* MSDK_PORT_LINUX_H */
