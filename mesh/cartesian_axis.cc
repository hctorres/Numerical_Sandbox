#include <vector>

#include "cartesian_axis.h"

using namespace numerical_sandbox;

CartesianAxis::CartesianAxis(std::vector<double> verts) : verts_(verts) { }

std::size_t CartesianAxis::NVerts(void) {
    return verts_.size();
}

std::size_t CartesianAxis::NCells(void) {
    return NVerts()-1;
}

double CartesianAxis::Vertex(VertexIndex idx) {
    return verts_.at(idx.value);
}

double CartesianAxis::Vertex(std::size_t idx) {
    return Vertex(VertexIndex(idx));
}