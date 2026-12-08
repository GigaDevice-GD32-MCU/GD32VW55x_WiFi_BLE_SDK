/*!
    \file    pcm_pwm.c
    \brief   PCM PWM for GD32VW55x SDK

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
#include "ll.h"
#include "dbg_print.h"
#include "pcm_pwm.h"
#include "app_cfg.h"

#ifdef CONFIG_PCM_PWM

#define RCU_PCM_TIMER         RCU_TIMER0
#define PCM_TIMER             TIMER0
#define PCM_TIMER_CHNL        TIMER_CH_0
#define PCM_TIMER_DMACFG      TIMER_DMACFG_DMATA_CH0CV

#define TIMER_DMATB_ADDR      ((uint32_t)(PCM_TIMER + 0x4CU))
#define PCM_DMA_CHNL          DMA_CH5
#define PCM_DMA_SUBPERI       DMA_SUBPERI6
#define PCM_DMA_IQR           DMA_Channel5_IRQn


static os_queue_t trans_q = NULL;
static pwm_buf_info_t next_pwm_buf_info;
static uint8_t buf_idx = 0;

void DMA_Channel5_IRQHandler(void)
{
    if (RESET != dma_interrupt_flag_get(PCM_DMA_CHNL, DMA_INT_FLAG_FTF)) {
        dma_interrupt_flag_clear(PCM_DMA_CHNL, DMA_INT_FLAG_FTF);
        next_pwm_buf_info.pwm_addr = buf_idx;

        if (trans_q != NULL && sys_queue_write(&trans_q, (void *)&next_pwm_buf_info, 0, true) != 0) {
            printf("pwm can't write data\r\n");
        }

        if (buf_idx == 0) {
            buf_idx = 1;
        }
        else {
            buf_idx = 0;
        }
    }
}


static void pcm_dma_config(uint32_t dma_addr0, uint32_t dma_addr1, uint32_t len)
{
    dma_single_data_parameter_struct dma_init_parameter;
    dma_single_data_para_struct_init(&dma_init_parameter);

    /* enable DMA clock */
    rcu_periph_clock_enable(RCU_DMA);

    eclic_irq_enable(PCM_DMA_IQR, 10, 0);

    /* initialize DMA channel */
    dma_deinit(PCM_DMA_CHNL);

    /* DMA channel5 initialize */
    dma_init_parameter.periph_addr = (uint32_t)TIMER_DMATB_ADDR;
    dma_init_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_parameter.memory0_addr = (uint32_t)dma_addr0;
    dma_init_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_parameter.periph_memory_width = DMA_PERIPH_WIDTH_16BIT;
    dma_init_parameter.direction = DMA_MEMORY_TO_PERIPH;
    dma_init_parameter.number = len;
    dma_init_parameter.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_single_data_mode_init(PCM_DMA_CHNL, &dma_init_parameter);

    dma_channel_subperipheral_select(PCM_DMA_CHNL, PCM_DMA_SUBPERI);
    dma_switch_buffer_mode_config(PCM_DMA_CHNL, (uint32_t)dma_addr1, DMA_MEMORY_0);
    dma_switch_buffer_mode_enable(PCM_DMA_CHNL);

    dma_interrupt_enable(PCM_DMA_CHNL, DMA_INT_FTF);

    dma_channel_enable(PCM_DMA_CHNL);
}


static void pcm_pwm_timer_config(uint16_t prescaler, uint32_t period, uint32_t rep_cnt)
{
    timer_oc_parameter_struct timer_ocintpara;
    timer_parameter_struct timer_initpara;

    rcu_timer_clock_prescaler_config(RCU_TIMER_PSC_MUL4);
    rcu_periph_clock_enable(RCU_PCM_TIMER);

    timer_deinit(PCM_TIMER);

    /* TIMER configuration */
    timer_initpara.prescaler         = prescaler - 1;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = period - 1;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = rep_cnt;
    timer_init(PCM_TIMER, &timer_initpara);

    /* CH3 configuration in PWM mode */
    timer_ocintpara.outputstate  = TIMER_CCX_ENABLE;
    timer_ocintpara.outputnstate = TIMER_CCXN_DISABLE;
    timer_ocintpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    timer_ocintpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    timer_ocintpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;
    timer_channel_output_config(PCM_TIMER, PCM_TIMER_CHNL, &timer_ocintpara);

    timer_channel_output_pulse_value_config(PCM_TIMER, PCM_TIMER_CHNL, 0);
    timer_channel_output_mode_config(PCM_TIMER, PCM_TIMER_CHNL, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(PCM_TIMER, PCM_TIMER_CHNL, TIMER_OC_SHADOW_DISABLE);

    /* TIMER primary output enable */
    timer_primary_output_config(PCM_TIMER, ENABLE);
    /* channel DMA request source selection */
    timer_channel_dma_request_source_select(PCM_TIMER, TIMER_DMAREQUEST_UPDATEEVENT);
    /* configure the TIMER DMA transfer */
    timer_dma_transfer_config(PCM_TIMER, PCM_TIMER_DMACFG, TIMER_DMACFG_DMATC_1TRANSFER);
    /* TIMER update DMA request enable */
    timer_dma_enable(PCM_TIMER, TIMER_DMA_UPD);

    /* auto-reload preload enable */
    timer_auto_reload_shadow_enable(PCM_TIMER);
}


void pcm_pwm_start_send(os_queue_t queue, uint32_t dma_addr0, uint32_t dma_addr1, uint32_t len)
{
    trans_q = queue;
    buf_idx = 0;

    pcm_dma_config(dma_addr0, dma_addr1, len);

    timer_enable(PCM_TIMER);
}

void pcm_pwm_stop_send(void)
{
    trans_q = NULL;

    timer_disable(PCM_TIMER);

    dma_channel_disable(PCM_DMA_CHNL);

    timer_deinit(PCM_TIMER);
}


// only support 16K pcm
void pcm_pwm_init_config(uint8_t multi)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_SYSCFG);

    /*configure PA2(TIMER0 CH0) as alternate function*/
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_2);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_MAX,GPIO_PIN_2);
    gpio_af_set(GPIOA, GPIO_AF_6, GPIO_PIN_2);

    pcm_pwm_timer_config(1, PWM_CAR_MAX / multi, multi - 1);
}
#endif
