add_library(grid_point)
target_sources(grid_point 
    PUBLIC 
    FILE_SET CXX_MODULES FILES grid_point.cppm
)

add_gtest(grid_point_test.cpp grid_point)