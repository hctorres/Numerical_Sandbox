add_library(differential_operators)
target_sources(differential_operators
    PUBLIC
    FILE_SET CXX_MODULES FILES differential_operators.cppm
)
target_link_libraries(differential_operators PUBLIC field)
set_strict_target_flags(differential_operators)

add_library(finite_difference)
target_sources(finite_difference
    PUBLIC
    FILE_SET CXX_MODULES FILES finite_difference.cppm
)
target_link_libraries(finite_difference PUBLIC field grid)
set_strict_target_flags(finite_difference)

add_gtest(finite_difference_test.cpp finite_difference differential_operators verification)
add_gtest(differential_operators_test.cpp differential_operators finite_difference)
