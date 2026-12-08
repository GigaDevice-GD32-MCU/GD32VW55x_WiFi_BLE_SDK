/*!
    \file    atcmd.c
    \brief   AT command for GD32VW55x SDK

    \version 2023-07-20, V1.0.0, firmware for GD32VW55x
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

#include "version.h"
#include "_build_date.h"
#include "app_cfg.h"
#include "wlan_config.h"
#include "build_config.h"
#include "gd32vw55x.h"
#include "lwip/igmp.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"
#include "wifi_vif.h"
#include "wifi_net_ip.h"
#include "wifi_management.h"
#include "wifi_export.h"
#include "wifi_init.h"
#include "cmd_shell.h"
#include "uart.h"
#include "uart_config.h"
#ifdef CONFIG_ATCMD_SPI
#include "spi.h"
#endif
#ifdef CONFIG_FATFS_SUPPORT
#include "fatfs.h"
#endif
#include "ping.h"
#include "net_iperf.h"
#include "log_uart.h"
#include "wakelock.h"
#include "atcmd.h"
#include "atcmd_wifi.h"
#include "atcmd_tcpip.h"
#ifdef CONFIG_SNTP
#include "sntp_api.h"
#endif
#ifdef CONFIG_MQTT
#include "atcmd_mqtt.h"
#endif
#ifdef CONFIG_ATCMD_HTTP_CLIENT
#include "atcmd_httpc.h"
#endif
#ifdef CONFIG_TINY_WEBSOCKETS
#include "tinyws.h"
#endif
#ifdef CONFIG_AZURE_IOT_SUPPORT
#include "atcmd_azure.h"
#endif
#include "config_gdm32.h"
#include "plf_assert.h"
#include "rom_export.h"

#ifdef CONFIG_ATCMD

#ifdef CFG_BLE_SUPPORT
static os_sema_t at_ble_async_sema = NULL;
#endif
static uint8_t at_task_exit = 0;
static const struct atcmd_entry atcmd_table[];
static void *p_atcmd_task = NULL;

#ifdef CONFIG_ATCMD_SPI
static volatile uint8_t at_cmd_received = 0;
static char at_hw_rx_buf[AT_HW_RX_BUF_SIZE];
static volatile uint16_t at_hw_rx_buf_idx = 0;
static os_sema_t at_hw_dma_sema = NULL;
struct spi_manager_s spi_manager;

static void at_spi_dma_receive_config(void);
static void at_spi_irq_receive_config(void);
static void at_spi_dma_receive_start(uint32_t address, uint32_t num);
static void at_spi_dma_receive_stop(void);
static void at_spi_dma_send_stop();
bool at_spi_rx_is_ongoing(void);
#else

uart_config_t at_uart_conf = {
    .usart_periph = AT_UART,
    .baudrate = AT_UART_BAUDRATE,
    .databits = USART_WL_8BIT,
    .stopbits = USART_STB_1BIT,
    .parity = USART_PM_NONE,
    .flow_ctrl = (USART_CTS_DISABLE | USART_RTS_DISABLE)
};

#define AT_UART_IRQ_PRI                 9
#define AT_CYC_BUFFER_SIZE              4096
#define AT_DMA_RX_WAIT_MS               0
#define AT_PARSE_BUF_SIZE               128

struct at_uart_cmd_msg
{
    // Length, in bytes, of the message
    uint16_t len;
    void *data;
};

static cyclic_buf_t at_uart_cyc_buf;
static char at_uart_parse_buf[AT_PARSE_BUF_SIZE];
static os_sema_t at_uart_tx_sema = NULL;
static os_sema_t at_uart_rx_sema = NULL;
static os_queue_t at_cmd_queue;
static uint8_t write_cycle = 0;
static uint8_t read_cycle = 0;

static void at_uart_rx_irq_hdl(uint32_t usart_periph);
static void at_uart_init(void);
static void at_uart_send(char *data, int size);
static int at_uart_dma_receive(uint32_t address, uint32_t num);
static void at_uart_dma_receive_config(void);
static void at_uart_irq_receive_config(void);
static int at_uart_dma_receive_start(uint32_t address_0, uint32_t address_1, uint32_t num);
static void at_uart_dma_receive_stop(void);
#endif

static void at_hw_send(char *data, int size);
static void at_hw_dma_receive_config(void);
static void at_hw_irq_receive_config(void);
static int at_hw_dma_receive_start(uint32_t address, uint32_t num, uint32_t timeout_ms);
static void at_hw_dma_receive_stop(void);
static void at_hw_fill_rx_buf(char *p, uint8_t len);

#ifndef CONFIG_ATCMD_SPI
/*!
    \brief      convert command to serial port configuration parameters
    \param[in]  cmd: serial port configuration parameters included in the command
    \param[out] gd: serial port configuration parameters
    \retval     none
*/
static void uart_param_at2gd(uart_config_t *cmd, uart_config_t *gd)
{
    gd->baudrate = cmd->baudrate;
    if (cmd->databits == 8)
        gd->databits = USART_WL_8BIT;
    else
        gd->databits = USART_WL_9BIT;

    if (cmd->stopbits == 0)
        gd->stopbits = USART_STB_0_5BIT;
    else if (cmd->stopbits == 1)
        gd->stopbits = USART_STB_1BIT;
    else if (cmd->stopbits == 2)
        gd->stopbits = USART_STB_1_5BIT;
    else
        gd->stopbits = USART_STB_2BIT;

    if (cmd->parity == 0)
        gd->parity = USART_PM_NONE;
    else if (cmd->parity == 1)
        gd->parity = USART_PM_ODD;
    else
        gd->parity = USART_PM_EVEN;

    if (cmd->flow_ctrl == 0)
        gd->flow_ctrl = 0;
    else if (cmd->flow_ctrl == 1)
        gd->flow_ctrl = USART_RTS_ENABLE;
    else if (cmd->flow_ctrl == 2)
        gd->flow_ctrl = USART_CTS_ENABLE;
    else
        gd->flow_ctrl = (USART_CTS_ENABLE | USART_RTS_ENABLE);
}

/*!
    \brief      convert serial port configuration parameters to command
    \param[in]  gd: serial port configuration parameters
    \param[out] cmd: serial port configuration parameters included in the command
    \retval     none
*/
static void uart_param_gd2at(uart_config_t *gd, uart_config_t *cmd)
{
    cmd->baudrate = gd->baudrate;
    if (gd->databits == USART_WL_8BIT)
        cmd->databits = 8;
    else
        cmd->databits = 9;
    if (gd->stopbits == USART_STB_0_5BIT)
        cmd->stopbits = 0;
    else if (gd->stopbits == USART_STB_1BIT)
        cmd->stopbits = 1;
    else if (gd->stopbits == USART_STB_1_5BIT)
        cmd->stopbits = 2;
    else
        cmd->stopbits = 3;
    if (gd->parity == USART_PM_NONE)
        cmd->parity = 0;
    else if (gd->parity == USART_PM_ODD)
        cmd->parity = 1;
    else
        cmd->parity = 2;
    cmd->flow_ctrl = 0;
    if ((gd->flow_ctrl & USART_RTS_ENABLE) == USART_RTS_ENABLE)
        cmd->flow_ctrl |= BIT(0);
    if ((gd->flow_ctrl & USART_CTS_ENABLE) == USART_CTS_ENABLE)
        cmd->flow_ctrl |= BIT(1);
}

int at_print(const char *format, ...)
{
    int ret;
    va_list args;

    va_start(args, format);
    ret = print((void *)at_uart_conf.usart_periph, format, args, 0);
    va_end(args);

    return ret;
}
#endif

/*!
    \brief      parse string
    \param[in]  param: pointer to a string waiting to be parsed
    \param[out] none
    \retval     none
*/
char *at_string_parse(char *param)
{
    char *find = strchr(param, AT_QUOTE);
    char *head = NULL, *ptr, *tail = NULL;

    if (find == NULL)
        return NULL;
    head = ptr = ++find;
    while (1) {
        find = strchr(ptr, AT_QUOTE);
        if (find == NULL)
            break;
        else
            tail = find;
        ptr = find + 1;
    }
    if (tail != NULL)
        *tail = '\0';
    else
        return NULL;
    if (*head == '\0')
        head = NULL;
    return head;
}

/*!
    \brief      test AT command mode
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
void at_entry(int argc, char **argv)
{
    AT_RSP_DIRECT("OK\r\n", 4);
}

/*!
    \brief      the AT command reset system
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
static void at_reset(int argc, char **argv)
{
    AT_RSP_DIRECT("OK\r\n", 4);
#ifdef CONFIG_ATCMD_SPI
    spi_tx_idle_wait();
#else
    uart_tx_idle_wait(at_uart_conf.usart_periph);
#endif
    rcu_deinit();
    SysTimer_SoftwareReset();
}

/*!
    \brief      the AT command show version of the software
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
static void at_version(int argc, char **argv)
{
    AT_RSP_START(256);
    AT_RSP("==================================\r\n");
    AT_RSP("SDK revsion: %s\r\n", WIFI_GIT_REVISION);
    AT_RSP("SDK Build date: %s\r\n", SDK_BUILD_DATE);
    AT_RSP("Image Version: %s%x.%x.%x.%03x\r\n",
        RE_CUSTOMER_NAME,
        (RE_IMG_VERSION >> 28),
        (RE_IMG_VERSION >> 20) & 0xFF,
        (RE_IMG_VERSION >> 12) & 0xFF,
        RE_IMG_VERSION & 0xFFF);
    AT_RSP_OK();
}

/*!
    \brief      the AT command show all of the tasks
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
static void at_task(int argc, char **argv)
{
    AT_RSP_START(1024);
    sys_task_list(rsp_buf);
    rsp_buf_idx += strlen(rsp_buf);
    AT_RSP_OK();
}

/*!
    \brief      the AT command show heap usage
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
static void at_heap(int argc, char **argv)
{
    uint32_t free_sram = sys_free_heap_size();

    AT_RSP_START(256);
    AT_RSP("==================================\r\n");
    AT_RSP("Total free heap size = %d\r\n", free_sram);
    AT_RSP("Total min free heap size = %d\r\n", sys_min_free_heap_size());
    AT_RSP_OK();
}

/*!
    \brief      the AT command show system ram usage
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
static void at_sysram(int argc, char **argv)
{
    uint32_t free_sram = sys_free_heap_size();

    AT_RSP_START(256);
    AT_RSP("==================================\r\n");
    AT_RSP("Free SRAM size = %u\r\n", free_sram);
    AT_RSP_OK();
}

#ifndef CONFIG_ATCMD_SPI
/*!
    \brief      the AT command show the configuration of log usart or conifgurate log usart
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
static void at_uart(int argc, char **argv)
{
    uart_config_t cmd;
    AT_RSP_START(256);
    if (argc == 1) {
        if (argv[0][strlen(argv[0]) - 1] == AT_QUESTION) {
            uart_param_gd2at(&at_uart_conf, &cmd);
            AT_RSP("+UART: %d, %d, %d, %d, %d\r\n",
                cmd.baudrate, cmd.databits, cmd.stopbits, cmd.parity, cmd.flow_ctrl);
        } else {
            goto Error;
        }
    } else if (argc == 2) {
        if (argv[1][0] == AT_QUESTION)
            goto Usage;
        else
            goto Error;
    } else if (argc == 6) {
        char *endptr = NULL;
        cmd.baudrate = (uint32_t)strtoul((const char *)argv[1], &endptr, 10);
        if (*endptr != '\0') {
            goto Error;
        }
        cmd.databits = (uint32_t)strtoul((const char *)argv[2], &endptr, 10);
        if (*endptr != '\0') {
            goto Error;
        }
        cmd.stopbits = (uint32_t)strtoul((const char *)argv[3], &endptr, 10);
        if (*endptr != '\0') {
            goto Error;
        }
        cmd.parity = (uint32_t)strtoul((const char *)argv[4], &endptr, 10);
        if (*endptr != '\0') {
            goto Error;
        }
        cmd.flow_ctrl = (uint32_t)strtoul((const char *)argv[5], &endptr, 10);
        if (*endptr != '\0') {
            goto Error;
        }
        if ((cmd.databits != 8 && cmd.databits != 9)
            || (cmd.stopbits > 3) || (cmd.parity > 2) || (cmd.flow_ctrl > 3))
            goto Error;

        uart_param_at2gd(&cmd, &at_uart_conf);
        at_uart_init();
    } else {
        goto Error;
    }

    AT_RSP_OK();
    return;

Error:
    AT_RSP_ERR();
    return;

Usage:
    AT_RSP("+UART=<baudrate>,<databits>,<stopbits>,<parity>,<flow control>\r\n");
    AT_RSP_OK();
    return;
}
#endif

#ifdef CONFIG_FATFS_SUPPORT
/*!
    \brief      write file
    \param[in]  path: pointer to file path
    \param[in]  offset: file offset address to write
    \param[in]  length: data length
    \param[out] none
    \retval     the result of operation
*/
static int at_fatfs_write(char *path, uint32_t offset, uint32_t length)
{
    char *write_buf = NULL;
    int res;

    write_buf = sys_malloc(length);
    if (NULL == write_buf) {
        AT_TRACE("Allocate write buffer failed (len = %u).\r\n", length);
        return -1;
    }

    AT_RSP_DIRECT(">\r\n", 3);

    // Block here to wait dma receive done
    at_hw_dma_receive((uint32_t)write_buf, length);
    res = fatfs_write_at_offset(path, offset, (uint8_t *)write_buf, length);

    sys_mfree(write_buf);
    return res;
}

