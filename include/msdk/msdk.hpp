/*
 * msdk.hpp - Minimal C++11 RAII wrapper around the C API.
 *
 * Header-only, no exceptions, no dynamic allocation, no STL containers -
 * safe to use on exception-disabled embedded C++ builds. Every call still
 * returns msdk_status_t; this only removes the init/deinit bookkeeping.
 */
#ifndef MSDK_HPP
#define MSDK_HPP

#include "msdk.h"

namespace msdk {

class Device {
public:
    Device() : handle_{}, valid_(false) {}

    Device(const Device &) = delete;
    Device &operator=(const Device &) = delete;

    ~Device() {
        if (valid_) {
            (void)msdk_deinit(&handle_);
        }
    }

    msdk_status_t begin(const msdk_io_t &io, uint8_t i2c_addr) {
        msdk_status_t st = msdk_init(&handle_, &io, i2c_addr);
        valid_ = (st == MSDK_OK);
        return st;
    }

    msdk_status_t configure(const msdk_config_t &cfg) {
        return msdk_configure(&handle_, &cfg);
    }

    msdk_status_t readSample(msdk_sample_t &out) {
        return msdk_read_sample(&handle_, &out);
    }

    msdk_status_t readRaw(msdk_raw_sample_t &out) {
        return msdk_read_raw(&handle_, &out);
    }

    msdk_status_t dataReady(bool &out) {
        return msdk_data_ready(&handle_, &out);
    }

    bool isValid() const { return valid_; }
    msdk_t *native() { return &handle_; }

private:
    msdk_t handle_;
    bool valid_;
};

} // namespace msdk

#endif /* MSDK_HPP */
