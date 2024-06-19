#include "directed_graph.h"

#include <string>

#include <gtest/gtest.h>

using namespace numerical_sandbox;

TEST(DirectedGraphTest, DirectedGraph) {
  DirectedGraph();
  SUCCEED();
}

TEST(DirectedGraphTest, DirectedGraphAddVertex) {
  DirectedGraph graph;

  DirectedGraph::VertexId vertex_id = graph.AddVertex();
  EXPECT_EQ(vertex_id, 0);
  EXPECT_EQ(graph.NumVertices(), 1);

  vertex_id = graph.AddVertex();
  EXPECT_EQ(vertex_id, 1);
  EXPECT_EQ(graph.NumVertices(), 2);

}

TEST(DirectedGraphTest, DirectedGraphClear) {
  DirectedGraph Directedgraph;

  EXPECT_EQ(Directedgraph.NumVertices(), 0);

  DirectedGraph::VertexId vertex_id = Directedgraph.AddVertex();
  EXPECT_EQ(Directedgraph.NumVertices(), 1);

  Directedgraph.Clear();
  EXPECT_EQ(Directedgraph.NumVertices(), 0);
}

TEST(DirectedGraphTest, DirectedGraphAddEdge) {
  DirectedGraph Directedgraph;

  DirectedGraph::VertexId u = Directedgraph.AddVertex();
  DirectedGraph::VertexId v = Directedgraph.AddVertex();
  Directedgraph.AddEdge(u,v);

  // Not allowing edges to from a vertex to itself. That should raise an expection.
  EXPECT_ANY_THROW( Directedgraph.AddEdge(u,u) );

  // If you insert an edge from a vertex that does not exist that should raise an expection.
  DirectedGraph::VertexId vertex_id_that_is_not_in_Directedgraph = Directedgraph.NumVertices()+1;
  EXPECT_ANY_THROW( Directedgraph.AddEdge(u,vertex_id_that_is_not_in_Directedgraph) );
  EXPECT_ANY_THROW( Directedgraph.AddEdge(vertex_id_that_is_not_in_Directedgraph,v) );
  DirectedGraph::VertexId another_vertex_id_that_is_not_in_Directedgraph = Directedgraph.NumVertices()+2;
  EXPECT_ANY_THROW( Directedgraph.AddEdge(vertex_id_that_is_not_in_Directedgraph,another_vertex_id_that_is_not_in_Directedgraph) );
}


TEST(DirectedGraphTest, DirectedGraphNumEdges) {
  DirectedGraph Directedgraph;

  EXPECT_EQ(Directedgraph.NumEdges(), 0);

  DirectedGraph::VertexId u = Directedgraph.AddVertex();
  DirectedGraph::VertexId v = Directedgraph.AddVertex();
  Directedgraph.AddEdge(u,v);
  EXPECT_EQ(Directedgraph.NumEdges(), 1);

  DirectedGraph::VertexId w = Directedgraph.AddVertex();
  Directedgraph.AddEdge(v,w);
  EXPECT_EQ(Directedgraph.NumEdges(), 2);

}

TEST(DirectedGraphTest, DirectedGraphWrite) {
  DirectedGraph Directedgraph;

  DirectedGraph::VertexId u = Directedgraph.AddVertex();
  DirectedGraph::VertexId v = Directedgraph.AddVertex();
  DirectedGraph::VertexId w = Directedgraph.AddVertex();
  Directedgraph.AddEdge(u,v);
  Directedgraph.AddEdge(v,w);
  Directedgraph.Write("directed_graph_test.dot");
  
  SUCCEED();
}