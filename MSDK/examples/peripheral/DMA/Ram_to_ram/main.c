/*!
    \file    main.c
    \brief   ram to ram demo

    \version 2026-02-04, V1.6.0, firmware for GD32VW55x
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

#include "gd32vw55x.h"
#include <string.h>
#include "gd32vw553h_eval.h"
#include <stdio.h>

#define DATANUM                  16

__IO uint32_t compareflag = 0;

uint8_t source_address[DATANUM]= {0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,
                                  0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x10};
uint8_t destination_address1[DATANUM];
uint8_t destination_address2[DATANUM];
uint8_t destination_address3[DATANUM];
uint8_t destination_address4[DATANUM];

void destbuf_init(void);
void led_config(void);
uint32_t uc_data_compare(uint8_t* src, uint8_t* dst, uint16_t length);

/*!
    \brief      main function
    \param[in]  none
    \param[out] none
    \retval     none
*/
int main(void)
{
    int i = 0;
    dma_multi_data_parameter_struct dma_init_struct;

    /* initialize LED */
    led_config();

    /* enable DMA clock */
    rcu_periph_clock_enable(RCU_DMA);

    destbuf_init();
    /* initialize DMA channel1 */
    dma_deinit(DMA_CH1);
    dma_multi_data_para_struct_init(&dma_init_struct);

    dma_init_struct.periph_addr = (uint32_t)source_address;
    dma_init_struct.periph_width = DMA_PERIPH_WIDTH_16BIT;
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_ENABLE;
    dma_init_struct.memory0_addr = (uint32_t)destination_address1;
    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_16BIT;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.memory_burst_width = DMA_MEMORY_BURST_4_BEAT;
    dma_init_struct.periph_burst_width = DMA_PERIPH_BURST_4_BEAT;
    dma_init_struct.critical_value = DMA_FIFO_2_WORD;
    dma_init_struct.circular_mode = DMA_CIRCULAR_MODE_DISABLE;
    dma_init_struct.direction = DMA_MEMORY_TO_MEMORY;
    dma_init_struct.number = DATANUM / 2U;
    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;

    dma_multi_data_mode_init(DMA_CH1, &dma_init_struct);

    /* initialize DMA channel2 */
    dma_deinit(DMA_CH2);
    dma_init_struct.memory0_addr = (uint32_t)destination_address2;
    dma_multi_data_mode_init(DMA_CH2, &dma_init_struct);

    /* initialize DMA channel3 */
    dma_deinit(DMA_CH3);
    dma_init_struct.memory0_addr = (uint32_t)destination_address3;
    dma_multi_data_mode_init(DMA_CH3, &dma_init_struct);

    /* initialize DMA channel4 */
    dma_deinit(DMA_CH4);
    dma_init_struct.memory0_addr = (uint32_t)destination_address4;
    dma_multi_data_mode_init(DMA_CH4, &dma_init_struct);

    /* enable DMA channel1~channel4 */
    dma_channel_enable(DMA_CH1);
    dma_channel_enable(DMA_CH2);
    dma_channel_enable(DMA_CH3);
    dma_channel_enable(DMA_CH4);

    /* wait for DMA transfer complete */
    for(i = 0; i < 200; i++){
    }
    /* compare the data of source_address with data of destination_address */
    compareflag += uc_data_compare(source_address, destination_address1, DATANUM);
    compareflag += uc_data_compare(source_address, destination_address2, DATANUM);
    compareflag += uc_data_compare(source_address, destination_address3, DATANUM);
    compareflag += uc_data_compare(source_address, destination_address4, DATANUM);

    /* if DMA channel transfer success,light LED1 LED2 LED3 */
    if(0U == compareflag){
        gd_eval_led_on(LED1);
        gd_eval_led_on(LED2);
        gd_eval_led_on(LED3);
    }

    while (1){
    }
}

/*!
    \brief      initialize destination buffer
    \param[in]  none
    \param[out] none
    \retval     none
*/
void destbuf_init(void)
{
    memset(destination_address1, 0, DATANUM);
    memset(destination_address2, 0, DATANUM);
    memset(destination_address3, 0, DATANUM);
    memset(destination_address4, 0, DATANUM);
}

/*!
    \brief      LEDs configure
    \param[in]  none
    \param[out] none
    \retval     none
*/
void led_config(void)
{
    gd_eval_led_init(LED1);
    gd_eval_led_init(LED2);
    gd_eval_led_init(LED3);

    /* all LED off */
    gd_eval_led_off(LED1);
    gd_eval_led_off(LED2);
    gd_eval_led_off(LED3);
}

/*!
    \brief      data compare function
    \param[in]  src : source data
    \param[in]  dst : destination data
    \param[in]  length : the compare data length
    \param[out] none
    \retval     ErrStatus : ERROR or SUCCESS
*/
uint32_t uc_data_compare(uint8_t* src, uint8_t* dst, uint16_t length)
{
    while (length--){
        if (*src++ != *dst++){
            return 1;
        }
    }
    return 0;
}
