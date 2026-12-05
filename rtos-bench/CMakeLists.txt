cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico2)
include(pico_sdk_import.cmake)

project(rtos_bench C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

include(FreeRTOS_Kernel_import.cmake)

add_executable(bench src/main.c)
target_include_directories(bench PRIVATE ${CMAKE_CURRENT_LIST_DIR}/config ${CMAKE_CURRENT_LIST_DIR}/src)
target_link_libraries(bench PRIVATE
    pico_stdlib hardware_resets hardware_clocks
    FreeRTOS-Kernel FreeRTOS-Kernel-Heap4)
pico_enable_stdio_usb(bench 1)
pico_enable_stdio_uart(bench 0)
pico_add_extra_outputs(bench)

add_custom_target(flash
    COMMAND picotool load -f -x $<TARGET_FILE_DIR:bench>/bench.uf2
    DEPENDS bench
    USES_TERMINAL)
