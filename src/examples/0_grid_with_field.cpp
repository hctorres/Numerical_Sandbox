import uniform_cartesian_grid;
import field;
import field_io;
import grid_io;
import hdf5_helpers;

#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>
#include <print>
#include <ranges>
#include <memory>
#include <execution>
#include <chrono>

//#include <omp.h>

template <std::size_t SpatialDimension, typename T>
numerical_sandbox::Field<SpatialDimension, T> d_dx(const numerical_sandbox::Field<SpatialDimension, T>& field) {
  // Placeholder for a function that computes the derivative of the field with respect to x.
  // This is just an example and does not perform any actual computation.
  numerical_sandbox::Field<SpatialDimension, T> derivative("d"+field.name+"_dx", {field.data.size()});
  derivative.SetLocationFunction([&field](std::size_t i) { return field.Location(i); });

  // Handle boundary conditions - Do this in a more general way later. This is just an example using finite difference approximations.
  //derivative(0) = (field(1) - field(0)) / (field.Location(1) - field.Location(0));  // Forward difference approximation at the left boundary.
  //derivative(field.data.size() - 1) = (field(field.data.size() - 1) - field(field.data.size() - 2)) / (field.Location(field.data.size() - 1) - field.Location(field.data.size() - 2));  // Backward difference approximation at the right boundary.
  //for (std::size_t i : std::views::iota(std::size_t(1), field.data.size() - 1)) {
  //  derivative(i) = (field(i+1) - field(i-1)) / (2 * (field.Location(i+1) - field.Location(i-1)));  // Example: central difference approximation.
  //}

  // lambda function to compute finite difference approximation
  auto finite_difference = [&field](std::size_t i) {
    if (i == 0) {
      return (field(1) - field(0)) / (field.Location(1) - field.Location(0));  // Forward difference approximation at the left boundary.
    } else if (i == field.data.size() - 1) {
      return (field(field.data.size() - 1) - field(field.data.size() - 2)) / (field.Location(field.data.size() - 1) - field.Location(field.data.size() - 2));  // Backward difference approximation at the right boundary.
    } else {
      return (field(i+1) - field(i-1)) / (field.Location(i+1) - field.Location(i-1));  // Example: central difference approximation.
    }
  };

  // Serial execution
  for (std::size_t i : field.Indices()) {
    derivative(i) = finite_difference(i); 
  }

  //// openmp execution
  //#pragma omp parallel for
  //for (std::size_t i = 0; i < field.Size(); ++i) {
  //  derivative(i) = finite_difference(i); 
  //}

  //// Ask for parallel execution... you might not get it
  //const auto indices = std::vector<std::size_t>(field.Indices().begin(), field.Indices().end());
  //std::for_each(std::execution::par, indices.begin(), indices.end(), [&](std::size_t i) {
  //  derivative(i) = finite_difference(i); 
  //});

  return derivative;
}

int main() {
  namespace nsb = numerical_sandbox;

  // Grid
  const double x_min = 0;
  const double x_max = 2 * std::numbers::pi;
  const std::size_t n_points = 100;

  // Time stepping
  const double t_final = 1.0;
  const double dt = 0.01;
  const double c = 1.0;  // Example wave speed for a simple advection equation.

  // IO
  const size_t write_interval = 10;


  /////////////////////////////////////////////////////////////////////////////
  // Set up data structures
  /////////////////////////////////////////////////////////////////////////////
  auto grid = std::make_shared<nsb::UniformCartesianGrid<1>>(x_min, x_max, n_points);

  nsb::Field<1, double> field("field_name", {grid->NumPoints()});
  field.SetLocationFunction([grid](std::size_t i) { return grid->Point(i).x(); });

  /////////////////////////////////////////////////////////////////////////////
  // Initial Condition
  /////////////////////////////////////////////////////////////////////////////
  //// Associate each index in the fild with a value based on the grid point's x-coordinate.
  //for (std::size_t i = 0; i < uniform_cartesian_grid.NumPoints(); ++i) {
  //  double x = uniform_cartesian_grid.GetPoint(i).x;
  //  field.data[i] = std::sin(x);  // Example: field value is sin(x) at each grid point.
  //}

  //for (const std::size_t i : uniform_cartesian_grid.Indices()) {
  //  const double x = uniform_cartesian_grid.Point(i).x;
  //  field(i) = std::sin(x);  // Example: field value is sin(x) at each grid point.
  //}

  for (std::size_t i : field.Indices()) {
    const double x = field.Location(i);  // Get the x-coordinate corresponding to index i.
    field(i) = std::sin(x);  // Example: field value is sin(x) at each grid point.
  }

  auto start = std::chrono::high_resolution_clock::now();
  auto df_dx = d_dx(field);
  auto end = std::chrono::high_resolution_clock::now();
  
  std::chrono::duration<double> elapsed = end - start;
  std::cout << "d_dx(field) took " << elapsed.count() << " seconds.\n";

  /////////////////////////////////////////////////////////////////////////////
  // Time stepping
  /////////////////////////////////////////////////////////////////////////////
  double t = 0.0;
  size_t time_step = 0;

  auto file_id = nsb::CreateHDF5File("output.h5");

  auto grid_grp = nsb::CreateHDF5Group(file_id, "grid");
  nsb::WriteHDF5(*grid, grid_grp);
  nsb::CloseHDF5Group(grid_grp);

  auto time_steps = nsb::CreateHDF5Group(file_id, "time_step");

  auto WriteTimeStep2HDF5 = [&time_steps](const nsb::Field<1, double>& field, const size_t time_step, const double t) {
    auto step = nsb::CreateHDF5Group(time_steps, std::to_string(time_step));
    nsb::WriteHDF5(field, step);
    nsb::WriteHDF5Attribute(step, "time_step", time_step);
    nsb::WriteHDF5Attribute(step, "time", t);
    nsb::CloseHDF5Group(step);
  };
  // Write the initial condition to HDF5 before starting the time stepping loop.
  WriteTimeStep2HDF5(field, time_step, t);


  while (t < t_final) {
    t += dt;
    ++time_step;

    auto df_dx = d_dx(field);  // Recompute the spatial derivative after updating the field.
    // Example: simple forward Euler time stepping for an advection equation.
    for (std::size_t i : field.Indices()) {
      field(i) += -c * df_dx(i) * dt;  // Update field value based on its spatial derivative.
    }

    if (time_step % write_interval == 0) {
      WriteTimeStep2HDF5(field, time_step, t);
    }
  }

  nsb::CloseHDF5Group(time_steps);
  nsb::CloseHDF5File(file_id);

  /////////////////////////////////////////////////////////////////////////////
  // Post run printout - just an example of how to access the data in the field and print it out.
  /////////////////////////////////////////////////////////////////////////////
  // Generator for putting x values in a vector for printing. This is just an example and does not perform any actual computation.
  //std::vector<double> x(std::from_range, grid->Indices() | std::views::transform([grid](std::size_t i) { return grid->Point(i).x; }));

  std::vector<double> x_values(    std::from_range, field.Indices() | std::views::transform([&field](std::size_t i) { return field.Location(i); }));
  std::vector<double> field_values(std::from_range, field.Indices() | std::views::transform([&field](std::size_t i) { return field(i); }));
  std::vector<double> df_dx_values(std::from_range, df_dx.Indices() | std::views::transform([&df_dx](std::size_t i) { return df_dx(i); }));

  //std::print("x = {}\n", x_values);
  //std::print("field = {}\n", field_values);
  //std::print("df_dx = {}\n", df_dx_values);

  return 0;
}