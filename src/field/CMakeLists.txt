
add_executable(
  field_test
  field_test.cc
  field.h
)

#target_include_directories(field_test PUBLIC "${PROJECT_SOURCE_DIR}/mesh")
#target_include_directories(field_test PUBLIC "${PROJECT_SOURCE_DIR}/field")

target_link_libraries(
  field_test
  Mesh
  GTest::gtest_main
)

#target_link_libraries(
#  field_test
#  GTest::gtest_main
#)

gtest_discover_tests(field_test)

######################

#add_executable(
#  field_container_test
#  field_container_test.cc
#  field_container.h
#  field.h
#)
#
#target_link_libraries(
#  field_container_test
#  Mesh
#  GTest::gtest_main
#)