/*!
    \brief      scan an dir and print all files or dir path under it
    \param[in]  path:pointer to dir path
    \param[out] none
    \retval     FRESULT: fatfs operation results
*/
int at_scan_dir(char* path)
{
    int res = FR_OK;
    DIR dir;
    UINT i;
    static FILINFO fno;

    res = f_opendir(&dir, path);
    if (res != FR_OK)
        return res;

    for (;;) {
        res = f_readdir(&dir, &fno);
        if (res != FR_OK || fno.fname[0] == 0)
            break;

        AT_RSP_START(1024);
        if (fno.fattrib & AM_DIR) {
            AT_RSP("DIR: %s/%s\r\n", path, fno.fname);
            AT_RSP_IMMEDIATE();
            i = strlen(path);
            snprintf(&path[i], (strlen(fno.fname) + 2), "/%s", fno.fname);
            res = at_scan_dir(path);
            if (res != FR_OK)
                break;
            path[i] = 0;
        } else {
            AT_RSP("FILE: %s/%s %dBytes\r\n", path, fno.fname, fno.fsize);
            AT_RSP_IMMEDIATE();
        }
        AT_RSP_FREE();
    }
    res = f_closedir(&dir);
    return res;
}

/*!
    \brief      the AT command operate a file system
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
static void at_fs(int argc, char **argv)
{
    int type, opt, res;
    uint32_t file_len = 0, offset = 0, length = 0;
    char *path;
    char *endptr = NULL;

    AT_RSP_START(128);
    if (argc == 2) {
        if (argv[1][0] == AT_QUESTION) {
            goto Usage;
        } else {
            goto Error;
        }
    } else if (argc >= 4 && argc <= 6) {
        FATFS *fs = fatfs_get_fs();
        if ((fs == NULL) || (fs->fs_type == 0)) {
            MKFS_PARM fatfs_opt = {
                .fmt = FM_FAT,
                .n_fat = 1,
                .align = 0,
                .n_root = 0,
                .au_size = FATFS_SECTOR_SIZE,
            };
            if (!fatfs_mk_mount(&fatfs_opt)) {
                goto Error;
            }
        }
        type = (uint32_t)strtoul((const char *)argv[1], &endptr, 10);
        if ((*endptr != '\0') || (type != 0)) {
            goto Error;
        }
        opt = (uint32_t)strtoul((const char *)argv[2], &endptr, 10);
        if ((*endptr != '\0') || (opt < 0) || (opt > 4)) {
            goto Error;
        }
        path = at_string_parse(argv[3]);
        if (path == NULL) {
            goto Error;
        }
        if (argc == 6) {
            offset = (uint32_t)strtoul((const char *)argv[4], &endptr, 10);
            if ((*endptr != '\0')) {
                goto Error;
            }
            length = (uint32_t)strtoul((const char *)argv[5], &endptr, 10);
            if ((*endptr != '\0')) {
                goto Error;
            }
        }
        switch (opt) {
        case FATFS_DELETE:
            res = fatfs_delete(path);
            if (res != FR_OK) {
                goto Error;
            }
            break;
        case FATFS_WRITE:
            if (argc < 6) {
                goto Error;
            } else {
                file_len = file_size(path);
                offset = offset < file_len ? offset : file_len;
                res = at_fatfs_write(path, offset, length);
                if(res != FR_OK){
                    goto Error;
                }
            }
            break;
        case FATFS_READ:
            if (argc < 6) {
                goto Error;
            } else {
                uint8_t *read_buf = NULL;
                uint32_t read_len = 0;
                file_len = file_size(path);
                if (file_len && (offset < file_len)) {
                    if (length) {
                        read_buf = (uint8_t *)sys_malloc(length + 1);
                        if (read_buf == NULL) {
                            goto Error;
                        }
                        read_len = fatfs_read(path, read_buf, length, offset);
                        if (read_len) {
                            read_buf[read_len] = '\0';
                            AT_RSP_START(128 + read_len)
                            AT_RSP("FATFS: read %dBytes, content:\r\n", read_len);
                            AT_RSP("%s\r\n", (char *)read_buf);
                            AT_RSP_IMMEDIATE();
                            AT_RSP_FREE();
                        } else {
                            sys_mfree(read_buf);
                            goto Error;
                        }
                        sys_mfree(read_buf);
                    }
                }
            }
            break;
        case FATFS_FILE_SIZE:
            file_len = file_size(path);
            AT_RSP("%dBytes\r\n", file_len);
            break;
        case FATFS_SHOW:
            if ((strlen(path) == 1) && (path[0] == '.')) {
                res = fatfs_show(NULL, 1, true);
            } else {
                res = fatfs_show(path, 0, true);
            }
            if (res != FR_OK) {
                goto Error;
            }
            break;
        default:
            break;
        }
    } else {
        goto Error;
    }
    AT_RSP_OK();
    return;

Error:
    AT_RSP_ERR();
    return;

Usage:
    AT_RSP("+FS=<type:0>,<operation:0-4>,<filename>,[offset],[length]\r\n");
    AT_RSP_OK();
    return;
}

/*!
    \brief      the AT command mount or unmount a file system
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
static void at_fsmount(int argc, char **argv)
{
    int mount, res;
    char *endptr = NULL;

    AT_RSP_START(128);
    if (argc == 2) {
        if (argv[1][0] == AT_QUESTION) {
            goto Usage;
        } else {
            mount = (uint32_t)strtoul((const char *)argv[1], &endptr, 10);
            if ((*endptr != '\0') || (mount < 0) || (mount > 1)) {
                goto Error;
            }
            FATFS *fs = fatfs_get_fs();
            if (mount) {
                if ((fs == NULL) || (fs->fs_type == 0)) {
                    MKFS_PARM fatfs_opt = {
                        .fmt = FM_FAT,
                        .n_fat = 1,
                        .align = 0,
                        .n_root = 0,
                        .au_size = FATFS_SECTOR_SIZE,
                    };
                    if (!fatfs_mk_mount(&fatfs_opt)) {
                        goto Error;
                    }
                }
            } else {
                if ((fs != NULL) && (fs->fs_type != 0)) {
                    if (!fatfs_unmount()) {
                        goto Error;
                    }
                }
            }
        }
    } else {
        goto Error;
    }
    AT_RSP_OK();
    return;

Error:
    AT_RSP_ERR();
    return;

Usage:
    AT_RSP("+FSMOUNT=<mount>\r\n");
    AT_RSP_OK();
    return;
}
#endif

/*!
    \brief      AT+IMAGESWITCH command - switch running image bank (reboot to take effect)
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
void at_image_switch(int argc, char **argv)
{
    uint8_t running_idx = 0;
    uint32_t res = 0;

    AT_RSP_START(128);

    if (argc == 2 && argv[1][0] == AT_QUESTION) {
        AT_RSP("+IMAGESWITCH\r\n");
        AT_RSP_OK();
        return;
    }

    if (argc != 1)
        goto Error;

    res = rom_sys_status_get(SYS_RUNNING_IMG, LEN_SYS_RUNNING_IMG, &running_idx);
    res = rom_sys_set_img_flag(running_idx, (IMG_FLAG_IA_MASK | IMG_FLAG_NEWER_MASK), (IMG_FLAG_IA_OK | IMG_FLAG_OLDER));
    res |= rom_sys_set_img_flag(!running_idx, (IMG_FLAG_IA_MASK | IMG_FLAG_VERIFY_MASK | IMG_FLAG_NEWER_MASK), 0);
    res |= rom_sys_set_img_flag(!running_idx, IMG_FLAG_NEWER_MASK, IMG_FLAG_NEWER);

    if (res != 0) {
        AT_TRACE("Set sys image status failed(res = %d)\r\n", res);
        goto Error;
    }

    AT_RSP("Switch image successful, please reboot now!\r\n");
    AT_RSP_OK();
    return;

Error:
    AT_RSP_ERR();
    return;
}

/*!
    \brief      the AT command show AT command list
    \param[in]  argc: number of parameters
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
static void at_help(int argc, char **argv)
{
    int i;
    AT_RSP_START(2048);
    AT_RSP("\rAT COMMAND LIST:\r\n");
    AT_RSP("==============================\r\n");

    for (i = 0; atcmd_table[i].exec != NULL; i++) {
        AT_RSP("    %s\r\n", atcmd_table[i].name);
    }
    AT_RSP("\r\n");
    AT_RSP_OK();
}

#include "atcmd_tcpip.c"
#include "atcmd_wifi.c"
#ifdef CONFIG_MQTT
#include "atcmd_mqtt.c"
#endif
#ifdef CONFIG_ATCMD_HTTP_CLIENT
#include "atcmd_httpc.c"
#endif

#ifdef CFG_BLE_SUPPORT
#include "atcmd_ble.c"
#endif
#ifdef CONFIG_AZURE_F527_DEMO_SUPPORT
#ifndef CONFIG_ATCMD_SPI
#include "atcmd_azure.c"
#endif
#endif

#ifdef CONFIG_ATCMD_OTA_DEMO
#include "atcmd_ota_demo.c"
#endif

static const struct atcmd_entry atcmd_table[] = {
    /* ====== Base ====== */
    {"AT", at_entry},
    {"AT+HELP", at_help},
    {"AT+RST", at_reset},
    {"AT+GMR", at_version},
    {"AT+TASK", at_task},
    {"AT+HEAP", at_heap},
    {"AT+SYSRAM", at_sysram},
    {"AT+IMAGESWITCH", at_image_switch},
