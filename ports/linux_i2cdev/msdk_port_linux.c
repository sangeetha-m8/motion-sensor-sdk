/*
 * msdk_port_linux.c - msdk_io_t binding for Linux i2c-dev (i2c-tools).
 *
 * Not part of the host CMake build (Linux-only headers) - build directly
 * with gcc on a Raspberry Pi / Linux SBC:
 *
 *   gcc -Iinclude -Isrc -Iports/linux_i2cdev \
 *       src/msdk.c ports/linux_i2cdev/msdk_port_linux.c your_app.c -o app
 *
 * This is the port a hardware-in-the-loop CI runner would use to exercise
 * the real device, alongside (not instead of) the mock-bus unit tests.
 */
#include "msdk_port_linux.h"

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

static int linux_write(void *ctx, uint8_t addr7, uint8_t reg, const uint8_t *data, size_t len) {
    int fd = *(int *)ctx;
    if (ioctl(fd, I2C_SLAVE, addr7) < 0) {
        return MSDK_PORT_EIO;
    }

    uint8_t buf[1 + 32];
    if (len > sizeof(buf) - 1) {
        return MSDK_PORT_EIO;
    }
    buf[0] = reg;
    memcpy(&buf[1], data, len);

    ssize_t written = write(fd, buf, len + 1);
    return (written == (ssize_t)(len + 1)) ? MSDK_PORT_OK : MSDK_PORT_EIO;
}

static int linux_read(void *ctx, uint8_t addr7, uint8_t reg, uint8_t *data, size_t len) {
    int fd = *(int *)ctx;
    if (ioctl(fd, I2C_SLAVE, addr7) < 0) {
        return MSDK_PORT_EIO;
    }
    if (write(fd, &reg, 1) != 1) {
        return MSDK_PORT_EIO;
    }
    ssize_t n = read(fd, data, len);
    return (n == (ssize_t)len) ? MSDK_PORT_OK : MSDK_PORT_EIO;
}

static void linux_delay_ms(void *ctx, uint32_t ms) {
    (void)ctx;
    struct timespec ts;
    ts.tv_sec = ms / 1000u;
    ts.tv_nsec = (long)(ms % 1000u) * 1000000L;
    nanosleep(&ts, NULL);
}

/* Backing storage for the fd, kept alive as long as `io` is in use. Static
 * because msdk_io_t.ctx must outlive the call - a single global instance is
 * fine for a CLI tool talking to one bus; embed it in your own struct if
 * you need more than one bus open at a time. */
static int g_fd = -1;

int msdk_port_linux_open(msdk_io_t *io, int bus_number) {
    char path[32];
    snprintf(path, sizeof(path), "/dev/i2c-%d", bus_number);

    g_fd = open(path, O_RDWR);
    if (g_fd < 0) {
        return MSDK_PORT_EIO;
    }

    io->write = linux_write;
    io->read = linux_read;
    io->delay_ms = linux_delay_ms;
    io->ctx = &g_fd;
    return MSDK_PORT_OK;
}

void msdk_port_linux_close(msdk_io_t *io) {
    (void)io;
    if (g_fd >= 0) {
        close(g_fd);
        g_fd = -1;
    }
}
