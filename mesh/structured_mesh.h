#ifndef NUMERICAL_SANDBOX_MESH_STRUCTURED_MESH_H_
#define NUMERICAL_SANDBOX_MESH_STRUCTURED_MESH_H_

#include <vector>
#include <string>
//#include <iostream> 
//#include <fstream>

#include "cartesian_axis.h"
//#include "field.h"

namespace numerical_sandbox {

class StructuredMesh {
public:

    using VertexIndex  = Index<IndexType::Vertex>;
    using CellIndex  = Index<IndexType::Cell>;

    StructuredMesh(std::vector<double> verts);

    StructuredMesh(double x_min, double x_max, std::size_t n_cells);

    std::size_t NVerts(void) const;

    std::size_t NCells(void) const;

    double Vertex(const VertexIndex &) const;

    double CellCenter(const CellIndex &) const;

    void Write(const std::string filename) const;

//    void AddField(const std::string name, FieldLocation location);

private:

    CartesianAxis x_axis_;

//    std::set<Field> feild_container;

};

}

#endif  // NUMERICAL_SANDBOX_MESH_STRUCTURED_MESH_H_