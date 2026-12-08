#include "config_gdm32.h"
#include "raw_flash_api.h"
#include "gd32vw55x_cau.h"
#include "gd32vw55x_rcu.h"
#include "gd32vw55x_fmc.h"

#ifdef TUYAOS_SUPPORT
#define TUYA_FLASH_LICENSE_SIZE         (0x1000) //4K
#define TUYA_FLASH_LICENSE_START        (RE_NVDS_DATA_OFFSET - TUYA_FLASH_LICENSE_SIZE) // 0x3FA000

#define UUID_LENGTH         20
#define AUTHKEY_LENGTH      32
#define GCM_KEY_LENGTH      16
#define GCM_KEY_BITS        128
#define GCM_IV_LENGTH       16
#define GCM_TAG_LENGTH      16
#define GCM_BLOCK_LENGTH    16
#define GCM_DATA_LENGTH     32

typedef struct {
    uint8_t uuid_cipher[GCM_DATA_LENGTH];
    uint8_t uuid_tag[GCM_TAG_LENGTH];
    uint8_t authkey_cipher[GCM_DATA_LENGTH];
    uint8_t authkey_tag[GCM_TAG_LENGTH];
    uint8_t aad[GCM_BLOCK_LENGTH];
    uint8_t iv[GCM_IV_LENGTH];
} authorize_flash_record_t;

static const uint8_t s_authorize_aad[] = "tuya-uuidauthkey";
static const uint8_t s_authorize_gcm_iv[GCM_IV_LENGTH] = { // "TuyaOpenFixedIV1"
    0x54, 0x75, 0x79, 0x61, 0x4f, 0x70, 0x65, 0x6e, 0x46, 0x69, 0x78, 0x65, 0x64, 0x49, 0x56, 0x31,
};

static int __authorize_tag_equal(const uint8_t *left, const uint8_t *right, size_t len)
{
    uint8_t diff = 0;
    size_t i;

    for (i = 0; i < len; i++) {
        diff |= left[i] ^ right[i];
    }

    return (0 == diff);
}

static int tuya_license_write_protection_status(void)
{
    uint32_t license_page = TUYA_FLASH_LICENSE_START / FLASH_PAGE_SIZE;
    uint32_t protected_start = FMC_OBWRP1 & FMC_OBWRP1_WRP1_SPAGE;
    uint32_t protected_end = (FMC_OBWRP1 & FMC_OBWRP1_WRP1_EPAGE) >> 16;

    if (protected_start == 0x3ffU && protected_end == 0U) {
        return 0;
    }

    if (protected_start != license_page || protected_end != license_page) {
        app_print("tuya_license_set: License page is protected by an unrelated WRP1 region.\r\n");
        return -1;
    }

    return 1;
}

static int __authorize_gcm_encrypt(const uint8_t *plain, size_t plain_len, const uint8_t *aad,
    const uint8_t *iv, uint8_t *ciphertext, uint8_t *tag)
{
    cau_parameter_struct cau_gcm_parameter;
    uint8_t padded_plain[GCM_DATA_LENGTH] = {0};
    uint8_t gcm_key[AES_KEY_SZ] = {0};

    if ((plain_len > sizeof(padded_plain)) || (NULL == aad) || (NULL == iv) ||
        (NULL == ciphertext) || (NULL == tag)) {
        return -1;
    }

    if (rom_do_symm_key_derive((uint8_t *)aad, GCM_BLOCK_LENGTH, gcm_key, AES_KEY_SZ)) {
        app_print("Authorization GCM key derive failed.\r\n");
        return -2;
    }

    sys_memcpy(padded_plain, plain, plain_len);

    cau_gcm_parameter.alg_dir = CAU_ENCRYPT;
    cau_gcm_parameter.key = gcm_key;
    cau_gcm_parameter.key_size = GCM_KEY_BITS;
    cau_gcm_parameter.iv = (uint8_t *)iv;
    cau_gcm_parameter.iv_size = GCM_IV_LENGTH;
    cau_gcm_parameter.input = padded_plain;
    cau_gcm_parameter.in_length = GCM_DATA_LENGTH;
    cau_gcm_parameter.aad = (uint8_t *)aad;
    cau_gcm_parameter.aad_size = GCM_BLOCK_LENGTH;

    rcu_periph_clock_enable(RCU_CAU);
    cau_deinit();
    if (SUCCESS != cau_aes_gcm(&cau_gcm_parameter, ciphertext, tag)) {
        app_print("Authorization CAU GCM encrypt failed.\r\n");
        return -3;
    }

    return 0;
}

