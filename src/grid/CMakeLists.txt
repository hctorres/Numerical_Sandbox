add_library(grid)
target_sources(grid
    PUBLIC
    FILE_SET CXX_MODULES FILES grid_point.cppm uniform_axis.cppm grid.cppm axis_topology.cppm structured_grid.cppm cartesian_grid.cppm uniform_cartesian_grid.cppm
)
# structured_grid delegates its multi-index -> flat encode to
# std::layout_right::mapping so grid indices and Field buffer offsets share one
# layout definition.
target_link_libraries(grid PUBLIC mdspan::mdspan)
set_strict_target_flags(grid)

add_library(grid_io)
target_sources(grid_io
    PUBLIC
    FILE_SET CXX_MODULES FILES grid_io.cppm
)
target_link_libraries(grid_io PUBLIC grid hdf5_helpers)
set_strict_target_flags(grid_io)

add_gtest(grid_point_test.cpp grid)
add_gtest(uniform_axis_test.cpp grid)
add_gtest(uniform_cartesian_grid_test.cpp grid)
add_gtest(grid_io_test.cpp grid_io)