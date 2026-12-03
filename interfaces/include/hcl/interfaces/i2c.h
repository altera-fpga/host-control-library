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

#include <stdint.h>
#include <stddef.h>

#include "hcl/register_interface_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct hcl_i2c hcl_i2c;
typedef struct hcl_i2c_interface hcl_i2c_interface;

typedef enum hcl_i2c_reg_addr_mode {
    HCL_I2C_REG_ADDR_8BIT = 0,
    HCL_I2C_REG_ADDR_16BIT_LE = 1,
    HCL_I2C_REG_ADDR_16BIT_BE = 2
} hcl_i2c_reg_addr_mode;

typedef struct hcl_i2c_interface {
    hcl_status (*init)(hcl_i2c* i2c);
    hcl_status (*transfer)(hcl_i2c* i2c,
                           uint8_t address,
                           const uint8_t* write_data,
                           size_t write_length,
                           uint8_t* read_data,
                           size_t read_length);
} hcl_i2c_interface;

struct hcl_i2c {
    void* context;
    const hcl_i2c_interface* vtable;
};

hcl_i2c* hcl_i2c_create(void* context,
                        const hcl_i2c_interface* vtable);
void hcl_i2c_destroy(hcl_i2c* i2c);

hcl_status hcl_i2c_init(hcl_i2c* i2c);

/* Raw transfer implemented by I2C drivers. */
hcl_status hcl_i2c_transfer(hcl_i2c* i2c,
                            uint8_t address,
                            const uint8_t* write_data,
                            size_t write_length,
                            uint8_t* read_data,
                            size_t read_length);

hcl_status hcl_i2c_write(hcl_i2c* i2c,
                         uint8_t address,
                         uint16_t reg,
                         hcl_i2c_reg_addr_mode reg_addr_mode,
                         const uint8_t* data,
                         size_t data_length);
hcl_status hcl_i2c_read(hcl_i2c* i2c,
                        uint8_t address,
                        uint16_t reg,
                        hcl_i2c_reg_addr_mode reg_addr_mode,
                        uint8_t* read_data,
                        size_t data_length);
hcl_status hcl_i2c_write_read(hcl_i2c* i2c,
                              uint8_t address,
                              uint16_t reg,
                              hcl_i2c_reg_addr_mode reg_addr_mode,
                              const uint8_t* write_data,
                              size_t write_length,
                              uint8_t* read_data,
                              size_t read_length);

#ifdef __cplusplus
}
#endif
