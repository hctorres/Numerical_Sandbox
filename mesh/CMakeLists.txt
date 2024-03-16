find_package(GTest REQUIRED)

enable_testing()

add_executable(
  cartesian_axis_test
  cartesian_axis_test.cc
  cartesian_axis.h
  cartesian_axis.cc
)

target_link_libraries(
  cartesian_axis_test
  GTest::gtest_main
)

target_include_directories(cartesian_axis_test PRIVATE .)

include(GoogleTest)
gtest_discover_tests(cartesian_axis_test)