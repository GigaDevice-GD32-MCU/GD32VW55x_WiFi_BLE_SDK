set(SNTP_INCLUDE_REL_PATHS
    .
)

msdk_agg_api(sntp_api ${SNTP_INCLUDE_REL_PATHS})

add_library(sntp STATIC)
file(GLOB_RECURSE SRC_SNTP  ${CMAKE_CURRENT_SOURCE_DIR}/*.c)

target_sources(sntp
    PRIVATE
        ${SRC_SNTP}
)

target_link_libraries(sntp
    sntp_api
    lwIP_api
    rtos_api
    riscv_api
    util_api
)

add_dependencies(${TARGET_EXE}
    sntp
)