static int __authorize_gcm_decrypt(const uint8_t *cipher, const uint8_t *aad, const uint8_t *iv,
    const uint8_t *tag, uint8_t *out, size_t out_len)
{
    cau_parameter_struct cau_gcm_parameter;
    uint8_t padded_plain[GCM_DATA_LENGTH] = {0};
    uint8_t calculated_tag[GCM_TAG_LENGTH] = {0};
    uint8_t gcm_key[AES_KEY_SZ] = {0};

    if ((out_len > sizeof(padded_plain)) || (NULL == cipher) || (NULL == aad) || (NULL == iv) || (NULL == tag) ||
        (NULL == out)) {
        return -4;
    }

    if (rom_do_symm_key_derive((uint8_t *)aad, GCM_BLOCK_LENGTH, gcm_key, AES_KEY_SZ)) {
        app_print("Authorization GCM key derive failed.\r\n");
        return -5;
    }

    cau_gcm_parameter.alg_dir = CAU_DECRYPT;
    cau_gcm_parameter.key = gcm_key;
    cau_gcm_parameter.key_size = GCM_KEY_BITS;
    cau_gcm_parameter.iv = (uint8_t *)iv;
    cau_gcm_parameter.iv_size = GCM_IV_LENGTH;
    cau_gcm_parameter.input = (uint8_t *)cipher;
    cau_gcm_parameter.in_length = GCM_DATA_LENGTH;
    cau_gcm_parameter.aad = (uint8_t *)aad;
    cau_gcm_parameter.aad_size = GCM_BLOCK_LENGTH;

    rcu_periph_clock_enable(RCU_CAU);
    cau_deinit();
    if (SUCCESS != cau_aes_gcm(&cau_gcm_parameter, padded_plain, calculated_tag)) {
        app_print("Authorization CAU GCM decrypt failed.\r\n");
        return -6;
    }

    if (!__authorize_tag_equal(tag, calculated_tag, GCM_TAG_LENGTH)) {
        app_print("Authorization CAU GCM tag verification failed.\r\n");
        return -7;
    }

    sys_memcpy(out, padded_plain, out_len);
    return 0;
}

/**
 * @brief tuya_iot_license_read
 *
 * @param[in] license: iot license struct pointer
 *
 * @note This API is used for read license .
 *
 * @return 0 on success. Others on error, please refer to tuya_error_code.h
 */
int tuya_iot_license_read(char *uuid, size_t uuid_buf_len, char *authkey, size_t authkey_buf_len)
{
    int ret;
    authorize_flash_record_t record = {0};

    if ((NULL == uuid) || (NULL == authkey) || (uuid_buf_len < (UUID_LENGTH + 1)) ||
        (authkey_buf_len < (AUTHKEY_LENGTH + 1))) {
        return -14;
    }

    uuid[0] = '\0';
    authkey[0] = '\0';

    ret = raw_flash_read(TUYA_FLASH_LICENSE_START, (uint8_t *)&record, sizeof(record));
    if (0 != ret) {
        app_print("Authorization flash read failed, ret = %d.\r\n", ret);
        return -11;
    }

    ret = __authorize_gcm_decrypt(record.uuid_cipher, record.aad, record.iv, record.uuid_tag,
        (uint8_t *)uuid, UUID_LENGTH);
    if (0 != ret) {
        app_print("Authorization uuid decrypt failed, ret = %d.\r\n", ret);
        return ret;
    }

    ret = __authorize_gcm_decrypt(record.authkey_cipher, record.aad, record.iv, record.authkey_tag,
        (uint8_t *)authkey, AUTHKEY_LENGTH);
    if (0 != ret) {
        app_print("Authorization authkey decrypt failed, ret = %d.\r\n", ret);
        return ret;
    }

    uuid[UUID_LENGTH] = '\0';
    authkey[AUTHKEY_LENGTH] = '\0';

    return 0;
}

int tuya_iot_license_write(const char *uuid, const char *authkey)
{
    int ret = 0;
    authorize_flash_record_t record = {0};
    char read_uuid[UUID_LENGTH + 1] = {0};
    char read_authkey[AUTHKEY_LENGTH + 1] = {0};

    sys_memcpy(record.aad, s_authorize_aad, sizeof(record.aad));
    sys_memcpy(record.iv, s_authorize_gcm_iv, sizeof(record.iv));

    ret = __authorize_gcm_encrypt((const uint8_t *)uuid, UUID_LENGTH, record.aad, record.iv, record.uuid_cipher,
        record.uuid_tag);
    if (0 != ret) {
        app_print("Authorization uuid encrypt failure.\r\n");
        return ret;
    }

    ret = __authorize_gcm_encrypt((const uint8_t *)authkey, AUTHKEY_LENGTH, record.aad, record.iv,
        record.authkey_cipher, record.authkey_tag);
    if (0 != ret) {
        app_print("Authorization authkey encrypt failure.\r\n");
        return ret;
    }

    if (sizeof(record) > TUYA_FLASH_LICENSE_SIZE) {
        app_print("KV protect flash size not enough.\r\n");
        return -8;
    }

    ret = raw_flash_erase(TUYA_FLASH_LICENSE_START, FLASH_PAGE_SIZE);
    if (0 != ret) {
        app_print("Authorization flash erase failed.\r\n");
        return -9;
    }

    if (0 != raw_flash_write(TUYA_FLASH_LICENSE_START, (const uint8_t *)&record, sizeof(record))) {
        app_print("Authorization write failure.\r\n");
        return -10;
    }

    ret = tuya_iot_license_read(read_uuid, sizeof(read_uuid), read_authkey, sizeof(read_authkey));
    if (0 != ret) {
        app_print("Authorization write verification by read failed, ret = %d.\r\n", ret);
        return ret;
    }

    if ((0 != sys_memcmp(read_uuid, uuid, UUID_LENGTH)) ||
        (0 != sys_memcmp(read_authkey, authkey, AUTHKEY_LENGTH))) {
        app_print("Authorization write readback plain-text comparison failed.\r\n");
        return -13;
    }

    return 0;
}

