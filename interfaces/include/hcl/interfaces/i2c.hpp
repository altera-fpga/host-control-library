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

#pragma once

#include <cstdint>
#include <vector>

#include "hcl/interfaces/i2c.h"
#include "hcl/register_interface_common.hpp"

namespace hcl::interfaces {

class I2C {
public:
    virtual ~I2C() = default;

    [[nodiscard]] virtual hcl_i2c* c_driver() const = 0;

    virtual hcl::Status init() = 0;

    virtual hcl::Status transfer(std::uint8_t address,
                                 const std::uint8_t* write_data,
                                 std::size_t write_length,
                                 std::uint8_t* read_data,
                                 std::size_t read_length) = 0;

    hcl::Status write(std::uint8_t address,
                      std::uint16_t reg,
                      hcl_i2c_reg_addr_mode reg_addr_mode,
                      const std::uint8_t* data,
                      std::size_t data_length) {
        return hcl::StatusHelper::to_status(hcl_i2c_write(c_driver(), address, reg,
                                                          reg_addr_mode, data, data_length));
    }

    [[nodiscard]] hcl::Result<std::vector<std::uint8_t>> read(std::uint8_t address,
                                                              std::uint16_t reg,
                                                              hcl_i2c_reg_addr_mode reg_addr_mode,
                                                              std::size_t data_length) {
        std::vector<std::uint8_t> value(data_length);
        hcl_status status = hcl_i2c_read(c_driver(), address, reg, reg_addr_mode,
                                         value.data(), value.size());
        return hcl::StatusHelper::to_result(status, std::move(value));
    }

    [[nodiscard]] hcl::Result<std::vector<std::uint8_t>> write_read(std::uint8_t address,
                                                                    std::uint16_t reg,
                                                                    hcl_i2c_reg_addr_mode reg_addr_mode,
                                                                    const std::uint8_t* write_data,
                                                                    std::size_t write_length,
                                                                    std::size_t read_length) {
        std::vector<std::uint8_t> value(read_length);
        hcl_status status = hcl_i2c_write_read(c_driver(), address, reg, reg_addr_mode,
                                               write_data, write_length,
                                               value.data(), value.size());
        return hcl::StatusHelper::to_result(status, std::move(value));
    }
};

}  // namespace hcl::interfaces