#ifndef CONFIG_ATCMD_SPI
    {"AT+UART", at_uart},
#endif
#ifdef CONFIG_FATFS_SUPPORT
    {"AT+FS", at_fs},
    {"AT+FSMOUNT", at_fsmount},
#endif
    /* ====== WLAN ====== */
#ifdef CFG_WLAN_SUPPORT
    {"AT+CWMODE_CUR", at_cw_mode_cur},
    {"AT+CWJAP_CUR", at_cw_ap_cur_join},
    {"AT+CWLAP", at_cw_ap_list},
    {"AT+CWSTATUS", at_cw_status},
    {"AT+CWQAP", at_cw_ap_quit},
    {"AT+CWSAP_CUR", at_cw_ap_cur_start},
    {"AT+CIPAP", at_cip_ap},
    {"AT+CWLIF", at_cw_ap_client_list},
    {"AT+CWAUTOCONN", at_cw_auto_connect},
    /* ====== TCPIP ====== */
    {"AT+PING", at_cip_ping},
    {"AT+CIPSTA", at_cip_sta_ip},
    {"AT+CIPSTART", at_cip_start},
    {"AT+CIPSEND", at_cip_send},
#ifdef CONFIG_ATCMD_SPI
    {"AT+CIPSDFILE", at_cip_send_file},
    {"AT+CIPRECVDATA", at_cip_recvdata},
#endif
    {"AT+CIPSERVER", at_cip_server},
    {"AT+CIPCLOSE", at_cip_close},
    {"AT+CIPSTATUS", at_cip_status},
    {"AT+CIPMUX", at_cip_mux},
    {"AT+CIPSTATE", at_cip_state},
    {"AT+CIPMODE", at_cip_mode},
    {"AT+TRANSINTVL", at_trans_interval},
    {"AT+CIFSR", at_cip_ip_addr_get},
    {"AT+CIPDOMAIN", at_cip_domain},
#ifdef CONFIG_SNTP
    {"AT+CIPSNTPCFG", at_cip_sntp_set},
    {"AT+CIPSNTPTIME", at_cip_sntp_get_time},
    {"AT+CIPSNTPINTV", at_cip_sntp_set_intv},
#endif
#ifdef CONFIG_TINY_WEBSOCKETS
    {"AT+WSCFG", at_ws_cfg},
    {"AT+WSHEAD", at_ws_head},
    {"AT+WSOPEN", at_ws_open},
    {"AT+WSSEND", at_ws_send},
    {"AT+WSCLOSE", at_ws_close},
#endif
#ifdef CONFIG_MQTT
    {"AT+MQTTUSERCFG", at_mqtt_user_cfg},
    {"AT+MQTTLONGCLIENTID", at_mqtt_set_client_id},
    {"AT+MQTTLONGUSERNAME", at_mqtt_set_username},
    {"AT+MQTTLONGPASSWORD", at_mqtt_set_password},
    {"AT+MQTTCONNCFG", at_mqtt_conn_cfg},
    {"AT+MQTTCONN", at_mqtt_conn},
    {"AT+MQTTPUB", at_mqtt_pub},
    {"AT+MQTTPUBRAW", at_mqtt_pub_raw},
    {"AT+MQTTSUB", at_mqtt_sub},
    {"AT+MQTTUNSUB", at_mqtt_unsub},
    {"AT+MQTTCLEAN", at_mqtt_clean},
#endif /* CONFIG_MQTT */

#ifdef CONFIG_ATCMD_OTA_DEMO
    {"AT+OTADEMO", at_ota_demo_start},
    {"AT+CIUPDATE", at_fw_update},
#endif /* CONFIG_ATCMD_OTA_DEMO */

#ifdef CONFIG_OTA_DEMO_SUPPORT
    {"AT+USEROTA", at_user_ota},
#endif /* CONFIG_OTA_DEMO_SUPPORT */

    /* ====== HTTP Client ====== */
#ifdef CONFIG_ATCMD_HTTP_CLIENT
    {"AT+HTTPCLIENT", at_httpc_req_send},
    {"AT+HTTPGETSIZE", at_httpc_getsize},
    {"AT+HTTPCGET", at_httpc_get},
    {"AT+HTTPCPOST", at_httpc_post},
    {"AT+HTTPCPUT", at_httpc_put},
    {"AT+HTTPURLCFG", at_httpc_url_cfg},
    {"AT+HTTPCHEAD", at_httpc_head_cfg},
#endif
#ifdef CONFIG_AZURE_F527_DEMO_SUPPORT
#ifndef CONFIG_ATCMD_SPI
    /* ====== Azure Cloud ====== */
    {"AT+AZCWJAP", at_azure_wifi_connect},
    {"AT+AZCOMC", at_azure_component_create},
    {"AT+AZCERT", at_azure_cert},
    {"AT+AZSYMKEY", at_azure_symkey},
    {"AT+AZEPT", at_azure_endpoint},
    {"AT+AZIDSP", at_azure_idsp},
    {"AT+AZDEVREGID", at_azure_regid},
    {"AT+AZPORT", at_azure_port},
    {"AT+AZPNPMODID", at_azure_pnp_modid},
    {"AT+AZDEVID", at_azure_devid},
    {"AT+AZHOSTNM", at_azure_host_name},
    {"AT+AZADUMANUF", at_azure_adu_manufacturer},
    {"AT+AZADUMOD", at_azure_adu_model},
    {"AT+AZADUPROV", at_azure_adu_provider},
    {"AT+AZADUPNM", at_azure_adu_updatename},
    {"AT+AZADUPVER", at_azure_adu_updatever},
    {"AT+AZCONN", at_azure_connect},
    {"AT+AZDISC", at_azure_disconnect},
    {"AT+AZTELS", at_azure_telemetry_update},
    {"AT+AZPROPS", at_azure_property_update},
    {"AT+AZPROPRSP", at_azure_property_rsp},
    {"AT+AZCMDRSP", at_azure_cmd_rsp},
    {"AT+AZSTAT", at_azure_state_get},
    //{"AT+AZOTARSP", at_azure_ota_rsp},
    {"AT+AZDEVUPT", at_azure_dev_update},  //directly update the value of slave device to azure
#endif //CONFIG_ATCMD_SPI
#endif //CONFIG_AZURE_F527_DEMO_SUPPORT
#endif //CFG_WLAN_SUPPORT

#ifdef CFG_BLE_SUPPORT
    {"AT+BLEENABLE", at_ble_enable},
    {"AT+BLEDISABLE", at_ble_disable},
    {"AT+BLENAME", at_ble_name},
    {"AT+BLEADDR", at_ble_bd_addr},
    {"AT+BLESETAUTH", at_ble_set_auth},
    {"AT+BLESETKEY", at_ble_set_key},
    {"AT+BLEPAIR", at_ble_pair},
    {"AT+BLEENCRYPT", at_ble_encrypt},
    {"AT+BLEPASSKEY", at_ble_passkey},
    {"AT+BLECOMPARE", at_ble_compare},
    {"AT+BLELISTENCDEV", at_ble_list_enc_dev},
    {"AT+BLECLEARENCDEV", at_ble_clear_enc_dev},
    {"AT+BLEMSGCFG", at_ble_msg_cfg},

#if (BLE_CFG_ROLE & (BLE_CFG_ROLE_BROADCASTER | BLE_CFG_ROLE_PERIPHERAL))
    {"AT+BLEADVSTART", at_ble_adv_start},
    {"AT+BLEADVSTOP", at_ble_adv_stop},
    {"AT+BLEADVDATA", at_ble_adv_data},
    {"AT+BLEADVDATAEX", at_ble_adv_data_ex},
    {"AT+BLESCANRSPDATA", at_ble_scan_rsp_data},
#ifndef CONFIG_ATCMD_SPI
    {"AT+BLEPASSTH", at_ble_passth_mode_enable},
    {"AT+BLEPASSTHAUTO", at_ble_passth_mode_auto_enable},
#endif
    {"AT+BLEDADATRANS", at_ble_normal_trans_mode_enable},
    {"AT+BLEDADATRANSSEND", at_ble_normal_trans_mode_send},
    {"AT+BLEGATTSSVC", at_ble_gatts_list_svc},
    {"AT+BLEGATTSLISTALL", at_ble_gatts_list_all},
    {"AT+BLEGATTSNTF", at_ble_gatts_ntf},
    {"AT+BLEGATTSIND", at_ble_gatts_ind},
    {"AT+BLEGATTSSETATTRVAL", at_ble_gatts_set_attr_val},
#ifdef CFG_WLAN_SUPPORT
    {"AT+BLECOURIER", at_ble_courier_wifi},
#endif
#endif // (BLE_CFG_ROLE & (BLE_CFG_ROLE_BROADCASTER | BLE_CFG_ROLE_PERIPHERAL))

#if (BLE_APP_GATT_CLIENT_SUPPORT)
    {"AT+BLEGATTCDISCSVC", at_ble_gattc_disc_svc},
    {"AT+BLEGATTCDISCCHAR", at_ble_gattc_disc_char},
    {"AT+BLEGATTCDISCDESC", at_ble_gattc_disc_desc},
    {"AT+BLEGATTCRD", at_ble_gattc_read},
    {"AT+BLEGATTCWR", at_ble_gattc_write},
#ifndef CONFIG_ATCMD_SPI
    {"AT+BLEPASSTHCLI", at_ble_passth_cli_mode_enable},
#endif
#endif

#if (BLE_CFG_ROLE & (BLE_CFG_ROLE_OBSERVER | BLE_CFG_ROLE_CENTRAL))
    {"AT+BLESCANPARAM", at_ble_scan_param},
    {"AT+BLESCAN", at_ble_scan},
#endif // (BLE_CFG_ROLE & (BLE_CFG_ROLE_OBSERVER | BLE_CFG_ROLE_CENTRAL))

#if (BLE_CFG_ROLE & (BLE_CFG_ROLE_PERIPHERAL | BLE_CFG_ROLE_CENTRAL))
#if (BLE_CFG_ROLE & BLE_CFG_ROLE_CENTRAL)
    {"AT+BLECONN", at_ble_conn},
#endif // (BLE_CFG_ROLE & BLE_CFG_ROLE_CENTRAL)

    {"AT+BLECONNPARAM", at_ble_conn_param},
    {"AT+BLEDISCONN", at_ble_dis_conn},
    {"AT+BLEMTU", at_ble_mtu},
#if (BLE_APP_PHY_UPDATE_SUPPORT)
    {"AT+BLEPHY", at_ble_phy},
#endif //(BLE_APP_PHY_UPDATE_SUPPORT)
#if (BLE_APP_DATA_LEN_EXTEN_SUPPORT)
    {"AT+BLEDATALEN", at_ble_data_len},
