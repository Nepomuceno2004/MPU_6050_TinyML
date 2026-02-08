if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
cmake_minimum_required(VERSION 3.13)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(PICO_BOARD pico_w CACHE STRING "Board type")
include(pico_sdk_import.cmake)
project(MPU_6050_TinyML C CXX ASM)
pico_sdk_init()

add_subdirectory(lib/pico-tflmicro EXCLUDE_FROM_ALL)

add_executable(MPU_6050_TinyML
    MPU_6050_TinyML.c
    tflm_wrapper.cpp
    tflm_wrapper.h
    mpu_mlp_float.h
)

pico_set_program_name(MPU_6050_TinyML "MPU_6050_TinyML")
pico_set_program_version(MPU_6050_TinyML "0.1")

pico_enable_stdio_uart(MPU_6050_TinyML 0)
pico_enable_stdio_usb(MPU_6050_TinyML 1)

target_link_libraries(MPU_6050_TinyML
    pico_stdlib
    hardware_sync
    pico-tflmicro
)

target_include_directories(MPU_6050_TinyML PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)

pico_add_extra_outputs(MPU_6050_TinyML)

