#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>

#include "line.h"
#include "field.h"
#include "structured_mesh.h"
#include "case.h"

using namespace numerical_sandbox;

int main() {
  double x_min = 0;
  double x_max = 2 * std::numbers::pi;
  std::size_t n_cells = 100;

  //std::shared_ptr<Line> line = std::make_shared<Line>(Vertex<1>(x_min), Vertex<1>(x_max));

  std::shared_ptr<StructuredMesh> mesh = std::make_shared<StructuredMesh>(0,x_max,n_cells);

  Case c(mesh);

  std::shared_ptr< Field<double> > v = c.CreateField<double>("v", FieldLocation::CellCentered);

  for (std::size_t cell_index = 0; cell_index < mesh->NCells(); ++cell_index) {
    v->data[cell_index] = std::sin(mesh->CellCenter(cell_index));
  }

  std::shared_ptr< Field<double> > dv_dx = c.CreateField<double>("dv_dx", FieldLocation::CellCentered);

  for (std::size_t cell_index = 0; cell_index < mesh->NCells(); ++cell_index) {
    if (cell_index == 0) {
      dv_dx->data[cell_index] = (v->data.at(cell_index+1) - v->data.at(cell_index)) / (mesh->CellCenter(cell_index+1) - mesh->CellCenter(cell_index));
    } else if (cell_index == (mesh->NCells()-1)) {
      dv_dx->data[cell_index] = (v->data.at(cell_index) - v->data.at(cell_index-1)) / (mesh->CellCenter(cell_index) - mesh->CellCenter(cell_index-1));
    } else {
      dv_dx->data[cell_index] = (v->data.at(cell_index+1) - v->data.at(cell_index-1)) / (mesh->CellCenter(cell_index+1) - mesh->CellCenter(cell_index-1));
    }
  }

  c.Write("0_case.h5");

  return 0;
}