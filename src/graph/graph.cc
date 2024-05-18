#include "graph.h"

#include <stdexcept>

using namespace numerical_sandbox;

Graph::Graph(void) : next_vertex_id_(0) {}

Graph::VertexId Graph::AddVertex(void) {
  const std::size_t size_pre_insert = std::size(adjacency_);
  auto it = adjacency_.insert(std::end(adjacency_), {next_vertex_id_++, {}});
  const std::size_t size_post_insert = std::size(adjacency_);
  if (size_pre_insert == size_post_insert) {
    throw std::runtime_error("Failed to insert vertex into graph.");
  }
  return it->first;
}

Graph::VertexId Graph::NumVertices(void) { return std::size(adjacency_); }

void Graph::Clear(void) {
  adjacency_.clear();
  return;
}


bool Graph::AddEdge(VertexId u, VertexId v) {

  // maybe don't allow edges to yourself
  if (u == v) {
    throw std::runtime_error("Edges from a vertex to itself are not allowed.");
  }

  if ( !(adjacency_.contains(u)) || !(adjacency_.contains(v)) ) {
    throw std::runtime_error("Both vertices must exist in the graph to add an edge between them.");
  }
  
  return (adjacency_.at(u).insert(v)).second;

}