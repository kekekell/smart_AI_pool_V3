cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME smart_AI_pool_V3)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM, C and C++ languages
enable_language(C CXX ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Add touchgfx generated sources and libraries
add_subdirectory(cmake/touchgfx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
   ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/OLED.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/serial.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/MPU6050.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/TDS.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/DS18B20.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/TS-300B.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/delay.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/LED.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/LTDC.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/lcd_fonts.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/sdram.c        
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/tough_800x480.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/touch_iic.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/Beef.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/save_config.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/ph.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/yf-s401.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/sccb.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/dcmi_ov2640.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/yewei.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/Bsp.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/kalman_filter.c
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/sd_storage.c
    ${CMAKE_CURRENT_SOURCE_DIR}/AI_contorl/AI_main.c
    ${CMAKE_CURRENT_SOURCE_DIR}/AI_contorl/model_quant.tflite-STM32H750B-DK-code/network.c
    ${CMAKE_CURRENT_SOURCE_DIR}/AI_contorl/model_quant.tflite-STM32H750B-DK-code/network_data.c
    
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Inc
  ${CMAKE_CURRENT_SOURCE_DIR}/AI_contorl
  ${CMAKE_CURRENT_SOURCE_DIR}/AI_contorl/model_quant.tflite-STM32H750B-DK-code
  ${CMAKE_CURRENT_SOURCE_DIR}/AI_contorl/model_quant.tflite-STM32H750B-DK-code/Inc
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx
    ${CMAKE_CURRENT_SOURCE_DIR}/AI_contorl/model_quant.tflite-STM32H750B-DK-code/Lib/NetworkRuntime1200_CM7_GCC.a
    ${CMAKE_CURRENT_SOURCE_DIR}/HARDWORK/Src/libneai.a
)
