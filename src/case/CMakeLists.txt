add_library(Case 
            case.h
            case.cc
            )
target_include_directories(Case PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(Case PUBLIC "${PROJECT_SOURCE_DIR}/field")

find_package(HDF5 REQUIRED COMPONENTS C)

set_strict_target_flags(Case)

target_include_directories(Case PRIVATE HDF5::HDF5)
target_link_libraries(Case 
                      PRIVATE HDF5::HDF5
                      PRIVATE Mesh)

###########################

add_executable(
  case_test
  case_test.cc
  case.h
  case.cc
)

target_link_libraries(
  case_test
  GTest::gtest_main
  Mesh
)

target_include_directories(case_test PUBLIC "${PROJECT_SOURCE_DIR}/field")

gtest_discover_tests(case_test)