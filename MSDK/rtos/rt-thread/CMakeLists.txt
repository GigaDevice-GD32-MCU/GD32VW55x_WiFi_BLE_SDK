
cmake_minimum_required(VERSION 3.15)

add_library(rtthread)

target_compile_options(rtthread
    PRIVATE
        -w
)

target_sources(rtthread
    PRIVATE
        src/clock.c
        src/components.c
        src/cpu_up.c
        src/defunct.c
        src/idle.c
        src/ipc.c
        src/irq.c
        src/kservice.c
        src/mem.c
        src/memheap.c
        src/mempool.c
        src/object.c
        src/scheduler_comm.c
        src/scheduler_up.c
        src/signal.c
        src/slab.c
        src/thread.c
        src/timer.c
        src/klibc/kerrno.c
        src/klibc/kstdio.c
        src/klibc/kstring.c
        src/klibc/rt_vsnprintf_tiny.c
        src/klibc/rt_vsscanf.c
)

target_sources(rtthread
    PRIVATE
        components/drivers/core/device.c
        components/drivers/pm/pm.c
        components/drivers/pm/drv_pm.c
        libcpu/risc-v/common/atomic_riscv.c
        libcpu/risc-v/common/cpuport.c
        libcpu/risc-v/common/context_gcc.S
        bsp/gd32vw55x/board.c
)

set(RTTHREAD_INCLUDE_REL_PATHS
    include
    bsp/gd32vw55x
    libcpu/risc-v/common
    components/drivers/include
)

msdk_agg_api(rtthread_api ${RTTHREAD_INCLUDE_REL_PATHS})

target_link_libraries(rtthread
    rtthread_api
    wifi_mgmt_api
    rtos_api
    riscv_api
    util_api
    bsp_api
)

msdk_agg_module(rtthread)
