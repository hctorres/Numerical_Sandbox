#include "graph.h"

#include <string>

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

}

TEST(GraphTest, GraphClear) {
  Graph graph;

  EXPECT_EQ(graph.NumVertices(), 0);

  Graph::VertexId vertex_id = graph.AddVertex();
  EXPECT_EQ(graph.NumVertices(), 1);

  graph.Clear();
  EXPECT_EQ(graph.NumVertices(), 0);
}

TEST(GraphTest, GraphAddEdge) {
  Graph graph;

  Graph::VertexId u = graph.AddVertex();
  Graph::VertexId v = graph.AddVertex();
  graph.AddEdge(u,v);

  // Not allowing edges to from a vertex to itself. That should raise an expection.
  EXPECT_ANY_THROW( graph.AddEdge(u,u) );

  // If you insert an edge from a vertex that does not exist that should raise an expection.
  Graph::VertexId vertex_id_that_is_not_in_graph = graph.NumVertices()+1;
  EXPECT_ANY_THROW( graph.AddEdge(u,vertex_id_that_is_not_in_graph) );
  EXPECT_ANY_THROW( graph.AddEdge(vertex_id_that_is_not_in_graph,v) );
  Graph::VertexId another_vertex_id_that_is_not_in_graph = graph.NumVertices()+2;
  EXPECT_ANY_THROW( graph.AddEdge(vertex_id_that_is_not_in_graph,another_vertex_id_that_is_not_in_graph) );
}


TEST(GraphTest, GraphNumEdges) {
  Graph graph;

  EXPECT_EQ(graph.NumEdges(), 0);

  Graph::VertexId u = graph.AddVertex();
  Graph::VertexId v = graph.AddVertex();
  graph.AddEdge(u,v);
  EXPECT_EQ(graph.NumEdges(), 1);

  Graph::VertexId w = graph.AddVertex();
  graph.AddEdge(v,w);
  EXPECT_EQ(graph.NumEdges(), 2);

}

TEST(GraphTest, GraphWrite) {
  Graph graph;

  Graph::VertexId u = graph.AddVertex();
  Graph::VertexId v = graph.AddVertex();
  Graph::VertexId w = graph.AddVertex();
  graph.AddEdge(u,v);
  graph.AddEdge(v,w);
  graph.Write("test.dot");
  
  SUCCEED();
}