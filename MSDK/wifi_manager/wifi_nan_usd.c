/*!
    \file    wifi_nan_usd.c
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

/*
 * USD provisioning flow:
 *   Enrollee     (board A): publish "gd_prov"
 *   Configurator (board B): active subscribe "gd_prov"
 *   B discovers A, sends the credentials in follow-up frames (NAN_TRANSMIT),
 *   A acks, stops NAN and connects to the AP with the received credentials.
 *
 * Credentials blob: [ssid_len][ssid][pwd_len][pwd]
 * Each follow-up SSI: [(frag_idx << 4) | frag_total][data (<= NAN_PROV_FRAG_DATA)]
 * Fragmentation is needed because a ctrl command is limited to WPA_MAX_CMD_SIZE.
 *
 * Backends:
 *   CONFIG_WPA_SUPPLICANT (msdk_ffd): hostap NAN via the wpa_supplicant ctrl interface.
 *   otherwise (msdk): slim wpas NAN engine (wpas/wpas_nan_usd.c) running in the
 *   wifi_mgmt eloop task, requests are marshalled with WIFI_MGMT_EVENT_NAN.
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app_cfg.h"
#include "wlan_config.h"
#include "wrapper_os.h"
#include "dbg_print.h"
#include "wifi_vif.h"
#include "wifi_wpa.h"
#include "wifi_netlink.h"
#include "wifi_management.h"
#include "wifi_nan_usd.h"
#ifndef CONFIG_WPA_SUPPLICANT
#include "wpas_nan_usd.h"
#endif

#ifdef CFG_NAN_USD

#define nan_printf(fmt, ...)        dbg_print(NOTICE, fmt, ## __VA_ARGS__)

#define NAN_VIF                     WIFI_VIF_INDEX_DEFAULT
#define NAN_PROV_FRAG_DATA          24
#define NAN_PROV_FRAG_MAX           8
#define NAN_PROV_BLOB_MAX           (1 + WIFI_SSID_MAX_LEN + 1 + WPAS_MAX_PASSPHRASE_LEN)
#define NAN_PROV_ACK                0xAC
#define NAN_PROV_RETRY              3
#define NAN_PROV_TASK_STACK_SIZE    768
#define NAN_PROV_TASK_PRIORITY      OS_TASK_PRIORITY(4)

/* Must match the type values passed by notify.c */
enum nan_evt_type {
    NAN_EVT_DISCOVERY = 0,
    NAN_EVT_REPLIED,
    NAN_EVT_RECEIVE,
    NAN_EVT_PUB_TERMINATED,
    NAN_EVT_SUB_TERMINATED,
};

enum nan_prov_role {
    NAN_PROV_IDLE = 0,
    NAN_PROV_ENROLLEE,
    NAN_PROV_CONFIGURATOR,
};

struct nan_prov_ctx {
    volatile uint8_t role;
    volatile uint8_t busy;
    volatile uint8_t acked;
    int local_id;
    int peer_id;
    uint8_t peer_addr[WIFI_ALEN];
    uint8_t blob[NAN_PROV_BLOB_MAX];
    uint8_t blob_len;
    uint8_t frag_total;
    uint8_t frag_mask;
};

static struct nan_prov_ctx nan_prov;

static void nan_print_ssi(const uint8_t *ssi, size_t len)
{
    size_t i;

    for (i = 0; i < len; i++)
        nan_printf("%02x", ssi[i]);
}

#ifdef CONFIG_WPA_SUPPLICANT
/*============================================================================
 * Backend: hostap wpa_supplicant (msdk_ffd)
 *==========================================================================*/
static void nan_bin2hex(char *hex, const uint8_t *bin, int len)
{
    static const char tbl[] = "0123456789abcdef";
    int i;

    for (i = 0; i < len; i++) {
        hex[2 * i] = tbl[bin[i] >> 4];
        hex[2 * i + 1] = tbl[bin[i] & 0xf];
    }
    hex[2 * len] = '\0';
}

/* Must be called from a task other than the WPA task. */
static int nan_exec(char *resp, int resp_size, const char *fmt, ...)
{
    char cmd[WPA_MAX_CMD_SIZE];
    char tmp[32];
    int len, ret;
    va_list args;

    va_start(args, fmt);
    len = vsnprintf(cmd, sizeof(cmd), fmt, args);
    va_end(args);
    if (len < 0 || len >= (int)sizeof(cmd)) {
        nan_printf("NAN: command too long (%d >= %d)\r\n", len, (int)sizeof(cmd));
        return -1;
    }

    if (!resp) {
        resp = tmp;
        resp_size = sizeof(tmp);
    }
    len = resp_size - 1;
    ret = wifi_wpa_execute_cmd(NAN_VIF, resp, &len, -1, "%s", cmd);
    if (ret < 0) {
        nan_printf("NAN: execute \"%s\" error %d\r\n", cmd, ret);
        return ret;
    }
    if (len < 0 || len >= resp_size)
        len = resp_size - 1;
    resp[len] = '\0';
    if (ret) {
        nan_printf("NAN: \"%s\" FAIL\r\n", cmd);
        return ret;
    }
    return 0;
}

