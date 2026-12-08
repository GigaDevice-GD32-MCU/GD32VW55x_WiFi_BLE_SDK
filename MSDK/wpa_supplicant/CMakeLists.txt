cmake_minimum_required(VERSION 3.15)

add_library(wpa_supplicant_api INTERFACE)

target_include_directories(wpa_supplicant_api
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/wpa_supplicant>
)

add_lib_api(wpa_supplicant_api)

if (CONFIG_EXAMPLE STREQUAL "exam_wpa_supplicant")

set(WPA_BASE ${CMAKE_CURRENT_SOURCE_DIR})

# Explicit file list derived from lib_wpa_supplicant/.project
set(SRC_WPA
    # crypto
    ${WPA_BASE}/src/crypto/aes-cbc.c
    ${WPA_BASE}/src/crypto/aes-ctr.c
    ${WPA_BASE}/src/crypto/aes-internal-dec.c
    ${WPA_BASE}/src/crypto/aes-internal-enc.c
    ${WPA_BASE}/src/crypto/aes-internal.c
    ${WPA_BASE}/src/crypto/aes-omac1.c
    ${WPA_BASE}/src/crypto/aes-siv.c
    ${WPA_BASE}/src/crypto/aes-unwrap.c
    ${WPA_BASE}/src/crypto/aes-wrap.c
    ${WPA_BASE}/src/crypto/crypto_internal-cipher.c
    ${WPA_BASE}/src/crypto/crypto_internal-modexp.c
    ${WPA_BASE}/src/crypto/crypto_internal-rsa.c
    ${WPA_BASE}/src/crypto/crypto_internal.c
    ${WPA_BASE}/src/crypto/des-internal.c
    ${WPA_BASE}/src/crypto/dh_group5.c
    ${WPA_BASE}/src/crypto/dh_groups.c
    ${WPA_BASE}/src/crypto/md5-internal.c
    ${WPA_BASE}/src/crypto/random.c
    ${WPA_BASE}/src/crypto/rc4.c
    ${WPA_BASE}/src/crypto/sha1-internal.c
    ${WPA_BASE}/src/crypto/sha1-pbkdf2.c
    ${WPA_BASE}/src/crypto/sha1-prf.c
    ${WPA_BASE}/src/crypto/sha1-tlsprf.c
    ${WPA_BASE}/src/crypto/sha256-internal.c
    ${WPA_BASE}/src/crypto/sha256-kdf.c
    ${WPA_BASE}/src/crypto/sha256-prf.c
    ${WPA_BASE}/src/crypto/sha256-tlsprf.c
    ${WPA_BASE}/src/crypto/sha384-internal.c
    ${WPA_BASE}/src/crypto/sha384-kdf.c
    ${WPA_BASE}/src/crypto/sha384-prf.c
    ${WPA_BASE}/src/crypto/sha384.c
    ${WPA_BASE}/src/crypto/sha512-internal.c
    ${WPA_BASE}/src/crypto/sha512-kdf.c
    ${WPA_BASE}/src/crypto/sha512-prf.c
    ${WPA_BASE}/src/crypto/sha512.c
    ${WPA_BASE}/src/crypto/tls_internal.c
    ${WPA_BASE}/src/crypto/wpa_md5.c
    ${WPA_BASE}/src/crypto/wpa_sha1.c
    ${WPA_BASE}/src/crypto/wpa_sha256.c
    # utils
    ${WPA_BASE}/src/utils/base64.c
    ${WPA_BASE}/src/utils/bitfield.c
    ${WPA_BASE}/src/utils/common.c
    ${WPA_BASE}/src/utils/crc32.c
    ${WPA_BASE}/src/utils/eloop.c
    ${WPA_BASE}/src/utils/ip_addr.c
    ${WPA_BASE}/src/utils/os_gdwifi.c
    ${WPA_BASE}/src/utils/uuid.c
    ${WPA_BASE}/src/utils/wpa_debug.c
    ${WPA_BASE}/src/utils/wpabuf.c
    # common
    ${WPA_BASE}/src/common/dragonfly.c
    ${WPA_BASE}/src/common/hw_features_common.c
    ${WPA_BASE}/src/common/ieee802_11_common.c
    ${WPA_BASE}/src/common/sae.c
    ${WPA_BASE}/src/common/sae_pk.c
    ${WPA_BASE}/src/common/sae_pk_gen.c
    ${WPA_BASE}/src/common/wpa_common.c
    # drivers
    ${WPA_BASE}/src/drivers/driver_common.c
    ${WPA_BASE}/src/drivers/driver_gdwifi.c
    ${WPA_BASE}/src/drivers/drivers.c
    # l2_packet
    ${WPA_BASE}/src/l2_packet/l2_packet_gdwifi.c
    # rsn_supp
    ${WPA_BASE}/src/rsn_supp/pmksa_cache.c
    ${WPA_BASE}/src/rsn_supp/preauth.c
    ${WPA_BASE}/src/rsn_supp/wpa.c
    ${WPA_BASE}/src/rsn_supp/wpa_ie.c
    # tls
    ${WPA_BASE}/src/tls/asn1.c
    ${WPA_BASE}/src/tls/bignum.c
    ${WPA_BASE}/src/tls/pkcs1.c
    ${WPA_BASE}/src/tls/pkcs5.c
    ${WPA_BASE}/src/tls/pkcs8.c
    ${WPA_BASE}/src/tls/rsa.c
    ${WPA_BASE}/src/tls/tlsv1_client.c
    ${WPA_BASE}/src/tls/tlsv1_client_ocsp.c
    ${WPA_BASE}/src/tls/tlsv1_client_read.c
    ${WPA_BASE}/src/tls/tlsv1_client_write.c
    ${WPA_BASE}/src/tls/tlsv1_common.c
    ${WPA_BASE}/src/tls/tlsv1_cred.c
    ${WPA_BASE}/src/tls/tlsv1_record.c
    ${WPA_BASE}/src/tls/x509v3.c
    # ap
    ${WPA_BASE}/src/ap/ap_config.c
    ${WPA_BASE}/src/ap/ap_drv_ops.c
    ${WPA_BASE}/src/ap/ap_list.c
    ${WPA_BASE}/src/ap/ap_mlme.c
    ${WPA_BASE}/src/ap/beacon.c
    ${WPA_BASE}/src/ap/bss_load.c
    ${WPA_BASE}/src/ap/ctrl_iface_ap.c
    ${WPA_BASE}/src/ap/drv_callbacks.c
    ${WPA_BASE}/src/ap/eap_user_db.c
    ${WPA_BASE}/src/ap/hostapd.c
    ${WPA_BASE}/src/ap/hw_features.c
    ${WPA_BASE}/src/ap/ieee802_11.c
    ${WPA_BASE}/src/ap/ieee802_11_auth.c
    ${WPA_BASE}/src/ap/ieee802_11_he.c
    ${WPA_BASE}/src/ap/ieee802_11_ht.c
    ${WPA_BASE}/src/ap/ieee802_11_shared.c
    ${WPA_BASE}/src/ap/ieee802_11_vht.c
    ${WPA_BASE}/src/ap/ieee802_1x.c
    ${WPA_BASE}/src/ap/mbo_ap.c
    ${WPA_BASE}/src/ap/neighbor_db.c
    ${WPA_BASE}/src/ap/pmksa_cache_auth.c
    ${WPA_BASE}/src/ap/rrm.c
    ${WPA_BASE}/src/ap/sta_info.c
    ${WPA_BASE}/src/ap/tkip_countermeasures.c
    ${WPA_BASE}/src/ap/utils.c
    ${WPA_BASE}/src/ap/wmm.c
    ${WPA_BASE}/src/ap/wpa_auth.c
    ${WPA_BASE}/src/ap/wpa_auth_glue.c
    ${WPA_BASE}/src/ap/wpa_auth_ie.c
    ${WPA_BASE}/src/ap/wps_hostapd.c
    # eap_common
    ${WPA_BASE}/src/eap_common/eap_common.c
    ${WPA_BASE}/src/eap_common/eap_wsc_common.c
    # eap_peer
    ${WPA_BASE}/src/eap_peer/eap.c
    ${WPA_BASE}/src/eap_peer/eap_methods.c
    ${WPA_BASE}/src/eap_peer/eap_tls.c
    ${WPA_BASE}/src/eap_peer/eap_tls_common.c
    ${WPA_BASE}/src/eap_peer/eap_wsc.c
    # eap_server
    ${WPA_BASE}/src/eap_server/eap_server.c
    ${WPA_BASE}/src/eap_server/eap_server_methods.c
    # eapol_auth
    ${WPA_BASE}/src/eapol_auth/eapol_auth_sm.c
    # eapol_supp
    ${WPA_BASE}/src/eapol_supp/eapol_supp_sm.c
    # wps
    ${WPA_BASE}/src/wps/wps.c
    ${WPA_BASE}/src/wps/wps_attr_build.c
    ${WPA_BASE}/src/wps/wps_attr_parse.c
    ${WPA_BASE}/src/wps/wps_attr_process.c
    ${WPA_BASE}/src/wps/wps_common.c
    ${WPA_BASE}/src/wps/wps_dev_attr.c
    ${WPA_BASE}/src/wps/wps_enrollee.c
    ${WPA_BASE}/src/wps/wps_registrar.c
    # wpa_supplicant
    ${WPA_BASE}/wpa_supplicant/ap.c
    ${WPA_BASE}/wpa_supplicant/bss.c
    ${WPA_BASE}/wpa_supplicant/bssid_ignore.c
    ${WPA_BASE}/wpa_supplicant/config.c
    ${WPA_BASE}/wpa_supplicant/config_none.c
    ${WPA_BASE}/wpa_supplicant/ctrl_iface.c
    ${WPA_BASE}/wpa_supplicant/ctrl_iface_gdwifi.c
    ${WPA_BASE}/wpa_supplicant/eap_register.c
    ${WPA_BASE}/wpa_supplicant/events.c
    ${WPA_BASE}/wpa_supplicant/main_gdwifi.c
    ${WPA_BASE}/wpa_supplicant/mbo.c
    ${WPA_BASE}/wpa_supplicant/op_classes.c
    ${WPA_BASE}/wpa_supplicant/rrm.c
    ${WPA_BASE}/wpa_supplicant/scan.c
    ${WPA_BASE}/wpa_supplicant/sme.c
    ${WPA_BASE}/wpa_supplicant/wmm_ac.c
    ${WPA_BASE}/wpa_supplicant/wnm_sta.c
    ${WPA_BASE}/wpa_supplicant/wpa_supplicant.c
    ${WPA_BASE}/wpa_supplicant/wpas_glue.c
    ${WPA_BASE}/wpa_supplicant/wps_supplicant.c
)