void cmd_tuya_license_lock(int argc, char **argv)
{
    fmc_state_enum state;
    uint32_t license_page = TUYA_FLASH_LICENSE_START / FLASH_PAGE_SIZE;
    char uuid[UUID_LENGTH + 1] = {0};
    char authkey[AUTHKEY_LENGTH + 1] = {0};

    if (argc != 1) {
        app_print("Usage: tuya_license_lock\r\n");
        return;
    }

    if (tuya_iot_license_read(uuid, sizeof(uuid), authkey, sizeof(authkey)) != 0) {
        app_print("valid License is required before locking.\r\n");
        return;
    }

    fmc_unlock();
    ob_unlock();
    fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_WPERR);

    state = ob_write_protection_config(license_page, license_page, OBWRP_INDEX1);

    ob_lock();
    fmc_lock();

    if (state == FMC_READY) {
        app_print("License flash page locked.\r\n");
    } else {
        app_print("lock failed, state = %d.\r\n", state);
    }
}

static int tuya_license_write_protection_clear(void)
{
    fmc_state_enum state;
    int protection_status = tuya_license_write_protection_status();

    if (protection_status <= 0) {
        return protection_status;
    }

    fmc_unlock();
    ob_unlock();
    fmc_flag_clear(FMC_FLAG_END | FMC_FLAG_WPERR);
    state = ob_write_protection_config(0x3ffU, 0U, OBWRP_INDEX1);
    ob_lock();
    fmc_lock();

    if (state != FMC_READY) {
        app_print("unlock failed, state = %d.\r\n", state);
        return -1;
    }

    return 1;
}

void cmd_tuya_license_unlock(int argc, char **argv)
{
    int protection_was_enabled;

    if (argc != 1) {
        app_print("Usage: tuya_license_unlock\r\n");
        return;
    }

    protection_was_enabled = tuya_license_write_protection_clear();
    if (protection_was_enabled < 0) {
        app_print("write protection unlock failed\r\n");
        return;
    }

    if (protection_was_enabled == 0) {
        app_print("License flash page is already unlocked.\r\n");
        return;
    }

    app_print("License flash page unlocked.\r\n");
}

void cmd_tuya_license_set(int argc, char **argv)
{
    int ret = 0;
    int protection_status;

    if (argc != 3) {
        goto usage;
    }

    if (strlen(argv[1]) != UUID_LENGTH) {
        app_print("UUID length must be %d characters.\r\n", UUID_LENGTH);
        goto usage;
    }

    if (strlen(argv[2]) != AUTHKEY_LENGTH) {
        app_print("AuthKey length must be %d characters.\r\n", AUTHKEY_LENGTH);
        goto usage;
    }

    protection_status = tuya_license_write_protection_status();
    if (protection_status < 0) {
        return;
    }

    if (protection_status > 0) {
        app_print("License page is already locked, please run tuya_license_unlock first.\r\n");
        return;
    }

    if ((ret = tuya_iot_license_write(argv[1], argv[2])) != 0) {
        app_print("write failed %d.\r\n", ret);
        return;
    }

    app_print("tuya license write OK.\r\n");

    return;

usage:
    app_print("Usage: tuya_license_set <uuid> <authkey>\r\n");
    app_print("\tuuid: %d characters\r\n", UUID_LENGTH);
    app_print("\tauthkey: %d characters\r\n", AUTHKEY_LENGTH);
}

void cmd_tuya_license_get(int argc, char **argv)
{
    char uuid[UUID_LENGTH + 1] = {0};
    char authkey[AUTHKEY_LENGTH + 1] = {0};

    if (argc != 1) {
        app_print("Usage: tuya_license_get\r\n");
        return;
    }

    if (tuya_iot_license_read(uuid, sizeof(uuid), authkey, sizeof(authkey)) != 0) {
        app_print("read failed.\r\n");
        return;
    }

    app_print("Read succeeds, uuid:%s, authkey:%s\r\n", uuid, authkey);

}
#endif /* TUYAOS_SUPPORT */