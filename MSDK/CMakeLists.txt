cmake_minimum_required(VERSION 3.15)

set(TARGET_EXE msdk  CACHE STRING    "main target")

set(TARGET_PROJECT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/projects/)

file(REMOVE_RECURSE ${CMAKE_BINARY_DIR}/bin)

add_library(MSDK_MODULES INTERFACE)

add_library(MSDK_CORE_API INTERFACE)

add_definitions(
    -DCFG_RTOS
)

if (CONFIG_BLE_FEATURE STREQUAL "MIN")
    set(ble_lib ble)
    set(ble_config_dir config)
else ()
    set(ble_lib ble_max)
    set(ble_config_dir config_max)
endif ()

# Select the header before module compilation, not in the later image pre-build step.
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/blesw/src/export/${ble_config_dir}/ble_config.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/blesw/src/export/ble_config.h"
    COPYONLY
)

add_compile_options (
    -fno-unroll-loops
#    -Werror
    -Wunused
    -Wall
    -Wno-format
    -Wno-unused-function
    -g
    -Os
    -Wno-pointer-sign
    -u_printf_float
)

add_link_options(
    -fno-unroll-loops
#    -Werror
    -Wunused
    -Wuninitialized
    -Wall -Wno-format
    -Wno-unused-function
    -Wno-unused-variable
    -Wno-unused-but-set-variable
    -Wno-pointer-sign
    -u_printf_float
)

add_executable(${TARGET_EXE})

if (CONFIG_MBEDTLS_VERSION STREQUAL "2.17.0")
    include_directories(
        ${PROJECT_SOURCE_DIR}/ROM-EXPORT/mbedtls-2.17.0-rom/include
    )

    target_link_options(${TARGET_EXE}
        PUBLIC
        -Wl,--just-symbols=${PROJECT_SOURCE_DIR}/ROM-EXPORT/symbol/rom_symbol_m.gcc
    )
endif ()

add_custom_target(static_libs)

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/blesw/CMakeLists.txt" OR NOT CONFIG_STATIC_LIB_BUILDED)
    add_subdirectory(blesw)
else()
    msdk_agg_api(gd32vw55x_ble_api blesw/src/export blesw/src/export/${ble_config_dir})
endif()
add_subdirectory(ble)
add_subdirectory(FatFS)
add_subdirectory(lwip)
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/macsw/CMakeLists.txt" OR NOT CONFIG_STATIC_LIB_BUILDED)
    add_subdirectory(macsw)
else()
    msdk_agg_api(wifi_api macsw/export macsw/import)
endif()
add_subdirectory(mbedtls)
add_subdirectory(plf)
add_subdirectory(rtos)
add_subdirectory(util)
add_subdirectory(wifi_manager)
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/gdfunc/CMakeLists.txt" OR NOT CONFIG_STATIC_LIB_BUILDED)
    add_subdirectory(gdfunc)
else()
    message(STATUS "gdfunc source build unavailable; skipping source targets")
endif()
add_subdirectory(wpa_supplicant)

if (APP)
    add_subdirectory(${APP})
else()
    add_subdirectory(app)
endif()

set_target_properties(${TARGET_EXE}
    PROPERTIES
        SUFFIX ".elf"
        ARCHIVE_OUTPUT_DIRECTORY "${TARGET_PROJECT_DIR}/cmake/output/lib"
        LIBRARY_OUTPUT_DIRECTORY "${TARGET_PROJECT_DIR}/cmake/output/lib"
        RUNTIME_OUTPUT_DIRECTORY "${TARGET_PROJECT_DIR}/cmake/output/bin"
    )


