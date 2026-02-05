add_executable(cartesian_geometry_test cartesian_geometry_test.cpp)
target_link_libraries(
  cartesian_geometry_test
  GTest::gtest_main
  geometry
)
gtest_discover_tests(cartesian_geometry_test)