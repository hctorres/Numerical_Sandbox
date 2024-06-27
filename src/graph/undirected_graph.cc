#include "undirected_graph.h"

#include <stdexcept>
#include <string>
#include <fstream>
#include <algorithm>

using namespace numerical_sandbox;

UndirectedGraph::UndirectedGraph(void) {}

UndirectedGraph::VertexId UndirectedGraph::AddVertex(void) {
  const std::size_t size_pre_insert = std::size(adjacency_);
  auto it = adjacency_.insert(std::end(adjacency_), {next_vertex_id_++, {}});
  const std::size_t size_post_insert = std::size(adjacency_);
  if (size_pre_insert == size_post_insert) {
    throw std::runtime_error("Failed to insert vertex into graph.");
  }
  return it->first;
}

std::size_t UndirectedGraph::NumVertices(void) { return std::size(adjacency_); }

void UndirectedGraph::Clear(void) {
  adjacency_.clear();
  return;
}


bool UndirectedGraph::AddEdge(VertexId u, VertexId v) {

  if ( !(adjacency_.contains(u)) || !(adjacency_.contains(v)) ) {
    throw std::runtime_error("Both vertices must exist in the graph to add an edge between them.");
  }
  
  return (adjacency_.at(u).insert(v)).second;
  return (adjacency_.at(v).insert(u)).second;

}

std::size_t UndirectedGraph::NumEdges(void) { 
  std::size_t num_edges = 0;

  for (auto const& [u, adj] : adjacency_) {
    //num_edges += std::size(adj);
    //num_edges += size(adj);
    num_edges += std::count_if(adj.begin(), adj.end(), [&](VertexId v) {return u <= v;});
  }

  return num_edges;
}

void UndirectedGraph::Write(std::string filename) {
  std::ofstream f(filename);
  if (f.is_open()) {
    // Header
    f << "graph {" << std::endl;

     
    // Write all vertices
    for (auto const& [u, adj] : adjacency_) {
      f << u << std::endl;
    }

    // Write all edges
    for (auto const& [u, adj] : adjacency_) {
      for (const VertexId & v : adj) {
        if (u <= v) {
          f << u << " -- " << v << std::endl;
        }
      }
    }

    // Footer
    f << "}" << std::endl;

    f.close();
  }
  else {
    throw std::runtime_error("Cold not create file.");
  }
}