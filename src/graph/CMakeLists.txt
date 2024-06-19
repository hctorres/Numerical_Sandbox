
#add_executable(
#  graph_test
#  graph_test.cc
#  graph.h
#  graph.cc
#)
#
#target_link_libraries(
#  graph_test
#  GTest::gtest_main
#)
#
#gtest_discover_tests(graph_test)

add_executable(
  directed_graph_test
  directed_graph_test.cc
  directed_graph.h
  directed_graph.cc
  graph.h
  graph.cc
)

target_link_libraries(
  directed_graph_test
  GTest::gtest_main
)

gtest_discover_tests(directed_graph_test)

add_executable(
  undirected_graph_test
  undirected_graph_test.cc
  undirected_graph.h
  undirected_graph.cc
  graph.h
  graph.cc
)

target_link_libraries(
  undirected_graph_test
  GTest::gtest_main
)

gtest_discover_tests(undirected_graph_test)