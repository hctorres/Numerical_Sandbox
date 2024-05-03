find_package(GTest REQUIRED)
enable_testing()

add_library(Field field.h field.cc)
target_include_directories(Field PUBLIC .)
target_include_directories(Field PUBLIC "${PROJECT_SOURCE_DIR}/mesh")

add_executable(
  field_test
  field_test.cc
  field.h
  field.cc
)

target_link_libraries(
  field_test
  Mesh
  GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(field_test)