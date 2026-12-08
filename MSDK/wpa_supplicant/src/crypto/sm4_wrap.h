/*
 * SM4-based functions
 *
 * - SM4-128 OFB mode encryption
 *
 * Copyright (c) 2015, CEVA-DSP
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

#ifndef SM4_WRAP_H
#define SM4_WRAP_H

int __must_check sm4_ofb_encrypt(const u8 *key, const u8 *nonce,
				 u8 *data, size_t data_len);
int __must_check sm4_ctr_encrypt(const u8 *key, const u8 *nonce,
				 u8 *data, size_t data_len);
#endif /* SM4_WRAP_H */
