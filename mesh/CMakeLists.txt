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

#target_include_directories(cartesian_axis_test PRIVATE .)


add_executable(
  structured_mesh_test
  structured_mesh_test.cc
  structured_mesh.h
  structured_mesh.cc
  cartesian_axis.h
  cartesian_axis.cc
)

target_include_directories(structured_mesh_test PRIVATE ../utils)

target_link_libraries(
  structured_mesh_test
  GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(cartesian_axis_test)
gtest_discover_tests(structured_mesh_test)