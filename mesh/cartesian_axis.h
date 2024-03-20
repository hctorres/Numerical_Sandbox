#ifndef NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_
#define NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_

#include <vector>

namespace numerical_sandbox {


enum IndexType {Vertex,
                Cell
};

template<IndexType>
class Index {
public:
  Index(std::size_t v) : value(v) {;}

  std::size_t value;
};

class CartesianAxis {
public:

    using VertexIndex  = Index<IndexType::Vertex>;

    CartesianAxis(std::vector<double> verts);

    std::size_t NVerts(void);

    std::size_t NCells(void);

    double Vertex(VertexIndex);
    double Vertex(std::size_t);

private:

  std::vector<double> verts_;

};

}

#endif  // NUMERICAL_SANDBOX_MESH_CARTESIAN_AXIS_H_