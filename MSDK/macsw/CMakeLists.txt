cmake_minimum_required(VERSION 3.15)

set(GD32VW55X_WIFI_INCLUDE_REL_PATHS
    export
    import
)
msdk_agg_api(wifi_api ${GD32VW55X_WIFI_INCLUDE_REL_PATHS})


if (NOT CONFIG_STATIC_LIB_BUILDED)
    add_library(wifi STATIC)
    file(GLOB_RECURSE SRC_WIFI_DRIVER  ${CMAKE_CURRENT_SOURCE_DIR}/*.c)

    MACRO(HEADER_DIRECTORIES return_list)
        FILE(GLOB_RECURSE new_list ${CMAKE_CURRENT_SOURCE_DIR}/*.h)
        SET(dir_list "")
        FOREACH(file_path ${new_list})
            GET_FILENAME_COMPONENT(dir_path ${file_path} PATH)
            SET(dir_list ${dir_list} ${dir_path})
        ENDFOREACH()
        LIST(REMOVE_DUPLICATES dir_list)
        SET(${return_list} ${dir_list})
    ENDMACRO()

    HEADER_DIRECTORIES(header_list)

    target_sources(wifi
        PRIVATE
            ${SRC_WIFI_DRIVER}
    )

    target_include_directories(wifi
        PRIVATE
            ${header_list}
    )

    target_sources(wifi
        PRIVATE
            _wifi_version.h
    )

    add_custom_command(OUTPUT _wifi_version.h
        COMMAND ${PROJECT_SOURCE_DIR}/NSPE/Project/WIFI_IOT/wifi_version.bat ${PROJECT_SOURCE_DIR}/NSPE
    )

    add_custom_command(TARGET wifi POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:wifi> ${PROJECT_SOURCE_DIR}/NSPE/WIFI_IOT/lib/GCC/libgd32w51x_wifi.a
    )
endif()

add_library(wifi_static STATIC EXCLUDE_FROM_ALL)
set_property(TARGET wifi_static PROPERTY INCLUDE_DIRECTORIES "")

target_sources(wifi_static PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/bfr/bfr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/chan/chan.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/gdwifi/coex.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/gdwifi/gdwifi.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/hal/hal_desc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/hal/hal_dm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/hal/hal_dma.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/hal/hal_efuse.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/hal/hal_machw.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/hal/hal_mib.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/hal/hal_phy.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/hal/hal_watchdog.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/intc/intc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/la/la_mem_mac.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/mm/mm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/mm/mm_bcn.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/mm/mm_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/mm/mm_timer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/p2p/p2p.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/priv/priv_req.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/ps/ps.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/rd/rd.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/rx/rxl/rxl_cntrl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/rx/rxl/v20/rxl_hwdesc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/scan/scan.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/scan/scan_shared.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/scan/scan_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/sta/sta_mgmt.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/sysctrl/sysctrl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/td/td.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tdls/tdls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tdls/tdls_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tpc/tpc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx/tx_swdesc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx/txl/txl_agg.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx/txl/txl_buffer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx/txl/txl_buffer_shared.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx/txl/txl_cfm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx/txl/txl_cntrl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx/txl/txl_frame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx/txl/txl_frame_shared.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx/txl/txl_he.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/uf/uf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/vif/vif_mgmt.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/macif/src/macif_cntrl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/macif/src/macif_ctl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/macif/src/macif_kmsg.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/macif/src/macif_misc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/macif/src/macif_rx.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/macif/src/macif_setting.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/macif/src/macif_tx.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/macif/src/macif_vif.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/apm/apm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/apm/apm_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/bam/bam.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/bam/bam_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/ftm/ftm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/ftm/ftm_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/hsu/hsu.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/llc/llc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/mac_ie/mac.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/mac_ie/mac_ie.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/me/me.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/me/me_mgmtframe.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/me/me_mic.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/me/me_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/me/me_utils.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/mfp/mfp.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/mfp/mfp_bip.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/rc/rc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/rm/rm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/rm/rm_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/rxu/rxu_cntrl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/scanu/scanu.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/scanu/scanu_shared.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/scanu/scanu_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/sm/sm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/sm/sm_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/twt/twt.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/twt/twt_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/txu/txu_cntrl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/common/src/co_dlist.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/common/src/co_list.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/common/src/co_math.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/common/src/co_pool.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/common/src/co_ring.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/dbg/src/dbg.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/dbg/src/dbg_assert.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/dbg/src/dbg_profiling.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/dbg/src/dbg_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/dbg/src/mac_print.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/dbg/src/trace.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/ke/src/ke_env.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/ke/src/ke_event.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/ke/src/ke_mem.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/ke/src/ke_msg.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/ke/src/ke_queue.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/ke/src/ke_task.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/ke/src/ke_timer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/rtos/src/mac_tasks.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/rtos/src/rtos_api.c"
)

target_include_directories(wifi_static PRIVATE
    "${PROJECT_SOURCE_DIR}/config"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/gdwifi"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/rx"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/mm"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/chan"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tdls"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/p2p"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/ps"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/sta"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/scan"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/vif"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tx/txl"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/rx/rxl"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/hal"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/rd"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/uf"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/td"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/tpc"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/bfr"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/priv"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/sysctrl"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/intc"
    "${CMAKE_CURRENT_SOURCE_DIR}/lmac/src/la"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/scanu"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/rxu"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/me"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/sm"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/llc"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/bam"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/mfp"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/rc"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/hsu"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/rm"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/twt"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/ftm"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/txu"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/apm"
    "${CMAKE_CURRENT_SOURCE_DIR}/umac/src/mac_ie"
    "${CMAKE_CURRENT_SOURCE_DIR}/macif/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/ke/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/common/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/dbg/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/modules/rtos/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/export"
    "${CMAKE_CURRENT_SOURCE_DIR}/import"
    "${CMAKE_CURRENT_SOURCE_DIR}/config"
    "${PROJECT_SOURCE_DIR}/MSDK/util/include"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/src"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/arch"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/arch/boot"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/arch/ll"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/riscv/arch/compiler"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/src/reg"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/src/rf"
    "${PROJECT_SOURCE_DIR}/MSDK/plf/src/time"
)

target_compile_definitions(wifi_static PRIVATE
    "CFG_RTOS"
)

target_compile_options(wifi_static PRIVATE
    -Os
    -g
    -fsigned-char
    -ffunction-sections
    -fdata-sections
    -fno-common
)

set_target_properties(wifi_static PROPERTIES
    OUTPUT_NAME "wifi"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/static_libs"
)

add_dependencies(static_libs wifi_static)
