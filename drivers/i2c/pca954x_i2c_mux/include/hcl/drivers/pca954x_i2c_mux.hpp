/*
 * Copyright (c) 2026 Altera Corporation
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <cstdint>
#include <memory>

#include "hcl/drivers/pca954x_i2c_mux.h"
#include "hcl/interfaces/i2c.hpp"

namespace hcl::drivers {

class PCA954xI2CChannel final : public hcl::interfaces::I2C {
public:
    PCA954xI2CChannel(std::shared_ptr<PCA954xI2CMux> mux, std::uint8_t channel);
    ~PCA954xI2CChannel() override = default;

    [[nodiscard]] hcl_i2c* c_driver() const override;
    hcl::Status init() override;
    hcl::Status transfer(std::uint8_t address,
                         const std::uint8_t* write_data,
                         std::size_t write_length,
                         std::uint8_t* read_data,
                         std::size_t read_length) override;

private:
    std::shared_ptr<PCA954xI2CMux> mux_;
    std::uint8_t channel_;
};

class PCA954xI2CMux final : public std::enable_shared_from_this<PCA954xI2CMux> {
public:
    PCA954xI2CMux(std::shared_ptr<hcl::interfaces::I2C> parent,
                  std::uint8_t address,
                  std::uint8_t channel_count = 8u);
    ~PCA954xI2CMux();

    [[nodiscard]] hcl_pca954x_i2c_mux* c_driver() const { return driver_; }
    [[nodiscard]] std::shared_ptr<hcl::interfaces::I2C> channel(std::uint8_t channel);

    hcl::Status select(std::uint8_t channel);
    hcl::Status disable();

private:
    std::shared_ptr<hcl::interfaces::I2C> parent_;
    hcl_pca954x_i2c_mux* driver_{nullptr};
};

}  // namespace hcl::drivers
