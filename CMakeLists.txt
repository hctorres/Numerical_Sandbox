cmake_minimum_required(VERSION 3.20)
project(NumericalSandbox)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
#set(CMAKE_CXX_COMPILER mpicxx)

add_subdirectory(utils)
add_subdirectory(mesh)
#add_subdirectory(examples)

find_package(GTest REQUIRED)

enable_testing()

add_executable(
  hello_test
  hello_test.cc
)
target_link_libraries(
  hello_test
  GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(hello_test)
