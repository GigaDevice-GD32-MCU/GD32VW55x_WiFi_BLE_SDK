/*!
    \file    wpas_nan_usd.h
    \brief   Slim NAN USD (Unsynchronized Service Discovery) engine for wpas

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

/*
 * Single channel NAN USD discovery engine, wire compatible with hostap nan_de.c:
 * publish (unsolicited/solicited), active subscribe, follow-up, cancel, flush.
 * Not supported: multi-channel publish, FSD/GAS, matching filter TX, NAN sync, pairing.
 *
 * All APIs must be called from the wifi_mgmt (eloop) task, except
 * wpas_nan_usd_is_active() and wpas_nan_usd_is_sdf().
 */

#ifndef _WPAS_NAN_USD_H_
#define _WPAS_NAN_USD_H_

#include <stdint.h>
#include <stddef.h>

#define WPAS_NAN_MAX_SERVICE        4
#define WPAS_NAN_SSI_MAX_LEN        255

/* Same values as hostap enum nan_de_reason */
enum wpas_nan_reason {
    WPAS_NAN_REASON_TIMEOUT = 0,
    WPAS_NAN_REASON_USER_REQUEST,
    WPAS_NAN_REASON_FAILURE,
};

struct wpas_nan_cb {
    void *ctx;
    /* Send a complete 802.11 action frame, return 0 on success */
    int (*tx)(void *ctx, const uint8_t *frame, size_t len);
    /* Start remain on channel, return 0 when the request is accepted */
    int (*listen)(void *ctx, int freq, unsigned int duration_ms);
    void (*cancel_listen)(void *ctx);
    void (*discovery)(void *ctx, int subscribe_id, int peer_publish_id,
                      const uint8_t *peer_addr, const uint8_t *ssi, size_t ssi_len);
    void (*replied)(void *ctx, int publish_id, int peer_subscribe_id,
                    const uint8_t *peer_addr, const uint8_t *ssi, size_t ssi_len);
    void (*receive)(void *ctx, int id, int peer_instance_id,
                    const uint8_t *peer_addr, const uint8_t *ssi, size_t ssi_len);
    void (*terminated)(void *ctx, int is_publish, int id, int reason);
};

int wpas_nan_usd_init(const uint8_t *nmi, const struct wpas_nan_cb *cb);

/* Return the publish/subscribe id (> 0), or < 0 on failure. ttl is in seconds. */
int wpas_nan_usd_publish(const char *service_name, int freq, int ttl,
                         const uint8_t *ssi, size_t ssi_len,
                         int unsolicited, int solicited);
int wpas_nan_usd_subscribe(const char *service_name, int freq, int ttl, int active,
                           const uint8_t *ssi, size_t ssi_len);
int wpas_nan_usd_transmit(int handle, int req_instance_id, const uint8_t *peer_addr,
                          const uint8_t *ssi, size_t ssi_len);
/* Return -1 if the id is invalid or not a local publish/subscribe of that type */
int wpas_nan_usd_cancel(int is_publish, int id);
void wpas_nan_usd_flush(void);

/* Received frame (complete 802.11 header + body) */
void wpas_nan_usd_rx(const uint8_t *frame, size_t len, int freq, int rssi);
/* Remain on channel started / expired notifications */
void wpas_nan_usd_listen_started(int freq, unsigned int duration_ms);
void wpas_nan_usd_listen_ended(int freq);

int wpas_nan_usd_is_active(void);
int wpas_nan_usd_is_sdf(const uint8_t *frame, size_t len);

#endif /* _WPAS_NAN_USD_H_ */
