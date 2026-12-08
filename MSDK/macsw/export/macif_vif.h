/*!
    \file    macif_vif.h
    \brief   Definition of MACIF VIF API.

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

#ifndef _MACIF_VIF_H_
#define _MACIF_VIF_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "macif_types.h"

// For STA
#define MAC_STA_MGMT_RX_FILTER ~(CO_BIT(WLAN_FC_STYPE_ACTION) \
                            | CO_BIT(WLAN_FC_STYPE_AUTH) \
                            | CO_BIT(WLAN_FC_STYPE_DEAUTH) \
                            | CO_BIT(WLAN_FC_STYPE_DISASSOC))

// For AP accept everyting except beacon
#define MAC_AP_MGMT_RX_FILTER CO_BIT(WLAN_FC_STYPE_BEACON)

/**
 ****************************************************************************************
 * @brief Get VIF type
 *
 * @param[in] vif_idx index of VIF
 *
 * @return VIF type.
 ****************************************************************************************
 */
enum mac_vif_type macif_vif_type_get(uint32_t vif_idx);

/**
 ****************************************************************************************
 * @brief Get VIF RSSI for STA mode
 *
 * @param[in] vif_idx index of VIF
 *
 * @return RSSI.
 ****************************************************************************************
 */
int8_t macif_vif_sta_rssi_get(uint32_t vif_idx);

/**
 ****************************************************************************************
 * @brief Get VIF AP state for AP mode
 *
 * @param[in] vif_idx index of VIF
 *
 * @return AP state.
 ****************************************************************************************
 */
enum wifi_ap_state macif_vif_ap_state_get(uint32_t vif_idx);

/**
 ****************************************************************************************
 * @brief Set VIF AP state for AP mode
 *
 * @param[in] vif_idx index of VIF
 * @param[in] ap_state AP state to set
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int32_t macif_vif_ap_state_set(uint32_t vif_idx, enum wifi_ap_state ap_state);

/**
 ****************************************************************************************
 * @brief Get VIF channel context channel information
 *
 * @param[in] vif_idx index of VIF
 *
 * @return context channel.
 ****************************************************************************************
 */
struct mac_chan_op *macif_vif_chan_ctxt_chan_get(uint32_t vif_idx);

/**
 ****************************************************************************************
 * @brief Set wpa rx filter
 *
 * @param[in] vif_idx index of VIF
 * @param[in] rx_filter wpa rx filter
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int32_t macif_vif_wpa_rx_filter_set(uint32_t vif_idx, uint32_t rx_filter);

/**
 ****************************************************************************************
 * @brief Set AP isolation mode
 *
 * @param[in] vif_idx index of VIF
 * @param[in] isolation_mode
 *                - true: don't route unciast traffic between AP clients at MAC level
 *                - false (default): route unicast traffic between AP client at MAC level
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int32_t macif_vif_ap_isolation_set(uint32_t vif_idx, bool isolation_mode);

/**
 ****************************************************************************************
 * @brief Check if input channel is the same as the current channel
 *
 * @param[in] vif_idx index of VIF
 * @param[in] channel for check
 *
 * @return ture if it is the current channel.
 ****************************************************************************************
 */
 int macif_vif_current_chan_get(uint32_t vif_idx, uint8_t *channel);

/**
 ****************************************************************************************
 * @brief Get mac vif status
 *
 * @param[in] vif_idx index of VIF
 * @param[out] status the mac vif status
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int macif_vif_status_get(int vif_idx, struct mac_vif_status *status);

/**
 ****************************************************************************************
 * @brief Get the associated client MAC addresses of the SoftAP
 *
 * @param[in] vif_idx index of VIF
 * @param[out] mac_info the associated client MAC addresses of the SoftAP
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int macif_vif_ap_assoc_info_get(uint32_t vif_idx, uint16_t *mac_info);

/**
 ****************************************************************************************
 * @brief Get the wireless mode for STA and Softap
 *
 * @param[in] vif_idx index of VIF
 *
 * @return wifi_wireless_mode
 ****************************************************************************************
 */
enum wifi_wireless_mode macif_vif_wireless_mode_get(uint32_t vif_idx);

/**
 ****************************************************************************************
 * @brief set wireless mode for the station
 *
 * @param[in] wirelss mode
 ****************************************************************************************
 */
void macif_vif_wireless_mode_set(uint32_t wireless_mode);

/**
 ****************************************************************************************
 * @brief get roaming rssi threshold
 *
 * @param[in] wirelss mode
 ****************************************************************************************
 */
int8_t macif_vif_roaming_rssi_get(uint32_t vif_idx);