#endif // (BLE_APP_DATA_LEN_EXTEN_SUPPORT)
#endif // (BLE_CFG_ROLE & (BLE_CFG_ROLE_PERIPHERAL | BLE_CFG_ROLE_CENTRAL))
#endif
    {"", NULL}
};
const uint32_t AT_CMD_TABLE_SZ = (sizeof(atcmd_table) / sizeof(atcmd_table[0]));

#ifdef CONFIG_ATCMD_SPI
int at_spi_hw_is_idle(void)
{
    /* CRITICAL: Check if Master is currently sending command
     * Even if DMA count is 0, Master might have just started sending (SPI clock active).
     * We can't trigger handshake while Master is in middle of sending command! */

    if ((spi_manager.stat == SPI_Slave_Idle) && (at_dma_get_cur_received_num(128) == 0)) {
        return 1;
    } else if (spi_manager.stat == SPI_Slave_AT_Recv) {
        if (at_dma_get_cur_received_num(128) != 0) {
            return 0;
        }
        /* received == 0, but need to verify Master truly finished or not started yet.
         * Check if command was already received and processed */
        if (at_cmd_received == 1) {
            /* Command received but not yet processed - NOT idle */
            return 0;
        }
        /* No data received, no command pending - truly idle */
        return 1;
    }
    return 0;
}

void spi_manager_state_set(uint8_t state)
{
    AT_TRACE("%d->%d\r\n", spi_manager.stat, state);
    spi_manager.stat = state;
}

/*!
    \brief      function used when SPI slave send to master using SPI DMA Tx
                function is mainly used when the input size is not fixed. An length
                header is added before the sent data.
    \param[in]  data send data
    \param[in]  size data size
    \retval     none
*/
void at_spi_send_with_handshake(char *data, int size)
{
    char *spi_send_data = NULL;
    int slen = size + SPI_SEND_LEN_FIELD;
    int ret = 0;
    uint8_t prev_stat;  /* Save state before sending to avoid modification by ISR */
    bool is_cipsend_cmd = false;   /* Flag to indicate if it's CIPSEND command */
    bool is_cipsdfile_cmd = false; /* Flag to indicate if it's CIPSDFILE command */

    if (size == 0 || data == NULL || size > SPI_SEND_LEN_MAX) {
        return;
    }

    AT_TRACE("E,s%d,d%d\r\n", spi_manager.stat, spi_manager.direction);

    /* 1. Prefix with spi header
        |----|----|----|----|----|
        |len3|len2|len1|len0|,   |
        |----|----|----|----|----|
    */
    spi_send_data = (char *)sys_zalloc(slen);
    if (spi_send_data == NULL) {
        AT_TRACE("%s memory alloc fail\r\n", __func__);
        ret = -1;
        goto Exit;
    }

    snprintf(spi_send_data, SPI_SEND_LEN_FIELD + 1, "%04d,", size);
    sys_memcpy(spi_send_data + SPI_SEND_LEN_FIELD, data, size);

    prev_stat = spi_manager.stat;
    if (prev_stat == SPI_Slave_AT_Recv || prev_stat == SPI_Slave_AT_ACK) {
        is_cipsend_cmd = (strncmp(at_hw_rx_buf, "AT+CIPSEND", 10) == 0);
        is_cipsdfile_cmd = (strncmp(at_hw_rx_buf, "AT+CIPSDFILE", 12) == 0);
    }

    if (spi_manager.stat == SPI_Slave_AT_Recv)
        spi_manager_state_set(SPI_Slave_AT_ACK);
    else if (spi_manager.stat == SPI_Slave_Data_Recv)
        spi_manager_state_set(SPI_Slave_Data_ACK);
    else if (spi_manager.stat == SPI_Slave_File_Recv)
        spi_manager_state_set(SPI_Slave_File_ACK);
    else if (spi_manager.stat == SPI_Slave_Idle) {
        /* Sending error response from Idle state (after DMA timeout cleanup) */
        spi_manager_state_set(SPI_Slave_AT_ACK);
    }

    spi_manager.rx_dma_done = 0;
    spi_manager.tx_dma_done = 0;

    /* Set TX direction before DMA config */
    spi_manager.direction = SPI_Slave_TX_Dir;

    spi_dma_config(false, 0, true, (uint32_t)&spi_send_data[0], slen, 0);

    /* 3. toggle sync gpio high to notify master */
    spi_handshake_rising_trigger(false);

    AT_TRACE("aT,s%d,d%d\r\n", spi_manager.stat, spi_manager.direction);

    /* 4. Waiting DMA TX done */
    ret = sys_sema_down(&at_hw_dma_sema, SPI_TRX_TIMEOUT);
    if (ret == OS_TIMEOUT) {
        uint32_t tx_remaining = dma_transfer_number_get(DMA_CH3);
        uint32_t rx_remaining = dma_transfer_number_get(DMA_CH2);
        uint32_t tx_sent = slen - tx_remaining;
        uint32_t rx_count = slen - rx_remaining;

        /* Check SPI hardware status */
        uint32_t spi_stat = SPI_STAT;
        uint32_t dma_ch2_cnt = DMA_CH2CNT;
        uint32_t dma_ch3_cnt = DMA_CH3CNT;

        AT_TRACE("[DMA_TX_TIMEOUT] tx:%d/%d, rx:%d/%d, stat=%d, dir=%d, flags:rx=%d,tx=%d\r\n",
                    tx_sent, slen, rx_count, slen, spi_manager.stat, spi_manager.direction,
                    spi_manager.rx_dma_done, spi_manager.tx_dma_done);
        AT_TRACE("[HW_STATE] SPI_STAT=0x%x, DMA_CH2CNT=%d, DMA_CH3CNT=%d\r\n",
                    spi_stat, dma_ch2_cnt, dma_ch3_cnt);
        AT_TRACE_DATA("TX Data:", spi_send_data, ((tx_sent > 50) ? 50 : tx_sent));

        /* CRITICAL: Stop DMA channels immediately */
        dma_transfer_number_config(DMA_CH2, 0);
        dma_transfer_number_config(DMA_CH3, 0);

        dma_channel_disable(DMA_CH2);
        dma_channel_disable(DMA_CH3);

        /* Disable SPI DMA */
        spi_dma_disable(SPI_DMA_RECEIVE);
        spi_dma_disable(SPI_DMA_TRANSMIT);

        /* Clear DMA interrupt flags */
        dma_interrupt_flag_clear(DMA_CH2, DMA_INT_FLAG_FTF);
        dma_interrupt_flag_clear(DMA_CH3, DMA_INT_FLAG_FTF);

        spi_slave_init();
        spi_enable();

        rcu_periph_reset_enable(RCU_DMARST);
        /* Additional delay to ensure FIFO is completely flushed after reset */
        sys_ms_sleep(2);
        rcu_periph_reset_disable(RCU_DMARST);

        /* Manually drain RX FIFO to ensure no residual data */
        volatile int flush_cnt = 0;
        while ((RESET != spi_flag_get(SPI_FLAG_RBNE)) && (flush_cnt++ < 100)) {
            (void)spi_data_receive();
        }

        /* Clear software DMA flags */
        spi_manager.rx_dma_done = 0;
        spi_manager.tx_dma_done = 0;

        ret = -2;
        goto Exit;
    }

    if ((prev_stat == SPI_Slave_AT_Recv || prev_stat == SPI_Slave_AT_ACK) &&
        spi_manager.stat == SPI_Slave_AT_ACK) {

        if (is_cipsend_cmd) {
            spi_manager_state_set(SPI_Slave_Data_Recv);
            at_cmd_received = 0;
            sys_memset(at_hw_rx_buf, 0, ATCMD_FIXED_LEN);
        } else if (is_cipsdfile_cmd) {
            spi_manager_state_set(SPI_Slave_File_Recv);
            sys_memset(at_hw_rx_buf, 0, ATCMD_FIXED_LEN);
        } else {

            sys_enter_critical();
            if (spi_manager.stat == SPI_Slave_AT_ACK) {
                spi_manager.rx_dma_done = 0;
                spi_manager.tx_dma_done = 0;
                spi_manager.direction = SPI_Slave_RX_Dir;
                spi_manager_state_set(SPI_Slave_AT_Recv);
                sys_exit_critical();
                at_spi_rcv_atcmd_config(0);
            } else {
                AT_TRACE("Skip AT reconfig: stat=%d\r\n", spi_manager.stat);
                sys_exit_critical();
            }
        }
    } else if ((prev_stat == SPI_Slave_Data_Recv || prev_stat == SPI_Slave_Data_ACK) &&
               spi_manager.stat == SPI_Slave_Data_ACK) {
        sys_enter_critical();
        if (spi_manager.stat == SPI_Slave_Data_ACK) {
            spi_manager.rx_dma_done = 0;
            spi_manager.tx_dma_done = 0;
            spi_manager.direction = SPI_Slave_RX_Dir;
            spi_manager_state_set(SPI_Slave_AT_Recv);
            sys_exit_critical();
            at_spi_rcv_atcmd_config(0);
        } else {
            AT_TRACE("Skip Data reconfig: stat=%d\r\n", spi_manager.stat);
            sys_exit_critical();
        }
    } else if (prev_stat == SPI_Slave_File_Recv || prev_stat == SPI_Slave_File_ACK ||
               prev_stat == SPI_Slave_File_Done) {
        at_cmd_received = 0;
    } else if (prev_stat == SPI_Slave_Idle && spi_manager.stat == SPI_Slave_AT_ACK) {
        sys_enter_critical();
        if (spi_manager.stat == SPI_Slave_AT_ACK) {
            spi_manager.rx_dma_done = 0;
            spi_manager.tx_dma_done = 0;
            spi_manager.direction = SPI_Slave_RX_Dir;
            spi_manager_state_set(SPI_Slave_AT_Recv);
            sys_exit_critical();
            at_spi_rcv_atcmd_config(0);
        } else {
            AT_TRACE("Skip Idle reconfig: stat=%d\r\n", spi_manager.stat);
            sys_exit_critical();
        }
    }

Exit:
    if (spi_send_data)
        sys_mfree(spi_send_data);
    if (ret) {
        AT_TRACE("stat:%d. back to atcmd rcv mode, ret=%d\r\n", spi_manager.stat, ret);
        at_cmd_received = 0;
        sys_memset(at_hw_rx_buf, 0, ATCMD_FIXED_LEN);
        spi_manager_state_set(SPI_Slave_Idle);
        at_spi_rcv_atcmd_config(0);
    }
}

