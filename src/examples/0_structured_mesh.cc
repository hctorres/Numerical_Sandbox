#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>

#include "field.h"
#include "hdf5.h"  // Remove this after field write is no longer a hack.
#include "structured_mesh.h"

using namespace numerical_sandbox;

int main() {
  double x_min = 0;
  double x_max = 2 * std::numbers::pi;
  std::size_t n_cells = 100;

  // StructuredMesh mesh(0,1,10);
  // StructuredMesh mesh(0,2*std::numbers::pi,100);
  StructuredMesh mesh(x_min, x_max, n_cells);

  std::cout << "Nverts = " << mesh.NVerts() << std::endl;

  // TODO: Add another way to loop over using iota to automatically generate a
  // range or something
  for (std::size_t vertex_index = 0; vertex_index < mesh.NVerts();
       ++vertex_index) {
    std::cout << " " << mesh.Vertex(vertex_index);
  }
  std::cout << std::endl;

  // TODO: Add another way to loop over using iota to automatically generate a
  // range or something
  for (std::size_t cell_index = 0; cell_index < mesh.NCells(); ++cell_index) {
    std::cout << " " << mesh.CellCenter(cell_index);
  }
  std::cout << std::endl;

  std::string filename = "mesh.h5";
  mesh.Write(filename);

  Field<double> v("v", &mesh, FieldLocation::CellCentered);

  for (std::size_t cell_index = 0; cell_index < mesh.NCells(); ++cell_index) {
    v.data[cell_index] = std::sin(mesh.CellCenter(cell_index));
  }

  {
    hid_t file_id, dataset_id, dataspace_id;
    hsize_t dims[1];
    herr_t status;

    file_id = H5Fopen(filename.c_str(), H5F_ACC_RDWR, H5P_DEFAULT);

    {
      dims[0] = v.data.size();
      dataspace_id = H5Screate_simple(1, dims, NULL);

      dataset_id =
          H5Dcreate2(file_id, "/test_value", H5T_NATIVE_DOUBLE, dataspace_id,
                     H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);

      status = H5Dwrite(dataset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL,
                        H5P_DEFAULT, v.data.data());

      status = H5Dclose(dataset_id);
      status = H5Sclose(dataspace_id);
    }

    status = H5Fclose(file_id);
  }

  return 0;
}