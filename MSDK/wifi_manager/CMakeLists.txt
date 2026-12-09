
cmake_minimum_required(VERSION 3.15)

add_library(wifi_mgmt)

target_sources(wifi_mgmt
    PRIVATE
        wifi_eloop.c
        wifi_init.c
        wifi_management.c
        wifi_nan_usd.c
        wifi_net_ip.c
        wifi_netlink.c
        wifi_softap_provisioning.c
        wifi_vif.c
        wifi_wpa.c
        wifi_mesh_smart/wifi_mesh_smart_config.c
)

set(WIFI_MGMT_INCLUDE_REL_PATHS
    .
    wpas
    wifi_mesh_smart
)

msdk_agg_api(wifi_mgmt_api ${WIFI_MGMT_INCLUDE_REL_PATHS})

target_link_libraries(wifi_mgmt
    PUBLIC
        wifi_mgmt_api
    PRIVATE
        lwIP_api
        rtos_api
        bsp_api
        mbedtls_api
        gd32vw55x_peripheral
        wifi_api
        lwIP
)

msdk_agg_module(wifi_mgmt)

foreach(module wpas wifi_mesh_smart)
    if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${module}/CMakeLists.txt" OR NOT CONFIG_STATIC_LIB_BUILDED)
        add_subdirectory(${module})
    else()
        message(STATUS "${module} source build unavailable; using prebuilt libraries")
    endif()
endforeach()
