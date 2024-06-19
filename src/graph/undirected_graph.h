#ifndef NUMERICAL_SANDBOX_GRAPH_UNDIRECTEDGRAPH_H
#define NUMERICAL_SANDBOX_GRAPH_UNDIRECTEDGRAPH_H

#include "graph.h"

#include <map>
#include <set>
#include <string>

namespace numerical_sandbox {

/**
 * \brief A class to represent directed graphs.
 *
 * \details To be used as a base class for other graphs. Implemented using an
 * adjacency list.
 *
 */
class UndirectedGraph : public Graph {
 public:

  UndirectedGraph(void);

  /**
   * \brief Removes all nodes and edges from the graph.
   * 
   * \details Note this does not reset the vertex numbering. 
   */
  virtual void Clear(void) override final;

  /**
   * \brief Add a vertex (A.K.A node) to the graph.
   *
   * \details Adds a vertex to the graph. 
   * 
   * \returns Returns the vertex id of the newly created vertex.
   */
  virtual VertexId AddVertex(void) override final;

  /**
   * \brief Returns the number of vertices in the graph.
   * 
   * \returns The number of vertices in the graph.
   */
  virtual std::size_t NumVertices(void) override final;

  /**
   * \brief Add an edge between two vertices in the graph.
   * 
   * \details Attempts to add an edge between two verticies. Behavior may differ depending on the type of graph. 
   * 
   * \param u A vertex id.
   * \param v A vertex id.
   * \returns Returns true if the edge was created and false otherwise.
   */
  virtual bool AddEdge(VertexId u, VertexId v) override final;

  /**
   * \brief Returns the number of edges in the graph.
   * 
   * \returns The number of edges in the graph.
   */
  virtual std::size_t NumEdges(void) override final;

  /**
   * \brief Writes the graph out in graphviz dot language format.
   * 
   * \details You can create images from this file, for examle with the command: dot -Tpdf -O *.dot
   */
  virtual void Write(std::string filename) override final;

};

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_GRAPH_UNDIRECTEDGRAPH_H