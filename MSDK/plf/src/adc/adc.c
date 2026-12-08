/*!
    \file    adc.c
    \brief   ADC for GD32VW55x SDK

    \version 2024-04-15, V1.0.0, firmware for GD32VW55x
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

#include <string.h>
#include "gd32vw55x.h"
#include "dbg_print.h"
#include "adc.h"
#include "app_cfg.h"
#include "wrapper_os.h"

void adc_init(void)
{
    /* config the GPIO PA13 as analog mode */
    gpio_mode_set(GPIOA, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_13);

    /* enable ADC1 clock */
    rcu_periph_clock_enable(RCU_ADC);

    /* config ADC clock */
    adc_clock_config(ADC_ADCCK_PCLK2_DIV6);
}

void adc_deinit()
{
    /* disable ADC1 clock */
    rcu_periph_clock_disable(RCU_ADC);

}

void adc_config(uint8_t adc_ch, uint8_t data_len)
{
    /* ADC channel length config */
    adc_channel_length_config(ADC_ROUTINE_CHANNEL, 1U);
    /* ADC regular channel config */
    adc_routine_channel_config(0U, adc_ch, ADC_SAMPLETIME_55POINT5);

    /* ADC trigger config */
    adc_external_trigger_config(ADC_ROUTINE_CHANNEL, EXTERNAL_TRIGGER_DISABLE);

    /* ADC data alignment config */
    adc_data_alignment_config(ADC_DATAALIGN_RIGHT);

    /* ADC data length 12 bits */
    adc_resolution_config(data_len);

    /* 16 times sample, 4 bits shift */
    adc_oversample_mode_config(ADC_OVERSAMPLING_ALL_CONVERT,
                                ADC_OVERSAMPLING_SHIFT_4B,
                                ADC_OVERSAMPLING_RATIO_MUL16);
    adc_oversample_mode_enable();
}

void adc_read(uint32_t *raw)
{
    if (raw == NULL) {
        return;
    }
    adc_enable();
    adc_software_trigger_enable(ADC_ROUTINE_CHANNEL);
    while(RESET == adc_flag_get(ADC_FLAG_EOC));
    sys_ms_sleep(1);
    *raw = ADC_RDATA;
    adc_disable();
}

void adc_raw_to_voltage(uint32_t raw, uint32_t *voltage, uint8_t data_len)
{
    if (voltage == NULL) {
        return;
    }
    /* Vref = 3.3V, ADC resolution 12/10/8/6 bits */
    *voltage = raw * 3300 / (1 << data_len);
}