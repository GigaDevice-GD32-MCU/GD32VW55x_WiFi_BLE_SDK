/*!
    \file    ws_server.c
    \brief   WebSocket server (plain TCP, no TLS) for GD32VW55x SDK

    Design notes
    ============
    * Reuses `struct ws_session` and the frame-level helpers from tinyws.c
      (ws_read, ws_write, ws_poll_read, ws_net_read/write/close).
    * The server send side sets mask_flag = 0 (RFC 6455 §5.1: servers MUST
      NOT mask frames they send to clients).
    * The server receive side relies on the existing masked-payload logic
      inside ws_read_data() — client frames MUST be masked and the mask key
      embedded in each frame is applied automatically.
    * One RTOS task per accepted client, plus one accept-loop task.

    \version 2024-01-01, V1.0.0, firmware for GD32VW55x
*/

/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are
    met:

    1. Redistributions of source code must retain the above copyright
       notice, this list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright
       notice, this list of conditions and the following disclaimer in the
       documentation and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its
       contributors may be used to endorse or promote products derived from
       this software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
    "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
    LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
    PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
    HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
    SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
    LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
    DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
    THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
    (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
    OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include "wrapper_os.h"
#include "mbedtls/base64.h"
#include "mbedtls/sha1.h"
#include <lwip/sockets.h>
#include <lwip/netdb.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "ws_server.h"
#include "tinyws.h"

#ifdef CONFIG_TINY_WEDSOCKET_SERVER

#ifndef CONFIG_TINY_WEBSOCKETS
#error "CONFIG_TINY_WEDSOCKET_SERVER is defined but CONFIG_TINY_WEBSOCKETS is not. Please enable CONFIG_TINY_WEBSOCKETS in app_cfg.h"
#endif

/* -----------------------------------------------------------------------
 * Internal logging
 * ---------------------------------------------------------------------- */
#define WS_SVR_LOG(lvl, fmt, ...) \
    WS_DEBUG("[WS_SRV %s] %s: " fmt "\r\n", lvl, __FUNCTION__, ##__VA_ARGS__)

#define WS_SVR_DBG(fmt, ...)   WS_SVR_LOG("DBG",  fmt, ##__VA_ARGS__)
#define WS_SVR_ERR(fmt, ...)   WS_SVR_LOG("ERR",  fmt, ##__VA_ARGS__)
#define WS_SVR_WARN(fmt, ...)  WS_SVR_LOG("WARN", fmt, ##__VA_ARGS__)

 /* Magic GUID defined by RFC 6455 */
#define WS_MAGIC  "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"

/* -----------------------------------------------------------------------
 * Forward declarations (static helpers)
 * ---------------------------------------------------------------------- */
static void ws_server_client_task(void *arg);

/* Set the receive timeout of a socket, 0 means block forever */
static void ws_srv_set_rcv_timeout(int fd, uint32_t timeout_ms)
{
#if LWIP_SO_SNDRCVTIMEO_NONSTANDARD
    int tmo = (int)timeout_ms;
#else
    struct timeval tmo;

    tmo.tv_sec = timeout_ms / 1000;
    tmo.tv_usec = (timeout_ms % 1000) * 1000;
#endif
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tmo, sizeof(tmo));
}

/* -----------------------------------------------------------------------
 * Per-client context (extends ws_session with server back-reference)
 * ---------------------------------------------------------------------- */
struct ws_srv_client_ctx {
    struct ws_session session;   /* MUST be first – cast freely between the two */
    struct ws_server *server;
    uint8_t           client_idx;
};

/* -----------------------------------------------------------------------
 * Helper: find and trim an HTTP header value (non-destructive version
 * operating on a working copy).
 * ---------------------------------------------------------------------- */
static char *srv_find_header(char *buf, const char *key)
{
    /* Case-insensitive search using the helper from tinyws.c */
    char *p = buf;
    size_t klen = strlen(key);
    while (*p) {
        if (my_strcasestr(p, key) == p) {
            p += klen;
            /* strip leading whitespace */
            while (*p == ' ' || *p == '\t') p++;
            /* terminate at \r\n */
            char *end = strstr(p, "\r\n");
            if (end) *end = '\0';
            return p;
        }
        /* advance to next line */
        char *nl = strstr(p, "\r\n");
        if (!nl) break;
        p = nl + 2;
    }
    return NULL;
}

/* -----------------------------------------------------------------------
 * ws_server_handshake
 *
 * Read the HTTP Upgrade request from the client socket, validate it and
 * send the 101 Switching Protocols response.
 *
 * Returns 0 on success, -1 on failure.
 * ---------------------------------------------------------------------- */
static int ws_server_handshake(struct ws_session *ws)
{
    /* Use the session rx_buf to accumulate the HTTP request */
    char *rx = (char *)ws->rx_buf;
    int    rx_sz = ws->rx_buf_size;
    int    total = 0;
    int    len;

    /* Read until we see the blank line ending the HTTP header */
    do {
        len = ws_net_read(ws, (uint8_t *)rx + total, rx_sz - total - 1);
        if (len <= 0) {
            WS_SVR_ERR("read HTTP request failed (%d)", len);
            return -1;
        }
        total += len;
        rx[total] = '\0';
    } while (strstr(rx, "\r\n\r\n") == NULL && total < rx_sz - 1);

    WS_SVR_DBG("HTTP request (%d bytes):\r\n%s", total, rx);

    /* Validate it is a WebSocket upgrade */
    if (strstr(rx, "GET ") == NULL) {
        WS_SVR_ERR("not a GET request");
        return -1;
    }
    if (my_strcasestr(rx, "Upgrade: websocket") == NULL) {
        WS_SVR_ERR("missing 'Upgrade: websocket'");
        return -1;
    }

    /* Extract Sec-WebSocket-Key */
    char *client_key = srv_find_header(rx, "Sec-WebSocket-Key:");
    if (client_key == NULL) {
        WS_SVR_ERR("Sec-WebSocket-Key not found");
        return -1;
    }
    WS_SVR_DBG("Sec-WebSocket-Key: %s", client_key);

    /* Compute Sec-WebSocket-Accept = base64(SHA1(key + GUID)) */
    mbedtls_sha1_context sha1_ctx;
    uint8_t digest[20];
    uint8_t accept_b64[33] = {0};
    size_t  out_len = sizeof(accept_b64);

    mbedtls_sha1_init(&sha1_ctx);
    mbedtls_sha1_starts(&sha1_ctx);
    mbedtls_sha1_update(&sha1_ctx, (const uint8_t *)client_key, strlen(client_key));
    mbedtls_sha1_update(&sha1_ctx, (const uint8_t *)WS_MAGIC, strlen(WS_MAGIC));
    mbedtls_sha1_finish(&sha1_ctx, digest);
    mbedtls_sha1_free(&sha1_ctx);

    mbedtls_base64_encode(accept_b64, sizeof(accept_b64), &out_len, digest, sizeof(digest));
    accept_b64[out_len] = '\0';

    WS_SVR_DBG("Sec-WebSocket-Accept: %s", accept_b64);

    /* Build and send the 101 response using tx_buf */
    len = snprintf((char *)ws->tx_buf, ws->tx_buf_size,
        "HTTP/1.1 101 Switching Protocols\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Accept: %s\r\n"
        "\r\n",
        accept_b64);

    if (len <= 0 || len >= ws->tx_buf_size) {
        WS_SVR_ERR("101 response too large for tx_buf (%d)", len);
        return -1;
    }

    if (ws_net_write(ws, ws->tx_buf, len) != len) {
        WS_SVR_ERR("send 101 Switching Protocols failed");
        return -1;
    }

    WS_SVR_DBG("Handshake complete");
    return 0;
}

/* -----------------------------------------------------------------------
 * Callback adapter: translate ws_session events to ws_server events
 * ---------------------------------------------------------------------- */
static void ws_srv_session_event(struct ws_session *ws,
    ws_session_event_t event,
    uint8_t *data, size_t len)
{
    struct ws_srv_client_ctx *ctx = (struct ws_srv_client_ctx *)ws;
    struct ws_server *srv = ctx->server;

    switch (event) {
    case WS_EVENT_CONNECTED:
        if (srv->cb)
            srv->cb(srv, WS_SVR_EVENT_CLIENT_CONNECTED, ctx->client_idx, NULL, 0);
        break;
    case WS_EVENT_RX_TXT_DATA:
        if (srv->cb)
            srv->cb(srv, WS_SVR_EVENT_RX_TXT_DATA, ctx->client_idx, data, len);
        break;
    case WS_EVENT_RX_BIN_DATA:
        if (srv->cb)
            srv->cb(srv, WS_SVR_EVENT_RX_BIN_DATA, ctx->client_idx, data, len);
        break;
    case WS_EVENT_DISCONNECT:
        if (srv->cb)
            srv->cb(srv, WS_SVR_EVENT_CLIENT_DISCONNECTED, ctx->client_idx, NULL, 0);
        break;
    default:
        break;
    }
}

/* -----------------------------------------------------------------------
 * ws_server_client_task
 *
 * RTOS task that drives a single WebSocket client session.
 * Mirrors ws_session_task() in tinyws.c but:
 *   - skips TCP connect (fd already accepted)
 *   - always sends frames without mask  (mask_flag == 0)
 *   - no auto-reconnect (server side)
 * ---------------------------------------------------------------------- */
static void ws_server_client_task(void *arg)
{
    struct ws_srv_client_ctx *ctx = (struct ws_srv_client_ctx *)arg;
    struct ws_session *ws = &ctx->session;
    int readable = 0;

    ws->run = true;
    ws->state = WS_STATE_INIT;

    /* --- Perform WebSocket handshake ---------------------------------- */
    /* Bound the wait for the upgrade request so that a silent peer cannot
       block this task (and ws_server_stop()) forever */
    ws_srv_set_rcv_timeout(ws->fd, WS_SERVER_HANDSHAKE_TIMEOUT_MS);
    if (ws_server_handshake(ws) != 0) {
        WS_SVR_ERR("client[%u] handshake failed", ctx->client_idx);
        goto task_exit;
    }
    ws_srv_set_rcv_timeout(ws->fd, 0);

    ws->state = WS_STATE_CONNECTED;
    ws->ping_tick_ms = sys_current_time_get();
    ws->ind(ws, WS_EVENT_CONNECTED, NULL, 0);

    /* --- Main receive / keepalive loop -------------------------------- */
    while (ws->run) {
        sys_mutex_get(&ws->lock);

        /* Server is stopping: close this session from its own task, the
           socket must not be closed by another task while in use here */
        if (!ctx->server->run && ws->state == WS_STATE_CONNECTED)
            ws->state = WS_STATE_CLOSING;

        switch (ws->state) {
        case WS_STATE_CONNECTED:
            /* Optional server-initiated PING */
            if (ws->conf.ping_interval_sec > 0 &&
                sys_current_time_get() - ws->ping_tick_ms
                    > (uint64_t)ws->conf.ping_interval_sec * 1000) {
                ws->ping_tick_ms = sys_current_time_get();
                ws_write(ws, WS_OPCODE_PING | WS_FIN, ws->mask_flag, NULL, 0);

                if (!ws->wait_for_pong_resp && ws->conf.pingpong_timeout_sec) {
                    ws->pingpong_tick_ms = sys_current_time_get();
                    ws->wait_for_pong_resp = true;
                }
            }

            /* PONG timeout */
            if (ws->wait_for_pong_resp && ws->conf.pingpong_timeout_sec > 0 &&
                sys_current_time_get() - ws->pingpong_tick_ms
                    > (uint64_t)ws->conf.pingpong_timeout_sec * 1000) {
                WS_SVR_ERR("client[%u] PONG timeout", ctx->client_idx);
                ws->state = WS_STATE_NET_ERROR;
                ws->net_close(ws);
                break;
            }

            if (readable < 0) {
                ws->state = WS_STATE_NET_ERROR;
                ws->net_close(ws);
                break;
            }

            if (readable > 0) {
                ws->ping_tick_ms = sys_current_time_get();
                if (ws_read(ws, ws->rx_buf, ws->rx_buf_size) < 0) {
                    WS_SVR_ERR("client[%u] read error", ctx->client_idx);
                    ws->state = WS_STATE_NET_ERROR;
                    ws->net_close(ws);
                }
            }
            break;

        case WS_STATE_NET_ERROR:
            ws->ind(ws, WS_EVENT_DISCONNECT, NULL, 0);
            ws->run = false;
            break;

        case WS_STATE_CLOSING:
            if (!ws->close_sended) {
                ws_write(ws, WS_OPCODE_CLOSE | WS_FIN, ws->mask_flag, NULL, 0);
                ws->close_sended = true;
            }
            ws->ind(ws, WS_EVENT_DISCONNECT, NULL, 0);
            ws->run = false;
            break;

        default:
            break;
        }

        sys_mutex_put(&ws->lock);

        if (ws->state == WS_STATE_CONNECTED) {
            readable = ws_poll_read(ws->fd, 1000);
        } else {
            break;
        }
    }

task_exit:
    /* Ensure socket is closed */
    if (ws->fd >= 0)
        ws->net_close(ws);

    ws->state = WS_STATE_UNKNOW;

    /* Remove self from server's client table */
    sys_mutex_get(&ctx->server->lock);
    ctx->server->clients[ctx->client_idx] = NULL;
    sys_mutex_put(&ctx->server->lock);

    /* Release per-client resources */
    if (ws->tx_buf) { sys_mfree(ws->tx_buf);  ws->tx_buf = NULL; }
    if (ws->rx_buf) { sys_mfree(ws->rx_buf);  ws->rx_buf = NULL; }
    if (ws->lock) { sys_mutex_free(&ws->lock); ws->lock = NULL; }
    if (ws->exit_sem) { sys_sema_free(&ws->exit_sem); ws->exit_sem = NULL; }

    sys_mfree(ctx);
    sys_task_delete(NULL);
}

/* -----------------------------------------------------------------------
 * ws_server_accept_task
 *
 * Listens on the TCP port and spawns one client task per accepted socket.
 * This task owns the listen socket: it polls with a timeout so that it can
 * notice srv->run == false and close the socket itself. Closing it from
 * another task while accept() is blocked deletes the netconn mailbox the
 * task is waiting on (LWIP_NETCONN_FULLDUPLEX == 0) and asserts in
 * vQueueDelete().
 * ---------------------------------------------------------------------- */
static void ws_server_accept_task(void *arg)
{
    struct ws_server *srv = (struct ws_server *)arg;
    struct sockaddr_in client_addr;
    socklen_t addr_len;
    int client_fd;
    int readable;
    char task_name[20];

    while (srv->run) {
        /* Wait for a pending connection, wake up periodically to check run */
        readable = ws_poll_read(srv->listen_fd, WS_SERVER_ACCEPT_POLL_MS);
        if (readable == 0)
            continue;
        if (readable < 0) {
            if (srv->run) {
                WS_SVR_ERR("poll listen socket failed, errno=%d", errno);
            }
            break;
        }

        addr_len = sizeof(client_addr);
        client_fd = accept(srv->listen_fd,
            (struct sockaddr *)&client_addr, &addr_len);
        if (client_fd < 0) {
            if (srv->run)
                WS_SVR_ERR("accept failed, errno=%d", errno);
            break;
        }

        if (!srv->run) {
            close(client_fd);
            break;
        }

        WS_SVR_DBG("accepted fd=%d from %s:%u",
            client_fd,
            inet_ntoa(client_addr.sin_addr),
            ntohs(client_addr.sin_port));

        /* Find a free slot */
        sys_mutex_get(&srv->lock);
        int slot = -1;
        for (int i = 0; i < srv->conf.max_clients; i++) {
            if (srv->clients[i] == NULL) {
                slot = i;
                break;
            }
        }

        if (slot < 0) {
            sys_mutex_put(&srv->lock);
            WS_SVR_WARN("no free client slot, rejecting fd=%d", client_fd);
            close(client_fd);
            continue;
        }

        /* Allocate context */
        struct ws_srv_client_ctx *ctx =
            (struct ws_srv_client_ctx *)sys_malloc(sizeof(struct ws_srv_client_ctx));
        if (ctx == NULL) {
            sys_mutex_put(&srv->lock);
            WS_SVR_ERR("malloc ctx failed, rejecting fd=%d", client_fd);
            close(client_fd);
            continue;
        }
        sys_memset(ctx, 0, sizeof(*ctx));

        struct ws_session *ws = &ctx->session;

        /* Allocate per-client buffers */
        ws->rx_buf = (uint8_t *)sys_malloc(srv->conf.rx_buf_size);
        ws->tx_buf = (uint8_t *)sys_malloc(srv->conf.tx_buf_size);
        if (!ws->rx_buf || !ws->tx_buf) {
            WS_SVR_ERR("malloc client buf failed");
            if (ws->rx_buf) sys_mfree(ws->rx_buf);
            if (ws->tx_buf) sys_mfree(ws->tx_buf);
            sys_mfree(ctx);
            sys_mutex_put(&srv->lock);
            close(client_fd);
            continue;
        }
        ws->rx_buf_size = (int)srv->conf.rx_buf_size;
        ws->tx_buf_size = (int)srv->conf.tx_buf_size;

        /* Wire up plain TCP I/O (no TLS) */
        ws->net_read = ws_net_read;
        ws->net_write = ws_net_write;
        ws->net_close = ws_net_close;
        ws->fd = client_fd;

        /* Server MUST NOT mask frames it sends (RFC 6455 §5.1) */
        ws->mask_flag = 0;

        /* Conference keepalive settings */
        ws->conf.ping_interval_sec = srv->conf.ping_interval_sec;
        ws->conf.pingpong_timeout_sec = srv->conf.pingpong_timeout_sec;
        ws->state = WS_STATE_INIT;
        ws->run = false;
        ws->ind = ws_srv_session_event;

        sys_mutex_init(&ws->lock);
        sys_sema_init_ext(&ws->exit_sem, 1, 0);

        ctx->server = srv;
        ctx->client_idx = (uint8_t)slot;
        srv->clients[slot] = ws;

        sys_mutex_put(&srv->lock);

        /* Spawn per-client task */
        snprintf(task_name, sizeof(task_name), "ws_srv_c%d", slot);
        os_task_t th = sys_task_create(NULL, (const uint8_t *)task_name, NULL,
            WS_SERVER_CLIENT_TASK_STK_SIZE, 0, 0,
            WS_SERVER_CLIENT_TASK_PRIO,
            (task_func_t)ws_server_client_task, ctx);
        if (th == NULL) {
            WS_SVR_ERR("failed to create client task for slot %d", slot);
            sys_mutex_get(&srv->lock);
            srv->clients[slot] = NULL;
            sys_mutex_put(&srv->lock);
            if (ws->lock)     sys_mutex_free(&ws->lock);
            if (ws->exit_sem) sys_sema_free(&ws->exit_sem);
            sys_mfree(ws->rx_buf);
            sys_mfree(ws->tx_buf);
            sys_mfree(ctx);
            close(client_fd);
        }
    }

    WS_SVR_DBG("accept task exiting");

    close(srv->listen_fd);
    srv->listen_fd = -1;

    /* Let ws_server_stop() know the listen socket is closed */
    sys_sema_up(&srv->accept_exit_sem);
    sys_task_delete(NULL);
}

/* -----------------------------------------------------------------------
 * Public API implementation
 * ---------------------------------------------------------------------- */

struct ws_server *ws_server_create(uint16_t port,
    uint8_t  max_clients,
    uint32_t rx_buf_size,
    uint32_t tx_buf_size,
    ws_server_event_cb_t cb)
{
    struct ws_server *srv =
        (struct ws_server *)sys_malloc(sizeof(struct ws_server));
    if (srv == NULL) {
        WS_SVR_ERR("malloc failed");
        return NULL;
    }
    sys_memset(srv, 0, sizeof(*srv));

    if (max_clients == 0 || max_clients > WS_SERVER_MAX_CLIENTS)
        max_clients = WS_SERVER_MAX_CLIENTS;

    srv->conf.port = port;
    srv->conf.max_clients = max_clients;
    srv->conf.rx_buf_size = rx_buf_size ? rx_buf_size : WS_SERVER_DEFAULT_RX_BUF_SIZE;
    srv->conf.tx_buf_size = tx_buf_size ? tx_buf_size : WS_SERVER_DEFAULT_TX_BUF_SIZE;
    srv->conf.ping_interval_sec = WS_SERVER_DEFAULT_PING_INTERVAL;
    srv->conf.pingpong_timeout_sec = WS_SERVER_DEFAULT_PING_TIMEOUT;
    srv->cb = cb;
    srv->listen_fd = -1;
    sys_mutex_init(&srv->lock);
    if (srv->lock == NULL ||
        sys_sema_init_ext(&srv->accept_exit_sem, 1, 0) != OS_OK) {
        WS_SVR_ERR("create lock or semaphore failed");
        if (srv->lock)
            sys_mutex_free(&srv->lock);
        if (srv->accept_exit_sem)
            sys_sema_free(&srv->accept_exit_sem);
        sys_mfree(srv);
        return NULL;
    }

    return srv;
}

int ws_server_start(struct ws_server *srv)
{
    if (srv == NULL)
        return -1;

    struct sockaddr_in addr;
    int opt = 1;

    srv->listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (srv->listen_fd < 0) {
        WS_SVR_ERR("socket() failed, errno=%d", errno);
        return -1;
    }

    setsockopt(srv->listen_fd, SOL_SOCKET, SO_REUSEADDR,
        (const char *)&opt, sizeof(opt));

    sys_memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(srv->conf.port);

    if (bind(srv->listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        WS_SVR_ERR("bind() failed on port %u, errno=%d",
            srv->conf.port, errno);
        close(srv->listen_fd);
        srv->listen_fd = -1;
        return -1;
    }

    if (listen(srv->listen_fd, srv->conf.max_clients) < 0) {
        WS_SVR_ERR("listen() failed, errno=%d", errno);
        close(srv->listen_fd);
        srv->listen_fd = -1;
        return -1;
    }

    WS_SVR_DBG("listening on port %u (max_clients=%u)",
        srv->conf.port, srv->conf.max_clients);

    srv->run = true;
    srv->accept_task = sys_task_create(NULL, (const uint8_t *)"ws_srv_accept",
        NULL,
        WS_SERVER_ACCEPT_TASK_STK_SIZE, 0, 0,
        WS_SERVER_ACCEPT_TASK_PRIO,
        (task_func_t)ws_server_accept_task, srv);
    if (srv->accept_task == NULL) {
        WS_SVR_ERR("failed to create accept task");
        close(srv->listen_fd);
        srv->listen_fd = -1;
        srv->run = false;
        return -1;
    }

    return 0;
}

void ws_server_stop(struct ws_server *srv)
{
    uint32_t waited_ms = 0;
    bool busy = false;

    if (srv == NULL)
        return;

    /* Only signal the tasks here: each of them closes the socket it owns.
       Closing a socket from this task while another task is blocked on it
       frees the netconn mailbox under that task and asserts in vQueueDelete() */
    srv->run = false;

    /* The accept task notices run == false within WS_SERVER_ACCEPT_POLL_MS */
    if (srv->accept_task != NULL) {
        if (sys_sema_down(&srv->accept_exit_sem, WS_SERVER_STOP_TIMEOUT_MS) != OS_OK) {
            WS_ERROR("accept task did not exit in %d ms, server handle leaked",
                     WS_SERVER_STOP_TIMEOUT_MS);
            return;
        }
        srv->accept_task = NULL;
    }

    /* Client tasks notice run == false within one poll period (or the
       handshake timeout), then send CLOSE, close their socket and remove
       themselves from clients[] */
    do {
        busy = false;
        sys_mutex_get(&srv->lock);
        for (int i = 0; i < WS_SERVER_MAX_CLIENTS; i++) {
            if (srv->clients[i] != NULL) {
                busy = true;
                break;
            }
        }
        sys_mutex_put(&srv->lock);

        if (!busy)
            break;

        sys_ms_sleep(50);
        waited_ms += 50;
    } while (waited_ms < WS_SERVER_STOP_TIMEOUT_MS);

    if (busy) {
        WS_ERROR("client tasks did not exit in %d ms, server handle leaked",
                 WS_SERVER_STOP_TIMEOUT_MS);
        return;
    }

    sys_sema_free(&srv->accept_exit_sem);
    sys_mutex_free(&srv->lock);
    sys_mfree(srv);
}

int ws_server_write_txt(struct ws_server *srv, uint8_t client_idx,
    uint8_t *buf, int len)
{
    if (srv == NULL || client_idx >= WS_SERVER_MAX_CLIENTS)
        return -1;

    sys_mutex_get(&srv->lock);
    struct ws_session *ws = srv->clients[client_idx];
    sys_mutex_put(&srv->lock);

    if (ws == NULL || ws->state != WS_STATE_CONNECTED)
        return -1;

    /* Server sends without mask */
    return ws_write(ws, WS_OPCODE_TEXT | WS_FIN, 0, buf, len);
}

int ws_server_write_bin(struct ws_server *srv, uint8_t client_idx,
    uint8_t *buf, int len)
{
    if (srv == NULL || client_idx >= WS_SERVER_MAX_CLIENTS)
        return -1;

    sys_mutex_get(&srv->lock);
    struct ws_session *ws = srv->clients[client_idx];
    sys_mutex_put(&srv->lock);

    if (ws == NULL || ws->state != WS_STATE_CONNECTED)
        return -1;

    return ws_write(ws, WS_OPCODE_BINARY | WS_FIN, 0, buf, len);
}

int ws_server_broadcast_txt(struct ws_server *srv, uint8_t *buf, int len)
{
    int count = 0;
    if (srv == NULL) return 0;

    for (int i = 0; i < srv->conf.max_clients; i++) {
        if (ws_server_write_txt(srv, (uint8_t)i, buf, len) >= 0)
            count++;
    }
    return count;
}

int ws_server_broadcast_bin(struct ws_server *srv, uint8_t *buf, int len)
{
    int count = 0;
    if (srv == NULL) return 0;

    for (int i = 0; i < srv->conf.max_clients; i++) {
        if (ws_server_write_bin(srv, (uint8_t)i, buf, len) >= 0)
            count++;
    }
    return count;
}

void ws_server_close_client(struct ws_server *srv, uint8_t client_idx)
{
    if (srv == NULL || client_idx >= WS_SERVER_MAX_CLIENTS)
        return;

    sys_mutex_get(&srv->lock);
    struct ws_session *ws = srv->clients[client_idx];
    sys_mutex_put(&srv->lock);

    if (ws == NULL)
        return;

    sys_mutex_get(&ws->lock);
    if (ws->state == WS_STATE_CONNECTED) {
        ws_write(ws, WS_OPCODE_CLOSE | WS_FIN, ws->mask_flag, NULL, 0);
        ws->close_sended = true;
        ws->state = WS_STATE_CLOSING;
    }
    sys_mutex_put(&ws->lock);
}

#endif /* CONFIG_TINY_WEDSOCKET_SERVER */
