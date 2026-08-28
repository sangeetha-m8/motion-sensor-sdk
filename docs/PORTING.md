# Porting to a new MCU / platform

Porting this SDK means implementing three functions and populating an
[`msdk_io_t`](../include/msdk/msdk_port.h). No other file needs to change.

## 1. Implement the three callbacks

```c
int  my_i2c_write(void *ctx, uint8_t addr7, uint8_t reg, const uint8_t *data, size_t len);
int  my_i2c_read (void *ctx, uint8_t addr7, uint8_t reg, uint8_t *data, size_t len);
void my_delay_ms (void *ctx, uint32_t ms);
```

- `addr7` is a **7-bit** address - shift it yourself if your HAL wants an
  8-bit address (`addr7 << 1`), as the STM32 port does.
- `reg` is the register/sub-address to seek to before the transfer. Most
  HALs have a "memory write/read" helper that does register-addressed I2C in
  one call (`HAL_I2C_Mem_Read`, `i2c_master_transmit_receive`, SMBus block
  read); use it if available. If your HAL only exposes raw transmit/receive,
  prefix `reg` onto the write payload and do a write-then-read-with-repeated-START
  for reads (see `ports/linux_i2cdev` for a raw-ioctl example).
- Return `MSDK_PORT_OK` (0) on success, `MSDK_PORT_ETIMEDOUT` for a timeout
  your HAL can distinguish, `MSDK_PORT_EIO` for anything else. The core maps
  these to `MSDK_ERR_TIMEOUT` / `MSDK_ERR_IO` respectively - getting the
  timeout case right is worth it, since it changes whether calling code
  should retry or bail.

## 2. Write a `msdk_port_<platform>_bind()` helper

Not required by the core, but keeps every port's public surface consistent
(see `ports/stm32_hal/msdk_port_stm32.h` and `ports/esp32_idf/msdk_port_esp32.h`):

```c
void msdk_port_<platform>_bind(msdk_io_t *io, <your bus handle type> handle);
```

## 3. Add the source to your build

This SDK ships as source, not a prebuilt library, specifically so it can be
dropped into whatever build system the target project already uses
(CubeIDE, PlatformIO, ESP-IDF `CMakeLists.txt`/`component.mk`, a bare
Makefile). You need:

- `include/msdk/` on the include path
- `src/msdk.c` (and `src/msdk_regs.h`, kept private - do not add `src/` to a
  *public* include path)
- your `ports/<platform>/msdk_port_<platform>.c`

## 4. Bring-up checklist

1. Build `examples/01_who_am_i.c` (swap in your port's `_open`/`_bind`
   call) - confirms wiring, address, and WHO_AM_I before anything else.
2. If step 1 returns `MSDK_ERR_TIMEOUT`, check pull-ups and bus speed before
   suspecting software.
3. If step 1 returns `MSDK_ERR_BAD_DEVICE_ID`, check `MSDK_I2C_ADDR_PRIMARY`
   vs `MSDK_I2C_ADDR_SECONDARY` (the AD0/SDO strap).
4. Run `examples/02_poll_accel.c` to confirm data conversion looks sane at
   rest (accel Z near ±1 g, gyro near 0 dps).
5. Run `examples/03_fifo_interrupt.c` to exercise the batch/interrupt path.
6. Port `tests/mock_i2c.c`'s pattern to run the *existing* unit test suite
   against your platform's toolchain (host-compiled, no hardware needed) to
   confirm the port's compiler/flags produce a clean build before touching
   real silicon.
