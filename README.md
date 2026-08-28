# motion-sensor-sdk

A reference-quality I2C motion-sensor SDK, structured the way a
customer-facing embedded SDK should be: a portable core with zero platform
dependencies, dependency-injected I2C transport, full error propagation, a
host-runnable unit test suite against a mock bus, three MCU ports, worked
examples, and porting/API docs.

**Why this exists:** it's a self-contained proof of concept for reviewing
and restructuring an existing I2C sensor SDK — the register map targets the
publicly documented InvenSense MPU-6050 (WHO_AM_I `0x68`) specifically so
the whole thing can be shared without an NDA, while demonstrating the exact
architecture (portability, error handling, testability, docs) a
proprietary SDK would be refactored toward.

## Highlights

- **Portable core, zero HAL coupling** — [`src/msdk.c`](src/msdk.c) never
  includes a vendor header. All bus access goes through three injected
  function pointers ([`msdk_io_t`](include/msdk/msdk_port.h)).
- **Every function returns a typed status** — [`msdk_status_t`](include/msdk/msdk.h),
  with `MSDK_ERR_TIMEOUT` distinguished from `MSDK_ERR_IO` so callers can
  decide whether to retry.
- **No dynamic allocation** — the caller owns `msdk_t` storage; safe on
  parts with a few KB of RAM and no heap.
- **Hardware-free test suite** — [`tests/`](tests/) exercises the real core
  logic (register math, scale factors, FIFO framing, error propagation)
  against an in-memory mock I2C bus. `ctest` runs it on any host.
- **Three reference ports** — [STM32 HAL](ports/stm32_hal/), [ESP-IDF](ports/esp32_idf/),
  [Linux i2c-dev](ports/linux_i2cdev/) (the last doubles as a
  hardware-in-the-loop target for a Raspberry Pi).
- **C and C++** — the C API is the source of truth; [`msdk.hpp`](include/msdk/msdk.hpp)
  is a thin, header-only, exception-free RAII wrapper for C++11 builds.

## Quick example

```c
#include "msdk/msdk.h"
#include "msdk_port_linux.h"   /* or stm32 / esp32 - see ports/ */

msdk_io_t io;
msdk_port_linux_open(&io, 1);        /* /dev/i2c-1 */

msdk_t dev;
msdk_status_t st = msdk_init(&dev, &io, MSDK_I2C_ADDR_PRIMARY);
if (st != MSDK_OK) {
    fprintf(stderr, "init failed: %s\n", msdk_status_str(st));
    return 1;
}

msdk_sample_t sample;
msdk_read_sample(&dev, &sample);
printf("accel g=[%.2f %.2f %.2f]\n",
       sample.accel_g[0], sample.accel_g[1], sample.accel_g[2]);
```

See [`examples/`](examples/) for complete programs covering WHO_AM_I
bring-up, polled reads, and FIFO/interrupt-driven batch capture.

## Layout

```
include/msdk/     public API (msdk.h, msdk_port.h, msdk.hpp)
src/               core implementation + internal register map, no platform code
ports/             stm32_hal/, esp32_idf/, linux_i2cdev/ - msdk_io_t bindings
examples/          3 worked programs, WHO_AM_I -> polling -> FIFO/interrupt
tests/             host unit tests + mock I2C bus, no hardware required
docs/              API design rationale, porting guide, getting started
```

## Build & test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Builds the core as a static library and runs the full mock-bus test suite
on the host — no MCU or sensor required. CI ([`.github/workflows/ci.yml`](.github/workflows/ci.yml))
runs the same build + tests, plus `cppcheck` and a `clang-format` check, on
every push.

## Documentation

- [`docs/API.md`](docs/API.md) — design rationale for the public API
  (error taxonomy, why no dynamic allocation, the opaque-handle trade-off).
- [`docs/PORTING.md`](docs/PORTING.md) — how to add a new MCU platform and
  a hardware bring-up checklist.
- [`docs/getting-started.md`](docs/getting-started.md) — build, test, and
  first integration steps.

## Status

Proof-of-concept / portfolio reference, version `0.1.0`. Register map and
conversion formulas follow the public MPU-6050 datasheet; not affiliated
with or endorsed by InvenSense/TDK.

## License

[MIT](LICENSE)
