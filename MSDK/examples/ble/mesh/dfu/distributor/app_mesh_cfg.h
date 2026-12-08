/*
 * Copyright (c) 2020 Nordic Semiconductor ASA
 * Copyright (c) 2026, GigaDevice Semiconductor Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/*!
    \file    app_mesh_cfg.h
    \brief   Header file for BLE mesh application.

    \version 2024-05-24, V1.0.0, firmware for GD32VW55x
*/

#ifndef APP_MESH_CFG_H_
#define APP_MESH_CFG_H_

#define APP_CID_NVAL   0xffff
extern struct bt_mesh_cfg_cli app_cfg_cli;

void app_mesh_cfg_get_comp(uint16_t net_idx, uint16_t dst, uint8_t page);
int app_mesh_cfg_mod_pub_set(uint16_t net_idx, uint16_t dst, uint16_t addr, bool is_va,
                             uint16_t mod_id, uint16_t cid, char *argv[]);
int app_mesh_cfg_mod_pub_get(uint16_t net_idx, uint16_t dst, uint16_t addr, uint16_t mod_id,
                             uint16_t cid);
void app_mesh_cfg_net_key_add(uint16_t net_idx, uint16_t dst, uint16_t key_net_idx,
                              uint8_t key_val[16]);
void app_mesh_cfg_app_key_add(uint16_t net_idx, uint16_t dst, uint16_t key_net_idx,
                              uint16_t key_app_idx, uint8_t key_val[16]);

void app_mesh_cfg_hb_pub_get(uint16_t net_idx, uint16_t dst);
void app_mesh_cfg_hb_pub_set(uint16_t net_idx, uint16_t dst, struct bt_mesh_cfg_cli_hb_pub *pub);
void app_mesh_cfg_hb_sub_get(uint16_t net_idx, uint16_t dst);
void app_mesh_cfg_hb_sub_set(uint16_t net_idx, uint16_t dst, struct bt_mesh_cfg_cli_hb_sub *sub);
#endif // APP_MESH_CFG_H_