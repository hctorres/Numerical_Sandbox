###########################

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

############################