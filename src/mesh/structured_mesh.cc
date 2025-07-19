#include <memory>
#include <vector>
#include <set>

#include "hdf5.h"

#include "structured_mesh.h"
#include "field.h"
#include "utils.h"


using namespace numerical_sandbox;

StructuredMesh::StructuredMesh(std::vector<double> verts)
    : x_axis_(CartesianAxis(verts)) {}

StructuredMesh::StructuredMesh(double x_min, double x_max, std::size_t n_cells)
    : x_axis_(linspace<double>(x_min, x_max, n_cells+1), y_axis_(linspace<double>(x_min, x_max, n_cells+1), z_axis_(linspace<double>(x_min, x_max, n_cells+1)) {}

std::size_t StructuredMesh::NVerts(void) const { return x_axis_.NVerts()*y_axis_.NVerts()*z_axis_.NVerts(); }

std::size_t StructuredMesh::NCells(void) const { return x_axis_.NCells()*y_axis_.NCells()*z_axis_.NCells(); }

double StructuredMesh::Vertex(const VertexIndex& idx) const {
  return x_axis_.Vertex(idx);
}

double StructuredMesh::CellCenter(const CellIndex& idx) const {
  return (x_axis_.Vertex(idx.value) + x_axis_.Vertex(idx.value + 1)) / 2.0;
}

bool StructuredMesh::ValidCellIndex(const CellIndex& idx) const { 
  return (idx.value >= 0) && (idx.value < NCells());
}

//bool StructuredMesh::CellIndex2IJK(const CellIndex& idx) const { 
//
//}

std::set<StructuredMesh::CellIndex> StructuredMesh::CellNeighbors(const CellIndex& idx) const {
  std::set<CellIndex> neighbors_idx_set;

  // Assume 1D and to index.value == i 
  std::size_t i = idx.value;
  for (int i_offset : {-1, 1}) {
    if (ValidCellIndex(i + i_offset)) {
      neighbors_idx_set.insert(CellIndex(i + i_offset));
    }
  }

  return neighbors_idx_set;
}

void StructuredMesh::Write(const std::string filename) const {
  hid_t file_id, dataset_id, dataspace_id;
  hsize_t dims[1];
  herr_t status;

  file_id =
      H5Fcreate(filename.c_str(), H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);

  {
    // Pack the verts for writing
    std::vector<double> verts;
    for (std::size_t vertex_index = 0; vertex_index < NVerts();
         ++vertex_index) {
      verts.push_back(Vertex(vertex_index));
    }

    dims[0] = verts.size();
    dataspace_id = H5Screate_simple(1, dims, NULL);

    dataset_id =
        H5Dcreate2(file_id, "/vertices", H5T_NATIVE_DOUBLE, dataspace_id,
                   H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);

    status = H5Dwrite(dataset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL,
                      H5P_DEFAULT, verts.data());

    status = H5Dclose(dataset_id);
    status = H5Sclose(dataspace_id);
  }

  {
    // Pack the cell centers for writing
    std::vector<double> cell_centers;
    for (std::size_t cell_index = 0; cell_index < NCells(); ++cell_index) {
      cell_centers.push_back(CellCenter(cell_index));
    }

    dims[0] = cell_centers.size();
    dataspace_id = H5Screate_simple(1, dims, NULL);

    dataset_id =
        H5Dcreate2(file_id, "/cell_centers", H5T_NATIVE_DOUBLE, dataspace_id,
                   H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);

    status = H5Dwrite(dataset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL,
                      H5P_DEFAULT, cell_centers.data());

    status = H5Dclose(dataset_id);
    status = H5Sclose(dataspace_id);
  }

  status = H5Fclose(file_id);
}

//bool StructuredMesh::CreateField(const std::string field_name,
//                                 FieldLocation field_location) {
//  auto [it, inserted] = double_fields.insert(
//      std::make_shared<Field<double> >(field_name, this, field_location));
//  return inserted;
//}