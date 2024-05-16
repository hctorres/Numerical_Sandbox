#ifndef NUMERICAL_SANDBOX_GRAPH_GRAPH_H
#define NUMERICAL_SANDBOX_GRAPH_GRAPH_H

#include <map>
#include <set>

namespace numerical_sandbox {

class Graph {

public:
  using VertexId = std::size_t;

  Graph(void);

  void Clear(void);

  VertexId AddVertex(void);

  std::size_t NumVertices(void);

private:

  std::map<VertexId, std::set<VertexId> > adjency_list_;
  VertexId next_vertex_id_;

};

}

#endif // NUMERICAL_SANDBOX_GRAPH_GRAPH_H