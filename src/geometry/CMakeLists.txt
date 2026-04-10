add_library(geometry)
target_sources(geometry
    PUBLIC
    FILE_SET CXX_MODULES FILES
        vertex.cppm
        line.cppm
        rectangle.cppm
        rectangular_prism.cppm
)
set_strict_target_flags(geometry)

add_gtest(vertex_test.cpp geometry)
add_gtest(line_test.cpp geometry)
add_gtest(rectangle_test.cpp geometry)
