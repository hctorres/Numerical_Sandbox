add_library(grid INTERFACE)
target_include_directories(grid INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

add_gtest(grid_point_test.cpp grid)
add_gtest(uniform_axis_test.cpp grid)
add_gtest(uniform_cartesian_grid_test.cpp grid)

