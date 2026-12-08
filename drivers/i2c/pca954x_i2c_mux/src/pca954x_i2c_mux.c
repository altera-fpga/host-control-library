/*
 * Copyright (c) 2026 Altera Corporation
 * SPDX-License-Identifier: Apache-2.0
 */

#include "hcl/drivers/pca954x_i2c_mux.h"

#include <pthread.h>
#include <stdlib.h>

struct hcl_pca954x_i2c_mux {
    hcl_i2c* parent;
    uint8_t address;
    uint8_t channel_count;
    uint8_t selected;
    hcl_i2c** channels;
    pthread_mutex_t lock;
};

typedef struct {
    hcl_pca954x_i2c_mux* mux;
    uint8_t channel;
} hcl_pca954x_channel_context;

static hcl_status vtable_init(hcl_i2c* i2c) {
    hcl_pca954x_channel_context* context =
        i2c != NULL ? (hcl_pca954x_channel_context*)i2c->context : NULL;
    if (context == NULL || context->mux == NULL) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }

    hcl_pca954x_i2c_mux* mux = context->mux;
    hcl_status status = hcl_i2c_init(mux->parent);
    return status;
}

static hcl_status vtable_transfer(hcl_i2c* i2c,
                                  uint8_t address,
                                  const uint8_t* write_data,
                                  size_t write_length,
                                  uint8_t* read_data,
                                  size_t read_length) {
    hcl_pca954x_channel_context* context =
        i2c != NULL ? (hcl_pca954x_channel_context*)i2c->context : NULL;
    if (context == NULL || context->mux == NULL ||
        (write_data == NULL && write_length != 0u) ||
        (read_data == NULL && read_length != 0u)) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }

    hcl_pca954x_i2c_mux* mux = context->mux;
    if (context->channel >= mux->channel_count) {
        return hcl_status_error(HCL_STATUS_OUT_OF_RANGE, NULL);
    }

    pthread_mutex_lock(&mux->lock);

    hcl_status status;
    if (mux->selected != (uint8_t)(1u << context->channel)) {
        uint8_t control = (uint8_t)(1u << context->channel);
        status = hcl_i2c_transfer(mux->parent, mux->address,
                                  &control, 1u, NULL, 0u);
        if (!hcl_status_is_ok(&status)) {
            pthread_mutex_unlock(&mux->lock);
            return status;
        }

        mux->selected = control;
    }

    status = hcl_i2c_transfer(mux->parent, address,
                              write_data, write_length,
                              read_data, read_length);

    pthread_mutex_unlock(&mux->lock);

    return status;
}

static const hcl_i2c_interface vtable = {
    .init = vtable_init,
    .transfer = vtable_transfer,
};

hcl_pca954x_i2c_mux* hcl_pca954x_i2c_mux_create(hcl_i2c* parent,
                                                uint8_t address,
                                                uint8_t channel_count) {
    if (parent == NULL || address > 0x7Fu || channel_count == 0u || channel_count > 8u) {
        return NULL;
    }

    hcl_pca954x_i2c_mux* mux = (hcl_pca954x_i2c_mux*)calloc(1u, sizeof(*mux));
    if (mux == NULL) {
        return NULL;
    }

    mux->channels = (hcl_i2c**)calloc(channel_count, sizeof(*mux->channels));
    if (mux->channels == NULL) {
        free(mux);
        return NULL;
    }

    mux->parent = parent;
    mux->address = address;
    mux->channel_count = channel_count;
    mux->selected = 0u;
    if (pthread_mutex_init(&mux->lock, NULL) != 0) {
        free(mux->channels);
        free(mux);
        return NULL;
    }

    for (uint8_t channel = 0u; channel < channel_count; ++channel) {
        hcl_pca954x_channel_context* context =
            (hcl_pca954x_channel_context*)calloc(1u, sizeof(*context));
        if (context == NULL) {
            hcl_pca954x_i2c_mux_destroy(mux);
            return NULL;
        }
        context->mux = mux;
        context->channel = channel;

        mux->channels[channel] = hcl_i2c_create(context, &vtable);
        if (mux->channels[channel] == NULL) {
            free(context);
            hcl_pca954x_i2c_mux_destroy(mux);
            return NULL;
        }
    }

    return mux;
}

void hcl_pca954x_i2c_mux_destroy(hcl_pca954x_i2c_mux* mux) {
    if (mux == NULL) {
        return;
    }

    pthread_mutex_lock(&mux->lock);
    if (mux->channels != NULL) {
        for (uint8_t channel = 0u; channel < mux->channel_count; ++channel) {
            hcl_i2c* i2c = mux->channels[channel];
            if (i2c != NULL) {
                free(i2c->context);
                hcl_i2c_destroy(i2c);
            }
        }
        free(mux->channels);
    }

    pthread_mutex_unlock(&mux->lock);
    pthread_mutex_destroy(&mux->lock);
    free(mux);
}

hcl_i2c* hcl_pca954x_i2c_mux_channel(hcl_pca954x_i2c_mux* mux,
                                     uint8_t channel) {
    if (mux == NULL || channel >= mux->channel_count) {
        return NULL;
    }
    return mux->channels[channel];
}

hcl_status hcl_pca954x_i2c_mux_select(hcl_pca954x_i2c_mux* mux,
                                      uint8_t channel) {
    if (mux == NULL || channel >= mux->channel_count) {
        return hcl_status_error(HCL_STATUS_OUT_OF_RANGE, NULL);
    }

    uint8_t control = (uint8_t)(1u << channel);

    pthread_mutex_lock(&mux->lock);
    hcl_status status = hcl_i2c_transfer(mux->parent, mux->address,
                                         &control, 1u, NULL, 0u);
    if (hcl_status_is_ok(&status)) {
        mux->selected = control;
    }
    pthread_mutex_unlock(&mux->lock);

    return status;
}

hcl_status hcl_pca954x_i2c_mux_disable(hcl_pca954x_i2c_mux* mux) {
    if (mux == NULL) {
        return hcl_status_error(HCL_STATUS_INVALID_ARGUMENT, NULL);
    }

    uint8_t control = 0u;

    pthread_mutex_lock(&mux->lock);
    hcl_status status = hcl_i2c_transfer(mux->parent, mux->address,
                                         &control, 1u, NULL, 0u);
    if (hcl_status_is_ok(&status)) {
        mux->selected = control;
    }
    pthread_mutex_unlock(&mux->lock);

    return status;
}
