/*
 * Copyright (c) 2026 Altera Corporation
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "hcl/drivers/hololink_i2c.hpp"

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

#if __has_include(<hololink/core/hololink.hpp>)
#include <hololink/core/hololink.hpp>

namespace hcl::drivers {

struct HololinkI2CContext {
    std::shared_ptr<hololink::Hololink::I2c> i2c;
    bool started{false};
};

static hcl_status i2c_status_error(hcl_status_code code,
                                   std::uint8_t address,
                                   std::uint32_t reg,
                                   std::uint32_t data) {
    const hcl_register_context context = {
        static_cast<std::uint32_t>(address),
        static_cast<std::uint32_t>(reg),
        static_cast<std::uint32_t>(data),
    };
    return hcl_status_error(code, &context);
}

static hcl_status vtable_init(void* context) {
    auto* state = static_cast<HololinkI2CContext*>(context);
    if (state == nullptr || state->i2c == nullptr) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }

    if (!state->started) {
        state->started = true;
    }
    return hcl_status_ok();
}

static hcl_status vtable_transfer(hcl_i2c* i2c,
                                  std::uint8_t address,
                                  const std::uint8_t* write_data,
                                  std::size_t write_length,
                                  std::uint8_t* read_data,
                                  std::size_t read_length) {
    auto* state = static_cast<HololinkI2CContext*>(i2c != nullptr ? i2c->context : nullptr);
    if (state == nullptr || state->i2c == nullptr ||
        (write_data == nullptr && write_length != 0u) ||
        (read_data == nullptr && read_length != 0u)) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }

    try {
        std::vector<std::uint8_t> write_bytes(write_data, write_data + write_length);
        const auto read_bytes = state->i2c->i2c_transaction(address, write_bytes, read_length);
        if (read_bytes.size() < read_length) {
            return i2c_status_error(HCL_STATUS_TRANSPORT_ERROR, address, 0u, 0u);
        }
        if (read_length != 0u) {
            std::copy(read_bytes.begin(), read_bytes.begin() + read_length, read_data);
        }
        return hcl_status_ok();
    } catch (const std::exception&) {
        return i2c_status_error(HCL_STATUS_TRANSPORT_ERROR, address, 0u, 0u);
    }
}

static const hcl_i2c_interface vtable = {
    .init = [](hcl_i2c* i2c) {
        auto* state = static_cast<HololinkI2CContext*>(i2c != nullptr ? i2c->context : nullptr);
        if (state == nullptr) {
            return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
        }
        return vtable_init(state);
    },
    .transfer = [](hcl_i2c* i2c,
                   std::uint8_t address,
                   const std::uint8_t* write_data,
                   std::size_t write_length,
                   std::uint8_t* read_data,
                   std::size_t read_length) {
        return vtable_transfer(i2c, address, write_data, write_length,
                               read_data, read_length);
    },
};

}  // namespace

namespace hcl::drivers {

HololinkI2C::HololinkI2C(std::shared_ptr<hololink::Hololink::I2c> i2c)
    : i2c_(std::move(i2c)), driver_(nullptr), started_(false) {
    if (!i2c_) {
        throw std::invalid_argument("hololink i2c instance must not be null");
    }

    auto* context = new HololinkI2CContext{i2c_};
    driver_ = hcl_i2c_create(context, &vtable);
    if (driver_ == nullptr) {
        delete context;
        throw std::runtime_error("failed to create Hololink I2C driver");
    }
}

HololinkI2C::~HololinkI2C() {
    if (driver_ != nullptr) {
        auto* state = static_cast<HololinkI2CContext*>(driver_->context);
        delete state;
        hcl_i2c_destroy(driver_);
        driver_ = nullptr;
    }
}

hcl::Status HololinkI2C::init() {
    if (driver_ == nullptr || i2c_ == nullptr) {
        return hcl::Status::error(StatusCode::InvalidArgument);
    }

    started_ = true;
    return hcl::StatusHelper::to_status(hcl_i2c_init(driver_));
}

hcl::Status HololinkI2C::transfer(std::uint8_t address,
                                  const std::uint8_t* write_data,
                                  std::size_t write_length,
                                  std::uint8_t* read_data,
                                  std::size_t read_length) {
    return hcl::StatusHelper::to_status(hcl_i2c_transfer(driver_, address,
                                                         write_data, write_length,
                                                         read_data, read_length));
}
}  // namespace hcl::drivers

#endif  // __has_include(<hololink/core/hololink.hpp>)