void at_spi_rcv_atcmd_config(bool from_isr)
{
    if ((spi_manager.stat == SPI_Slave_Data_Recv || spi_manager.stat == SPI_Slave_AT_Recv)
        && at_cmd_received == 1) {
        AT_TRACE("Ir ah,seq%d,s%d\r\n", at_cmd_received, spi_manager.stat);
    }

    /* 1. Reset receive buffer and flags */
    sys_memset(at_hw_rx_buf, 0, ATCMD_FIXED_LEN);
    at_hw_rx_buf_idx = 0;
    at_cmd_received = 0;

    /* 2. Set direction and state BEFORE configuring DMA (if not already set by caller) */
    if (spi_manager.direction != SPI_Slave_RX_Dir) {
        spi_manager.direction = SPI_Slave_RX_Dir;
    }
    if (spi_manager.stat != SPI_Slave_AT_Recv) {
        spi_manager_state_set(SPI_Slave_AT_Recv);
    }

    /* 3. Config and start DMA (spi_dma_config will disable channels, clear flags, then enable) */
    spi_dma_config(true, (uint32_t)at_hw_rx_buf, false, 0, ATCMD_FIXED_LEN, from_isr);

    /* CRITICAL: Small delay to ensure DMA hardware is fully ready */
    if (from_isr == 0) {
        sys_us_delay(5);
    }

#ifdef CONFIG_SPI_3_WIRED
    /* 4. Notify master that slave is ready (after DMA fully started) */
    spi_nss_rising_trigger(from_isr);
#endif
}

/*!
    \brief      configure the SPI peripheral
    \param[in]  none
    \param[out] none
    \retval     none
*/
void at_spi_init(void)
{
    spi_slave_init();

    at_hw_rx_buf[0] = '\0';
    at_hw_rx_buf_idx = 0;
    at_cmd_received = 0;

    spi_enable();

    spi_handshake_gpio_config();
#ifdef CONFIG_SPI_3_WIRED
    spi_nss_gpio_config();
#endif
    at_spi_rcv_atcmd_config(0);
    AT_TRACE("AT SPI Slave Initialized\r\n");
}

void at_spi_deinit(void)
{
    spi_disable();
    spi_deinit();
}

static void at_spi_reconfig_from_isr(void)
{
    if (spi_manager.direction == SPI_Slave_RX_Dir) {
        if (spi_manager.rx_dma_done == 0)
            return;
    } else {
        if (spi_manager.rx_dma_done == 0 || spi_manager.tx_dma_done == 0)
            return;
    }

    AT_TRACE("Is%d,d%d,r%d,t%d\r\n", spi_manager.stat, spi_manager.direction, spi_manager.rx_dma_done, spi_manager.tx_dma_done);

    if (spi_manager.direction == SPI_Slave_TX_Dir && spi_manager.tx_dma_done == 1) {
        spi_manager.rx_dma_done = 0;  /* Clear first, before any processing */
    }

    if (spi_manager.direction == SPI_Slave_RX_Dir) {
        spi_manager.tx_dma_done = 0;
        spi_manager.rx_dma_done = 0;

        if (SPI_Slave_Data_Recv == spi_manager.stat || SPI_Slave_File_Recv == spi_manager.stat) {
            uint32_t rx_remaining = dma_transfer_number_get(DMA_CH2);
            if (rx_remaining == 0) {
                AT_TRACE("I,rs,s%d\r\n", spi_manager.stat);
                sys_sema_up_from_isr(&at_hw_dma_sema);
            } else {
                AT_TRACE("I,rs_partial,s%d,remain=%d\r\n", spi_manager.stat, rx_remaining);
            }
            goto exit;
        }
        if (spi_manager.stat == SPI_Slave_AT_Recv) {
            AT_TRACE("I,NR,s%d,cr%d\r\n", spi_manager.stat, at_cmd_received);
            spi_manager_state_set(SPI_Slave_AT_ACK);
            at_cmd_received = 1;
            goto exit;
        }
    } else if (spi_manager.direction == SPI_Slave_TX_Dir) {
        spi_manager.tx_dma_done = 0;

        AT_TRACE("iTX r s%d\r\n", spi_manager.stat);
        sys_sema_up_from_isr(&at_hw_dma_sema);

        if ((spi_manager.stat == SPI_Slave_File_ACK) ||
                ((spi_manager.stat == SPI_Slave_AT_ACK) && (strncmp(at_hw_rx_buf, "AT+CIPSDFILE", 12) == 0))) {
            goto exit;
        } else if ((spi_manager.stat == SPI_Slave_AT_ACK) && (strncmp(at_hw_rx_buf, "AT+CIPSEND", 10) == 0)) {
            goto exit;
        }
        if (spi_manager.stat == SPI_Slave_File_Done) {
            dma_interrupt_flag_clear(SPI_RX_DMA_CH, DMA_INT_FLAG_FTF);
            at_spi_rcv_atcmd_config(1);
        } else if (spi_manager.stat == SPI_Slave_AT_ACK || spi_manager.stat == SPI_Slave_Data_ACK) {
            dma_interrupt_flag_clear(SPI_RX_DMA_CH, DMA_INT_FLAG_FTF);
        }
    }
exit:
    return;
}

void at_spi_tx_dma_irq_hdl(uint32_t dma_channel)
{
    if (RESET != dma_interrupt_flag_get(SPI_TX_DMA_CH, DMA_INT_FLAG_FTF)) {
        dma_interrupt_flag_clear(SPI_TX_DMA_CH, DMA_INT_FLAG_FTF);
        /* CRITICAL: Verify transfer is really complete before setting flag */
        uint32_t remaining = dma_transfer_number_get(SPI_TX_DMA_CH);
        if (remaining == 0) {
            spi_manager.tx_dma_done = 1;
        } else {
            AT_TRACE("[TX_ISR_GHOST] FTF triggered but %d bytes remaining\r\n", remaining);
        }
    }
    at_spi_reconfig_from_isr();
}

void at_spi_rx_dma_irq_hdl(uint32_t dma_channel)
{
    if (RESET != dma_interrupt_flag_get(SPI_RX_DMA_CH, DMA_INT_FLAG_FTF)) {
        dma_interrupt_flag_clear(SPI_RX_DMA_CH, DMA_INT_FLAG_FTF);
        /* CRITICAL: Verify transfer is really complete before setting flag */
        uint32_t remaining = dma_transfer_number_get(SPI_RX_DMA_CH);
        if (remaining == 0) {
            spi_manager.rx_dma_done = 1;
        } else {
            AT_TRACE("[RX_ISR_GHOST] FTF triggered but %d bytes remaining\r\n", remaining);
        }
    }
    at_spi_reconfig_from_isr();
}

static int at_spi_dma_receive(uint32_t address, uint32_t num)
{
    int ret = OS_OK;

    /* 1. update spi manager dir */
    AT_TRACE("E:s%d,d%d,num=%d\r\n", spi_manager.stat, spi_manager.direction, num);
    spi_manager.direction = SPI_Slave_RX_Dir;

    spi_dma_config(true, address, false, 0, num, 0);

    /* 3. Notify Master using a pulse */
    spi_handshake_rising_trigger(false);

    /* 4. Waiting RX Done */
    AT_TRACE("W:s%d,d%d\r\n", spi_manager.stat, spi_manager.direction);
    ret = sys_sema_down(&at_hw_dma_sema, SPI_TRX_TIMEOUT);
    if (ret == OS_TIMEOUT) {
        uint32_t rx_remaining = dma_transfer_number_get(DMA_CH2);
        uint32_t tx_remaining = dma_transfer_number_get(DMA_CH3);
        uint32_t rx_received = num - rx_remaining;
        uint32_t tx_sent = num - tx_remaining;

        /* Check SPI hardware status */
        uint32_t spi_stat = SPI_STAT;
        uint32_t dma_ch2_cnt = DMA_CH2CNT;
        uint32_t dma_ch3_cnt = DMA_CH3CNT;

        AT_TRACE("[DMA_RX_TIMEOUT] rx:%d/%d, tx:%d/%d, stat=%d, dir=%d, flags:rx=%d,tx=%d\r\n",
                 rx_received, num, tx_sent, num, spi_manager.stat, spi_manager.direction,
                 spi_manager.rx_dma_done, spi_manager.tx_dma_done);
        AT_TRACE("[HW_STATE] SPI_STAT=0x%x, DMA_CH2CNT=%d, DMA_CH3CNT=%d\r\n",
                    spi_stat, dma_ch2_cnt, dma_ch3_cnt);

        if (rx_received < num) {
            AT_TRACE("!!! Master only provided %d SPI clocks (expected %d) during data send\r\n",
                        rx_received, num);
            AT_TRACE("!!! Check Master: spi_send(buf, header(5) + data_len)\r\n");
        }

        AT_TRACE_DATA("RX Data:", (char*)address, ((rx_received > 50) ? 50 : rx_received));

        dma_transfer_number_config(DMA_CH2, 0);
        dma_transfer_number_config(DMA_CH3, 0);

        dma_channel_disable(DMA_CH2);
        dma_channel_disable(DMA_CH3);

        spi_dma_disable(SPI_DMA_RECEIVE);
        spi_dma_disable(SPI_DMA_TRANSMIT);

        dma_interrupt_flag_clear(DMA_CH2, DMA_INT_FLAG_FTF);
        dma_interrupt_flag_clear(DMA_CH3, DMA_INT_FLAG_FTF);

        spi_slave_init();
        spi_enable();

        rcu_periph_reset_enable(RCU_DMARST);
        /* Additional delay to ensure FIFO is completely flushed after reset */
        sys_ms_sleep(2);
        rcu_periph_reset_disable(RCU_DMARST);

        volatile int flush_cnt = 0;
        while ((RESET != spi_flag_get(SPI_FLAG_RBNE)) && (flush_cnt++ < 100)) {
            (void)spi_data_receive();
        }

        /* Clear software DMA flags */
        spi_manager.rx_dma_done = 0;
        spi_manager.tx_dma_done = 0;

        ret = -2;
        goto exit;
    }
    AT_TRACE("g.s%d\r\n", spi_manager.stat);

exit:
    if (ret) {
        AT_TRACE("[DMA_RX_ERR] clean state, stat=%d, ret=%d\r\n", spi_manager.stat, ret);
        at_cmd_received = 0;
        sys_memset(at_hw_rx_buf, 0, ATCMD_FIXED_LEN);
        spi_manager_state_set(SPI_Slave_Idle);
    }
    return ret;
}

static void at_spi_dma_receive_config(void)
{
    spi_tx_idle_wait();

    eclic_irq_enable(DMA_Channel2_IRQn, 8, 0);

    spi_interrupt_disable(SPI_INT_RBNE);
    rcu_periph_clock_enable(RCU_DMA);
    spi_dma_single_mode_config(DMA_PERIPH_TO_MEMORY);
}

static void at_spi_irq_receive_config(void)
{
    uint32_t dma_channel = DMA_CH2;

    eclic_irq_disable(DMA_Channel2_IRQn);
    spi_dma_disable(SPI_DMA_RECEIVE);
}

static void at_spi_fill_rx_buf(char *p, uint8_t len)
{
    sys_memcpy(at_hw_rx_buf, p, len);
    at_cmd_received = 1;
    sys_wakelock_release(LOCK_ID_SPI);
}

static void at_spi_dma_receive_start(uint32_t address, uint32_t num)
{
    uint32_t dma_channel;

    spi_dma_single_mode_config(DMA_PERIPH_TO_MEMORY);

    dma_channel = DMA_CH2;
    dma_memory_address_config(dma_channel, DMA_MEMORY_0, address);
    dma_transfer_number_config(dma_channel, num);
    dma_channel_enable(dma_channel);
    spi_dma_enable(SPI_DMA_RECEIVE);
}

