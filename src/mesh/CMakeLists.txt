
add_gtest(uniform_axis_test.cpp)
target_include_directories(uniform_axis_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_gtest(mesh_test.cpp domain_geometry geometry)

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