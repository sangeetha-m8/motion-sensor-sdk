/*
 * msdk_regs.h - Internal register map. Not installed, not part of the ABI.
 *
 * Values follow the public InvenSense MPU-6050 register map (document
 * RM-MPU-6000A-00). Kept in one place so a device revision only touches
 * this file.
 */
#ifndef MSDK_REGS_H
#define MSDK_REGS_H

#define MSDK_REG_SMPLRT_DIV 0x19u
#define MSDK_REG_CONFIG 0x1Au       /* [2:0] DLPF_CFG                        */
#define MSDK_REG_GYRO_CONFIG 0x1Bu  /* [4:3] FS_SEL                          */
#define MSDK_REG_ACCEL_CONFIG 0x1Cu /* [4:3] AFS_SEL                         */
#define MSDK_REG_FIFO_EN 0x23u
#define MSDK_REG_INT_ENABLE 0x38u
#define MSDK_REG_INT_STATUS 0x3Au
#define MSDK_REG_ACCEL_XOUT_H 0x3Bu /* 14-byte burst: accel, temp, gyro     */
#define MSDK_REG_USER_CTRL 0x6Au
#define MSDK_REG_PWR_MGMT_1 0x6Bu
#define MSDK_REG_FIFO_COUNT_H 0x72u
#define MSDK_REG_FIFO_R_W 0x74u
#define MSDK_REG_WHO_AM_I 0x75u

#define MSDK_WHO_AM_I_VALUE 0x68u

/* PWR_MGMT_1 */
#define MSDK_PWR1_DEVICE_RESET 0x80u
#define MSDK_PWR1_SLEEP 0x40u
#define MSDK_PWR1_CLKSEL_PLL_XGYRO 0x01u

/* USER_CTRL */
#define MSDK_USERCTRL_FIFO_EN 0x40u
#define MSDK_USERCTRL_FIFO_RESET 0x04u

/* FIFO_EN: queue accel (bit3) + gyro X/Y/Z (bits 6/5/4) -> 12 bytes/frame */
#define MSDK_FIFO_EN_ACCEL_GYRO 0x78u
#define MSDK_FIFO_FRAME_BYTES 12u

/* INT_ENABLE / INT_STATUS bit positions */
#define MSDK_INT_BIT_DATA_RDY 0x01u
#define MSDK_INT_BIT_FIFO_OFLOW 0x10u

/* 14-byte data burst layout */
#define MSDK_BURST_BYTES 14u

#endif /* MSDK_REGS_H */
