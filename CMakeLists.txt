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
set(sdkVersion 2.1.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.1.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(embarcatech_tinyml C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()



# Common CMake test switch
set(BUILD_TESTING OFF CACHE BOOL "Disable building tests" FORCE)

# These option names are used by pico-tflmicro in many versions; if a given
# variable is unknown it is simply ignored by CMake.
set(PICO_TFLMICRO_BUILD_TESTS OFF CACHE BOOL "Disable pico-tflmicro tests" FORCE)
set(PICO_TFLMICRO_BUILD_EXAMPLES OFF CACHE BOOL "Disable pico-tflmicro examples" FORCE)
set(PICO_TFLMICRO_BUILD_BENCHMARKS OFF CACHE BOOL "Disable pico-tflmicro benchmarks" FORCE)

# Add pico-tflmicro (vendored in ./pico-tflmicro)
add_subdirectory(pico-tflmicro pico-tflmicro-build EXCLUDE_FROM_ALL)

# Detect the correct pico-tflmicro library target name (varies by fork/version)
set(TFLM_TARGET "")
foreach(candidate IN ITEMS pico_tflmicro pico-tflmicro tflmicro pico_tflmicro_lib)
    if(TARGET ${candidate})
        set(TFLM_TARGET ${candidate})
        break()
    endif()
endforeach()

if(TFLM_TARGET STREQUAL "")
    message(FATAL_ERROR
        "Could not find a pico-tflmicro library target after add_subdirectory(). "
        "Expected one of: pico_tflmicro, pico-tflmicro, tflmicro, pico_tflmicro_lib."
    )
endif()

# Add executable. Default name is the project name, version 0.1

include_directories(${CMAKE_SOURCE_DIR}/lib)

file(GLOB_RECURSE SRC_FILES 
        "${CMAKE_SOURCE_DIR}/src/*.c"
        "${CMAKE_SOURCE_DIR}/src/*.cpp")

add_executable(
    ${PROJECT_NAME}  
    ${PROJECT_NAME}.c
    ${SRC_FILES} 
)

pico_set_program_name(embarcatech_tinyml "embarcatech_tinyml")
pico_set_program_version(embarcatech_tinyml "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(embarcatech_tinyml 0)
pico_enable_stdio_usb(embarcatech_tinyml 1)

# Add the standard library to the build
target_link_libraries(embarcatech_tinyml
        pico_stdlib)

# Add the standard include files to the build
target_include_directories(embarcatech_tinyml PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# Add any user requested libraries
target_link_libraries(embarcatech_tinyml
        hardware_i2c
        ${TFLM_TARGET}
        )

pico_add_extra_outputs(embarcatech_tinyml)

