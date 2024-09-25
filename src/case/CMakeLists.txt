add_executable(
  case_test
  case_test.cc
  case.h
)

target_link_libraries(
  case_test
  GTest::gtest_main
  Mesh
)

target_include_directories(case_test PUBLIC "${PROJECT_SOURCE_DIR}/field")
target_include_directories(case_test PUBLIC "${PROJECT_SOURCE_DIR}/field")

gtest_discover_tests(case_test)