static void at_spi_dma_receive_stop(void)
{
    uint32_t dma_channel;

    dma_channel = DMA_CH2;

    dma_interrupt_flag_clear(dma_channel, DMA_INT_FLAG_FTF);
    dma_interrupt_disable(dma_channel, DMA_INT_FTF);
    dma_channel_disable(dma_channel);
}

static void at_spi_dma_send_stop(void)
{
    uint32_t dma_channel;

    dma_channel = DMA_CH3;

    dma_interrupt_flag_clear(dma_channel, DMA_INT_FLAG_FTF);
    dma_interrupt_disable(dma_channel, DMA_INT_FTF);
    dma_channel_disable(dma_channel);
}

/*======================== SPI above ===================*/
#else
#undef isprint
#define in_range(c, lo, up)  ((uint8_t)c >= lo && (uint8_t)c <= up)
#define isprint(c)           in_range(c, 0x20, 0xff)

static uint16_t at_uart_cyclic_buf_count(void)
{
    uint32_t rx_dma_channel;

    if (!at_uart_cyc_buf.buf) {
        return 0;
    }

    if (at_uart_conf.usart_periph == USART0) {
        rx_dma_channel = DMA_CH2;
    } else if (at_uart_conf.usart_periph == UART1) {
        rx_dma_channel = DMA_CH0;
    } else {
        rx_dma_channel = DMA_CH5;
    }

    at_uart_cyc_buf.write_idx = (uint16_t)(at_uart_cyc_buf.len - dma_transfer_number_get(rx_dma_channel));

    // AT_TRACE("write_cycle %d, read_cycle %d, read_cycle %d, read_idx %d\r\n",
    //           write_cycle, read_cycle, super_uart_cyc_buf.write_idx, super_uart_cyc_buf.read_idx);
    // FIX TODO there is a risk that write will recover index before read.
    if (at_uart_cyc_buf.write_idx == at_uart_cyc_buf.len) {
        at_uart_cyc_buf.write_idx = 0;
    }

    if (read_cycle != write_cycle && at_uart_cyc_buf.write_idx > at_uart_cyc_buf.read_idx) {
        AT_TRACE("write wrapper write_cycle %d, read_cycle %d, write_idx %d, read_idx %d\r\n",
                  write_cycle, read_cycle, at_uart_cyc_buf.write_idx, at_uart_cyc_buf.read_idx);
        PLF_ASSERT_ERR(true);
        read_cycle = write_cycle - 1;
        at_uart_cyc_buf.read_idx = (at_uart_cyc_buf.write_idx + 1) % at_uart_cyc_buf.len;
    }

    return ((at_uart_cyc_buf.write_idx + at_uart_cyc_buf.len - at_uart_cyc_buf.read_idx) %
            at_uart_cyc_buf.len);
}

static bool at_uart_cyclic_buf_read(uint8_t *buf, uint16_t len)
{
    cyclic_buf_t *cyclic = &at_uart_cyc_buf;
    uint16_t read_idx = at_uart_cyc_buf.read_idx;

    if (!cyclic->buf) {
        return false;
    }

    if (len > cyclic_buf_count(cyclic)) {
        return false;
    }

    if (cyclic->read_idx + len <= cyclic->len) {
        sys_memcpy(buf, cyclic->buf + cyclic->read_idx, len);
        cyclic->read_idx += len;
    } else {
        uint16_t tlen = cyclic->len - cyclic->read_idx;

        sys_memcpy(buf, cyclic->buf + cyclic->read_idx, tlen);
        sys_memcpy(buf + tlen, cyclic->buf, len - tlen);
        cyclic->read_idx = len - tlen;
    }

    cyclic->read_idx %= cyclic->len;

    if (cyclic->read_idx < read_idx) {
        read_cycle++;
    }

    return true;
}

bool at_uart_cyclic_buf_drop(uint16_t len)
{
    cyclic_buf_t *cyclic = &at_uart_cyc_buf;
    uint16_t read_idx = at_uart_cyc_buf.read_idx;

    if (!cyclic->buf) {
        return false;
    }

    if (len > cyclic_buf_count(cyclic)) {
        return false;
    }

    if (cyclic->read_idx + len <= cyclic->len) {
        cyclic->read_idx += len;
    } else {
        uint16_t tlen = cyclic->len - cyclic->read_idx;

        cyclic->read_idx = len - tlen;
    }

    cyclic->read_idx %= cyclic->len;

    if (cyclic->read_idx < read_idx) {
        read_cycle++;
    }

    return true;
}

// strict match
static uint16_t at_uart_cyclic_find_cmd_end(void)
{
    uint16_t read_idx;
    uint16_t total_len = 0;
    uint16_t read_len = 0;
    uint16_t found_r_idx = 0;    //cyclic buff len never larger than 0xFFFF

    if (!at_uart_cyc_buf.buf) {
        return 0;
    }

    total_len = (at_uart_cyc_buf.write_idx + at_uart_cyc_buf.len - at_uart_cyc_buf.read_idx) %
                at_uart_cyc_buf.len;

    read_idx = at_uart_cyc_buf.read_idx;

    while (total_len) {
        if (*(at_uart_cyc_buf.buf + read_idx) == '\r') {
            if (read_len == 0) {
                at_uart_cyclic_buf_drop(1);
            } else {
                read_len++;
                found_r_idx = read_idx;
            }
        } else if (*(at_uart_cyc_buf.buf + read_idx) == '\n') {
            if (read_len == 0) {
                at_uart_cyclic_buf_drop(1);
            } else {
                if (((read_idx + at_uart_cyc_buf.len - found_r_idx) % at_uart_cyc_buf.len) != 1) {
                    AT_TRACE("Warnning CR and LF not match\r\n");
                }
                if (read_len > 0) {
                    *(at_uart_cyc_buf.buf + found_r_idx) = '\0';
                    read_len++;
                    return read_len;
                }
            }
        } else {
            read_len++;
        }

        read_idx = (read_idx + 1) % at_uart_cyc_buf.len;
        total_len--;
    }

    return 0;
}

static uint16_t at_uart_cyclic_find_char(const char c)
{
    uint16_t read_idx;
    uint16_t total_len = 0;
    uint16_t read_len = 0;

    if (!at_uart_cyc_buf.buf) {
        return 0;
    }

    total_len = (at_uart_cyc_buf.write_idx + at_uart_cyc_buf.len - at_uart_cyc_buf.read_idx) %
                at_uart_cyc_buf.len;

    read_idx = at_uart_cyc_buf.read_idx;

    while (total_len) {
        if (*(at_uart_cyc_buf.buf + read_idx) == c) {
            break;
        }

        read_idx = (read_idx + 1) % at_uart_cyc_buf.len;
        total_len--;
        read_len++;
    }

    if (total_len > 0) {
        return read_len + 1;
    }

    return 0;
}

static void at_uart_rx_irq_hdl(uint32_t usart_periph)
{
    if (RESET != usart_flag_get(usart_periph, USART_FLAG_IDLE)) {
        usart_flag_clear(usart_periph, USART_FLAG_IDLE);
        sys_sema_up_from_isr(&at_uart_rx_sema);
    }
}

static void at_uart_init(void)
{
    uint32_t rx_dma_channel;
    uint32_t tx_dma_channel;
    dma_single_data_parameter_struct dma_init_struct;

    cyclic_buf_init(&at_uart_cyc_buf, AT_CYC_BUFFER_SIZE);

    if (at_uart_cyc_buf.buf == NULL) {
        AT_TRACE("atcmd_uart_init alloc at_uart_cyc_buf fail!\r\n");
        return;
    }

    if (at_uart_conf.usart_periph == USART0) {
        eclic_irq_enable(USART0_IRQn, AT_UART_IRQ_PRI, 0);
        eclic_irq_enable(DMA_Channel2_IRQn, AT_UART_IRQ_PRI, 0);
        rx_dma_channel = DMA_CH2;
        eclic_irq_enable(DMA_Channel7_IRQn, AT_UART_IRQ_PRI, 0);
        tx_dma_channel = DMA_CH7;
    } else if (at_uart_conf.usart_periph == UART1) {
        eclic_irq_enable(UART1_IRQn, AT_UART_IRQ_PRI, 0);
        eclic_irq_enable(DMA_Channel0_IRQn, AT_UART_IRQ_PRI, 0);
        rx_dma_channel = DMA_CH0;
        eclic_irq_enable(DMA_Channel1_IRQn, AT_UART_IRQ_PRI, 0);
        tx_dma_channel = DMA_CH1;
    } else {
        eclic_irq_enable(UART2_IRQn, AT_UART_IRQ_PRI, 0);
        eclic_irq_enable(DMA_Channel5_IRQn, AT_UART_IRQ_PRI, 0);
        rx_dma_channel = DMA_CH5;
        eclic_irq_enable(DMA_Channel6_IRQn, AT_UART_IRQ_PRI, 0);
        tx_dma_channel = DMA_CH6;
    }

    uart_config(at_uart_conf.usart_periph, at_uart_conf.baudrate, false, true, true);

    dma_single_data_para_struct_init(&dma_init_struct);
    dma_init_struct.direction = DMA_PERIPH_TO_MEMORY;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_init_struct.periph_addr = (uint32_t)&USART_RDATA(at_uart_conf.usart_periph);
    dma_deinit(rx_dma_channel);
    dma_single_data_mode_init(rx_dma_channel, &dma_init_struct);

    dma_circulation_disable(rx_dma_channel);
    dma_channel_subperipheral_select(rx_dma_channel, DMA_SUBPERI4);
    dma_flow_controller_config(rx_dma_channel, DMA_FLOW_CONTROLLER_DMA);

    dma_interrupt_enable(rx_dma_channel, DMA_INT_FTF);

    usart_interrupt_disable(at_uart_conf.usart_periph, USART_INT_RBNE);
    usart_dma_receive_config(at_uart_conf.usart_periph, USART_RECEIVE_DMA_ENABLE);
    usart_flag_clear(at_uart_conf.usart_periph, USART_FLAG_IDLE);
    usart_interrupt_enable(at_uart_conf.usart_periph, USART_INT_IDLE);   // enable uart idle interrupt

    dma_memory_address_config(rx_dma_channel, DMA_MEMORY_0, (uint32_t)at_uart_cyc_buf.buf);
    dma_transfer_number_config(rx_dma_channel, at_uart_cyc_buf.len);
    dma_circulation_enable(rx_dma_channel);     // enable circulation mode

    dma_channel_enable(rx_dma_channel);

    uart_dma_single_mode_config(at_uart_conf.usart_periph, DMA_MEMORY_TO_PERIPH);
    usart_dma_transmit_config(at_uart_conf.usart_periph, USART_TRANSMIT_DMA_ENABLE);

    dma_interrupt_flag_clear(tx_dma_channel, DMA_INT_FLAG_FTF);
    dma_interrupt_flag_clear(tx_dma_channel, DMA_INT_FLAG_TAE);
    dma_interrupt_enable(tx_dma_channel, DMA_INT_FTF | DMA_INT_TAE);

    uart_irq_callback_register(at_uart_conf.usart_periph, at_uart_rx_irq_hdl);
}

