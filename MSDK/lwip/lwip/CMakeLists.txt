cmake_minimum_required(VERSION 3.15)

add_library(lwIP)

set(LWIP_DIR ${CMAKE_CURRENT_SOURCE_DIR})
# The minimum set of files needed for lwIP.
set(lwipcore_SRCS
    ${LWIP_DIR}/src/core/init.c
    ${LWIP_DIR}/src/core/def.c
    ${LWIP_DIR}/src/core/dns.c
    ${LWIP_DIR}/src/core/inet_chksum.c
    ${LWIP_DIR}/src/core/ip.c
    ${LWIP_DIR}/src/core/mem.c
    ${LWIP_DIR}/src/core/memp.c
    ${LWIP_DIR}/src/core/netif.c
    ${LWIP_DIR}/src/core/pbuf.c
    ${LWIP_DIR}/src/core/raw.c
    ${LWIP_DIR}/src/core/stats.c
    ${LWIP_DIR}/src/core/sys.c
    ${LWIP_DIR}/src/core/altcp.c
    ${LWIP_DIR}/src/core/altcp_alloc.c
    ${LWIP_DIR}/src/core/altcp_tcp.c
    ${LWIP_DIR}/src/core/tcp.c
    ${LWIP_DIR}/src/core/tcp_in.c
    ${LWIP_DIR}/src/core/tcp_out.c
    ${LWIP_DIR}/src/core/timeouts.c
    ${LWIP_DIR}/src/core/udp.c
)

set(lwipcore4_SRCS
    ${LWIP_DIR}/src/core/ipv4/autoip.c
    ${LWIP_DIR}/src/core/ipv4/dhcp.c
    ${LWIP_DIR}/src/core/ipv4/etharp.c
    ${LWIP_DIR}/src/core/ipv4/icmp.c
    ${LWIP_DIR}/src/core/ipv4/igmp.c
    ${LWIP_DIR}/src/core/ipv4/ip4_frag.c
    ${LWIP_DIR}/src/core/ipv4/ip4.c
    ${LWIP_DIR}/src/core/ipv4/ip4_addr.c
    ${LWIP_DIR}/src/core/ipv4/ip4_napt.c
)

# APIFILES: The files which implement the sequential and socket APIs.
set(lwipapi_SRCS
    ${LWIP_DIR}/src/api/api_lib.c
    ${LWIP_DIR}/src/api/api_msg.c
    ${LWIP_DIR}/src/api/err.c
    ${LWIP_DIR}/src/api/if_api.c
    ${LWIP_DIR}/src/api/netbuf.c
    ${LWIP_DIR}/src/api/netdb.c
    ${LWIP_DIR}/src/api/netifapi.c
    ${LWIP_DIR}/src/api/sockets.c
    ${LWIP_DIR}/src/api/tcpip.c
)

# PortFiles

set(lwipport_SRCS
    ${LWIP_DIR}/port/dhcpd.c
    ${LWIP_DIR}/port/dnsd.c
    ${LWIP_DIR}/port/httpd_post.c
    ${LWIP_DIR}/port/sys_arch.c
    ${LWIP_DIR}/port/wifi_netif.c
)

# IPv6 Files

set(lwipcore6_SRCS
    ${LWIP_DIR}/src/core/ipv6/dhcp6.c
    ${LWIP_DIR}/src/core/ipv6/ethip6.c
    ${LWIP_DIR}/src/core/ipv6/icmp6.c
    ${LWIP_DIR}/src/core/ipv6/inet6.c
    ${LWIP_DIR}/src/core/ipv6/ip6.c
    ${LWIP_DIR}/src/core/ipv6/ip6_addr.c
    ${LWIP_DIR}/src/core/ipv6/ip6_frag.c
    ${LWIP_DIR}/src/core/ipv6/mld6.c
    ${LWIP_DIR}/src/core/ipv6/nd6.c
)

# Netif Files

set(lwipnetif_SRCS
    ${LWIP_DIR}/src/netif/ethernet.c
)

# AppFiles
set(lwipapp_SRCS
    ${LWIP_DIR}/demo/lwip_sockets_demo.c
    ${LWIP_DIR}/src/apps/altcp_tls/altcp_tls_mbedtls.c
    ${LWIP_DIR}/src/apps/altcp_tls/altcp_tls_mbedtls_mem.c
    ${LWIP_DIR}/src/apps/http/http_client.c
    ${LWIP_DIR}/src/apps/http/fs.c
    ${LWIP_DIR}/src/apps/http/httpd.c
    ${LWIP_DIR}/src/apps/mqtt/mqtt.c
    ${LWIP_DIR}/src/apps/mqtt/mqtt5.c
    ${LWIP_DIR}/src/apps/sntp/sntp.c
)


target_sources(lwIP
    PRIVATE
        ${lwipcore_SRCS}
        ${lwipcore4_SRCS}
        ${lwipcore6_SRCS}
        ${lwipapi_SRCS}
        ${lwipnetif_SRCS}
        ${lwipport_SRCS}
        ${lwipapp_SRCS}
)

set(LWIP_INCLUDE_REL_PATHS
    src/include
    src/include/lwip
    port
    src/include/compat/posix
)
msdk_agg_api(lwIP_api ${LWIP_INCLUDE_REL_PATHS})

target_include_directories(lwIP
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/port/arch>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../../app/mqtt_app
        ${CMAKE_CURRENT_SOURCE_DIR}/../../plf/src/trng
)

target_link_libraries(lwIP
    lwIP_api
    wifi_api
    rtos_api
    wifi_mgmt_api
    bsp_api
    riscv_api
    util_api
    mbedtls_api
)

msdk_agg_module(lwIP)