target_add_scatter_file(${TARGET_EXE}
    ${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/env/gd32vw55x.ld
    )


target_link_directories(${TARGET_EXE}
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/lib
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/plf/riscv/NMSIS/Library/DSP/GCC
    )



get_target_property(MSDK_MODULE_PATHS MSDK_MODULES INTERFACE_LINK_LIBRARIES)

target_link_libraries(${TARGET_EXE}
    PRIVATE
        MSDK_CORE_API
        -Wl,--start-group
        wifi
        rf
        rftest
        wpas
        ${ble_lib}
        nmsis_dsp_rv32imafcbp
        m
        iperf3
        sntp
        tinyws
        ${MSDK_MODULE_PATHS}
        -Wl,--whole-archive riscv -Wl,--no-whole-archive
    -Wl,--end-group
    )

target_link_options(${TARGET_EXE}
    PUBLIC
    -Wl,-Map=${TARGET_PROJECT_DIR}/cmake/output/bin/${TARGET_EXE}.map
)

target_sources(${TARGET_EXE}
    PRIVATE
    _build_date.h
)

# pre-build and post-build scripts using batch file for windows and shell script for linux
if(${CMAKE_HOST_WIN32})
    add_custom_command(OUTPUT _build_date.h
        COMMAND ${TARGET_PROJECT_DIR}/image_prebuild.bat ${CROSS_COMPILE}- ${CMAKE_CURRENT_SOURCE_DIR}
    )
    add_custom_command(TARGET ${TARGET_EXE} POST_BUILD
        COMMAND  ${CMAKE_OBJDUMP} --source --all-headers --demangle --line-numbers --wide ${TARGET_EXE}.elf > ${TARGET_EXE}.lst
        COMMAND  ${CMAKE_OBJCOPY} -O ihex  ${TARGET_EXE}.elf  ${TARGET_EXE}.hex
        COMMAND  ${CMAKE_OBJCOPY} -O binary  ${TARGET_EXE}.elf  ${TARGET_EXE}.bin
        COMMAND  ${TARGET_PROJECT_DIR}/image_afterbuild.bat ${CROSS_COMPILE}- ECDSA256 CERT ${OPENOCD_DIR} ${PROJECT_SOURCE_DIR} ""
        WORKING_DIRECTORY "${TARGET_PROJECT_DIR}/cmake/output/bin"
        COMMENT "Building ${TARGET_EXE}"
    )
elseif(${CMAKE_HOST_UNIX})
    add_custom_command(OUTPUT _build_date.h
        COMMAND ${TARGET_PROJECT_DIR}/image_prebuild.sh ${CROSS_COMPILE}- ${CMAKE_CURRENT_SOURCE_DIR}
    )
    add_custom_command(TARGET ${TARGET_EXE} POST_BUILD
        COMMAND  cd ${TARGET_PROJECT_DIR}/cmake/output/bin && ${CMAKE_OBJDUMP} --source --all-headers --demangle --line-numbers --wide ${TARGET_EXE}.elf > ${TARGET_EXE}.lst
        COMMAND  cd ${TARGET_PROJECT_DIR}/cmake/output/bin && ${CMAKE_OBJCOPY} -O ihex  ${TARGET_EXE}.elf  ${TARGET_EXE}.hex
        COMMAND  cd ${TARGET_PROJECT_DIR}/cmake/output/bin && ${CMAKE_OBJCOPY} -O binary  ${TARGET_EXE}.elf  ${TARGET_EXE}.bin
        COMMAND  cd ${TARGET_PROJECT_DIR}/cmake/output/bin && ${TARGET_PROJECT_DIR}/image_afterbuild.sh  ${CROSS_COMPILE}- ECDSA256 CERT ${OPENOCD_DIR} ${PROJECT_SOURCE_DIR} \"\"
        COMMENT "Building ${TARGET_EXE}"
    )
else()
    message( FATAL_ERROR "only support Windows platform or Linux platform")
endif()

# pre-build and post-build scripts using python for both windows and linux
# find_package(Python3 COMPONENTS Interpreter REQUIRED)
# add_custom_command(OUTPUT _build_date.h
#     COMMAND ${Python3_EXECUTABLE} ${TARGET_PROJECT_DIR}/image_prebuild.py ${CROSS_COMPILE}- ${CMAKE_CURRENT_SOURCE_DIR}
# )
# add_custom_command(TARGET ${TARGET_EXE} POST_BUILD
#     COMMAND  ${CMAKE_OBJDUMP} --source --all-headers --demangle --line-numbers --wide ${TARGET_EXE}.elf > ${TARGET_EXE}.lst
#     COMMAND  ${CMAKE_OBJCOPY} -O ihex  ${TARGET_EXE}.elf  ${TARGET_EXE}.hex
#     COMMAND  ${Python3_EXECUTABLE} ${TARGET_PROJECT_DIR}/image_afterbuild.py ${CROSS_COMPILE}- ECDSA256 CERT ${OPENOCD_DIR} ${PROJECT_SOURCE_DIR}
#     WORKING_DIRECTORY "${TARGET_PROJECT_DIR}/cmake/output/bin"
#     COMMENT "Building ${TARGET_EXE}"
# )

message(STATUS "CMAKE_OBJDUMP path: ${CMAKE_OBJDUMP}")
message(STATUS "CMAKE_OBJCOPY path: ${CMAKE_OBJCOPY}")

