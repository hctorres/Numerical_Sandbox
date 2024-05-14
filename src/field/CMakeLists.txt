find_package(GTest REQUIRED)
enable_testing()

add_executable(
  field_test
  field_test.cc
  field.h
)

target_link_libraries(
  field_test
  Mesh
  GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(field_test)