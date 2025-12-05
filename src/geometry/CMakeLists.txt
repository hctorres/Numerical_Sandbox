
add_executable(
  vertex_test
  vertex_test.cc
  vertex.h
)

target_link_libraries(
  vertex_test
  GTest::gtest_main
)

gtest_discover_tests(vertex_test)

###########################

add_executable(
  line_test
  line_test.cc
  line.h
)

target_link_libraries(
  line_test
  GTest::gtest_main
)

gtest_discover_tests(line_test)

############################

add_executable(
  rectangle_test
  rectangle_test.cc
  rectangle.h
)

target_link_libraries(
  rectangle_test
  GTest::gtest_main
)

gtest_discover_tests(rectangle_test)