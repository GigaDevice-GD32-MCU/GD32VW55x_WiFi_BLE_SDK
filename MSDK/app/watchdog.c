/*!
    \file    watchdog.c
    \brief   Watchdog task for GD32VW55x SDK application.
             Creates a dedicated RTOS task that periodically feeds the hardware
             watchdog (FWDGT). If any task hangs and blocks the scheduler, the
             watchdog will not be fed and the system will reset after
             WDT_TIMEOUT_MS milliseconds.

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

#include "app_cfg.h"
#include "dbg_print.h"
#include "watchdog.h"
#include "gd32vw55x.h"

/*!
    \brief      Watchdog feed task.
                Runs at the highest application priority so it can always
                preempt other tasks and feed the hardware watchdog on time.
                If the RTOS scheduler is blocked (e.g. a task is looping with
                interrupts disabled), the watchdog will expire and trigger a
                system reset.
    \param[in]  param  unused
    \param[out] none
    \retval     none
*/
static void wdt_task(void *param)
{
    (void)param;

    for (;;) {
        fwdgt_refresh();
        sys_ms_sleep(WDT_FEED_INTERVAL_MS);
    }
}

/*!
    \brief      Initialize the watchdog hardware and start the watchdog feed task.
    \param[in]  none
    \param[out] none
    \retval     0 on success, non-zero on failure
*/
int wdt_init(void)
{
    if (fwdgt_init(WDT_TIMEOUT_MS) != SUCCESS) {
        dbg_print(ERR, "WDT: fwdgt_init failed\r\n");
        return -1;
    }

    if (sys_task_create_dynamic((const uint8_t *)"WDT",
            WDT_TASK_STACK_SIZE, WDT_TASK_PRIO, wdt_task, NULL) == NULL) {
        dbg_print(ERR, "WDT: task create failed\r\n");
        return -1;
    }

    fwdgt_start();
    dbg_print(NOTICE, "WDT: started, timeout=%d ms, feed interval=%d ms\r\n",
              WDT_TIMEOUT_MS, WDT_FEED_INTERVAL_MS);
    return 0;
}
