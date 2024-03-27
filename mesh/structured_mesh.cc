#include <vector>

#include "structured_mesh.h"

using namespace numerical_sandbox;

StructuredMesh::StructuredMesh(std::vector<double> verts) : x_axis_(CartesianAxis(verts)) { }

std::size_t StructuredMesh::NVerts(void) {
    return x_axis_.NVerts();
}

std::size_t StructuredMesh::NCells(void) {
    return x_axis_.NCells();
}

double StructuredMesh::Vertex(VertexIndex idx) {
    return x_axis_.Vertex(idx);
}

double StructuredMesh::CellCenter(CellIndex idx) {
    return (x_axis_.Vertex(idx.value) + x_axis_.Vertex(idx.value+1))/2.0;
}
