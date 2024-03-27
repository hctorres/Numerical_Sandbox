#ifndef NUMERICAL_SANDBOX_MESH_STRUCTURED_MESH_H_
#define NUMERICAL_SANDBOX_MESH_STRUCTURED_MESH_H_

#include <vector>

#include "cartesian_axis.h"

namespace numerical_sandbox {


class StructuredMesh {
public:

    using VertexIndex  = Index<IndexType::Vertex>;
    using CellIndex  = Index<IndexType::Cell>;

    StructuredMesh(std::vector<double> verts);

    std::size_t NVerts(void);

    std::size_t NCells(void);

    double Vertex(VertexIndex);

    double CellCenter(CellIndex);

private:

    CartesianAxis x_axis_;

};

}

#endif  // NUMERICAL_SANDBOX_MESH_STRUCTURED_MESH_H_