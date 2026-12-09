cmake_minimum_required(VERSION 3.27)

option(BUILD_SHARED_LIBS "Build using object libraries" 0)

# Required for McuLib, to know the target system
set(
  MCULIB_TARGET MCUXPRESSO CACHE STRING
  "Select McuLib target: RP2040, MCUXPRESSO or ESP32"
)

if(NOT DEFINED ENV{TOOLCHAIN_PATH} OR "$ENV{TOOLCHAIN_PATH}" STREQUAL "")
    message(FATAL_ERROR "TOOLCHAIN_PATH environment variable is not set. Have your run the environment script to set it?")
endif()

if (CMAKE_BUILD_TYPE STREQUAL "gcov")
  message(STATUS "gcov build type")
endif()
if (CMAKE_BUILD_TYPE STREQUAL "gprof")
  message(STATUS "gprof build type")
endif()

# Optional: print out extra messages to see what is going on. Comment it to have less verbose messages
#set(CMAKE_VERBOSE_MAKEFILE ON)

# Set variables for project directory and SDK
set(PROJECT_ROOT_DIR  "${CMAKE_CURRENT_SOURCE_DIR}")
set(MCULIB_DIR        "${PROJECT_ROOT_DIR}/McuLib")
set(SDK_DIR           "${PROJECT_ROOT_DIR}/sdk")
set(BUILD_DIR         "${PROJECT_ROOT_DIR}/build")
set(BOARD_DIR         "${PROJECT_ROOT_DIR}/board")

# Path to toolchain file. This one has to be before 'project()' below
set(CMAKE_TOOLCHAIN_FILE ${CMAKE_SOURCE_DIR}/arm-none-eabi-gcc.cmake)

# Setup project name
# set project name which is used as CMake target too
set(PROJECT_NAME  "epp-lpc804")
project(${PROJECT_NAME})

set(EXECUTABLE ${PROJECT_NAME}.elf)
set(EXECUTABLE_OUTPUT_PATH ${BUILD_DIR}/${CMAKE_BUILD_TYPE})
set(LINKER_FILE "${BOARD_DIR}/linker.ld")

enable_language(C ASM)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Build the executable based on the source files
add_executable(${PROJECT_NAME} ${SRC_FILES})

set_target_properties(${PROJECT_NAME} PROPERTIES
    SUFFIX ".elf"
)
target_compile_options(${PROJECT_NAME} PRIVATE
    -include
    "${PROJECT_ROOT_DIR}/src/IncludeMcuLibConfig.h"
)

# set global compiler options, which includes board/SDK related paths for the McuLib
add_compile_options( # these options are *not* used for sources maintained by the SDK, but for example for the McuLib 
  -include "${PROJECT_ROOT_DIR}/src/IncludeMcuLibConfig.h"
  -I${SDK_DIR}/device
)

set(PROJECT_DEFINES
  -DCPU_LPC804M101JDH20 
  -DSDK_OS_BAREMETAL
  -DSDK_DEBUGCONSOLE=0
  -DCR_INTEGER_PRINTF
  -DPRINTF_FLOAT_ENABLE=0
  -DSERIAL_PORT_TYPE_UART=0
  -D__MCUXPRESSO
  -D__USE_CMSIS
  -D__NEWLIB__
)

if (CMAKE_BUILD_TYPE STREQUAL "debug")
  list(APPEND PROJECT_DEFINES -DDEBUG)
endif()

if (CMAKE_BUILD_TYPE STREQUAL "release")
  list(APPEND PROJECT_DEFINES -DNDEBUG)
endif()

if (CMAKE_BUILD_TYPE STREQUAL "gcov")
  list(APPEND PROJECT_DEFINES -DPL_CONFIG_USE_GCOV=1)
endif()

if (CMAKE_BUILD_TYPE STREQUAL "gprof")
  list(APPEND PROJECT_DEFINES -DPL_CONFIG_USE_GPROF=1)
endif()

# List of compiler defines, prefix with -D compiler option. Copy from the project settings
add_compile_options(
  ${PROJECT_DEFINES}
  -include "${PROJECT_ROOT_DIR}/src/IncludeMcuLibConfig.h"
  $<$<NOT:$<CONFIG:Release>>:-O0> # -O0 nur ohne Release: sonst ueberschreibt es -Os aus CMAKE_C_FLAGS_RELEASE (Messprotokoll B2, L06)
  -fno-common
  -g3
  -Wall

  -ffunction-sections 
  -fdata-sections 

  -ffreestanding 
  -fno-builtin 
  -fmerge-constants 
  -mcpu=cortex-m0plus
  -mthumb
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
  ${PROJECT_DEFINES}
)

# Linker options
target_link_options(${PROJECT_NAME} PRIVATE
  -T "${LINKER_FILE}"
)

# McuLib to find our local header files
include_directories(${PROJECT_ROOT_DIR}/src)
include_directories(${PROJECT_ROOT_DIR}/sdk/drivers)
include_directories(${SDK_DIR}/device)
include_directories(${SDK_DIR}/CMSIS)
include_directories(${BOARD_DIR}) 

add_subdirectory(./src                  src)
add_subdirectory(${BOARD_DIR}           board)
add_subdirectory(${SDK_DIR}             sdk)
add_subdirectory(${MCULIB_DIR}          McuLib)
add_subdirectory(${MCULIB_DIR}/rdimon   rdimon)

if (CMAKE_BUILD_TYPE STREQUAL "gcov")
  add_subdirectory(./gcov                 gcov)
endif()

if (CMAKE_BUILD_TYPE STREQUAL "gprof")
  add_subdirectory(./gprof                gprof)
endif()

target_link_libraries(
  ${PROJECT_NAME}
  srcLib
  sdkLib
  boardLib
  McuLib
#  common
  rdimonLib # file I/O with semihosting
)

if (CMAKE_BUILD_TYPE STREQUAL "gcov")
  target_link_libraries(
    ${PROJECT_NAME}
    gcovLib   # gcov wrapper library
    #gcov
    embeddedGcovLib
  )
endif()

if (CMAKE_BUILD_TYPE STREQUAL "gprof")
  target_link_libraries(
    ${PROJECT_NAME}
    gprofLib  # profiler wrapper library
  )
endif()

# Optional: Print executable size as part of the post build process
add_custom_command(TARGET ${PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_SIZE_UTIL} ${EXECUTABLE_OUTPUT_PATH}/${EXECUTABLE}
)

# Optional: Create hex, bin and S-Record files after the build
add_custom_command(TARGET ${PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} -O srec --srec-len=64 "${EXECUTABLE_OUTPUT_PATH}/${EXECUTABLE}" "${EXECUTABLE_OUTPUT_PATH}/${PROJECT_NAME}.s19"
  COMMAND ${CMAKE_OBJCOPY} -O ihex "${EXECUTABLE_OUTPUT_PATH}/${EXECUTABLE}" "${EXECUTABLE_OUTPUT_PATH}/${PROJECT_NAME}.hex"
  COMMAND ${CMAKE_OBJCOPY} -O binary "${EXECUTABLE_OUTPUT_PATH}/${EXECUTABLE}" "${EXECUTABLE_OUTPUT_PATH}/${PROJECT_NAME}.bin" 
)
