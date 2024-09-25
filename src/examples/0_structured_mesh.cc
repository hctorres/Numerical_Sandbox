#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>

#include "field.h"
#include "structured_mesh.h"
#include "case.h"

using namespace numerical_sandbox;

int main() {
  double x_min = 0;
  double x_max = 2 * std::numbers::pi;
  std::size_t n_cells = 100;

  std::shared_ptr<StructuredMesh> mesh = std::make_shared<StructuredMesh>(0,x_max,n_cells);

  std::cout << "Nverts = " << mesh->NVerts() << std::endl;

  // TODO: Add another way to loop over using iota to automatically generate a
  // range or something
  for (std::size_t vertex_index = 0; vertex_index < mesh->NVerts();
       ++vertex_index) {
    std::cout << " " << mesh->Vertex(vertex_index);
  }
  std::cout << std::endl;

  // TODO: Add another way to loop over using iota to automatically generate a
  // range or something
  for (std::size_t cell_index = 0; cell_index < mesh->NCells(); ++cell_index) {
    std::cout << " " << mesh->CellCenter(cell_index);
  }
  std::cout << std::endl;

  Case c(mesh);

  c.CreateField<double>("v", FieldLocation::CellCentered);
  std::shared_ptr< Field<double> > v = c.GetField<double>("v");

  for (std::size_t cell_index = 0; cell_index < mesh->NCells(); ++cell_index) {
    v->data[cell_index] = std::sin(mesh->CellCenter(cell_index));
  }

  c.Write("0_case.h5");

  return 0;
}