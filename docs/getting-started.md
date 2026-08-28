# Getting started

## Build and run the tests (any host with CMake + a C compiler)

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

This builds `libmsdk.a` from `src/msdk.c` alone (no hardware, no platform
headers) and runs `tests/test_msdk.c` against the in-memory mock I2C bus in
`tests/mock_i2c.c`.

## Use it on real hardware

1. Pick your platform's port under `ports/` (`stm32_hal`, `esp32_idf`, or
   `linux_i2cdev` for a Raspberry-Pi-class SBC) and read its header comment.
2. Add `include/`, `src/msdk.c`, and your chosen port's `.c`/`.h` to your
   project.
3. Bind an `msdk_io_t` with that port's `_bind()`/`_open()` helper, then:

```c
msdk_io_t io;
/* e.g. msdk_port_stm32_bind(&io, &hi2c1); */

msdk_t dev;
msdk_status_t st = msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY);
if (st != MSDK_OK) {
    /* handle: msdk_status_str(st) */
}

msdk_sample_t sample;
st = msdk_read_sample(&dev, &sample);
```

See `examples/01_who_am_i.c` through `examples/03_fifo_interrupt.c` for
complete programs, and [`docs/PORTING.md`](PORTING.md) if your MCU isn't one
of the three ports included here.

## Not building against real silicon yet?

That's fine - the point of the mock-bus test suite is that the core logic
(register math, scale factors, error propagation, FIFO framing) is fully
verified before a single wire is connected. Hardware bring-up should only
be debugging the *port*, not the SDK.
