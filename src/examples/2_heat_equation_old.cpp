#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>
//#include <format>
#include <iomanip>
#include <sstream>

#include "field.h"
#include "structured_mesh.h"
#include "case.h"

using namespace numerical_sandbox;

int main() {
  double x_min = 0;
  double x_max = std::numbers::pi;
  std::size_t n_cells = 100;

  std::size_t n_time_step = 100;

  // Thermal diffusivity
  double alpha = 1.0;
  double dt = 0.0001;

  std::shared_ptr<StructuredMesh> mesh = std::make_shared<StructuredMesh>(x_min,x_max,n_cells);

  Case c(mesh);

  std::shared_ptr< Field<double> > T = c.CreateField<double>("T", FieldLocation::CellCentered);

  double t = 0.0;
  std::size_t time_step = 0;

  for (std::size_t cell_index = 0; cell_index < mesh->NCells(); ++cell_index) {
    T->data[cell_index] = std::sin(mesh->CellCenter(cell_index));
  }
  
  // Write initial condition
  {
    std::ostringstream filename;
    filename << "heat_equation_" << std::setw(5) << std::setfill('0') << time_step << ".h5";
    c.Write(filename.str());
  }


  // Assumes that mesh is uniform
  double h = mesh->CellCenter(1) - mesh->CellCenter(0);

  std::cout << "h = " << h << std::endl;

  std::vector<double> rhs(T->data.size());

  for (time_step = 1; time_step <= n_time_step; ++time_step) {
    
    // Loop over interior cells
    for (std::size_t cell_index = 1; cell_index < (mesh->NCells()-1); ++cell_index) {
        rhs[cell_index] = (T->data.at(cell_index+1) - 2*T->data.at(cell_index) + T->data.at(cell_index-1)) / (h*h);
    }
    // Aplly boundary conditions
    {
        std::size_t cell_index = 0;
        double T_wall = T->data.at(cell_index); // Wall temp so addiadian boundary condition
        rhs[cell_index] = (T->data.at(cell_index+1) - 2*T->data.at(cell_index) + T_wall) / (h*h);
    }
    {
        std::size_t cell_index = mesh->NCells()-1;
        double T_wall = T->data.at(cell_index); // Wall temp so addiadian boundary condition
        rhs[cell_index] =  (T_wall - 2*T->data.at(cell_index) + T->data.at(cell_index-1)) / (h*h);
    }

    for (std::size_t cell_index = 0; cell_index < mesh->NCells(); ++cell_index) {
        T->data[cell_index] = T->data.at(cell_index) +  dt * rhs.at(cell_index);
    }

    //c.Write("heat_equation_" + std::to_string(time_step) + ".h5");
    std::ostringstream filename;
    filename << "heat_equation_" << std::setw(5) << std::setfill('0') << time_step << ".h5";
    c.Write(filename.str());

    //c.Write(std::format("heat_equation_{0:5.d}.h5",time_step));

    t += dt;
  }

  return 0;
}