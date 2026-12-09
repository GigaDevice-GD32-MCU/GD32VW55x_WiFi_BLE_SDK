cmake_minimum_required(VERSION 3.15)

add_subdirectory(lwip)

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/iperf3/CMakeLists.txt" OR NOT CONFIG_STATIC_LIB_BUILDED)
    add_subdirectory(iperf3)
else()
    message(STATUS "iperf3 source build unavailable; using prebuilt iperf3 library")
endif()

add_subdirectory(sntp)
add_subdirectory(tinyws)
add_subdirectory(iperf)

# libcoap ships its own upstream CMakeLists.txt, so build it here instead of add_subdirectory
msdk_agg_api(coap_api libcoap/include libcoap/port)

add_library(coap STATIC)

target_sources(coap
    PRIVATE
        libcoap/src/coap_address.c
        libcoap/src/coap_asn1.c
        libcoap/src/coap_async.c
        libcoap/src/coap_block.c
        libcoap/src/coap_cache.c
        libcoap/src/coap_debug.c
        libcoap/src/coap_dtls.c
        libcoap/src/coap_encode.c
        libcoap/src/coap_event.c
        libcoap/src/coap_hashkey.c
        libcoap/src/coap_io.c
        libcoap/src/coap_io_lwip.c
        libcoap/src/coap_layers.c
        libcoap/src/coap_mem.c
        libcoap/src/coap_net.c
        libcoap/src/coap_netif.c
        libcoap/src/coap_notls.c
        libcoap/src/coap_option.c
        libcoap/src/coap_pdu.c
        libcoap/src/coap_prng.c
        libcoap/src/coap_resource.c
        libcoap/src/coap_session.c
        libcoap/src/coap_str.c
        libcoap/src/coap_subscribe.c
        libcoap/src/coap_tcp.c
        libcoap/src/coap_threadsafe.c
        libcoap/src/coap_time.c
        libcoap/src/coap_uri.c
        libcoap/src/coap_ws.c
        libcoap/port/client-coap.c
        libcoap/port/server-coap.c
)

target_link_libraries(coap
    coap_api
    lwIP_api
    rtos_api
    riscv_api
    util_api
    wifi_api
)

msdk_agg_module(coap)
