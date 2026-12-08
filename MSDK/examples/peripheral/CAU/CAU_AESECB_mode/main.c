/*!
    \file    main.c
    \brief   CAU AESECB mode example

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

#include "main.h"
#include "gd32vw553h_eval.h"
#include <string.h>

__attribute__((aligned(32)))

__attribute__((aligned(32)))
uint8_t decrypt_result[64];
__IO uint8_t check_flag = 0;
uint8_t encrypt_result[64];

/* encrypt/decrypt data using AES */
static void aes_128_dma(uint32_t mode, uint32_t *source, uint32_t *dest);
/* printf data by a block of 16 bytes */
static void data_display(uint32_t datalength, uint8_t *data);
/* check data in bytes */
void data_check(uint8_t *src, uint8_t *dst, uint32_t len);

/*!
    \brief      main function
    \param[in]  none
    \param[out] none
    \retval     none
*/
int main(void)
{
    gd_eval_led_init(LED1);
    gd_eval_com_init(EVAL_COM0);

    printf(" plain data :\n\r");

    data_display(DATA_SIZE, (uint8_t *)plaintext);

    /* encryption */
    aes_128_dma(CAU_ENCRYPT, (uint32_t *)&plaintext[0], (uint32_t *)&encrypt_result[0]);
    printf(" \r\n\r\nAES-128 encrypted data:\r\n\r\n");

    data_display(DATA_SIZE, encrypt_result);
    data_check((uint8_t *)&encrypt_result[0], (uint8_t *)&exp_ecb_128[0], 64U);

    /* decryption */
    aes_128_dma(CAU_DECRYPT, (uint32_t *)&encrypt_result[0], (uint32_t *)&decrypt_result[0]);
    printf(" \r\n\r\nAES-128 decrypted data:\r\n\r\n");

    data_display(DATA_SIZE, decrypt_result);
    data_check((uint8_t *)&decrypt_result[0], (uint8_t *)&plaintext[0], 64U);

    /* check result */
    if(0U == check_flag) {
        gd_eval_led_on(LED1);
    }

    while(1) {
    }
}

/*!
    \brief      encrypt/decrypt data using AES
    \param[in]  mode: algorithm direction
      \arg        CAU_ENCRYPT: encrypt
      \arg        CAU_DECRYPT: decrypt
    \param[in]  source: pointer to the source address
    \param[in]  dest: pointer to the dest address
    \param[out] none
    \retval     none
*/
static void aes_128_dma(uint32_t mode, uint32_t *source, uint32_t *dest)
{
    cau_key_parameter_struct key_initpara;
    dma_single_data_parameter_struct dma_init_struct;
    uint32_t *key_temp = (uint32_t *)&key_128[0];

    /* enable CAU clock */
    rcu_periph_clock_enable(RCU_CAU);
    /* enable DMA1 clock */
    rcu_periph_clock_enable(RCU_DMA);

    /* initialization key structure */
    cau_deinit();
    cau_key_struct_para_init(&key_initpara);
    cau_aes_keysize_config(CAU_KEYSIZE_128BIT);
    key_initpara.key_2_high = __REV(*key_temp);
    key_initpara.key_2_low  = __REV(*(++key_temp));
    key_initpara.key_3_high = __REV(*(++key_temp));
    key_initpara.key_3_low  = __REV(*(++key_temp));
    /* initialize key */
    cau_key_init(&key_initpara);

    /* flush the IN and OUT FIFOs */
    cau_fifo_flush();

    if(CAU_ENCRYPT == mode) {
        /* initialize the CAU peripheral */
        cau_init(CAU_ENCRYPT, CAU_MODE_AES_ECB, CAU_SWAPPING_8BIT);
        cau_enable();
    } else {
        /* prepare the key */
        cau_init(CAU_DECRYPT, CAU_MODE_AES_KEY, CAU_SWAPPING_8BIT);
        cau_enable();

        /* wait until the busy flag is reset */
        while(RESET != cau_flag_get(CAU_FLAG_BUSY)) {
        }

        /* initialization the CAU peripheral */
        cau_init(CAU_DECRYPT, CAU_MODE_AES_ECB, CAU_SWAPPING_8BIT);
        /* flush the IN and OUT FIFOs */
        cau_fifo_flush();
        cau_enable();
    }

    /* enable the CAU DMA interface */
    cau_dma_enable(CAU_DMA_INFIFO | CAU_DMA_OUTFIFO);

    /* DMA configuration */
    dma_deinit(DMA_CH5);
    dma_deinit(DMA_CH6);
    dma_single_data_para_struct_init(&dma_init_struct);

    /* DMA channel6 for CAU_IN configuration */
    dma_init_struct.direction = DMA_MEMORY_TO_PERIPH;
    dma_init_struct.memory0_addr = (uint32_t)source;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.periph_memory_width = DMA_PERIPH_WIDTH_32BIT;
    dma_init_struct.number = DATA_SIZE / 4U;
    dma_init_struct.periph_addr = (uint32_t)(&CAU_DI);
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.priority = DMA_PRIORITY_HIGH;

    dma_single_data_mode_init(DMA_CH6, &dma_init_struct);
    /* configure DMA channel6 mode */
    dma_circulation_disable(DMA_CH6);
    dma_channel_subperipheral_select(DMA_CH6, DMA_SUBPERI2);

    /* configure DMA channel5 for CAU_OUT */
    dma_init_struct.direction = DMA_PERIPH_TO_MEMORY;
    dma_init_struct.memory0_addr = (uint32_t)dest;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.periph_memory_width = DMA_PERIPH_WIDTH_32BIT;
    dma_init_struct.number = DATA_SIZE / 4U;
    dma_init_struct.periph_addr = (uint32_t)(&CAU_DO);
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.priority = DMA_PRIORITY_HIGH;

    dma_single_data_mode_init(DMA_CH5, &dma_init_struct);
    /* configure DMA channel5 mode */
    dma_circulation_disable(DMA_CH5);
    dma_channel_subperipheral_select(DMA_CH5, DMA_SUBPERI2);

    /* enable DMA transfer */
    dma_channel_enable(DMA_CH6);
    dma_channel_enable(DMA_CH5);

    /* wait until the last transfer from OUT FIFO */
    while(!dma_flag_get(DMA_CH5, DMA_FLAG_FTF)) {
    }

    dma_flag_clear(DMA_CH5, DMA_FLAG_FTF);
    dma_flag_clear(DMA_CH6, DMA_FLAG_FTF);

    cau_disable();
    cau_dma_disable(CAU_DMA_INFIFO | CAU_DMA_OUTFIFO);
    dma_channel_disable(DMA_CH5);
    dma_channel_disable(DMA_CH6);
}

