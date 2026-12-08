/*
 * Copyright (c) 2026 Altera Corporation
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstdint>
#include <memory>
#include <stdexcept>

#include <pybind11/pybind11.h>

#include "hcl/drivers/pca954x_i2c_mux.h"
#include "hcl/pybind_i2c.h"

namespace py = pybind11;

namespace {

using hcl::pybind::PyI2CMixin;

class PyPCA954xI2CChannel : public PyI2CMixin {
public:
    PyPCA954xI2CChannel(hcl_i2c* handle,
                        std::shared_ptr<class PyPCA954xI2CMux> mux)
        : PyI2CMixin(handle), mux_(std::move(mux)) {}

    [[nodiscard]] std::uintptr_t _handle_address() const {
        return handle_address();
    }

private:
    std::shared_ptr<class PyPCA954xI2CMux> mux_;
};

class PyPCA954xI2CMux
    : public std::enable_shared_from_this<PyPCA954xI2CMux> {
public:
    PyPCA954xI2CMux(hcl_i2c* parent,
                    std::uint8_t address,
                    std::uint8_t channel_count)
        : mux_(hcl_pca954x_i2c_mux_create(parent, address, channel_count)) {
        if (mux_ == nullptr) {
            throw std::runtime_error("failed to create PCA954x I2C mux");
        }
    }

    ~PyPCA954xI2CMux() {
        hcl_pca954x_i2c_mux_destroy(mux_);
        mux_ = nullptr;
    }

    [[nodiscard]] hcl_pca954x_i2c_mux* c_driver() const { return mux_; }

    [[nodiscard]] std::uintptr_t _handle_address() const {
        return reinterpret_cast<std::uintptr_t>(mux_);
    }

    py::object select(std::uint8_t channel) {
        return hcl::pybind::to_py_status(
            hcl_pca954x_i2c_mux_select(mux_, channel));
    }

    py::object disable() {
        return hcl::pybind::to_py_status(
            hcl_pca954x_i2c_mux_disable(mux_));
    }

    std::shared_ptr<PyPCA954xI2CChannel> channel(std::uint8_t channel) {
        hcl_i2c* handle = hcl_pca954x_i2c_mux_channel(mux_, channel);
        if (handle == nullptr) {
            throw std::out_of_range("mux channel is out of range");
        }
        return std::make_shared<PyPCA954xI2CChannel>(
            handle, shared_from_this());
    }

private:
    hcl_pca954x_i2c_mux* mux_{nullptr};
};

}  // namespace

PYBIND11_MODULE(pca954x_i2c_mux, m) {
    m.doc() = "PCA954x I2C Mux Driver";

    py::class_<PyPCA954xI2CMux, std::shared_ptr<PyPCA954xI2CMux>>(m, "PCA954xI2CMux")
        .def(py::init([](py::object parent,
                         std::uint8_t address,
                         std::uint8_t channel_count) {
                if (parent.is_none()) {
                    throw std::invalid_argument("I2C parent must not be None");
                }
                if (!py::hasattr(parent, "_handle") && !py::hasattr(parent, "_handle_address")) {
                    throw std::invalid_argument("I2C parent is invalid");
                }

                py::object handle_method = py::hasattr(parent, "_handle")
                    ? parent.attr("_handle")
                    : parent.attr("_handle_address");
                auto* handle = reinterpret_cast<hcl_i2c*>(
                    handle_method().cast<std::uintptr_t>());
                return std::make_shared<PyPCA954xI2CMux>(handle, address, channel_count);
            }),
            py::arg("parent"),
            py::arg("address"),
            py::arg("channel_count") = 8u,
            py::keep_alive<1, 2>())
        .def("_handle", &PyPCA954xI2CMux::_handle_address)
        .def("channel", &PyPCA954xI2CMux::channel, py::arg("channel"))
        .def("select", &PyPCA954xI2CMux::select, py::arg("channel"))
        .def("disable", &PyPCA954xI2CMux::disable);

    py::class_<PyPCA954xI2CChannel, std::shared_ptr<PyPCA954xI2CChannel>>(m, "PCA954xI2CChannel")
        .def("_handle", &PyPCA954xI2CChannel::_handle_address)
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
