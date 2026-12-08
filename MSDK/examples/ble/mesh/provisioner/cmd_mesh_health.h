/*
 * Copyright (c) 2020 Nordic Semiconductor ASA
 * Copyright (c) 2026, GigaDevice Semiconductor Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/*!
    \file    cmd_mesh_health.h
    \brief   Header file for BLE mesh application.

    \version 2024-05-24, V1.0.0, firmware for GD32VW55x
*/

#ifndef CMD_MESH_HEALTH_H_
#define CMD_MESH_HEALTH_H_

void cmd_ble_mesh_fault_get(int argc, char **argv);
void cmd_ble_mesh_fault_clear(int argc, char **argv);
void cmd_ble_mesh_fault_clear_unack(int argc, char **argv);
void cmd_ble_mesh_fault_test(int argc, char **argv);
void cmd_ble_mesh_fault_test_unack(int argc, char **argv);
void cmd_ble_mesh_period_get(int argc, char **argv);
void cmd_ble_mesh_period_set(int argc, char **argv);
void cmd_ble_mesh_period_set_unack(int argc, char **argv);
void cmd_ble_mesh_attention_get(int argc, char **argv);
void cmd_ble_mesh_attention_set(int argc, char **argv);
void cmd_ble_mesh_attention_set_unack(int argc, char **argv);

void cmd_ble_mesh_add_fault(int argc, char **argv);
void cmd_ble_mesh_del_fault(int argc, char **argv);
#endif