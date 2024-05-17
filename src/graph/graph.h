#ifndef NUMERICAL_SANDBOX_GRAPH_GRAPH_H
#define NUMERICAL_SANDBOX_GRAPH_GRAPH_H

#include <map>
#include <set>

namespace numerical_sandbox {

/**
 * \brief A class to represent graphs.
 *
 * \details To be used as a base class for other graphs. Implemented using an
 * adjacency list.
 *
 */
class Graph {
 public:
  using VertexId = std::size_t;

  Graph(void);

  /**
   * \brief Removes all nodes and edges from the graph.
   * 
   * \details Note this does not reset the vertex numbering. 
   */
  void Clear(void);

  /**
   * \brief Add a vertex (A.K.A node) to the graph.
   *
   * \details Adds a vertex to the graph. 
   * 
   * \returns Returns the vertex id of the newly created vertex.
   *
   */
  VertexId AddVertex(void);

  /**
   * \brief Returns the number of vertices in the graph.
   * 
   * \returns The number of vertices in the graph.
   *
   */
  std::size_t NumVertices(void);

 private:
  std::map<VertexId, std::set<VertexId> > adjacency_;
  VertexId next_vertex_id_;
};

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_GRAPH_GRAPH_H