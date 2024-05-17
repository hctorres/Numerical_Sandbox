#include "graph.h"

#include <gtest/gtest.h>

using namespace numerical_sandbox;

TEST(GraphTest, Graph) {
  Graph();
  SUCCEED();
}

TEST(GraphTest, GraphAddVertex) {
  Graph graph;

  Graph::VertexId vertex_id = graph.AddVertex();
  EXPECT_EQ(vertex_id, 0);
  EXPECT_EQ(graph.NumVertices(), 1);

  vertex_id = graph.AddVertex();
  EXPECT_EQ(vertex_id, 1);
  EXPECT_EQ(graph.NumVertices(), 2);

  graph.Clear();
  EXPECT_EQ(graph.NumVertices(), 0);
}