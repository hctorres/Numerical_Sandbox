cmake_minimum_required(VERSION 3.20)
project(NumericalSandbox)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

enable_testing()
find_package(GTest REQUIRED)

set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g")

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

add_subdirectory(utils)
add_subdirectory(geometry)
#add_subdirectory(mesh)
#add_subdirectory(field)
#add_subdirectory(graph)
#add_subdirectory(case)
#add_subdirectory(examples)