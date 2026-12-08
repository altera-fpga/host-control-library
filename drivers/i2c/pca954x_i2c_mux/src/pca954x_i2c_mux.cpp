/*
 * Copyright (c) 2026 Altera Corporation
 * SPDX-License-Identifier: Apache-2.0
 */

#include "hcl/drivers/pca954x_i2c_mux.hpp"

#include <utility>

namespace hcl::drivers {

PCA954xI2CMux::PCA954xI2CMux(std::shared_ptr<hcl::interfaces::I2C> parent,
                             std::uint8_t address,
                             std::uint8_t channel_count)
    : parent_(std::move(parent)),
      driver_(hcl_pca954x_i2c_mux_create(
          parent_ ? parent_->c_driver() : nullptr,
          address,
          channel_count)) {}

PCA954xI2CMux::~PCA954xI2CMux() {
    hcl_pca954x_i2c_mux_destroy(driver_);
    driver_ = nullptr;
}

std::shared_ptr<hcl::interfaces::I2C>
PCA954xI2CMux::channel(std::uint8_t channel) {
    if (driver_ == nullptr ||
        hcl_pca954x_i2c_mux_channel(driver_, channel) == nullptr) {
        return nullptr;
    }
    return std::make_shared<PCA954xI2CChannel>(shared_from_this(), channel);
}

hcl::Status PCA954xI2CMux::select(std::uint8_t channel) {
    return hcl::StatusHelper::to_status(
        hcl_pca954x_i2c_mux_select(driver_, channel));
}

hcl::Status PCA954xI2CMux::disable() {
    return hcl::StatusHelper::to_status(
        hcl_pca954x_i2c_mux_disable(driver_));
}

PCA954xI2CChannel::PCA954xI2CChannel(std::shared_ptr<PCA954xI2CMux> mux,
                                     std::uint8_t channel)
    : mux_(std::move(mux)), channel_(channel) {}

hcl_i2c* PCA954xI2CChannel::c_driver() const {
    if (mux_ == nullptr) {
        return nullptr;
    }
    return hcl_pca954x_i2c_mux_channel(mux_->c_driver(), channel_);
}

hcl::Status PCA954xI2CChannel::init() {
    hcl_i2c* i2c = c_driver();
    return hcl::StatusHelper::to_status(hcl_i2c_init(i2c));
}

hcl::Status PCA954xI2CChannel::transfer(std::uint8_t address,
                                        const std::uint8_t* write_data,
                                        std::size_t write_length,
                                        std::uint8_t* read_data,
                                        std::size_t read_length) {
    hcl_i2c* i2c = c_driver();
    return hcl::StatusHelper::to_status(hcl_i2c_transfer(i2c, address,
                                                         write_data, write_length,
                                                         read_data, read_length));
}

}  // namespace hcl::drivers
