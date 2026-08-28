# API design notes

This document explains the *why* behind [`msdk.h`](../include/msdk/msdk.h),
so a reviewer (or a future contributor) doesn't have to reverse-engineer the
intent from the header alone.

## Every function returns `msdk_status_t`

No function returns a sensor value directly and no function silently no-ops
on bad input. A caller that ignores the return value gets a compiler warning
in most toolchains configured with `-Wunused-result`-style checks, and every
error path is a named enum value, not a magic negative number. See
[`msdk_status_str()`](../src/msdk.c) for turning a code into a log line.

## No dynamic allocation, caller owns the handle

`msdk_t` is a plain struct the caller places on the stack, in `.bss`, or
inside their own driver-context struct. There is no `msdk_create()` /
`msdk_destroy()` pair and no heap dependency, which matters on parts with a
few KB of RAM and no allocator, and makes worst-case memory usage visible at
link time instead of at runtime.

**Trade-off acknowledged:** the handle's fields are technically public (a C
struct has no `private`). An alternative is a fully opaque handle where the
public header only forward-declares `struct msdk_s;` and the caller passes a
`sizeof()`-provided byte buffer for storage. That buys real encapsulation at
the cost of the caller needing to know the struct's size (usually solved
with a `MSDK_HANDLE_SIZE` macro kept in sync by a static_assert in the .c
file). This SDK uses the simpler public-struct approach and documents the
fields as private-by-convention; flip to the opaque-buffer approach if the
team's ABI-stability bar is higher (e.g. shipping a prebuilt `.a` against
which third parties link across SDK versions).

## Portability: dependency injection, not `#ifdef`

The core (`src/msdk.c`) never includes a vendor HAL header. Every register
access goes through three function pointers ([`msdk_io_t`](../include/msdk/msdk_port.h))
supplied at `msdk_init()` time. Adding a new MCU means writing ~3 small
functions in `ports/<platform>/`, not touching the core - and it means the
core can be unit-tested on a host machine against a mock bus
([`tests/mock_i2c.c`](../tests/mock_i2c.c)), which is what actually catches
register-math bugs before they reach hardware.

## Error taxonomy

| Code | Meaning | Typical cause |
|---|---|---|
| `MSDK_ERR_NULL_ARG` | required pointer was NULL | programmer error |
| `MSDK_ERR_INVALID_ARG` | value out of the documented range | programmer error |
| `MSDK_ERR_NOT_INITIALIZED` | handle used before a successful `msdk_init()` | lifecycle bug |
| `MSDK_ERR_IO` | transport callback returned a generic failure | wiring, power, bus contention |
| `MSDK_ERR_TIMEOUT` | transport callback returned `MSDK_PORT_ETIMEDOUT` | bus stuck, clock stretching, dead device |
| `MSDK_ERR_BAD_DEVICE_ID` | WHO_AM_I didn't match | wrong part, wrong address, dead device |
| `MSDK_ERR_NOT_READY` | reserved for future non-blocking reads | - |
| `MSDK_ERR_BUFFER_TOO_SMALL` | reserved for future variable-length reads | - |

Splitting timeout from generic I/O failure matters in practice: a timeout on
a shared bus is often a transient contention issue worth retrying, while a
generic NACK/error more often means a wiring or address problem worth
surfacing to the user immediately.

## Naming convention

`msdk_<noun>_<verb>()` for anything operating on a sub-system (`msdk_fifo_read`,
`msdk_int_enable`), `msdk_<verb>()` for whole-device operations
(`msdk_init`, `msdk_configure`). Enums are `MSDK_<CATEGORY>_<VALUE>`. This is
mechanical on purpose - a third-party integrator should be able to guess a
function's name from the header's table of contents.

## Logging without a stdio dependency

`msdk_set_logger()` installs a callback that receives a level and a
**static string literal** - the core never formats a string, so there's no
`vsnprintf` pulled onto a part that may not want the code-size or stack cost.
If a project wants formatted diagnostics, wrap the level+message at the
integration layer with whatever logging library the firmware already uses.
