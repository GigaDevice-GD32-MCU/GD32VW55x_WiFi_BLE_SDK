/*!
    \file    wifi_nan_usd.h
    \brief   NAN USD (Unsynchronized Service Discovery) and USD provisioning

    \version 2026-11-13, V1.0.0, firmware for GD32VW55x
*/

/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#ifndef _WIFI_NAN_USD_H
#define _WIFI_NAN_USD_H

#include <stdint.h>
#include <stddef.h>
#include "wlan_config.h"

#define WIFI_NAN_USD_DEF_FREQ       2437
#define WIFI_NAN_USD_DEF_TTL        120
#define WIFI_NAN_USD_PROV_SERVICE   "gd_prov"

/* Basic NAN USD operations, return 0 on success (publish/subscribe return the id > 0) */
int wifi_nan_usd_publish(const char *service, int freq, int ttl, const char *ssi_hex);
int wifi_nan_usd_subscribe(const char *service, int freq, int ttl);
int wifi_nan_usd_transmit(int handle, int peer_id, const char *peer_mac, const char *ssi_hex);
int wifi_nan_usd_cancel_publish(int publish_id);
int wifi_nan_usd_cancel_subscribe(int subscribe_id);
int wifi_nan_usd_flush(void);

/* USD provisioning */
int wifi_nan_usd_prov_enrollee_start(int freq, int ttl);
int wifi_nan_usd_prov_configurator_start(const char *ssid, const char *password, int freq);

/* Event hook called by wpa_supplicant (notify.c) in WPA task context,
   or by the wpas NAN engine in wifi_mgmt task context (msdk config) */
void nan_usd_app_event(int type, int id, int peer_id, const uint8_t *peer_addr,
                       const uint8_t *ssi, size_t ssi_len);

#if defined(CFG_NAN_USD) && !defined(CONFIG_WPA_SUPPLICANT)
/* Reason of WIFI_MGMT_EVENT_NAN messages */
enum wifi_nan_usd_msg {
    WIFI_NAN_MSG_REQ = 0,
    WIFI_NAN_MSG_RX,
    WIFI_NAN_MSG_ROC_START,
    WIFI_NAN_MSG_ROC_EXP,
};

/* Called in wifi_mgmt task for WIFI_MGMT_EVENT_NAN, param is freed by the caller */
void wifi_nan_usd_eloop_msg(int vif_idx, int reason, uint8_t *param, uint32_t len);
/* Called in RX context, return 1 if the frame is a NAN SDF consumed by NAN */
int wifi_nan_usd_rx_mgmt(int vif_idx, const uint8_t *frame, uint32_t len, int freq, int rssi);
#endif

#endif /* _WIFI_NAN_USD_H */
