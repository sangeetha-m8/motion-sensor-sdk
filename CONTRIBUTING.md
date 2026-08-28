# Contributing

## Build & test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Before opening a PR

- Format changed files: `clang-format -i <files>` (style in `.clang-format`).
- Add or update a mock-bus test in `tests/test_msdk.c` for any behavior
  change in `src/msdk.c` - the core must stay fully testable without
  hardware.
- Update `docs/API.md` if you change the public header's contract, and
  `CHANGELOG.md` under an `[Unreleased]` heading.
- Keep `src/msdk.c` free of platform `#include`s. New platform support goes
  under `ports/<platform>/`, implementing the three callbacks in
  [`msdk_port.h`](include/msdk/msdk_port.h) - see
  [`docs/PORTING.md`](docs/PORTING.md).

## Reporting a hardware bug

Include: sensor part number/rev, MCU + port used, `msdk_status_str()`
output, and - if possible - a bus trace (logic analyzer capture of the
failing transaction). Register-math bugs should first be reproduced as a
mock-bus unit test; that isolates whether the bug is in the SDK's math or in
a specific port's transport.
