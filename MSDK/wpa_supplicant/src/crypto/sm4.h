/*
 * SM4 functions
 *
 * Copyright (c) 2015, CEVA-DSP
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

#ifndef SM4_H
#define SM4_H

#define SM4_BLOCK_SIZE 16

/**
 * sm4_encrypt_init - Initialize SM4 for encryption
 * @key: Encryption key (16 Bytes)
 *
 * Returns: Pointer to context data or %NULL on failure
 */
void *sm4_encrypt_init(const u8 *key);

/**
 * sm4_encrypt_init - Initialize SM4 for decryption
 * @key: Decryption key (16 Bytes)
 *
 * Returns: Pointer to context data or %NULL on failure
 */
void *sm4_decrypt_init(const u8 *key);

/**
 * sm4_encrypt - Encrypt one SM4 block
 * @ctx: Context pointer from sm4_encrypt_init()
 * @plain: Plaintext data to be encrypted (16 bytes)
 * @crypt: Buffer for the encrypted data (16 bytes)
 */
void sm4_encrypt(void *ctx, const u8 *plain, u8 *crypt);


/**
 * sm4_decrypt - Decrypt one SM4 block
 * @ctx: Context pointer from sm4_decrypt_init()
 * @crypt: Buffer for the encrypted data (16 bytes)
 * @plain: Plaintext data to be encrypted (16 bytes)
 */
void sm4_decrypt(void *ctx, const u8 *crypt, u8 *plain);

/**
 * sm4_encrypt_deinit - Deinitialize SM4 encryption
 * @ctx: Context pointer from sm4_encrypt_init()
 */
void sm4_encrypt_deinit(void *ctx);

/**
 * sm4_encrypt_deinit - Deinitialize SM4 decryption
 * @ctx: Context pointer from sm4_decrypt_init()
 */
void sm4_decrypt_deinit(void *ctx);


#endif	/* SM4_H */
