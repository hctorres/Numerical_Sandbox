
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