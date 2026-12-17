cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

add_subdirectory(lib/pico-ds3231/lib ds3231)

pico_sdk_init()

set(NAME pico-explorer-clock)

project(${NAME} C CXX ASM)

# set(PICO_PLATFORM rp2350)
# set(PICO_BOARD pico2_w)

set(PICO_PLATFORM rp2040)
set(PICO_BOARD pico)

add_executable(${NAME}
    src/main.cpp
)

pico_set_program_name(${PROJECT_NAME} ${PROJECT_NAME})
pico_set_program_version(${PROJECT_NAME} "0.1")

set(PIMORONI_PICO_PATH /home/duhrer/Source/third-party/pimoroni-pico)
include(pimoroni_pico_import.cmake)

# Include required libraries
include(common/pimoroni_i2c)
include(common/pimoroni_bus)
include(libraries/pico_explorer/pico_explorer)
include(drivers/button/button)

target_link_libraries(
    ${PROJECT_NAME}
    pico_stdlib
    hardware_i2c
    pico-ds3231

    pico_explorer
    pico_graphics
    st7789
    button
    pico_bootsel_via_double_reset
)

# create map/bin/hex file etc.
pico_add_extra_outputs(${NAME})

# Set up files for the release packages
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/${NAME}.uf2
    ${CMAKE_CURRENT_LIST_DIR}/README.md
    DESTINATION .
)

set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
set(CPACK_GENERATOR "ZIP" "TGZ")
include(CPack)

# Disable USB serial and enable UART serial
pico_enable_stdio_usb(${PROJECT_NAME} 0)
pico_enable_stdio_uart(${PROJECT_NAME} 1)
