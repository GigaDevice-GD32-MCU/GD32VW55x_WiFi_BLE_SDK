set(FATFS_INCLUDE_REL_PATHS
    port
    src
)

msdk_agg_api(fatfs_api ${FATFS_INCLUDE_REL_PATHS})

add_library(fatfs STATIC)

target_sources(fatfs
    PRIVATE
        src/diskio.c
        src/ff.c
        src/ffsystem.c
        src/ffunicode.c
        port/fatfs.c
)

target_link_libraries(fatfs
    fatfs_api
    rtos_api
    riscv_api
    util_api
    bsp_api
    wifi_api
)

msdk_agg_module(fatfs)
