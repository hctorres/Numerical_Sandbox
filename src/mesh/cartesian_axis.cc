#include <vector>

#include "cartesian_axis.h"

using namespace numerical_sandbox;

CartesianAxis::CartesianAxis(std::vector<double> verts) : verts_(verts) { }

std::size_t CartesianAxis::NVerts(void) const {
    return verts_.size();
}

std::size_t CartesianAxis::NCells(void) const {
    return NVerts()-1;
}

double CartesianAxis::Vertex(const VertexIndex idx) const {
    return verts_.at(idx.value);
}

double CartesianAxis::Vertex(const std::size_t idx) const {
    return Vertex(VertexIndex(idx));
}