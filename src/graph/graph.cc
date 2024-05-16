#include <stdexcept>

#include "graph.h"

using namespace numerical_sandbox;

Graph::Graph(void) : next_vertex_id_(0) { }

Graph::VertexId Graph::AddVertex(void) {
    const std::size_t size_pre_insert = std::size(adjency_list_);
    auto it = adjency_list_.insert(std::end(adjency_list_), {next_vertex_id_++, {}});
    const std::size_t size_post_insert = std::size(adjency_list_);
    if (size_pre_insert == size_post_insert) {
        throw std::runtime_error("Failed to insert vertex into graph.");
    }
    return it->first;
}

Graph::VertexId Graph::NumVertices(void) {
    return std::size(adjency_list_);
}

void Graph::Clear(void) {
    adjency_list_.clear();
    return;
}