static int nan_vif_prepare(void)
{
    if (wifi_vif_tab[NAN_VIF].wvif_type != WVIF_STA) {
        nan_printf("NAN: vif %d is not in STA mode\r\n", NAN_VIF);
        return -1;
    }
    if (wifi_wpa_get_state(NAN_VIF) == WIFI_WPA_STATE_STOPPED) {
        if (wifi_wpa_add_vif(NAN_VIF)) {
            nan_printf("NAN: add wpa interface failed\r\n");
            return -1;
        }
    }
    return 0;
}

static int nan_transmit_bin(int handle, int peer_id, const uint8_t *addr,
                            const uint8_t *ssi, int ssi_len)
{
    char hex[2 * (1 + NAN_PROV_FRAG_DATA) + 1];

    if (ssi_len > 1 + NAN_PROV_FRAG_DATA)
        return -1;
    nan_bin2hex(hex, ssi, ssi_len);
    return nan_exec(NULL, 0, "NAN_TRANSMIT handle=%d req_instance_id=%d address="
                    MAC_FMT " ssi=%s", handle, peer_id, MAC_ARG_UINT8(addr), hex);
}

/*
 * hostap ignores cancel requests for unknown IDs and still returns OK, so keep
 * track of the active IDs here. Bit n set: ID n is active (hostap IDs are 1..20).
 */
static volatile uint32_t nan_pub_ids;
static volatile uint32_t nan_sub_ids;

static int nan_id_valid(int id)
{
    return id > 0 && id < 32;
}

static void nan_id_set(int is_pub, int id)
{
    if (!nan_id_valid(id))
        return;
    if (is_pub)
        nan_pub_ids |= (1UL << id);
    else
        nan_sub_ids |= (1UL << id);
}

static void nan_id_clear(int is_pub, int id)
{
    if (!nan_id_valid(id))
        return;
    if (is_pub)
        nan_pub_ids &= ~(1UL << id);
    else
        nan_sub_ids &= ~(1UL << id);
}

static int nan_id_active(int is_pub, int id)
{
    if (!nan_id_valid(id))
        return 0;
    return ((is_pub ? nan_pub_ids : nan_sub_ids) >> id) & 1;
}

static int nan_backend_flush(void)
{
    nan_pub_ids = 0;
    nan_sub_ids = 0;
    return nan_exec(NULL, 0, "NAN_FLUSH");
}

/* Release the WPA interface so that wifi_management_connect() can re-add it */
static void nan_backend_release(void)
{
    wifi_wpa_remove_vif(NAN_VIF);
    nan_pub_ids = 0;
    nan_sub_ids = 0;
}

static int nan_cancel(int is_pub, int id)
{
    int ret;

    if (!nan_id_active(is_pub, id)) {
        nan_printf("NAN: cancel %s %d FAIL\r\n", is_pub ? "publish" : "subscribe", id);
        return -1;
    }
    if (is_pub)
        ret = nan_exec(NULL, 0, "NAN_CANCEL_PUBLISH publish_id=%d", id);
    else
        ret = nan_exec(NULL, 0, "NAN_CANCEL_SUBSCRIBE subscribe_id=%d", id);
    if (ret == 0)
        nan_id_clear(is_pub, id);
    return ret;
}

int wifi_nan_usd_publish(const char *service, int freq, int ttl, const char *ssi_hex)
{
    char resp[16];
    int id;

    if (!service || nan_vif_prepare())
        return -1;
    if (nan_exec(resp, sizeof(resp), "NAN_PUBLISH service_name=%s ttl=%d freq=%d%s%s",
                 service, ttl, freq, ssi_hex ? " ssi=" : "", ssi_hex ? ssi_hex : ""))
        return -1;
    nan_printf("NAN: publish_id=%s\r\n", resp);
    id = atoi(resp);
    nan_id_set(1, id);
    return id;
}

int wifi_nan_usd_subscribe(const char *service, int freq, int ttl)
{
    char resp[16];
    int id;

    if (!service || nan_vif_prepare())
        return -1;
    if (nan_exec(resp, sizeof(resp), "NAN_SUBSCRIBE service_name=%s active=1 ttl=%d freq=%d",
                 service, ttl, freq))
        return -1;
    nan_printf("NAN: subscribe_id=%s\r\n", resp);
    id = atoi(resp);
    nan_id_set(0, id);
    return id;
}

