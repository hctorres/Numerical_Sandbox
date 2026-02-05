# Create a geometry library that we can use in other parts of the project
add_library(geometry INTERFACE)
target_include_directories(geometry INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

add_gtest(vertex_test.cpp geometry)
add_gtest(line_test.cpp geometry)
add_gtest(rectangle_test.cpp geometry)

#############################
#
#add_executable(
#  rectangle_test
#  rectangle_test.cc
#  rectangle.h
#)
#
#target_link_libraries(
#  rectangle_test
#  GTest::gtest_main
#)
#
#gtest_discover_tests(rectangle_test)