/**
 ****************************************************************************************
 * @brief get ap country code
 *
 * @param[in] vif_idx index of VIF
 *
 * @return wifi_wireless_mode
 ****************************************************************************************
 */
uint8_t macif_vif_country_code_get(uint32_t vif_idx);

// Highest 2.4GHz channel considered by softap auto channel selection
#define MACIF_AP_ACS_CHAN_MAX           13
// Cost reported for a channel on which softap is not allowed to start
#define MACIF_AP_ACS_COST_INVALID       0xFFFFFFFFUL
// Busy ratio reported for a channel without valid survey during the last scan
#define MACIF_AP_ACS_BUSY_INVALID       0xFFFF

/// Per channel result of softap auto channel selection
struct macif_ap_acs_chan_info
{
    /// Total cost of the channel (bss_cost + load_cost),
    /// MACIF_AP_ACS_COST_INVALID if softap is not allowed on it
    uint32_t cost;
    /// Part of the cost due to the BSSs (beacons) found on this and overlapping channels
    uint32_t bss_cost;
    /// Part of the cost due to the measured channel load (CCA busy) and noise floor
    uint32_t load_cost;
    /// CCA busy ratio measured on the channel (in 1/1000), MACIF_AP_ACS_BUSY_INVALID if not measured
    uint16_t busy_permille;
    /// Noise floor measured on the channel (in dBm), 0 if not measured
    int8_t noise_dbm;
    /// Number of BSSs found on the channel itself
    uint8_t bss_num;
};

/**
 ****************************************************************************************
 * @brief Start ACS: ask the WiFi task to record the per channel survey (CCA busy, noise
 * floor) during the following scans
 *
 * The survey table is allocated by the WiFi task (no memory used out of ACS). Call it
 * before the ACS scan; @ref macif_vif_ap_auto_channel_select ends ACS and frees it.
 *
 * @param[in] chan_num Number of channels recorded (channel 1 to chan_num),
 *                     MACIF_AP_ACS_CHAN_MAX for 2.4GHz ACS
 *
 * @return 0 if the request has been sent, non-zero otherwise (ACS then only uses the
 *         BSS cost)
 ****************************************************************************************
 */
int macif_vif_ap_acs_start(uint8_t chan_num);

/**
 ****************************************************************************************
 * @brief Select the cleanest 2.4GHz channel for softap (ACS)
 *
 * The cost of each channel is the sum of:
 * - BSS cost: every BSS in the latest scan results adds a cost, weighted by its RSSI and
 *   by the spectrum overlap, to its own channel and to the overlapping channels around it.
 *   Additional BSSs of the same radio (same BSSID except the last byte) only count for a
 *   fraction since they only add beacon overhead.
 * - Load cost: CCA busy ratio measured by HW on each channel during the latest scan, plus
 *   the noise floor excess over the lowest noise of all channels. This catches traffic and
 *   non-WiFi interference that cannot be seen from beacons (e.g. a STA transmitting close
 *   to us). It is only used if all allowed channels have been measured.
 * The allowed channel with the lowest cost is selected. Channel 1/6/11 is preferred if
 * its cost is close to the lowest one.
 * A full scan (preferably passive, so that probe responses do not count as channel load)
 * shall be done before calling this function, after @ref macif_vif_ap_acs_start.
 * This function ends ACS: it gets the survey from the WiFi task, which then frees the
 * survey table (so it must be called even if the scan failed). It blocks until the WiFi
 * task answers and must not be called in the WiFi task context.
 *
 * @param[out] info optional array of (MACIF_AP_ACS_CHAN_MAX + 1) entries indexed by channel
 *                  number (index 0 unused) to get the details of each channel. cost is set
 *                  to MACIF_AP_ACS_COST_INVALID for channels not allowed. Can be NULL.
 *
 * @return selected channel (1 - MACIF_AP_ACS_CHAN_MAX), 0 if no channel is allowed.
 ****************************************************************************************
 */
uint8_t macif_vif_ap_auto_channel_select(struct macif_ap_acs_chan_info *info);

#ifdef CFG_WIFI_MESH_SMART
/**
 ****************************************************************************************
 * @brief get vendor ie
 *
 * @param[in] vif_idx index of VIF
 * @param[out] vendor_ie the vendor ie buffer
 * @param[in] max_len the max length of vendor ie buffer
 *
 * @return length of vendor ie, -1 if error occurred.
 ****************************************************************************************
 */
int8_t macif_vif_vendor_ie_get(uint32_t vif_idx, uint8_t *vendor_ie, uint8_t max_len);
#endif

#ifdef __cplusplus
 }
#endif

#endif // _MACIF_VIF_H_
