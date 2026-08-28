/*
 * 03_fifo_interrupt.c - Batch capture via the FIFO, gated by the
 * DATA_READY/FIFO_OVERFLOW interrupt status bits instead of polling every
 * sample individually. Shows the pattern for a GPIO-interrupt-driven
 * integration: on your MCU, an EXTI/GPIO ISR would set a flag and the main
 * loop would call msdk_int_status() + msdk_fifo_read() from there instead
 * of this free-running loop.
 */
#include <stdio.h>

#include "msdk/msdk.h"

extern int msdk_port_linux_open(msdk_io_t *io, int bus_number);

#define BATCH_SIZE 32

int main(void) {
    msdk_io_t io;
    if (msdk_port_linux_open(&io, 1) != 0) {
        fprintf(stderr, "failed to open I2C bus\n");
        return 1;
    }

    msdk_t dev;
    msdk_status_t st = msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY);
    if (st != MSDK_OK) {
        fprintf(stderr, "msdk_init failed: %s\n", msdk_status_str(st));
        return 1;
    }

    st = msdk_int_enable(&dev, MSDK_INT_FIFO_OVERFLOW);
    if (st != MSDK_OK) {
        fprintf(stderr, "msdk_int_enable failed: %s\n", msdk_status_str(st));
        return 1;
    }

    st = msdk_fifo_reset(&dev);
    if (st == MSDK_OK) {
        st = msdk_fifo_enable(&dev, true);
    }
    if (st != MSDK_OK) {
        fprintf(stderr, "FIFO setup failed: %s\n", msdk_status_str(st));
        return 1;
    }

    for (int batch = 0; batch < 5; ++batch) {
        uint32_t flags = 0;
        st = msdk_int_status(&dev, &flags);
        if (st == MSDK_OK && (flags & MSDK_INT_FIFO_OVERFLOW)) {
            fprintf(stderr, "FIFO overflow - consumer too slow, resetting\n");
            msdk_fifo_reset(&dev);
            continue;
        }

        msdk_raw_sample_t frames[BATCH_SIZE];
        size_t count = 0;
        st = msdk_fifo_read(&dev, frames, BATCH_SIZE, &count);
        if (st != MSDK_OK) {
            fprintf(stderr, "msdk_fifo_read failed: %s\n", msdk_status_str(st));
            break;
        }

        printf("batch %d: drained %zu frames\n", batch, count);
        for (size_t i = 0; i < count && i < 3; ++i) {
            printf("  accel=[%d %d %d] gyro=[%d %d %d]\n",
                   frames[i].accel[0], frames[i].accel[1], frames[i].accel[2],
                   frames[i].gyro[0], frames[i].gyro[1], frames[i].gyro[2]);
        }
    }

    msdk_fifo_enable(&dev, false);
    msdk_deinit(&dev);
    return 0;
}