/*!
    \brief      printf data by a block of 16 bytes
    \param[in]  datalength: length of the data to display
    \param[in]  data: pointer to the data to display
    \param[out] none
    \retval     none
*/
static void data_display(uint32_t datalength, uint8_t *data)
{
    uint32_t i = 0, count = 0;
    uint8_t transmitter_buffer[20];
    uint8_t txcount = 0;

    for(i = 0; i < datalength; i++) {
        /* format: "0x%02X " */
        transmitter_buffer[0] = '0';
        transmitter_buffer[1] = 'x';
        transmitter_buffer[2] = (data[i] >> 4) > 9 ? ((data[i] >> 4) - 10 + 'A') : ((data[i] >> 4) + '0');
        transmitter_buffer[3] = (data[i] & 0x0F) > 9 ? ((data[i] & 0x0F) - 10 + 'A') : ((data[i] & 0x0F) + '0');
        transmitter_buffer[4] = ' ';

        for(txcount = 0; txcount < 5; txcount++) {
            usart_data_transmit(USART0, transmitter_buffer[txcount]);
            while(usart_flag_get(USART0, USART_FLAG_TBE) == RESET);
        }

        count++;
        if(8 == count) {
            count = 0;
            usart_data_transmit(USART0, '\r');
            while(usart_flag_get(USART0, USART_FLAG_TBE) == RESET);
            usart_data_transmit(USART0, '\n');
            while(usart_flag_get(USART0, USART_FLAG_TBE) == RESET);
        }
    }
}

/*!
    \brief      check data in bytes
    \param[in]  src: source
    \param[in]  dst: destination
    \param[in]  len: length of the data to check
    \param[out] none
    \retval     none
*/
void data_check(uint8_t *src, uint8_t *dst, uint32_t len)
{
    if(memcmp((const void *)src, (const void *)dst, len) != 0) {
        check_flag++;
    }
}

/* retarget the C library printf function to the USART */
int _put_char(int ch)
{
    usart_data_transmit(EVAL_COM0, (uint8_t) ch);
    while(usart_flag_get(EVAL_COM0, USART_FLAG_TBE) == RESET) {
    }

    return ch;
}
