/*!
    \file    ws_server.h
    \brief   WebSocket server (plain TCP, no TLS) for GD32VW55x SDK

    \version 2024-01-01, V1.0.0, firmware for GD32VW55x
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

#ifndef __WS_SERVER_H
#define __WS_SERVER_H

#include <stdbool.h>
#include <stdint.h>
#include "tinyws.h"

/* -----------------------------------------------------------------------
 * Compile-time limits
 * ---------------------------------------------------------------------- */
#ifndef WS_SERVER_MAX_CLIENTS
#define WS_SERVER_MAX_CLIENTS   3       /* max simultaneous WebSocket clients */
#endif

 /* RTOS task parameters for the accept-loop task */
#define WS_SERVER_ACCEPT_TASK_PRIO      15
#define WS_SERVER_ACCEPT_TASK_STK_SIZE  512

/* RTOS task parameters per client-handler task */
#define WS_SERVER_CLIENT_TASK_PRIO      16
#define WS_SERVER_CLIENT_TASK_STK_SIZE  1024

/* Default buffer sizes (bytes) */
#define WS_SERVER_DEFAULT_RX_BUF_SIZE   1024
#define WS_SERVER_DEFAULT_TX_BUF_SIZE   1024

/* Default keepalive intervals (seconds, 0 = disabled) */
#define WS_SERVER_DEFAULT_PING_INTERVAL    0
#define WS_SERVER_DEFAULT_PING_TIMEOUT     0

/* Accept-loop poll period, also the max latency for the accept task to notice stop */
#define WS_SERVER_ACCEPT_POLL_MS        500
/* Max time to wait for the client's HTTP upgrade request */
#define WS_SERVER_HANDSHAKE_TIMEOUT_MS  5000
/* Max time ws_server_stop() waits for the accept task and all client tasks to exit */
#define WS_SERVER_STOP_TIMEOUT_MS       (WS_SERVER_HANDSHAKE_TIMEOUT_MS + 3000)

/* -----------------------------------------------------------------------
 * Event types reported to the application
 * ---------------------------------------------------------------------- */
typedef enum {
    WS_SVR_EVENT_CLIENT_CONNECTED,    /* new client completed handshake       */
    WS_SVR_EVENT_CLIENT_DISCONNECTED, /* client disconnected / task exiting   */
    WS_SVR_EVENT_RX_TXT_DATA,         /* TEXT frame received from a client    */
    WS_SVR_EVENT_RX_BIN_DATA,         /* BINARY frame received from a client  */
} ws_server_event_t;

struct ws_server;

/* Callback: event, client index (0..max-1), data pointer, data length */
typedef void (*ws_server_event_cb_t)(struct ws_server *srv,
    ws_server_event_t event,
    uint8_t client_idx,
    uint8_t *data,
    size_t   len);

/* -----------------------------------------------------------------------
 * Server configuration (fill before calling ws_server_start)
 * ---------------------------------------------------------------------- */
struct ws_server_conf {
    uint16_t    port;               /* TCP listen port, e.g. 8080             */
    uint8_t     max_clients;        /* up to WS_SERVER_MAX_CLIENTS            */
    uint32_t    rx_buf_size;        /* per-client RX buffer (bytes)           */
    uint32_t    tx_buf_size;        /* per-client TX buffer (bytes)           */
    uint32_t    ping_interval_sec;  /* 0 = no server-initiated PING           */
    uint32_t    pingpong_timeout_sec; /* 0 = no PONG timeout enforcement      */
};

/* -----------------------------------------------------------------------
 * Server handle (opaque to caller – allocate with ws_server_create)
 * ---------------------------------------------------------------------- */
struct ws_server {
    int                  listen_fd;
    os_task_t            accept_task;
    os_sema_t            accept_exit_sem;   /* signalled when the accept task exits */
    bool                 run;
    struct ws_server_conf conf;
    struct ws_session *clients[WS_SERVER_MAX_CLIENTS];
    os_mutex_t           lock;
    ws_server_event_cb_t cb;
};

/* -----------------------------------------------------------------------
 * Public API
 * ---------------------------------------------------------------------- */

 /**
  * @brief  Allocate and configure a WebSocket server instance.
  *
  * @param  port           TCP port to listen on.
  * @param  max_clients    Maximum simultaneous connected clients
  *                        (capped at WS_SERVER_MAX_CLIENTS).
  * @param  rx_buf_size    Per-client receive buffer in bytes.
  * @param  tx_buf_size    Per-client transmit buffer in bytes.
  * @param  cb             Application event callback.
  * @return Pointer to server handle, or NULL on allocation failure.
  */
struct ws_server *ws_server_create(uint16_t port,
    uint8_t  max_clients,
    uint32_t rx_buf_size,
    uint32_t tx_buf_size,
    ws_server_event_cb_t cb);

/**
 * @brief  Start listening and accepting WebSocket clients.
 *         Creates the accept-loop RTOS task.
 *
 * @param  srv  Server handle returned by ws_server_create().
 * @return 0 on success, -1 on error.
 */
int ws_server_start(struct ws_server *srv);

/**
 * @brief  Stop the server and release it.
 *
 *         Each task closes the sockets it owns: the accept task closes the
 *         listen socket, every client task sends CLOSE and closes its own
 *         socket. This function only signals them and waits (bounded by
 *         WS_SERVER_STOP_TIMEOUT_MS) for all of them to exit, then frees
 *         the server handle. Also usable to release a server whose
 *         ws_server_start() failed.
 *
 *         The handle MUST NOT be used after this call. If the tasks fail to
 *         exit in time the handle is intentionally leaked (not freed) to
 *         avoid use-after-free.
 *
 * @param  srv  Server handle.
 */
void ws_server_stop(struct ws_server *srv);

/**
 * @brief  Send a TEXT frame to a specific connected client.
 *
 * @param  srv         Server handle.
 * @param  client_idx  Index of the target client (0-based).
 * @param  buf         Data buffer.
 * @param  len         Number of bytes.
 * @return Number of bytes written, or -1 on error.
 */
int ws_server_write_txt(struct ws_server *srv, uint8_t client_idx,
    uint8_t *buf, int len);

/**
 * @brief  Send a BINARY frame to a specific connected client.
 */
int ws_server_write_bin(struct ws_server *srv, uint8_t client_idx,
    uint8_t *buf, int len);

/**
 * @brief  Broadcast a TEXT frame to all connected clients.
 *
 * @return Number of clients that were sent to successfully.
 */
int ws_server_broadcast_txt(struct ws_server *srv, uint8_t *buf, int len);

/**
 * @brief  Broadcast a BINARY frame to all connected clients.
 */
int ws_server_broadcast_bin(struct ws_server *srv, uint8_t *buf, int len);

/**
 * @brief  Gracefully close a specific client connection.
 */
void ws_server_close_client(struct ws_server *srv, uint8_t client_idx);

#endif /* __WS_SERVER_H */
