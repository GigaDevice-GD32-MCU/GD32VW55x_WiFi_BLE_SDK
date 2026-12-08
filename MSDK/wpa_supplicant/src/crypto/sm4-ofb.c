/*
 * SM4 - OFB (Output FeedBack)
 *
 * Copyright (c) 2015, CEVA-DSP
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

#include "includes.h"

#include "common.h"
#include "sm4.h"

/**
 * sm4_ofb_encrypt - SM4 OFB mode encryption
 * @key: Key for encryption (16 bytes)
 * @nonce: Initial value for OFB mode (16 bytes)
 * @data: Data to encrypt in-place
 * @data_len: Length of data in bytes
 * Returns: 0 on success, -1 on failure
 */
int sm4_ofb_encrypt(const u8 *key, const u8 *nonce,
		     u8 *data, size_t data_len)
{
	void *ctx;
	size_t j, len, left = data_len;
	u8 *pos = data;
	u8 iv[SM4_BLOCK_SIZE];

	ctx = sm4_encrypt_init(key);
	if (ctx == NULL)
		return -1;

	os_memcpy(iv, nonce, SM4_BLOCK_SIZE);
	while (left > 0) {
		sm4_encrypt(ctx, iv, iv);

		len = (left < SM4_BLOCK_SIZE) ? left : SM4_BLOCK_SIZE;
		for (j = 0; j < len; j++)
			pos[j] ^= iv[j];
		pos += len;
		left -= len;
	}

	sm4_encrypt_deinit(ctx);
	return 0;
}
