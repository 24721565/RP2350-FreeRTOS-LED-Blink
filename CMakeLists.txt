# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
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
cmake_minimum_required(VERSION 3.15)

# The name of our project
set(PROJECT_NAME led-blink-freertos)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Set board to pico2 (RP2350) unless overridden
if(NOT PICO_BOARD)
    set(PICO_BOARD pico2)
endif()
message(STATUS "Building for Pico Board: ${PICO_BOARD}")

# Pull in Raspberry Pi Pico SDK
# The VS Code Raspberry Pi Pico extension sets PICO_SDK_PATH automatically.
# If building manually, set it via environment variable or cmake flag.
include(pico_sdk_import.cmake)

# Project declaration must come BEFORE pico_sdk_init()
project(${PROJECT_NAME} C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# --- FreeRTOS Setup ---

# The freertos_config target MUST be defined before FreeRTOS is included,
# because FreeRTOS's CMakeLists.txt checks for it at configure time.
add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(freertos_config INTERFACE PICO_BUILD=1)

# Check for FreeRTOS in multiple locations:
# 1. User-provided FREERTOS_KERNEL_PATH
# 2. Local lib/FreeRTOS-Kernel (if cloned with submodules)
# 3. Auto-download ZIPs into build directory (fast, no git needed)
if(NOT FREERTOS_KERNEL_PATH)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/lib/FreeRTOS-Kernel/tasks.c")
        set(FREERTOS_KERNEL_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lib/FreeRTOS-Kernel)
        message(STATUS "Using local FreeRTOS found at: ${FREERTOS_KERNEL_PATH}")
    else()
        message(STATUS "FreeRTOS not found locally. Downloading into build directory...")
        include(FetchContent)

        # Download FreeRTOS Kernel source (ZIP — fast, no git history)
        FetchContent_Declare(freertos_kernel
            URL https://github.com/FreeRTOS/FreeRTOS-Kernel/archive/refs/tags/V11.2.0.zip
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )

        # Download the Community-Supported-Ports (contains the RP2350 port)
        # Note: This repo has no version tags, only a main branch
        FetchContent_Declare(freertos_community_ports
            URL https://github.com/FreeRTOS/FreeRTOS-Kernel-Community-Supported-Ports/archive/refs/heads/main.zip
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )

        FetchContent_GetProperties(freertos_kernel)
        if(NOT freertos_kernel_POPULATED)
            FetchContent_Populate(freertos_kernel)
        endif()

        FetchContent_GetProperties(freertos_community_ports)
        if(NOT freertos_community_ports_POPULATED)
            FetchContent_Populate(freertos_community_ports)
        endif()

        set(FREERTOS_KERNEL_PATH ${freertos_kernel_SOURCE_DIR})

        # Place the community ports where FreeRTOS_Kernel_import.cmake expects them
        set(_COMMUNITY_PORTS_DST "${FREERTOS_KERNEL_PATH}/portable/ThirdParty/Community-Supported-Ports")
        if(NOT EXISTS "${_COMMUNITY_PORTS_DST}/GCC")
            message(STATUS "Copying Community-Supported-Ports into FreeRTOS kernel tree...")
            file(COPY "${freertos_community_ports_SOURCE_DIR}/" DESTINATION "${_COMMUNITY_PORTS_DST}")
        endif()
    endif()
else()
    message(STATUS "Using user-provided FREERTOS_KERNEL_PATH: ${FREERTOS_KERNEL_PATH}")
endif()

# Import the FreeRTOS kernel for RP2350 using the port-specific import script
include(FreeRTOS_Kernel_import.cmake)

# Ensure the Kernel library sees the PICO_BUILD definition
target_compile_definitions(FreeRTOS-Kernel INTERFACE PICO_BUILD=1)

# --- End FreeRTOS Setup ---

set(TARGET_NAME ${PROJECT_NAME})

add_executable(${TARGET_NAME}
    src/main.c
)

target_compile_definitions(${TARGET_NAME} PRIVATE
    PICO_BUILD=1
)

target_link_libraries(${TARGET_NAME} PRIVATE
    pico_stdlib
    hardware_gpio

    freertos_config
    FreeRTOS-Kernel
    FreeRTOS-Kernel-Heap3
)

pico_add_extra_outputs(${TARGET_NAME})

# Disable UART StdIO
pico_enable_stdio_uart(${TARGET_NAME} 0)

# Enable USB StdIO (for Serial Monitor via USB)
pico_enable_stdio_usb(${TARGET_NAME} 1)
