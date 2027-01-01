cmake_minimum_required(VERSION 3.25)

project(
  Slipstream
  VERSION 0.0.1
  DESCRIPTION
    "High performance trading engine with volume weighted benchmarking"
  LANGUAGES CXX)

# --------------------------------------------------
# Language configuration
# --------------------------------------------------

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable compile_commands.json for clangd and tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --------------------------------------------------
# Build options
# --------------------------------------------------

option(BUILD_TESTS "Build unit and integration tests" ON)
option(BUILD_BENCHMARKS "Build performance benchmarks" ON)

option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)

# --------------------------------------------------
# Compiler warnings
# --------------------------------------------------

# Activate the DEBUG define if this is a debug build
set(IS_DEBUG_BUILD CMAKE_BUILD_TYPE STREQUAL "Debug")
if(${IS_DEBUG_BUILD})
  message(STATUS "debug build detected; DEBUG definition activated;")
  add_compile_definitions(DEBUG)
endif()

add_library(project_options INTERFACE)

target_compile_options(
  project_options
  INTERFACE $<$<CXX_COMPILER_ID:GNU,Clang>:
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wshadow
            -Wnon-virtual-dtor
            >)
# --------------------------------------------------
# Sanitizers
# --------------------------------------------------

if(ENABLE_ASAN AND ENABLE_TSAN)
  message(FATAL_ERROR "ASan and TSan cannot be enabled together")
endif()

if(ENABLE_TSAN AND ENABLE_UBSAN)
  message(FATAL_ERROR "TSan must be built separately")
endif()

if(ENABLE_ASAN
   OR ENABLE_UBSAN
   OR ENABLE_TSAN)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    message(FATAL_ERROR "Sanitizers require GCC or Clang")
  endif()

  set(SANITIZER_FLAGS "")

  if(ENABLE_ASAN)
    list(APPEND SANITIZER_FLAGS address)
  endif()

  if(ENABLE_UBSAN)
    list(APPEND SANITIZER_FLAGS undefined)
  endif()

  if(ENABLE_TSAN)
    list(APPEND SANITIZER_FLAGS thread)
  endif()

  list(JOIN SANITIZER_FLAGS "," SANITIZER_LIST)

  target_compile_options(project_options INTERFACE -fsanitize=${SANITIZER_LIST}
                                                   -fno-omit-frame-pointer)

  target_link_options(project_options INTERFACE -fsanitize=${SANITIZER_LIST})
endif()

# --------------------------------------------------
# Subdirectories
# --------------------------------------------------

# # Vendor libraries

# CLI11
set(CLI11_PRECOMPILED CACHE BOOL "ON" FORCE)
add_subdirectory(vendor/CLI11)
# fmt
add_subdirectory(vendor/fmt)
# spdlog
set(SPDLOG_FMT_EXTERNAL CACHE BOOL "ON" FORCE)
add_subdirectory(vendor/spdlog)

# # Mine
add_subdirectory(libs)
add_subdirectory(src)

if(BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()
