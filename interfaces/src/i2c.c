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

#include "hcl/interfaces/i2c.h"

#include <stdlib.h>
#include <string.h>

hcl_i2c* hcl_i2c_create(void* context,
                        const hcl_i2c_interface* vtable) {
    if (vtable == NULL) {
        return NULL;
    }

    hcl_i2c* i2c = (hcl_i2c*)calloc(1u, sizeof(*i2c));
    if (i2c == NULL) {
        return NULL;
    }

    i2c->context = context;
    i2c->vtable = vtable;
    return i2c;
}

void hcl_i2c_destroy(hcl_i2c* i2c) {
    free(i2c);
}

hcl_status hcl_i2c_init(hcl_i2c* i2c) {
    if (i2c == NULL || i2c->vtable == NULL || i2c->vtable->init == NULL) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }

    return i2c->vtable->init(i2c);
}

hcl_status hcl_i2c_transfer(hcl_i2c* i2c,
                            uint8_t address,
                            const uint8_t* write_data,
                            size_t write_length,
                            uint8_t* read_data,
                            size_t read_length) {
    if (i2c == NULL || i2c->vtable == NULL || i2c->vtable->transfer == NULL ||
        (write_data == NULL && write_length != 0u) ||
        (read_data == NULL && read_length != 0u)) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }

    return i2c->vtable->transfer(i2c, address, write_data, write_length,
                                 read_data, read_length);
}

static hcl_status append_register_address(uint16_t reg,
                                          hcl_i2c_reg_addr_mode mode,
                                          uint8_t* register_data,
                                          size_t* register_length) {
    switch (mode) {
        case HCL_I2C_REG_ADDR_8BIT:
            register_data[0] = (uint8_t)reg;
            *register_length = 1u;
            return hcl_status_ok();
        case HCL_I2C_REG_ADDR_16BIT_LE:
            register_data[0] = (uint8_t)reg;
            register_data[1] = (uint8_t)((uint32_t)reg >> 8u);
            *register_length = 2u;
            return hcl_status_ok();
        case HCL_I2C_REG_ADDR_16BIT_BE:
            register_data[0] = (uint8_t)((uint32_t)reg >> 8u);
            register_data[1] = (uint8_t)reg;
            *register_length = 2u;
            return hcl_status_ok();
        default:
            *register_length = 0u;
            return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }
}

hcl_status hcl_i2c_write(hcl_i2c* i2c,
                         uint8_t address,
                         uint16_t reg,
                         hcl_i2c_reg_addr_mode reg_addr_mode,
                         const uint8_t* data,
                         size_t data_length) {
    if (i2c == NULL || (data == NULL && data_length != 0u)) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }
    if (data_length > (size_t)-3) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }

    uint8_t* write_data = (uint8_t*)malloc(2u + data_length);
    if (write_data == NULL) {
        return hcl_status_error(HCL_STATUS_ALLOCATION_FAILED, NULL);
    }

    size_t register_length = 0u;
    hcl_status status = append_register_address(reg, reg_addr_mode,
                                                write_data, &register_length);
    if (!hcl_status_is_ok(&status)) {
        free(write_data);
        return status;
    }

    if (data_length != 0u) {
        memcpy(write_data + register_length, data, data_length);
    }

    status = hcl_i2c_transfer(i2c, address, write_data,
                              register_length + data_length, NULL, 0u);
    free(write_data);
    return status;
}

hcl_status hcl_i2c_read(hcl_i2c* i2c,
                        uint8_t address,
                        uint16_t reg,
                        hcl_i2c_reg_addr_mode reg_addr_mode,
                        uint8_t* read_data,
                        size_t data_length) {
    if (i2c == NULL || (read_data == NULL && data_length != 0u)) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }

    uint8_t register_data[2u];
    size_t register_length = 0u;
    hcl_status status = append_register_address(reg, reg_addr_mode,
                                                register_data, &register_length);
    if (!hcl_status_is_ok(&status)) return status;

    return hcl_i2c_transfer(i2c, address, register_data, register_length,
                            read_data, data_length);
}

hcl_status hcl_i2c_write_read(hcl_i2c* i2c,
                              uint8_t address,
                              uint16_t reg,
                              hcl_i2c_reg_addr_mode reg_addr_mode,
                              const uint8_t* write_data,
                              size_t write_length,
                              uint8_t* read_data,
                              size_t read_length) {
    if (i2c == NULL || (write_data == NULL && write_length != 0u) ||
        (read_data == NULL && read_length != 0u)) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }
    if (write_length > (size_t)-3) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }

    uint8_t* register_write_data = (uint8_t*)malloc(2u + write_length);
    if (register_write_data == NULL) {
        return hcl_status_error(HCL_STATUS_ALLOCATION_FAILED, NULL);
    }

    size_t register_length = 0u;
    hcl_status status = append_register_address(reg, reg_addr_mode,
                                                register_write_data, &register_length);
    if (!hcl_status_is_ok(&status)) {
        free(register_write_data);
        return status;
    }

    if (write_length != 0u) {
        memcpy(register_write_data + register_length, write_data, write_length);
    }

    status = hcl_i2c_transfer(i2c, address, register_write_data,
                              register_length + write_length,
                              read_data, read_length);
    free(register_write_data);
    return status;
}
