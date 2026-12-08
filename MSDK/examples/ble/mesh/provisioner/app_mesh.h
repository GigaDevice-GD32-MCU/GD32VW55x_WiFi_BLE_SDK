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

void app_mesh_cdb_node_add(uint16_t addr, uint8_t num_elem, uint16_t net_idx, uint8_t uuid[16],
                           uint8_t dev_key[16]);

void app_mesh_cdb_subnet_add(uint16_t net_idx, uint8_t net_key[16]);

void app_mesh_cdb_app_key_add(uint16_t net_idx, uint16_t app_idx, uint8_t app_key[16]);

void app_mesh_provision_local(uint16_t net_idx, uint32_t iv_index, uint16_t addr, uint8_t *net_key, uint8_t *dev_key);

void app_mesh_set_dev_uuid_prop(uint8_t uuid[16]);

void app_mesh_init(void);

void app_mesh_cdb_print_nodes(void);

void app_mesh_cdb_print_subnets(void);

void app_mesh_cdb_print_app_keys(void);

void app_mesh_auth_method_set_done(void);

int vnd_button_op(uint16_t net_idx, uint16_t app_idx, uint16_t dst, uint8_t op);

int vnd_button_op_va(uint16_t net_idx, uint16_t app_idx, uint16_t dst, uint8_t op, uint8_t uuid[16]);
#endif // APP_MESH_H_