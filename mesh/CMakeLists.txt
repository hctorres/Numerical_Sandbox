find_package(GTest REQUIRED)
enable_testing()

add_library(Mesh cartesian_axis.h cartesian_axis.cc structured_mesh.h structured_mesh.cc)
target_include_directories(Mesh PUBLIC .)
target_include_directories(Mesh PRIVATE "${PROJECT_SOURCE_DIR}/utils")
target_include_directories(Mesh PUBLIC "${PROJECT_SOURCE_DIR}/field")

find_package(HDF5 REQUIRED COMPONENTS C)
target_include_directories(Mesh PRIVATE HDF5::HDF5)
target_link_libraries(Mesh
                      PRIVATE HDF5::HDF5
                      PUBLIC Field)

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

add_executable(
  structured_mesh_test
  structured_mesh_test.cc
  structured_mesh.h
  structured_mesh.cc
  cartesian_axis.h
  cartesian_axis.cc
)

target_include_directories(structured_mesh_test PRIVATE ".")
target_include_directories(structured_mesh_test PRIVATE "${PROJECT_SOURCE_DIR}/utils")
target_include_directories(structured_mesh_test PUBLIC "${PROJECT_SOURCE_DIR}/field")
target_include_directories(structured_mesh_test PRIVATE HDF5::HDF5)

target_link_libraries(
  structured_mesh_test
  GTest::gtest_main
  HDF5::HDF5
  Field
)

include(GoogleTest)
gtest_discover_tests(cartesian_axis_test)
gtest_discover_tests(structured_mesh_test)