add_library(mesh)
target_sources(mesh 
    PUBLIC 
    FILE_SET CXX_MODULES FILES mesh.cppm structured_mesh.cppm cartesian_mesh.cppm uniform_cartesian_mesh.cppm
)
target_link_libraries(mesh PUBLIC grid)
set_strict_target_flags(mesh)

add_gtest(uniform_cartesian_mesh_test.cpp mesh grid)

#add_gtest(mesh_test.cpp mesh domain_geometry grid)
#
#add_library(Mesh 
#            cartesian_axis.h
#            cartesian_axis.cc
#            structured_mesh.h
#            structured_mesh.cc
#            )
#target_include_directories(Mesh PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
#target_include_directories(Mesh PRIVATE "${PROJECT_SOURCE_DIR}/utils")
#target_include_directories(Mesh PUBLIC "${PROJECT_SOURCE_DIR}/field")
#
#find_package(HDF5 REQUIRED COMPONENTS C)
#
#target_include_directories(Mesh PRIVATE HDF5::HDF5)
#target_link_libraries(Mesh PRIVATE HDF5::HDF5)
#
############################
#
#add_executable(
#  cartesian_axis_test
#  cartesian_axis_test.cc
#  cartesian_axis.h
#  cartesian_axis.cc
#)
#
#target_link_libraries(
#  cartesian_axis_test
#  GTest::gtest_main
#)
#
#gtest_discover_tests(cartesian_axis_test)
#
############################
#
#add_executable(
#  structured_mesh_test
#  structured_mesh_test.cc
#)
#target_link_libraries(
#  structured_mesh_test
#  GTest::gtest_main
#  Mesh
#)
#
#target_include_directories(structured_mesh_test PUBLIC "${PROJECT_SOURCE_DIR}/field")
#
#gtest_discover_tests(structured_mesh_test)