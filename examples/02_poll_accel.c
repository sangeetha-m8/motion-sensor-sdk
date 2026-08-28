/*
 * 02_poll_accel.c - Configure a full-scale range and poll converted
 * accel/gyro samples, waiting on the data-ready status bit each cycle.
 */
#include <stdio.h>

#include "msdk/msdk.h"

extern int msdk_port_linux_open(msdk_io_t *io, int bus_number);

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

    msdk_config_t cfg;
    msdk_config_init_defaults(&cfg);
    cfg.accel_fs = MSDK_ACCEL_FS_8G;
    cfg.gyro_fs = MSDK_GYRO_FS_1000DPS;
    st = msdk_configure(&dev, &cfg);
    if (st != MSDK_OK) {
        fprintf(stderr, "msdk_configure failed: %s\n", msdk_status_str(st));
        return 1;
    }

    for (int i = 0; i < 20; ++i) {
        bool ready = false;
        st = msdk_data_ready(&dev, &ready);
        if (st != MSDK_OK) {
            fprintf(stderr, "msdk_data_ready failed: %s\n", msdk_status_str(st));
            break;
        }
        if (!ready) {
            continue; /* a real app would sleep/yield here */
        }

        msdk_sample_t s;
        st = msdk_read_sample(&dev, &s);
        if (st != MSDK_OK) {
            fprintf(stderr, "msdk_read_sample failed: %s\n", msdk_status_str(st));
            break;
        }

        printf("accel g=[%.3f %.3f %.3f]  gyro dps=[%.2f %.2f %.2f]  temp=%.1fC\n",
               s.accel_g[0], s.accel_g[1], s.accel_g[2],
               s.gyro_dps[0], s.gyro_dps[1], s.gyro_dps[2], s.temp_c);
    }

    msdk_deinit(&dev);
    return 0;
}
