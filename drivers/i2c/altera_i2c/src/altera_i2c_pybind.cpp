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

#include <cstdint>
#include <memory>
#include <stdexcept>

#include <pybind11/pybind11.h>

#include "hcl/drivers/altera_i2c.h"
#include "hcl/pybind_helpers.h"
#include "hcl/pybind_i2c.h"
#include "hcl/register_interface.h"

namespace py = pybind11;

namespace {

using HclPyStatus = hcl::pybind::Status;
using HclPyResult = hcl::pybind::Result;
using hcl::pybind::to_py_result;
using hcl::pybind::to_py_status;
using hcl::pybind::PyI2CMixin;

class PyAlteraI2C : public PyI2CMixin {
public:
    PyAlteraI2C(hcl_register_interface* reg,
                std::uint32_t base_address,
                std::uint32_t sys_clk,
                std::uint32_t transaction_timeout_ms)
        : PyI2CMixin(
              hcl_altera_i2c_create(reg, base_address, sys_clk, transaction_timeout_ms)) {
        if (i2c_handle() == nullptr) {
            throw std::runtime_error("failed to create Altera I2C driver");
        }
    }

    ~PyAlteraI2C() {
        if (i2c_handle() != nullptr) {
            hcl_altera_i2c_destroy(i2c_handle());
            handle_ = nullptr;
        }
    }

    [[nodiscard]] std::uintptr_t _handle_address() const {
        return handle_address();
    }
};

}  // namespace

PYBIND11_MODULE(altera_i2c, m) {
    m.doc() = "Altera-backed I2C adapter";

    py::class_<PyAlteraI2C, std::shared_ptr<PyAlteraI2C>>(m, "AlteraI2C")
        .def(py::init([](py::object reg,
                         std::uint32_t base_address,
                         std::uint32_t sys_clk,
                         std::uint32_t transaction_timeout_ms) {
                if (reg.is_none()) {
                    throw std::invalid_argument("register interface must not be null");
                }
                if (!py::hasattr(reg, "_handle")) {
                    throw std::invalid_argument("register interface is invalid");
                }
                const std::uintptr_t handle_address = reg.attr("_handle")().cast<std::uintptr_t>();
                auto* handle = reinterpret_cast<hcl_register_interface*>(handle_address);
                return std::make_shared<PyAlteraI2C>(handle,
                                                     base_address,
                                                     sys_clk,
                                                     transaction_timeout_ms);
            }),
            py::arg("reg"),
            py::arg("base_address"),
            py::arg("sys_clk"),
            py::arg("transaction_timeout_ms") = 1000u,
            py::keep_alive<1, 2>())
        .def("_handle", &PyAlteraI2C::_handle_address)
        .def("init", &PyI2CMixin::init)
        .def("transfer", &PyI2CMixin::transfer,
             py::arg("address"), py::arg("write_data") = py::none(), py::arg("read_data") = py::none())
        .def("write", &PyI2CMixin::write,
             py::arg("address"), py::arg("reg"), py::arg("reg_addr_mode"), py::arg("data") = py::none())
        .def("read", &PyI2CMixin::read,
             py::arg("address"), py::arg("reg"), py::arg("reg_addr_mode"), py::arg("data_length") = 1u)
        .def("write_read", &PyI2CMixin::write_read,
             py::arg("address"), py::arg("reg"), py::arg("reg_addr_mode"),
             py::arg("write_data") = py::none(), py::arg("read_length") = 1u);
}
