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

  void Clear(void);

  VertexId AddVertex(void);

  std::size_t NumVertices(void);

 private:
  std::map<VertexId, std::set<VertexId> > adjacency_;
  VertexId next_vertex_id_;
};

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_GRAPH_GRAPH_H