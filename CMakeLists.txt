# Include general CMake helper functions
cmake_minimum_required(VERSION 3.31)
project(NumericalSandbox LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)


if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
  message(STATUS "CMAKE_BUILD_TYPE not set. Defaulting to Debug.")
endif()

enable_testing()
find_package(GTest REQUIRED)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(gtest_helpers)

include(cmake_helpers)

add_subdirectory(src)