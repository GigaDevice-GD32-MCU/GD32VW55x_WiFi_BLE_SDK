
cmake_minimum_required(VERSION 3.15)

target_include_directories(${TARGET_EXE}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/mqtt_app
        ${CMAKE_CURRENT_SOURCE_DIR}/atcmd_ota_demo
)

target_sources(${TARGET_EXE}
    PRIVATE
        atcmd.c
        atcmd_ota_demo/atcmd_dfu.c
        ../ble/app/ble_init.c
        cmd_shell.c
        iperf.c
        main.c
        mqtt_app/mqtt_cmd.c
        ota_demo.c
        ping.c
        watchdog.c
    )

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmd_rftest.c" OR NOT CONFIG_STATIC_LIB_BUILDED)
add_library(rftest_static STATIC EXCLUDE_FROM_ALL)
set_property(TARGET rftest_static PROPERTY INCLUDE_DIRECTORIES "")

target_sources(rftest_static PRIVATE
    "${PROJECT_SOURCE_DIR}/MSDK/ble/app/app_cmd_rftest.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/cmd_rftest.c"
)

target_include_directories(rftest_static PRIVATE
    "${PROJECT_SOURCE_DIR}/config"
    "${PROJECT_SOURCE_DIR}/ROM-EXPORT/halcomm"
    "${PROJECT_SOURCE_DIR}/ROM-EXPORT/mbedtls-2.17.0-rom/include"
    "${PROJECT_SOURCE_DIR}/ROM-EXPORT/bootloader"
    "${PROJECT_SOURCE_DIR}/MSDK/lwip/lwip/port"
    "${PROJECT_SOURCE_DIR}/MSDK/lwip/lwip/src/include"
    "${PROJECT_SOURCE_DIR}/MSDK/app"
    "${PROJECT_SOURCE_DIR}/MSDK/wifi_manager"
    "${PROJECT_SOURCE_DIR}/MSDK/wifi_manager/wpas"
    "${PROJECT_SOURCE_DIR}/MSDK/macsw/export"
    "${PROJECT_SOURCE_DIR}/MSDK/macsw/import"
    "${PROJECT_SOURCE_DIR}/MSDK/util/include"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/src"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/src/rf"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/src/reg"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/src/time"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/src/raw_flash"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/arch/boot"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/arch/ll"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/arch/compiler"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/NMSIS/DSP/Include"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/NMSIS/Core/Include"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/gd32vw55x"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/GD32VW55x_standard_peripheral"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/GD32VW55x_standard_peripheral/Include"
    "${PROJECT_SOURCE_DIR}/MSDK/rtos/rtos_wrapper"
    "${PROJECT_SOURCE_DIR}/MSDK/blesw/src/export/config"
    "${PROJECT_SOURCE_DIR}/MSDK/blesw/src/export"
    "${PROJECT_SOURCE_DIR}/MSDK/ble/app"
)

target_compile_definitions(rftest_static PRIVATE
    "CFG_RTOS"
)

target_compile_options(rftest_static PRIVATE
    -Os
    -g
    -fsigned-char
    -ffunction-sections
    -fdata-sections
    -fno-common
)

set_target_properties(rftest_static PROPERTIES
    OUTPUT_NAME "rftest"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/static_libs"
)

add_dependencies(static_libs rftest_static)
else()
    message(STATUS "RF test source build unavailable; using prebuilt rftest library")
endif()
