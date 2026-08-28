# Changelog

All notable changes to this project are documented in this file.
Format loosely follows [Keep a Changelog](https://keepachangelog.com/); this
project uses [semantic versioning](https://semver.org/).

## [0.1.0] - 2026-08-29

### Added
- Initial reference SDK: `msdk_init`, `msdk_configure`, `msdk_read_raw`,
  `msdk_read_sample`, FIFO (`msdk_fifo_*`), interrupt status
  (`msdk_int_*`), and an injectable logger.
- Portability layer (`msdk_io_t`) with STM32 HAL, ESP-IDF, and Linux
  i2c-dev reference ports.
- Host unit test suite against a mock I2C bus (no hardware required).
- C++11 header-only RAII wrapper (`msdk.hpp`).
- Three worked examples and porting/API documentation.
