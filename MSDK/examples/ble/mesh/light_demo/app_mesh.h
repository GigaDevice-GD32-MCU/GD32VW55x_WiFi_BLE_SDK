/*
 * Copyright (c) 2020 Nordic Semiconductor ASA
 * Copyright (c) 2026, GigaDevice Semiconductor Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/*!
    \file    app_mesh.h
    \brief   Header file for BLE mesh application.

    \version 2024-05-24, V1.0.0, firmware for GD32VW55x
*/

#ifndef APP_MESH_H_
#define APP_MESH_H_

const char *bearer2str(bt_mesh_prov_bearer_t bearer);

void app_mesh_provision_local(uint16_t net_idx, uint32_t iv_index, uint16_t addr);

void app_mesh_set_dev_uuid_prop(uint8_t uuid[16]);

void app_mesh_init(void);

#endif // APP_MESH_H_