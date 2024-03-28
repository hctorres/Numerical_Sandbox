#include <vector>

#include "structured_mesh.h"
#include "utils.h"

using namespace numerical_sandbox;

StructuredMesh::StructuredMesh(std::vector<double> verts) : x_axis_(CartesianAxis(verts)) { }

StructuredMesh::StructuredMesh(double x_min, double x_max, std::size_t n_cells) : x_axis_(linspace<double>(x_min,x_max,n_cells)) { }

std::size_t StructuredMesh::NVerts(void) const {
    return x_axis_.NVerts();
}

std::size_t StructuredMesh::NCells(void) const {
    return x_axis_.NCells();
}

double StructuredMesh::Vertex(const VertexIndex & idx) const {
    return x_axis_.Vertex(idx);
}

double StructuredMesh::CellCenter(const CellIndex & idx) const {
    return (x_axis_.Vertex(idx.value) + x_axis_.Vertex(idx.value+1))/2.0;
}