int wifi_nan_usd_transmit(int handle, int peer_id, const char *peer_mac, const char *ssi_hex)
{
    if (!peer_mac || !ssi_hex || nan_vif_prepare())
        return -1;
    return nan_exec(NULL, 0, "NAN_TRANSMIT handle=%d req_instance_id=%d address=%s ssi=%s",
                    handle, peer_id, peer_mac, ssi_hex);
}

int wifi_nan_usd_cancel_publish(int publish_id)
{
    return nan_cancel(1, publish_id);
}

int wifi_nan_usd_cancel_subscribe(int subscribe_id)
{
    return nan_cancel(0, subscribe_id);
}

#else /* CONFIG_WPA_SUPPLICANT */
/*============================================================================
 * Backend: slim wpas NAN engine (msdk)
 *==========================================================================*/
#define NAN_TX_RETRY                10
#define NAN_TX_RETRY_INTERVAL       20

enum nan_req_type {
    NAN_REQ_PUBLISH = 0,
    NAN_REQ_SUBSCRIBE,
    NAN_REQ_TRANSMIT,
    NAN_REQ_CANCEL,
    NAN_REQ_FLUSH,
};

/* Lives on the caller stack, processed in the wifi_mgmt task */
struct nan_req {
    int type;
    const char *service;
    int freq;
    int ttl;
    int id;
    int peer_id;
    int is_pub;
    const uint8_t *addr;
    const uint8_t *ssi;
    size_t ssi_len;
    int result;
    os_sema_t sema;
};

/* Eloop message param, freed by the eloop after wifi_nan_usd_eloop_msg() */
struct nan_req_msg {
    struct nan_req *req;
};

struct nan_rx_msg {
    int freq;
    int rssi;
    uint32_t len;
    uint8_t data[];
};

static uint8_t nan_engine_inited;

static int nan_cb_tx(void *ctx, const uint8_t *frame, size_t len)
{
    /* wifi_send_80211_frame() copies the frame and returns 0 on failure */
    return wifi_send_80211_frame(NAN_VIF, frame, (uint32_t)len, 0, NULL, NULL) ? 0 : -1;
}

static int nan_cb_listen(void *ctx, int freq, unsigned int duration_ms)
{
    struct macif_cmd_remain_on_channel cmd;
    struct macif_cmd_resp resp;

    sys_memset(&cmd, 0, sizeof(cmd));
    sys_memset(&resp, 0, sizeof(resp));
    cmd.hdr.len = sizeof(cmd);
    cmd.hdr.id = MACIF_REMAIN_ON_CHANNEL_CMD;
    cmd.vif_idx = NAN_VIF;
    cmd.freq = freq;
    cmd.duration = duration_ms;
    cmd.sock = -1;

    if (macif_ctl_cmd_execute(&cmd.hdr, &resp.hdr) || resp.status != MACIF_STATUS_SUCCESS)
        return -1;
    return 0;
}

static void nan_cb_cancel_listen(void *ctx)
{
    struct macif_cmd_cancel_remain_on_channel cmd;
    struct macif_cmd_resp resp;

    sys_memset(&cmd, 0, sizeof(cmd));
    sys_memset(&resp, 0, sizeof(resp));
    cmd.hdr.len = sizeof(cmd);
    cmd.hdr.id = MACIF_CANCEL_REMAIN_ON_CHANNEL_CMD;
    cmd.vif_idx = NAN_VIF;

    macif_ctl_cmd_execute(&cmd.hdr, &resp.hdr);
}

static void nan_cb_discovery(void *ctx, int subscribe_id, int peer_publish_id,
                             const uint8_t *peer_addr, const uint8_t *ssi, size_t ssi_len)
{
    nan_usd_app_event(NAN_EVT_DISCOVERY, subscribe_id, peer_publish_id, peer_addr, ssi, ssi_len);
}

static void nan_cb_replied(void *ctx, int publish_id, int peer_subscribe_id,
                           const uint8_t *peer_addr, const uint8_t *ssi, size_t ssi_len)
{
    nan_usd_app_event(NAN_EVT_REPLIED, publish_id, peer_subscribe_id, peer_addr, ssi, ssi_len);
}

static void nan_cb_receive(void *ctx, int id, int peer_instance_id,
                           const uint8_t *peer_addr, const uint8_t *ssi, size_t ssi_len)
{
    nan_usd_app_event(NAN_EVT_RECEIVE, id, peer_instance_id, peer_addr, ssi, ssi_len);
}

static void nan_cb_terminated(void *ctx, int is_publish, int id, int reason)
{
    nan_usd_app_event(is_publish ? NAN_EVT_PUB_TERMINATED : NAN_EVT_SUB_TERMINATED,
                      id, reason, NULL, NULL, 0);
}

