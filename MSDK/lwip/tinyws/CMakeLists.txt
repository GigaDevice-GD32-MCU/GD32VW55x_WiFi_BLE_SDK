set(TINYWS_INCLUDE_REL_PATHS
    .
)

msdk_agg_api(tinyws_api ${TINYWS_INCLUDE_REL_PATHS})

add_library(tinyws STATIC)
file(GLOB_RECURSE SRC_TINYWS  ${CMAKE_CURRENT_SOURCE_DIR}/*.c)

target_sources(tinyws
    PRIVATE
        ${SRC_TINYWS}
)

target_link_libraries(tinyws
    tinyws_api
    lwIP_api
    rtos_api
    riscv_api
    util_api
    bsp_api
    mbedtls_api
)

add_dependencies(${TARGET_EXE}
    tinyws
)
