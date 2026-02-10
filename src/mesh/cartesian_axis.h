#ifndef NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_
#define NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_

#include <vector>

namespace numerical_sandbox {

enum IndexType { VertexIndexType, CellIndexType };

template <IndexType>
class Index {
 public:
  Index(std::size_t v) : value(v) { ; }

  std::size_t value;

  bool operator<(const Index& idx) const
  { 
    return (value < idx.value); 
  } 

  bool operator==(const Index&) const = default;

};

//class CartesianIndex : public Index {
// public:
//  CartesianIndex(std::size_t v) : Index(v) { ; }
//
//  CartesianIndex(std::size_t i, std::size_t j, std::size_t k) : Index() { ; }
//
//};

class CartesianAxis {
 public:
  using VertexIndex = Index<IndexType::VertexIndexType>;

  CartesianAxis(std::vector<double> verts);

  std::size_t NVerts(void) const;

  std::size_t NCells(void) const;

  double Vertex(const VertexIndex) const;
  double Vertex(const std::size_t) const;

 private:
  std::vector<double> verts_;
};

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_