/*
 * Copyright (c) 2026 Altera Corporation
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <stdint.h>

#include "hcl/interfaces/i2c.h"
#include "hcl/register_interface_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct hcl_pca954x_i2c_mux hcl_pca954x_i2c_mux;

/* The mux borrows an i2c parent; the caller must keep the parent alive for the mux lifetime. */
hcl_pca954x_i2c_mux* hcl_pca954x_i2c_mux_create(hcl_i2c* parent,
                                                uint8_t address,
                                                uint8_t channel_count);

void hcl_pca954x_i2c_mux_destroy(hcl_pca954x_i2c_mux* mux);

/* Channel handles are owned by the mux and remain valid until the mux is destroyed. */
hcl_i2c* hcl_pca954x_i2c_mux_channel(hcl_pca954x_i2c_mux* mux,
                                     uint8_t channel);

hcl_status hcl_pca954x_i2c_mux_select(hcl_pca954x_i2c_mux* mux,
                                      uint8_t channel);

hcl_status hcl_pca954x_i2c_mux_disable(hcl_pca954x_i2c_mux* mux);

#ifdef __cplusplus
}
#endif