static const struct wpas_nan_cb nan_engine_cb = {
    .ctx = NULL,
    .tx = nan_cb_tx,
    .listen = nan_cb_listen,
    .cancel_listen = nan_cb_cancel_listen,
    .discovery = nan_cb_discovery,
    .replied = nan_cb_replied,
    .receive = nan_cb_receive,
    .terminated = nan_cb_terminated,
};

static int nan_engine_init(void)
{
    if (nan_engine_inited)
        return 0;
    if (wpas_nan_usd_init(wifi_vif_mac_addr_get(NAN_VIF), &nan_engine_cb))
        return -1;
    nan_engine_inited = 1;
    return 0;
}

/* Runs in the wifi_mgmt task */
static void nan_req_process(struct nan_req *req)
{
    if (req->type == NAN_REQ_CANCEL || req->type == NAN_REQ_FLUSH) {
        req->result = 0;
        if (req->type == NAN_REQ_CANCEL) {
            req->result = nan_engine_inited ? wpas_nan_usd_cancel(req->is_pub, req->id) : -1;
        } else if (nan_engine_inited) {
            wpas_nan_usd_flush();
            /* Make sure no remain-on-channel is left running: the enrollee
             * connects to the AP right after the flush, and an ongoing ROC
             * would keep taking the radio off the AP channel.
             */
            nan_cb_cancel_listen(NULL);
        }
        return;
    }

    if (nan_engine_init()) {
        req->result = -1;
        return;
    }

    switch (req->type) {
    case NAN_REQ_PUBLISH:
        req->result = wpas_nan_usd_publish(req->service, req->freq, req->ttl,
                                           req->ssi, req->ssi_len, 1, 1);
        break;
    case NAN_REQ_SUBSCRIBE:
        req->result = wpas_nan_usd_subscribe(req->service, req->freq, req->ttl, 1,
                                             req->ssi, req->ssi_len);
        break;
    case NAN_REQ_TRANSMIT:
        req->result = wpas_nan_usd_transmit(req->id, req->peer_id, req->addr,
                                            req->ssi, req->ssi_len);
        break;
    default:
        req->result = -1;
        break;
    }
}

/* Execute a request in the wifi_mgmt task and wait for the result */
static int nan_req_run(struct nan_req *req)
{
    struct nan_req_msg *msg;

    if (sys_current_task_handle_get() == (os_task_t)wifi_mgmt_task_tcb) {
        nan_req_process(req);
        return req->result;
    }

    msg = (struct nan_req_msg *)sys_malloc(sizeof(*msg));
    if (msg == NULL)
        return -1;
    if (sys_sema_init(&req->sema, 0)) {
        sys_mfree(msg);
        return -1;
    }
    msg->req = req;
    req->result = -1;
    if (eloop_message_send(NAN_VIF, WIFI_MGMT_EVENT_NAN, WIFI_NAN_MSG_REQ,
                           (uint8_t *)msg, sizeof(*msg))) {
        sys_mfree(msg);
        sys_sema_free(&req->sema);
        nan_printf("NAN: send request to wifi_mgmt failed\r\n");
        return -1;
    }
    sys_sema_down(&req->sema, 0);
    sys_sema_free(&req->sema);
    return req->result;
}

void wifi_nan_usd_eloop_msg(int vif_idx, int reason, uint8_t *param, uint32_t len)
{
    switch (reason) {
    case WIFI_NAN_MSG_REQ: {
        struct nan_req *req;

        if (param == NULL || len < sizeof(struct nan_req_msg))
            break;
        req = ((struct nan_req_msg *)param)->req;
        nan_req_process(req);
        sys_sema_up(&req->sema);
        break;
    }
    case WIFI_NAN_MSG_RX: {
        struct nan_rx_msg *rx = (struct nan_rx_msg *)param;

        if (rx == NULL || len < sizeof(*rx) || !nan_engine_inited)
            break;
        wpas_nan_usd_rx(rx->data, rx->len, rx->freq, rx->rssi);
        break;
    }
    case WIFI_NAN_MSG_ROC_START: {
        struct macif_remain_on_channel_event *evt = (struct macif_remain_on_channel_event *)param;

        if (evt == NULL || len < sizeof(*evt) || !nan_engine_inited)
            break;
        wpas_nan_usd_listen_started(evt->freq, evt->duration);
        break;
    }
    case WIFI_NAN_MSG_ROC_EXP: {
        struct macif_remain_on_channel_event *evt = (struct macif_remain_on_channel_event *)param;

        if (evt == NULL || len < sizeof(*evt) || !nan_engine_inited)
            break;
        wpas_nan_usd_listen_ended(evt->freq);
        break;
    }
    default:
        break;
    }
}

