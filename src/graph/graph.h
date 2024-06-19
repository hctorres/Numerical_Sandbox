#ifndef NUMERICAL_SANDBOX_GRAPH_GRAPH_H
#define NUMERICAL_SANDBOX_GRAPH_GRAPH_H

#include <map>
#include <set>
#include <string>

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
  virtual void Clear(void);

  /**
   * \brief Add a vertex (A.K.A node) to the graph.
   *
   * \details Adds a vertex to the graph. 
   * 
   * \returns Returns the vertex id of the newly created vertex.
   */
  virtual VertexId AddVertex(void);

  /**
   * \brief Returns the number of vertices in the graph.
   * 
   * \returns The number of vertices in the graph.
   */
  virtual std::size_t NumVertices(void);

  /**
   * \brief Add an edge between two vertices in the graph.
   * 
   * \details Attempts to add an edge between two verticies. Behavior may differ depending on the type of graph. 
   * 
   * \param u A vertex id.
   * \param v A vertex id.
   * \returns Returns true if the edge was created and false otherwise.
   */
  virtual bool AddEdge(VertexId u, VertexId v);

  /**
   * \brief Returns the number of edges in the graph.
   * 
   * \returns The number of edges in the graph.
   */
  virtual std::size_t NumEdges(void);

  /**
   * \brief Writes the graph out in graphviz dot language format.
   * 
   * \details You can create images from this file, for examle with the command: dot -Tpdf -O *.dot
   */
  virtual void Write(std::string filename);

 protected:
  std::map<VertexId, std::set<VertexId> > adjacency_;
  VertexId next_vertex_id_;
};

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_GRAPH_GRAPH_H