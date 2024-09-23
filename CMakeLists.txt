# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NEVER EDIT THE NEXT LINES for Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 1.5.0)
set(toolchainVersion 13_2_Rel1)
set(picotoolVersion 2.0.0)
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
  pot_over_bluetooth pot_over_bluetooth.cpp M_callback_button.cpp M_uart.cpp M_connection.cpp M_potentiometer.cpp
)

pico_set_program_name(pot_over_bluetooth "pot_over_bluetooth")
pico_set_program_version(pot_over_bluetooth "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(pot_over_bluetooth 1)
pico_enable_stdio_usb(pot_over_bluetooth 0)

# Add the standard library to the build
target_link_libraries(pot_over_bluetooth
        pico_stdlib hardware_adc)

# Add the standard include files to the build
target_include_directories(pot_over_bluetooth PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}
  ${CMAKE_CURRENT_LIST_DIR}/.. # for our common lwipopts or any other standard includes, if required
)

pico_add_extra_outputs(pot_over_bluetooth)

