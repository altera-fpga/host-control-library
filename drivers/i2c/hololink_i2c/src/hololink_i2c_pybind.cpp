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
#include <vector>

#include <pybind11/pybind11.h>

#include "hcl/interfaces/i2c.h"
#include "hcl/pybind_helpers.h"
#include "hcl/pybind_i2c.h"

namespace py = pybind11;

namespace {

using HclPyStatus = hcl::pybind::Status;
using HclPyResult = hcl::pybind::Result;
using hcl::pybind::to_py_result;
using hcl::pybind::to_py_status;
using hcl::pybind::PyI2CMixin;

struct PyHololinkI2CState {
    py::object i2c;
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

static const hcl_i2c_interface vtable = {
    .init = [](hcl_i2c* i2c) {
        auto* state = static_cast<PyHololinkI2CState*>(i2c != nullptr ? i2c->context : nullptr);
        if (state == nullptr || state->i2c.is_none()) {
            return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
        }
        state->started = true;
        return hcl_status_ok();
    },
    .transfer = [](hcl_i2c* i2c,
                   std::uint8_t address,
                   const std::uint8_t* write_data,
                   std::size_t write_length,
                   std::uint8_t* read_data,
                   std::size_t read_length) {
        auto* state = static_cast<PyHololinkI2CState*>(i2c != nullptr ? i2c->context : nullptr);
        if (state == nullptr || state->i2c.is_none() ||
            (write_data == nullptr && write_length != 0u) ||
            (read_data == nullptr && read_length != 0u)) {
            return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
        }
        try {
            std::vector<std::uint8_t> write_bytes(write_data, write_data + write_length);
            py::object result = state->i2c.attr("i2c_transaction")(
                address, py::cast(write_bytes), read_length);
            const auto read_bytes = result.cast<std::vector<std::uint8_t>>();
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
    },
};

class PyHololinkI2C : public PyI2CMixin {
public:
    explicit PyHololinkI2C(py::object i2c)
        : PyI2CMixin(nullptr),
          state_(std::make_unique<PyHololinkI2CState>()) {
        if (i2c.is_none()) {
            throw std::invalid_argument("hololink i2c instance must not be None");
        }
        if (!py::hasattr(i2c, "i2c_transaction")) {
            throw std::invalid_argument("hololink i2c is invalid");
        }

        state_->i2c = std::move(i2c);
        state_->started = false;
        handle_ = hcl_i2c_create(state_.get(), &vtable);
        if (i2c_handle() == nullptr) {
            throw std::runtime_error("failed to create Hololink I2C driver");
        }
    }

    ~PyHololinkI2C() {
        if (i2c_handle() != nullptr) {
            hcl_i2c_destroy(i2c_handle());
            handle_ = nullptr;
        }
    }

    [[nodiscard]] std::uintptr_t _handle_address() const {
        return handle_address();
    }

private:
    std::unique_ptr<PyHololinkI2CState> state_;
};

}  // namespace

PYBIND11_MODULE(hololink_i2c, m) {
    m.doc() = "Hololink-backed I2C adapter";

    py::class_<PyHololinkI2C, std::shared_ptr<PyHololinkI2C>>(m, "HololinkI2C")
        .def(py::init<py::object>(), py::arg("i2c"))
        .def("_handle", &PyHololinkI2C::_handle_address)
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