# Auto-collect include dirs from src/ subdirectories actually used
# wpa_supplicant/ must come BEFORE src/utils to ensure wpa_supplicant/config.h
# (defines struct wpa_config) is found instead of the unrelated src/utils/config.h
set(WPA_INCLUDE_DIRS
    ${WPA_BASE}/wpa_supplicant
    ${WPA_BASE}/src
    ${WPA_BASE}/src/utils
    ${WPA_BASE}/src/common
    ${WPA_BASE}/src/crypto
    ${WPA_BASE}/src/tls
    ${WPA_BASE}/src/drivers
    ${WPA_BASE}/src/l2_packet
    ${WPA_BASE}/src/rsn_supp
    ${WPA_BASE}/src/ap
    ${WPA_BASE}/src/eap_common
    ${WPA_BASE}/src/eap_peer
    ${WPA_BASE}/src/eap_server
    ${WPA_BASE}/src/eapol_auth
    ${WPA_BASE}/src/eapol_supp
    ${WPA_BASE}/src/wps
)

add_library(wpa_supplicant STATIC ${SRC_WPA})
target_compile_options(wpa_supplicant PRIVATE -w -DCONFIG_WPA_SUPPLICANT)
target_include_directories(wpa_supplicant PUBLIC
    ${WPA_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/../wifi_manager
    ${PROJECT_SOURCE_DIR}/MSDK/network/lwip/lwip/src/include
    ${PROJECT_SOURCE_DIR}/MSDK/network/lwip/lwip/port
    ${PROJECT_SOURCE_DIR}/MSDK/network/lwip/lwip/src/include/compat/posix
)
target_link_libraries(wpa_supplicant PUBLIC wpa_supplicant_api)
add_lib(wpa_supplicant)

endif() # CONFIG_EXAMPLE STREQUAL "exam_wpa_supplicant"
