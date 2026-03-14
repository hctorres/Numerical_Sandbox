add_library(grid)
target_sources(grid 
    PUBLIC 
    FILE_SET CXX_MODULES FILES grid_point.cppm uniform_axis.cppm grid.cppm structured_grid.cppm cartesian_grid.cppm uniform_cartesian_grid.cppm
)
#target_sources(grid 
#    PUBLIC 
#    FILE_SET CXX_MODULES FILES grid_point.cppm  uniform_axis.cppm 
#)

add_gtest(grid_point_test.cpp grid)
add_gtest(uniform_axis_test.cpp grid)
add_gtest(uniform_cartesian_grid_test.cpp grid)