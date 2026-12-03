/*
 * Copyright (c) 2026 Altera Corporation
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "hcl/interfaces/i2c.h"
#include "hcl/pybind_helpers.h"

namespace py = pybind11;

namespace hcl::pybind {

class PyI2CMixin {
public:
    explicit PyI2CMixin(hcl_i2c* handle) : handle_(handle) {}

    [[nodiscard]] hcl_i2c* i2c_handle() const { return handle_; }

    [[nodiscard]] std::uintptr_t handle_address() const {
        return reinterpret_cast<std::uintptr_t>(handle_);
    }

    py::object init() {
        return to_py_status(hcl_i2c_init(handle_));
    }

    py::object transfer(std::uint8_t address,
                        py::object write_data,
                        py::object read_data) {
        std::vector<std::uint8_t> write_bytes;
        if (!write_data.is_none()) {
            write_bytes = py::cast<std::vector<std::uint8_t>>(write_data);
        }

        std::vector<std::uint8_t> read_bytes;
        if (!read_data.is_none()) {
            read_bytes = py::cast<std::vector<std::uint8_t>>(read_data);
        }

        const hcl_status status = hcl_i2c_transfer(
            handle_, address,
            write_bytes.empty() ? nullptr : write_bytes.data(), write_bytes.size(),
            read_bytes.empty() ? nullptr : read_bytes.data(), read_bytes.size());
        return to_py_status(status);
    }

    py::object write(std::uint8_t address,
                     std::uint16_t reg,
                     hcl_i2c_reg_addr_mode reg_addr_mode,
                     py::object data) {
        std::vector<std::uint8_t> bytes;
        if (!data.is_none()) {
            bytes = py::cast<std::vector<std::uint8_t>>(data);
        }

        const hcl_status status = hcl_i2c_write(
            handle_, address, reg, reg_addr_mode,
            bytes.empty() ? nullptr : bytes.data(), bytes.size());
        return to_py_status(status);
    }

    py::object read(std::uint8_t address,
                    std::uint16_t reg,
                    hcl_i2c_reg_addr_mode reg_addr_mode,
                    std::size_t data_length) {
        std::vector<std::uint8_t> value(data_length);
        const hcl_status status = hcl_i2c_read(
            handle_, address, reg, reg_addr_mode,
            value.empty() ? nullptr : value.data(), value.size());
        return to_py_result(status, py::cast(value));
    }

    py::object write_read(std::uint8_t address,
                          std::uint16_t reg,
                          hcl_i2c_reg_addr_mode reg_addr_mode,
                          py::object write_data,
                          std::size_t read_length) {
        std::vector<std::uint8_t> write_bytes;
        if (!write_data.is_none()) {
            write_bytes = py::cast<std::vector<std::uint8_t>>(write_data);
        }

        std::vector<std::uint8_t> read_bytes(read_length);
        const hcl_status status = hcl_i2c_write_read(
            handle_, address, reg, reg_addr_mode,
            write_bytes.empty() ? nullptr : write_bytes.data(), write_bytes.size(),
            read_bytes.empty() ? nullptr : read_bytes.data(), read_bytes.size());
        return to_py_result(status, py::cast(read_bytes));
    }

protected:
    hcl_i2c* handle_{nullptr};
};

}  // namespace hcl::pybind
