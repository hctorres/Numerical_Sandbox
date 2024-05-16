
add_executable(
  graph_test
  graph_test.cc
  graph.h
  graph.cc
)

target_link_libraries(
  graph_test
  GTest::gtest_main
)

gtest_discover_tests(graph_test)