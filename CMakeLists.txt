# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.0)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.0)
include(${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

if (PICO_SDK_VERSION_STRING VERSION_LESS "1.4.0")
  message(FATAL_ERROR "Raspberry Pi Pico SDK version 1.4.0 (or later) required. Your version is ${PICO_SDK_VERSION_STRING}")
endif()

project(pot_over_bluetooth C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(
  pot_over_bluetooth pot_over_bluetooth.cpp M_uart.cpp M_connection.cpp M_potentiometer.cpp jdy08.cpp
)

pico_set_program_name(pot_over_bluetooth "pot_over_bluetooth")
pico_set_program_version(pot_over_bluetooth "0.1")

# Modify the below lines to enable/disable output over UART/USB.
# The Seeed XIAO RP2040 only exposes one full-duplex UART pin pair (GPIO0/1),
# and that pair is claimed by the JDY-08 link on that board, so it gets no
# stdio backend at all.
if(PICO_BOARD STREQUAL "seeed_xiao_rp2040")
  pico_enable_stdio_uart(pot_over_bluetooth 0)
  pico_enable_stdio_usb(pot_over_bluetooth 0)
else()
  pico_enable_stdio_uart(pot_over_bluetooth 1)
  pico_enable_stdio_usb(pot_over_bluetooth 0)
endif()

# Add the standard library to the build
target_link_libraries(pot_over_bluetooth
        pico_stdlib hardware_adc)

# Add the standard include files to the build
target_include_directories(pot_over_bluetooth PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}
)

pico_add_extra_outputs(pot_over_bluetooth)

