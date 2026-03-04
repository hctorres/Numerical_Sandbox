add_library(grid_point)
target_sources(grid_point 
    PUBLIC 
    FILE_SET CXX_MODULES FILES grid_point.cppm
)

add_library(uniform_axis)
target_sources(uniform_axis 
    PUBLIC 
    FILE_SET CXX_MODULES FILES uniform_axis.cppm
)

add_gtest(grid_point_test.cpp grid_point)
add_gtest(uniform_axis_test.cpp uniform_axis)