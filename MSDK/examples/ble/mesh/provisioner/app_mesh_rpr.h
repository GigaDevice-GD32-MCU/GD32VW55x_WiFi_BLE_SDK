/*
 * Copyright (c) 2020 Nordic Semiconductor ASA
 * Copyright (c) 2026, GigaDevice Semiconductor Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/*!
    \file    app_mesh_rpr.h
    \brief   Header file for BLE mesh application.

    \version 2024-05-24, V1.0.0, firmware for GD32VW55x
*/

#ifndef APP_MESH_RPR_H_
#define APP_MESH_RPR_H_

extern struct bt_mesh_rpr_cli app_rpr_cli;

int app_mesh_rpr_scan(struct bt_mesh_rpr_node *srv, uint8_t *uuid, uint8_t timeout);
int app_mesh_rpr_scan_ext(struct bt_mesh_rpr_node *srv, uint8_t timeout, uint8_t uuid[16],
                          uint8_t *ad_types, size_t ad_count);
int app_mesh_rpr_scan_caps(struct bt_mesh_rpr_node *srv);
int app_mesh_rpr_scan_get(struct bt_mesh_rpr_node *srv);
int app_mesh_rpr_scan_stop(struct bt_mesh_rpr_node *srv);
int app_mesh_rpr_link_get(struct bt_mesh_rpr_node *srv);
int app_mesh_rpr_link_close(struct bt_mesh_rpr_node *srv);
int app_mesh_rpr_provision_remote(struct bt_mesh_rpr_node *srv, uint8_t uuid[16], uint16_t net_idx,
                                  uint16_t addr);
int app_mesh_rpr_reprovision_remote(struct bt_mesh_rpr_node *srv, uint16_t addr,
                                    bool composition_changed);
#endif // APP_MESH_RPR_H_