static void at_uart_deinit(void)
{
    uint32_t rx_dma_channel;
    uint32_t tx_dma_channel;

    uart_irq_callback_unregister(at_uart_conf.usart_periph);
    usart_interrupt_disable(at_uart_conf.usart_periph, USART_INT_RBNE);
    usart_deinit(at_uart_conf.usart_periph);

    if (at_uart_conf.usart_periph == USART0) {
        rx_dma_channel = DMA_CH2;
        tx_dma_channel = DMA_CH7;
    } else if (at_uart_conf.usart_periph == UART1) {
        rx_dma_channel = DMA_CH0;
        tx_dma_channel = DMA_CH1;
    } else {
        rx_dma_channel = DMA_CH5;
        tx_dma_channel = DMA_CH6;
    }

    dma_channel_disable(rx_dma_channel);
    dma_deinit(rx_dma_channel);

    dma_channel_disable(tx_dma_channel);
    dma_deinit(tx_dma_channel);
}

static void at_uart_send(char *data, int size)
{
    uint32_t tx_dma_channel;

    if (size == 0) {
        return;
    }

    sys_sema_down(&at_uart_tx_sema, 0);

    if (at_uart_conf.usart_periph == USART0) {
        tx_dma_channel = DMA_CH7;
    } else if (at_uart_conf.usart_periph == UART1) {
        tx_dma_channel = DMA_CH1;
    } else {
        tx_dma_channel = DMA_CH6;
    }

    dma_interrupt_flag_clear(tx_dma_channel, DMA_INT_FLAG_FTF);
    dma_memory_address_config(tx_dma_channel, DMA_MEMORY_0, (uint32_t)data);
    dma_transfer_number_config(tx_dma_channel, size);
    dma_channel_enable(tx_dma_channel);

    sys_sema_down(&at_uart_tx_sema, 0);
    sys_sema_up(&at_uart_tx_sema);
}

static int at_uart_dma_receive(uint32_t address, uint32_t num)
{
    uint16_t data_len = 0;
    uint16_t read_len = num;
    uint8_t *p_data = (uint8_t *)address;

    while ((data_len = at_uart_cyclic_buf_count()) < read_len) {
        at_uart_cyclic_buf_read(&p_data[num - read_len], data_len);
        read_len -= data_len;
        if (sys_sema_down(&at_uart_rx_sema, AT_DMA_RX_WAIT_MS) == OS_TIMEOUT) {
            break;
        }
    }

    data_len = at_uart_cyclic_buf_count();

    if (data_len < read_len) {
        at_uart_cyclic_buf_read(&p_data[num - read_len], data_len);
        AT_TRACE("at_hw_dma_receive(%d : %d) fail\r\n", num, (num - read_len));
        read_len -= data_len;
        return num - read_len;
    } else {
        at_uart_cyclic_buf_read(&p_data[num - read_len], read_len);
    }

    AT_TRACE("read cyclic buf len %d\r\n", num);
    return 0;
}

static void at_uart_dma_receive_config(void)
{
    uart_tx_idle_wait(at_uart_conf.usart_periph);

    uart_config(at_uart_conf.usart_periph, at_uart_conf.baudrate, false, true, false);

    switch (at_uart_conf.usart_periph) {
    case USART0:
        eclic_irq_enable(DMA_Channel2_IRQn, 8, 0);
        break;
    case UART1:
        eclic_irq_enable(DMA_Channel0_IRQn, 8, 0);
        break;
    case UART2:
    default:
        eclic_irq_enable(DMA_Channel5_IRQn, 8, 0);
        break;
    }

}

static void at_uart_irq_receive_config(void)
{
    uint32_t dma_channel;

    switch (at_uart_conf.usart_periph) {
    case USART0:
        eclic_irq_disable(DMA_Channel2_IRQn);
        dma_channel = DMA_CH2;
        break;
    case UART1:
        eclic_irq_disable(DMA_Channel0_IRQn);
        dma_channel = DMA_CH0;
        break;
    case UART2:
    default:
        eclic_irq_disable(DMA_Channel5_IRQn);
        dma_channel = DMA_CH5;
        break;
    }

    usart_dma_receive_config(at_uart_conf.usart_periph, USART_RECEIVE_DMA_DISABLE);
    uart_config(at_uart_conf.usart_periph, at_uart_conf.baudrate, false, false, false);
}

static void at_uart_fill_rx_buf(char *p, uint8_t len)
{
    struct at_uart_cmd_msg msg;
    msg.len = len;

    msg.data = sys_malloc(len);
    if (msg.data) {
        sys_memcpy(msg.data, p, len);
        if (sys_queue_write(&at_cmd_queue, &msg, 0, false)) {
            AT_TRACE("at_hw_dma_receive send msg fail\r\n");
            sys_mfree(msg.data);
        }
        else {
            sys_sema_up(&at_uart_rx_sema);
        }
    }
}

static int at_uart_dma_receive_start(uint32_t address, uint32_t num, uint32_t timeout_ms)
{
    uint16_t data_len = 0;
    uint16_t read_len = num;
    uint8_t *p_data = (uint8_t *)address;

    while ((data_len = at_uart_cyclic_buf_count()) < read_len) {
        at_uart_cyclic_buf_read(&p_data[num - read_len], data_len);
        read_len -= data_len;
        if (sys_sema_down(&at_uart_rx_sema, timeout_ms) == OS_TIMEOUT) {
            break;
        }
    }

    data_len = at_uart_cyclic_buf_count();
    if (data_len < read_len) {
        at_uart_cyclic_buf_read(&p_data[num - read_len], data_len);
        read_len -= data_len;
        //AT_TRACE("at_hw_dma_receive_start(%d : %d) fail\r\n", num, (num - read_len));
        return num - read_len;
    } else {
        at_uart_cyclic_buf_read(&p_data[num - read_len], read_len);
    }

    AT_TRACE("read cyclic buf len %d\r\n", num);
    return num;
}

static void at_uart_dma_receive_stop(void)
{
    sys_sema_up(&at_uart_rx_sema);
}

static void at_uart_cmd_rx_indicate(uint16_t len)
{
    sys_sema_up_from_isr(&at_uart_rx_sema);
}

void at_uart_rx_dma_irq_hdl(uint32_t dma_channel)
{
    if (RESET != dma_interrupt_flag_get(dma_channel, DMA_INT_FLAG_FTF)) {
        dma_interrupt_flag_clear(dma_channel, DMA_INT_FLAG_FTF);
        write_cycle++;
        sys_sema_up_from_isr(&at_uart_rx_sema);
    } else if (RESET != dma_interrupt_flag_get(dma_channel, DMA_INT_FLAG_SDE)) {
        dma_interrupt_flag_clear(dma_channel, DMA_INT_FLAG_SDE);
        sys_sema_up_from_isr(&at_uart_rx_sema);
    } else if (RESET != dma_interrupt_flag_get(dma_channel, DMA_INT_FLAG_TAE)) {
        dma_interrupt_flag_clear(dma_channel, DMA_INT_FLAG_TAE);
        sys_sema_up_from_isr(&at_uart_rx_sema);
    }
}

void at_uart_tx_dma_irq_hdl(uint32_t dma_channel)
{
    if (RESET != dma_interrupt_flag_get(dma_channel, DMA_INT_FLAG_FTF)) {
        dma_interrupt_flag_clear(dma_channel, DMA_INT_FLAG_FTF);
        sys_sema_up_from_isr(&at_uart_tx_sema);
    } else if (RESET != dma_interrupt_flag_get(dma_channel, DMA_INT_FLAG_TAE)) {
        dma_interrupt_flag_clear(dma_channel, DMA_INT_FLAG_TAE);
        sys_sema_up_from_isr(&at_uart_tx_sema);
    }
}
#endif

static void at_hw_init(void)
{
#ifdef CONFIG_ATCMD_SPI
    memset(at_hw_rx_buf, 0, AT_HW_RX_BUF_SIZE);
    at_hw_rx_buf_idx = 0;
    at_spi_init();
#else
    at_uart_init();
#endif
}

static void at_hw_deinit(void)
{
#ifdef CONFIG_ATCMD_SPI
    at_spi_deinit();
    memset(at_hw_rx_buf, 0, AT_HW_RX_BUF_SIZE);
    at_hw_rx_buf_idx = 0;
#else
    at_uart_deinit();
#endif
}

static void at_hw_send(char *data, int size)
{
#ifdef CONFIG_ATCMD_SPI
    at_spi_send_with_handshake(data, size);
#else
    at_uart_send(data, size);
#endif
}

int at_hw_dma_receive(uint32_t address, uint32_t num)
{
#ifdef CONFIG_ATCMD_SPI
    return at_spi_dma_receive(address, num);
#else
    return at_uart_dma_receive(address, num);
#endif
}

uint32_t at_dma_get_cur_received_num(uint32_t size)
{
    uint32_t dma_channel;

#ifdef CONFIG_ATCMD_SPI
    dma_channel = DMA_CH2;
#else
    switch (at_uart_conf.usart_periph) {
    case USART0:
        dma_channel = DMA_CH2;
        break;
    case UART1:
        dma_channel = DMA_CH0;
        break;
    case UART2:
    default:
        dma_channel = DMA_CH5;
        break;
    }
#endif
    return (size - dma_transfer_number_get(dma_channel));
}

static void at_hw_dma_receive_config(void)
{
#ifdef CONFIG_ATCMD_SPI
    at_spi_dma_receive_config();
#else
    at_uart_dma_receive_config();
#endif
}

static int at_hw_dma_receive_start(uint32_t address, uint32_t num, uint32_t timeout_ms)
{
#ifdef CONFIG_ATCMD_SPI
    at_spi_dma_receive_start(address, num);
    return 0;
#else
    return at_uart_dma_receive_start(address, num, timeout_ms);
#endif
}

static void at_hw_dma_receive_stop(void)
{
#ifdef CONFIG_ATCMD_SPI
    at_spi_dma_receive_stop();
#else
    at_uart_dma_receive_stop();
#endif
}

static void at_hw_irq_receive_config(void)
{
#ifdef CONFIG_ATCMD_SPI
    at_spi_irq_receive_config();
#else
    at_uart_irq_receive_config();
#endif
}

static void at_hw_fill_rx_buf(char *p, uint8_t len)
{
#ifdef CONFIG_ATCMD_SPI
    at_spi_fill_rx_buf(p, len);
#else
    at_uart_fill_rx_buf(p, len);
#endif
}

static char *get_next_param(char **params)
{
    char *ptr = *params, *next;
    char sep = AT_SEPARATE;

    if (!ptr)
        return NULL;

    if (ptr[0] == '\'') {
        sep = ptr[0];
        ptr++;
    }

    next = strchr(ptr, sep);
    if (next) {
        *next++ = '\0';
        while (*next == AT_SPACE)
            next++;
        if (*next == '\0')
            next = NULL;
    }
    *params = next;
    return ptr;
}

