#include "undirected_graph.h"

#include <string>

#include <gtest/gtest.h>

using namespace numerical_sandbox;

TEST(UndirectedGraphTest, UndirectedGraph) {
  UndirectedGraph();
  SUCCEED();
}

TEST(UndirectedGraphTest, UndirectedGraphAddVertex) {
  UndirectedGraph graph;

  UndirectedGraph::VertexId vertex_id = graph.AddVertex();
  EXPECT_EQ(vertex_id, 0);
  EXPECT_EQ(graph.NumVertices(), 1);

  vertex_id = graph.AddVertex();
  EXPECT_EQ(vertex_id, 1);
  EXPECT_EQ(graph.NumVertices(), 2);

}

TEST(UndirectedGraphTest, UndirectedGraphClear) {
  UndirectedGraph g;

  EXPECT_EQ(g.NumVertices(), 0);

  UndirectedGraph::VertexId vertex_id = g.AddVertex();
  EXPECT_EQ(g.NumVertices(), 1);

  g.Clear();
  EXPECT_EQ(g.NumVertices(), 0);
}

TEST(UndirectedGraphTest, UndirectedGraphAddEdge) {
  UndirectedGraph g;

  UndirectedGraph::VertexId u = g.AddVertex();
  UndirectedGraph::VertexId v = g.AddVertex();
  g.AddEdge(u,v);

  // Not allowing edges to from a vertex to itself. That should raise an expection.
  EXPECT_ANY_THROW( g.AddEdge(u,u) );

  // If you insert an edge from a vertex that does not exist that should raise an expection.
  UndirectedGraph::VertexId vertex_id_that_is_not_in_Undirectedgraph = g.NumVertices()+1;
  EXPECT_ANY_THROW( g.AddEdge(u,vertex_id_that_is_not_in_Undirectedgraph) );
  EXPECT_ANY_THROW( g.AddEdge(vertex_id_that_is_not_in_Undirectedgraph,v) );
  UndirectedGraph::VertexId another_vertex_id_that_is_not_in_Undirectedgraph = g.NumVertices()+2;
  EXPECT_ANY_THROW( g.AddEdge(vertex_id_that_is_not_in_Undirectedgraph,another_vertex_id_that_is_not_in_Undirectedgraph) );
}


TEST(UndirectedGraphTest, UndirectedGraphNumEdges) {
  UndirectedGraph g;

  EXPECT_EQ(g.NumEdges(), 0);

  UndirectedGraph::VertexId u = g.AddVertex();
  UndirectedGraph::VertexId v = g.AddVertex();
  g.AddEdge(u,v);
  EXPECT_EQ(g.NumEdges(), 1);

  UndirectedGraph::VertexId w = g.AddVertex();
  g.AddEdge(v,w);
  EXPECT_EQ(g.NumEdges(), 2);

}

TEST(UndirectedGraphTest, UndirectedGraphWrite) {
  UndirectedGraph g;

  UndirectedGraph::VertexId u = g.AddVertex();
  UndirectedGraph::VertexId v = g.AddVertex();
  UndirectedGraph::VertexId w = g.AddVertex();
  g.AddEdge(u,v);
  g.AddEdge(v,w);
  g.Write("undriedted_graph_test.dot");
  
  SUCCEED();
}