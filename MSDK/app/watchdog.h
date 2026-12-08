/*!
    \file    watchdog.h
    \brief   Watchdog task for GD32VW55x SDK application.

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

#ifndef _APP_WATCHDOG_H_
#define _APP_WATCHDOG_H_

#include "wrapper_os.h"
#include "wdt/wdt.h"

/* WDT hardware timeout in milliseconds. If the watchdog is not fed within
 * this time the system will reset. Valid range: 1 ~ 32760 ms.               */
#define WDT_TIMEOUT_MS              10000

/* Feed interval for the watchdog task, must be less than WDT_TIMEOUT_MS.   */
#define WDT_FEED_INTERVAL_MS        5000

#define WDT_TASK_STACK_SIZE         128
#define WDT_TASK_PRIO               (OS_TASK_PRIO_IDLE + 1)

/*!
    \brief      Initialize the watchdog hardware and start the watchdog feed task.
    \param[in]  none
    \param[out] none
    \retval     0 on success, non-zero on failure
*/
int wdt_init(void);

#endif  /* _APP_WATCHDOG_H_ */