/*!
    \brief      parse AT command
    \param[in]  atcmd: the pointer of AT command
    \param[in]  argv: the pointer to the array that holds the parameters
    \param[out] none
    \retval     none
*/
static int atcmd_parse(char *atcmd, char **argv)
{
    int32_t i;
    int32_t argc = 0;
    char *param;
    char *buf;
    uint32_t size;

    if (atcmd == NULL) {
        return -1;
    }

    buf = atcmd;
    size = strlen(atcmd);

    /* Get command */
    argv[argc] = buf;
    for (i = 0; i < size; i++) {
        if (*buf == AT_EQU) {
            break;
        } else if ((*buf == AT_CR) || (*buf == AT_LF)) {
            goto Exit;
        } else {
            buf++;
        }
    }
    if (i == size)
        goto Exit;

    /* Get parameters */
    *buf++ = '\0';
    argc++;

    param = get_next_param(&buf);
    while (param && (argc < AT_MAX_ARGC)) {
        argv[argc] = param;
        argc++;
        param = get_next_param(&buf);
    }

    for (i = 0; i < argc; i++) {
        AT_TRACE("argv[%d] = %s\r\n", i, argv[i]);
    }
    return argc;

Exit:
    *buf = '\0';
    argc++;
    return argc;
}

static void atcmd_task(void *param)
{
    int argc = 0, i = 0;
    char *argv[AT_MAX_ARGC];
    /* Copy command to local buffer BEFORE processing,
    * because ISR may overwrite at_hw_rx_buf during command execution! */
#ifdef CONFIG_ATCMD_SPI
    char cmd_backup[ATCMD_FIXED_LEN];
#else
    uint16_t at_cmd_len = 0;
    uint8_t *p_parse_buf = NULL;
#endif

#ifdef CFG_WLAN_SUPPORT
    wifi_wait_ready();
#endif

#ifdef CFG_BLE_SUPPORT
    ble_wait_ready();
#endif

    at_hw_init();

#ifndef CONFIG_ATCMD_SPI
    AT_RSP_DIRECT("READY\r\n", 7);
#endif

#ifdef CONFIG_ATCMD_SPI
    for (;;) {
        while (at_cmd_received == 0) {
            sys_ms_sleep(2);
        }

        if (at_task_exit == 1)
            break;

        if (spi_manager.stat != SPI_Slave_AT_ACK) {
            at_cmd_received = 0;
            AT_TRACE("Unexpected, %s, spi_manager->stat=%d\r\n", at_hw_rx_buf, spi_manager.stat);
            /* Clear buffer to prevent processing stale command */
            sys_memset(at_hw_rx_buf, 0, ATCMD_FIXED_LEN);
            at_spi_rcv_atcmd_config(0);
            goto cont;
       }

        sys_memcpy(cmd_backup, at_hw_rx_buf, ATCMD_FIXED_LEN);

        if (at_hw_rx_buf[0] == '\0') {
            at_cmd_received = 0;
            goto cont;
        } else {
            argc = atcmd_parse(cmd_backup, argv);
            if (argc == 0)
                goto cont;
        }
        for (i = 0; i < AT_CMD_TABLE_SZ - 1; i++) {
            if ((strcmp(argv[0], atcmd_table[i].name) == 0) ||
                (strncmp(argv[0], atcmd_table[i].name, strlen(atcmd_table[i].name)) == 0
                && argv[0][strlen(argv[0]) - 1] == AT_QUESTION
                && (strlen(argv[0]) == strlen(atcmd_table[i].name) + 1))) {
                if (atcmd_table[i].exec) {
                    atcmd_table[i].exec(argc, argv);
                }
                break;
            }
        }

        if (i == AT_CMD_TABLE_SZ - 1) {//not found
            AT_TRACE("Invalid atcmd, %s\r\n", cmd_backup);
            AT_RSP_DIRECT("ERROR\r\n", 7);
        }
cont:
        AT_TRACE("# ");
    }
#else
    for (;;) {
        uint16_t data_len = at_uart_cyclic_buf_count();
        char *p_copy_buf = NULL;

        if (data_len == 0) {
            struct at_uart_cmd_msg msg;
            if (sys_queue_read(&at_cmd_queue, &msg, 0, false) == 0) {
                argc = atcmd_parse((char *)msg.data, argv);
                if (argc > 0) {
                    for (i = 0; i < AT_CMD_TABLE_SZ - 1; i++) {
                        if ((strcmp(argv[0], atcmd_table[i].name) == 0) ||
                          (strncmp(argv[0], atcmd_table[i].name, strlen(atcmd_table[i].name)) == 0
                              && argv[0][strlen(argv[0]) - 1] == AT_QUESTION
                              && (strlen(argv[0]) == strlen(atcmd_table[i].name) + 1))) {
                            if (atcmd_table[i].exec) {
                                atcmd_table[i].exec(argc, argv);
                            }
                            break;
                        }
                    }
                }
                sys_mfree(msg.data);
            }

            sys_sema_down(&at_uart_rx_sema, 0);
        } else {
            at_cmd_len = at_uart_cyclic_find_cmd_end();
            if (at_cmd_len == 0) {
                sys_sema_down(&at_uart_rx_sema, 0);
                continue;
            } else {
                // AT_TRACE("task at_cmd_len = %d\r\n", at_cmd_len);
                if ((AT_CYC_BUFFER_SIZE << 1) < at_cmd_len) {
                    AT_TRACE("cmd len = %d is too large, drop this cmd\r\n", at_cmd_len);
                    at_uart_cyclic_buf_drop(at_cmd_len);
                    continue;
                }
                else if ((AT_PARSE_BUF_SIZE - 1) < at_cmd_len) {
                    if (p_parse_buf == NULL) {
                        p_parse_buf = sys_malloc(at_cmd_len);
                    }
                    else {
                        AT_TRACE("p_parse_buf is not NULL\r\n");
                        PLF_ASSERT_ERR(0);
                    }

                    if (p_parse_buf == NULL) {
                        AT_TRACE("malloc fail, drop this cmd %d\r\n", at_cmd_len);
                        at_uart_cyclic_buf_drop(at_cmd_len);
                        continue;
                    }

                    at_uart_cyclic_buf_read((uint8_t *)p_parse_buf, at_cmd_len);
                    p_copy_buf = (char *)p_parse_buf;
                }
                else {
                    at_uart_cyclic_buf_read((uint8_t *)at_uart_parse_buf, at_cmd_len);
                    p_copy_buf = at_uart_parse_buf;
                }

                argc = atcmd_parse(p_copy_buf, argv);
                if (argc == 0) {
                    goto parse_done;
                }
            }

            for (i = 0; i < AT_CMD_TABLE_SZ - 1; i++) {
                if ((strcmp(argv[0], atcmd_table[i].name) == 0) ||
                      (strncmp(argv[0], atcmd_table[i].name, strlen(atcmd_table[i].name)) == 0
                       && argv[0][strlen(argv[0]) - 1] == AT_QUESTION
                       && (strlen(argv[0]) == strlen(atcmd_table[i].name) + 1))) {
                    if (atcmd_table[i].exec) {
                        atcmd_table[i].exec(argc, argv);
                    }
                    break;
                }
            }

            if (i == AT_CMD_TABLE_SZ - 1) {//not found
                AT_TRACE("Invalid atcmd, %s\r\n", p_copy_buf);
                AT_RSP_DIRECT("ERROR\r\n", 7);
            }
    parse_done:
            if (p_parse_buf != NULL) {
                sys_mfree(p_parse_buf);
                p_parse_buf = NULL;
            }
        }
    }
#endif

    sys_task_delete(NULL);
}

static void atcmd_spi_task(void *param)
{
#ifdef CONFIG_ATCMD_SPI
    for (;;) {
        /* Check exit condition */
        if (at_task_exit == 1)
            break;

        sys_enter_critical();
        if (!list_is_empty(&cip_info.recv_data_list) && at_spi_hw_is_idle()
            && cip_info.triger_count == 0 && spi_manager.stat == SPI_Slave_AT_Recv) {
            /* Only trigger if we're in stable AT_Recv state, not just after TX */
            spi_handshake_rising_trigger(false);
            cip_info.triger_count++;
            AT_TRACE("Tri\r\n");
        }
        sys_exit_critical();

        /* Sleep to reduce CPU usage and allow other tasks to run */
        sys_ms_sleep(10);
    }
#endif

    sys_task_delete(NULL);
}

int atcmd_init(void)
{
    int ret = 0;

#ifdef CONFIG_ATCMD_SPI
    at_cmd_received = 0;

    if (sys_sema_init(&at_hw_dma_sema, 0)) {
        ret = -1;
        goto Exit;
    }
#else
    if (LOG_UART == AT_UART) {
        AT_TRACE("AT_UART and LOG_UART select the same uart. Please seperate them.\r\n");
        ret = -2;
        goto Exit;
    }

    if (sys_sema_init(&at_uart_tx_sema, 1)) {
        ret = -3;
        goto Exit;
    }

    if (sys_sema_init(&at_uart_rx_sema, 0)) {
        ret = -4;
        goto Exit;
    }

    if (sys_queue_init(&at_cmd_queue, 10, sizeof(struct at_uart_cmd_msg))) {
        ret = -5;
        goto Exit;
    }
#endif

#ifdef CFG_BLE_SUPPORT
    if (sys_sema_init(&at_ble_async_sema, 0)) {
        ret = -6;
        goto Exit;
    }
#endif

#ifdef CFG_WLAN_SUPPORT
    cip_info_init();
#endif

    if ((p_atcmd_task = sys_task_create_dynamic((const uint8_t *)"ATCMD",
            ATCMD_STACK_SIZE, ATCMD_PRIORITY, atcmd_task, NULL)) == NULL) {
        ret = -7;
    }

#ifdef CONFIG_ATCMD_SPI
    if (sys_task_create_dynamic((const uint8_t *)"ATCMD_SPI",
            128, OS_TASK_PRIORITY(1), atcmd_spi_task, NULL) == NULL) {
        ret = -8;
    }
#endif

Exit:
    if (ret) {
        AT_TRACE("%s: return %d\r\n", __func__, ret);

#ifdef CONFIG_ATCMD_SPI
        if (at_hw_dma_sema)
            sys_sema_free(&at_hw_dma_sema);
#else
        if (at_uart_tx_sema)
            sys_sema_free(&at_uart_tx_sema);

        if (at_uart_rx_sema)
            sys_sema_free(&at_uart_rx_sema);

        if (at_cmd_queue)
            sys_queue_free(&at_cmd_queue);
#endif

#ifdef CFG_BLE_SUPPORT
        if (at_ble_async_sema)
            sys_sema_free(&at_ble_async_sema);
#endif
    }

    return ret;
}

void atcmd_deinit(void)
{
    at_task_exit = 1;

    sys_ms_sleep(100);  //wait atcmd task finished and idle task released the task tcb

    at_hw_deinit();

#ifdef CFG_WLAN_SUPPORT
    cip_info_reset();
#endif

#ifdef CONFIG_ATCMD_SPI
    if (at_hw_dma_sema) {
        sys_sema_free(&at_hw_dma_sema);
        at_hw_dma_sema = NULL;
    }
#else
    if (at_uart_tx_sema) {
        sys_sema_free(&at_uart_tx_sema);
        at_uart_tx_sema = NULL;
    }

    if (at_uart_rx_sema) {
        sys_sema_free(&at_uart_rx_sema);
        at_uart_rx_sema = NULL;
    }

    if (at_cmd_queue) {
        sys_queue_free(&at_cmd_queue);
        at_cmd_queue = NULL;
    }
#endif

#ifdef CFG_BLE_SUPPORT
    if (at_ble_async_sema) {
        sys_sema_free(&at_ble_async_sema);
        at_ble_async_sema = NULL;
    }
#endif
}
#endif