int wifi_nan_usd_rx_mgmt(int vif_idx, const uint8_t *frame, uint32_t len, int freq, int rssi)
{
    struct nan_rx_msg *rx;

    if (vif_idx != NAN_VIF || !wpas_nan_usd_is_active() || !wpas_nan_usd_is_sdf(frame, len))
        return 0;

    rx = (struct nan_rx_msg *)sys_malloc(sizeof(*rx) + len);
    if (rx == NULL)
        return 1;
    rx->freq = freq;
    rx->rssi = rssi;
    rx->len = len;
    sys_memcpy(rx->data, frame, len);
    if (eloop_message_send(NAN_VIF, WIFI_MGMT_EVENT_NAN, WIFI_NAN_MSG_RX,
                           (uint8_t *)rx, sizeof(*rx) + len))
        sys_mfree(rx);
    return 1;
}

static int nan_hex_val(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

/* Return the binary length, or -1 on error */
static int nan_hex2bin(const char *hex, uint8_t *bin, int max_len)
{
    int len, i, hi, lo;

    len = strlen(hex);
    if ((len & 1) || len / 2 > max_len)
        return -1;
    for (i = 0; i < len / 2; i++) {
        hi = nan_hex_val(hex[2 * i]);
        lo = nan_hex_val(hex[2 * i + 1]);
        if (hi < 0 || lo < 0)
            return -1;
        bin[i] = (uint8_t)((hi << 4) | lo);
    }
    return len / 2;
}

/* Parse "xx:xx:xx:xx:xx:xx" */
static int nan_parse_mac(const char *str, uint8_t *addr)
{
    int i, hi, lo;

    for (i = 0; i < WIFI_ALEN; i++) {
        hi = nan_hex_val(str[0]);
        lo = (hi < 0) ? -1 : nan_hex_val(str[1]);
        if (hi < 0 || lo < 0)
            return -1;
        addr[i] = (uint8_t)((hi << 4) | lo);
        str += 2;
        if (i < WIFI_ALEN - 1) {
            if (*str != ':' && *str != '-')
                return -1;
            str++;
        }
    }
    return (*str == '\0') ? 0 : -1;
}

static int nan_vif_prepare(void)
{
    if (wifi_vif_tab[NAN_VIF].wvif_type != WVIF_STA) {
        nan_printf("NAN: vif %d is not in STA mode\r\n", NAN_VIF);
        return -1;
    }
    return 0;
}

static int nan_transmit_bin(int handle, int peer_id, const uint8_t *addr,
                            const uint8_t *ssi, int ssi_len)
{
    struct nan_req req;
    int i, ret = -1;

    sys_memset(&req, 0, sizeof(req));
    req.type = NAN_REQ_TRANSMIT;
    req.id = handle;
    req.peer_id = peer_id;
    req.addr = addr;
    req.ssi = ssi;
    req.ssi_len = ssi_len;

    /* -2: not on the NAN channel at the moment, retry while the ROC is renewed */
    for (i = 0; i < NAN_TX_RETRY; i++) {
        ret = nan_req_run(&req);
        if (ret != -2)
            break;
        sys_ms_sleep(NAN_TX_RETRY_INTERVAL);
    }
    if (ret)
        nan_printf("NAN: transmit failed %d\r\n", ret);
    return ret ? -1 : 0;
}

static int nan_backend_flush(void)
{
    struct nan_req req;

    sys_memset(&req, 0, sizeof(req));
    req.type = NAN_REQ_FLUSH;
    return nan_req_run(&req);
}

static void nan_backend_release(void)
{
}

static int nan_cancel(int is_pub, int id)
{
    struct nan_req req;
    int ret;

    sys_memset(&req, 0, sizeof(req));
    req.type = NAN_REQ_CANCEL;
    req.is_pub = is_pub;
    req.id = id;
    ret = nan_req_run(&req);
    if (ret)
        nan_printf("NAN: cancel %s %d FAIL\r\n", is_pub ? "publish" : "subscribe", id);
    return ret;
}

int wifi_nan_usd_publish(const char *service, int freq, int ttl, const char *ssi_hex)
{
    uint8_t ssi[WPAS_NAN_SSI_MAX_LEN];
    struct nan_req req;
    int ssi_len = 0, id;

    if (!service || nan_vif_prepare())
        return -1;
    if (ssi_hex) {
        ssi_len = nan_hex2bin(ssi_hex, ssi, sizeof(ssi));
        if (ssi_len < 0) {
            nan_printf("NAN: invalid ssi hex\r\n");
            return -1;
        }
    }

    sys_memset(&req, 0, sizeof(req));
    req.type = NAN_REQ_PUBLISH;
    req.service = service;
    req.freq = freq;
    req.ttl = ttl;
    req.ssi = ssi_len ? ssi : NULL;
    req.ssi_len = ssi_len;
    id = nan_req_run(&req);
    if (id <= 0) {
        nan_printf("NAN: publish FAIL\r\n");
        return -1;
    }
    nan_printf("NAN: publish_id=%d\r\n", id);
    return id;
}

int wifi_nan_usd_subscribe(const char *service, int freq, int ttl)
{
    struct nan_req req;
    int id;

    if (!service || nan_vif_prepare())
        return -1;

    sys_memset(&req, 0, sizeof(req));
    req.type = NAN_REQ_SUBSCRIBE;
    req.service = service;
    req.freq = freq;
    req.ttl = ttl;
    id = nan_req_run(&req);
    if (id <= 0) {
        nan_printf("NAN: subscribe FAIL\r\n");
        return -1;
    }
    nan_printf("NAN: subscribe_id=%d\r\n", id);
    return id;
}

int wifi_nan_usd_transmit(int handle, int peer_id, const char *peer_mac, const char *ssi_hex)
{
    uint8_t ssi[WPAS_NAN_SSI_MAX_LEN];
    uint8_t addr[WIFI_ALEN];
    int ssi_len;

    if (!peer_mac || !ssi_hex || nan_vif_prepare())
        return -1;
    if (nan_parse_mac(peer_mac, addr)) {
        nan_printf("NAN: invalid peer mac\r\n");
        return -1;
    }
    ssi_len = nan_hex2bin(ssi_hex, ssi, sizeof(ssi));
    if (ssi_len < 0) {
        nan_printf("NAN: invalid ssi hex\r\n");
        return -1;
    }
    return nan_transmit_bin(handle, peer_id, addr, ssi, ssi_len);
}

int wifi_nan_usd_cancel_publish(int publish_id)
{
    return nan_cancel(1, publish_id);
}

int wifi_nan_usd_cancel_subscribe(int subscribe_id)
{
    return nan_cancel(0, subscribe_id);
}

#endif /* CONFIG_WPA_SUPPLICANT */

/*============================================================================
 * USD provisioning (common)
 *==========================================================================*/
static void nan_prov_reset(void)
{
    sys_memset(&nan_prov, 0, sizeof(nan_prov));
}

int wifi_nan_usd_flush(void)
{
    int ret;

    if (nan_prov.busy) {
        nan_printf("NAN: provisioning in progress\r\n");
        return -1;
    }
    ret = nan_backend_flush();
    nan_prov_reset();
    return ret;
}

/* Enrollee: ack the configurator, stop NAN and connect to the AP. */
static void nan_prov_enrollee_task(void *arg)
{
    char ssid[WIFI_SSID_MAX_LEN + 1];
    char pwd[WPAS_MAX_PASSPHRASE_LEN + 1];
    uint8_t ack = NAN_PROV_ACK;
    uint8_t ssid_len, pwd_len;
    int i, ret;

    ssid_len = nan_prov.blob[0];
    sys_memcpy(ssid, &nan_prov.blob[1], ssid_len);
    ssid[ssid_len] = '\0';
    pwd_len = nan_prov.blob[1 + ssid_len];
    sys_memcpy(pwd, &nan_prov.blob[2 + ssid_len], pwd_len);
    pwd[pwd_len] = '\0';
    nan_printf("NAN PROV: got credentials ssid=\"%s\" pwd_len=%d\r\n", ssid, pwd_len);

    for (i = 0; i < NAN_PROV_RETRY; i++) {
        nan_transmit_bin(nan_prov.local_id, nan_prov.peer_id, nan_prov.peer_addr, &ack, 1);
        sys_ms_sleep(100);
    }

    nan_backend_flush();
    nan_backend_release();
    nan_prov_reset();

    nan_printf("NAN PROV: connecting to \"%s\"...\r\n", ssid);
    ret = wifi_management_connect(ssid, pwd_len ? pwd : NULL, true);
    if (ret == 0)
        nan_printf("NAN PROV: provisioning succeeded\r\n");
    else
        nan_printf("NAN PROV: connect failed %d\r\n", ret);

    sys_task_delete(NULL);
}

/* Configurator: send credentials to the discovered enrollee and wait for ack. */
static void nan_prov_configurator_task(void *arg)
{
    uint8_t frag[1 + NAN_PROV_FRAG_DATA];
    int total, idx, off, len, retry, wait;
    int sub_id = nan_prov.local_id;

    total = (nan_prov.blob_len + NAN_PROV_FRAG_DATA - 1) / NAN_PROV_FRAG_DATA;
    for (retry = 0; retry < NAN_PROV_RETRY && !nan_prov.acked; retry++) {
        nan_printf("NAN PROV: send credentials to " MAC_FMT " peer_id=%d (%d frags, try %d)\r\n",
                   MAC_ARG_UINT8(nan_prov.peer_addr), nan_prov.peer_id, total, retry + 1);
        for (idx = 0; idx < total; idx++) {
            off = idx * NAN_PROV_FRAG_DATA;
            len = nan_prov.blob_len - off;
            if (len > NAN_PROV_FRAG_DATA)
                len = NAN_PROV_FRAG_DATA;
            frag[0] = (uint8_t)((idx << 4) | total);
            sys_memcpy(&frag[1], &nan_prov.blob[off], len);
            if (nan_transmit_bin(sub_id, nan_prov.peer_id, nan_prov.peer_addr, frag, len + 1))
                nan_printf("NAN PROV: transmit frag %d failed\r\n", idx);
            sys_ms_sleep(100);
        }
        for (wait = 0; wait < 20 && !nan_prov.acked; wait++)
            sys_ms_sleep(100);
    }

    if (nan_prov.acked)
        nan_printf("NAN PROV: enrollee acked, provisioning data delivered\r\n");
    else
        nan_printf("NAN PROV: no ack from enrollee\r\n");

    wifi_nan_usd_cancel_subscribe(sub_id);
    nan_prov_reset();
    sys_task_delete(NULL);
}

static int nan_prov_task_start(void (*func)(void *))
{
    if (sys_task_create_dynamic((const uint8_t *)"nan_prov", NAN_PROV_TASK_STACK_SIZE,
                                NAN_PROV_TASK_PRIORITY, func, NULL) == NULL) {
        nan_printf("NAN PROV: create task failed\r\n");
        return -1;
    }
    return 0;
}

static void nan_prov_rx_frag(int peer_id, const uint8_t *addr,
                             const uint8_t *ssi, size_t ssi_len)
{
    uint8_t idx, total;
    size_t len;

    if (ssi_len < 2)
        return;
    idx = ssi[0] >> 4;
    total = ssi[0] & 0x0f;
    len = ssi_len - 1;
    if (total == 0 || total > NAN_PROV_FRAG_MAX || idx >= total ||
        len > NAN_PROV_FRAG_DATA || (idx + 1 < total && len != NAN_PROV_FRAG_DATA) ||
        idx * NAN_PROV_FRAG_DATA + len > NAN_PROV_BLOB_MAX)
        return;

    if (nan_prov.frag_total != total || nan_prov.peer_id != peer_id ||
        sys_memcmp(nan_prov.peer_addr, addr, WIFI_ALEN)) {
        nan_prov.frag_total = total;
        nan_prov.frag_mask = 0;
        nan_prov.blob_len = 0;
        nan_prov.peer_id = peer_id;
        sys_memcpy(nan_prov.peer_addr, addr, WIFI_ALEN);
    }
    sys_memcpy(&nan_prov.blob[idx * NAN_PROV_FRAG_DATA], &ssi[1], len);
    nan_prov.frag_mask |= (1 << idx);
    if (idx == total - 1)
        nan_prov.blob_len = idx * NAN_PROV_FRAG_DATA + len;

    if (nan_prov.frag_mask != (1 << total) - 1)
        return;

    /* validate blob: [ssid_len][ssid][pwd_len][pwd] */
    if (nan_prov.blob_len < 2 || nan_prov.blob[0] == 0 ||
        nan_prov.blob[0] > WIFI_SSID_MAX_LEN ||
        nan_prov.blob_len != 2 + nan_prov.blob[0] + nan_prov.blob[1 + nan_prov.blob[0]] ||
        nan_prov.blob[1 + nan_prov.blob[0]] > WPAS_MAX_PASSPHRASE_LEN) {
        nan_printf("NAN PROV: invalid credentials blob\r\n");
        nan_prov.frag_mask = 0;
        return;
    }

    nan_prov.busy = 1;
    if (nan_prov_task_start(nan_prov_enrollee_task)) {
        nan_prov.busy = 0;
        nan_prov.frag_mask = 0;
    }
}

/*
 * Called by wpa_supplicant (notify.c) in WPA task context (msdk_ffd),
 * or by the wpas NAN engine in wifi_mgmt task context (msdk).
 * Never block on a NAN request here.
 */
void nan_usd_app_event(int type, int id, int peer_id, const uint8_t *peer_addr,
                       const uint8_t *ssi, size_t ssi_len)
{
    switch (type) {
    case NAN_EVT_DISCOVERY:
        nan_printf("NAN EVT: discovery subscribe_id=%d publish_id=%d addr=" MAC_FMT " ssi=",
                   id, peer_id, MAC_ARG_UINT8(peer_addr));
        nan_print_ssi(ssi, ssi_len);
        nan_printf("\r\n");
        if (nan_prov.role == NAN_PROV_CONFIGURATOR && !nan_prov.busy &&
            id == nan_prov.local_id) {
            nan_prov.peer_id = peer_id;
            sys_memcpy(nan_prov.peer_addr, peer_addr, WIFI_ALEN);
            nan_prov.busy = 1;
            if (nan_prov_task_start(nan_prov_configurator_task))
                nan_prov.busy = 0;
        }
        break;
    case NAN_EVT_REPLIED:
        nan_printf("NAN EVT: replied publish_id=%d subscribe_id=%d addr=" MAC_FMT "\r\n",
                   id, peer_id, MAC_ARG_UINT8(peer_addr));
        break;
    case NAN_EVT_RECEIVE:
        nan_printf("NAN EVT: receive id=%d peer_instance_id=%d addr=" MAC_FMT " ssi=",
                   id, peer_id, MAC_ARG_UINT8(peer_addr));
        nan_print_ssi(ssi, ssi_len);
        nan_printf("\r\n");
        if (id != nan_prov.local_id || !ssi)
            break;
        if (nan_prov.role == NAN_PROV_CONFIGURATOR) {
            if (ssi_len == 1 && ssi[0] == NAN_PROV_ACK)
                nan_prov.acked = 1;
        } else if (nan_prov.role == NAN_PROV_ENROLLEE && !nan_prov.busy) {
            nan_prov_rx_frag(peer_id, peer_addr, ssi, ssi_len);
        }
        break;
    case NAN_EVT_PUB_TERMINATED:
        nan_printf("NAN EVT: publish %d terminated reason=%d\r\n", id, peer_id);
#ifdef CONFIG_WPA_SUPPLICANT
        nan_id_clear(1, id);
#endif
        if (nan_prov.role == NAN_PROV_ENROLLEE && !nan_prov.busy && id == nan_prov.local_id)
            nan_prov_reset();
        break;
    case NAN_EVT_SUB_TERMINATED:
        nan_printf("NAN EVT: subscribe %d terminated reason=%d\r\n", id, peer_id);
#ifdef CONFIG_WPA_SUPPLICANT
        nan_id_clear(0, id);
#endif
        if (nan_prov.role == NAN_PROV_CONFIGURATOR && !nan_prov.busy && id == nan_prov.local_id)
            nan_prov_reset();
        break;
    default:
        break;
    }
}

int wifi_nan_usd_prov_enrollee_start(int freq, int ttl)
{
    int id;

    if (nan_prov.role != NAN_PROV_IDLE) {
        nan_printf("NAN PROV: already running, use nan_flush to stop\r\n");
        return -1;
    }

    nan_prov_reset();
    id = wifi_nan_usd_publish(WIFI_NAN_USD_PROV_SERVICE, freq, ttl, NULL);
    if (id <= 0)
        return -1;
    nan_prov.local_id = id;
    nan_prov.role = NAN_PROV_ENROLLEE;
    nan_printf("NAN PROV: enrollee waiting for credentials (ttl %ds)\r\n", ttl);
    return 0;
}

int wifi_nan_usd_prov_configurator_start(const char *ssid, const char *password, int freq)
{
    int ssid_len, pwd_len, id;

    if (nan_prov.role != NAN_PROV_IDLE) {
        nan_printf("NAN PROV: already running, use nan_flush to stop\r\n");
        return -1;
    }
    ssid_len = ssid ? strlen(ssid) : 0;
    pwd_len = password ? strlen(password) : 0;
    if (ssid_len == 0 || ssid_len > WIFI_SSID_MAX_LEN || pwd_len > WPAS_MAX_PASSPHRASE_LEN) {
        nan_printf("NAN PROV: invalid ssid or password length\r\n");
        return -1;
    }

    nan_prov_reset();
    nan_prov.blob[0] = (uint8_t)ssid_len;
    sys_memcpy(&nan_prov.blob[1], ssid, ssid_len);
    nan_prov.blob[1 + ssid_len] = (uint8_t)pwd_len;
    if (pwd_len)
        sys_memcpy(&nan_prov.blob[2 + ssid_len], password, pwd_len);
    nan_prov.blob_len = (uint8_t)(2 + ssid_len + pwd_len);

    id = wifi_nan_usd_subscribe(WIFI_NAN_USD_PROV_SERVICE, freq, WIFI_NAN_USD_DEF_TTL);
    if (id <= 0) {
        nan_prov_reset();
        return -1;
    }
    nan_prov.local_id = id;
    nan_prov.role = NAN_PROV_CONFIGURATOR;
    nan_printf("NAN PROV: configurator searching for enrollee...\r\n");
    return 0;
}

#endif /* CFG_NAN_USD */
