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
find_package(HDF5 REQUIRED COMPONENTS C)
find_package(mdspan REQUIRED)

#find_package(OpenMP REQUIRED)
#get_property(all_targets GLOBAL PROPERTY TARGETS)
#foreach(target IN LISTS all_targets)
#    # Optionally filter out imported or interface targets
#    if(NOT TARGET ${target} OR TARGET ${target} AND NOT (IMPORTED OR INTERFACE))
#        target_link_libraries(${target} PRIVATE OpenMP::OpenMP_CXX)
#    endif()
#endforeach()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(gtest_helpers)
include(cmake_helpers)

add_subdirectory(src)