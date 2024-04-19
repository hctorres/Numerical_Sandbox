#include <vector>

#include "hdf5.h"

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


void StructuredMesh::Write(const std::string filename) const {

    hid_t  file_id, dataset_id; /* identifiers */
    herr_t status;

    file_id = H5Fcreate(filename.c_str(), H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);

    status = H5Fclose(file_id);
    
}
