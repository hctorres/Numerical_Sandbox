// Standard headers are included before the module imports: with Clang + the
// libstdc++ global module fragment, textual #includes of glibc-backed headers
// (via <chrono>/<cstdio>) after an import trip an asm-label redeclaration bug.
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory>
#include <numbers>
#include <ranges>
#include <string>
#include <vector>

import uniform_cartesian_grid;
import field;
import field_io;
import grid_io;
import hdf5_helpers;
import differential_operators;
import finite_difference;

int main() {
  namespace nsb = numerical_sandbox;

  // Grid
  const double x_min = 0;
  const double x_max = 2 * std::numbers::pi;
  const std::size_t n_points = 100;

  // Time stepping
  const double t_final = 1.0;
  const double dt = 0.01;
  const double c = 1.0;  // wave speed for a simple advection equation

  // IO
  const std::size_t write_interval = 10;

  /////////////////////////////////////////////////////////////////////////////
  // Set up data structures
  /////////////////////////////////////////////////////////////////////////////
  auto grid = std::make_shared<nsb::UniformCartesianGrid<1>>(x_min, x_max, n_points);

  nsb::Field<1, double> field("field_name", {grid->NumPoints()});
  field.SetLocationFunction([grid](std::array<std::size_t, 1> idx) {
    return std::array<double, 1>{grid->Point(idx[0]).x()};
  });

  /////////////////////////////////////////////////////////////////////////////
  // Initial Condition
  /////////////////////////////////////////////////////////////////////////////
  for (std::size_t i : field.Indices()) {
    const double x = field.Location({i})[0];
    field(i) = std::sin(x);
  }

  /////////////////////////////////////////////////////////////////////////////
  // Compute the derivative using finite differences
  /////////////////////////////////////////////////////////////////////////////
  // 2nd-order central finite differences, sourced from the grid's geometry.
  // Boundaries are one-sided but still 2nd order (a strict upgrade over the
  // first-order edges the old hand-rolled d_dx used).
  nsb::FiniteDifference fd{2};

  auto start = std::chrono::high_resolution_clock::now();
  auto df_dx = nsb::Partial<0>(field, *grid, fd);
  auto end = std::chrono::high_resolution_clock::now();

  std::chrono::duration<double> elapsed = end - start;
  std::cout << "d_dx(field) took " << elapsed.count() << " seconds.\n";

  /////////////////////////////////////////////////////////////////////////////
  // Time stepping
  /////////////////////////////////////////////////////////////////////////////
  double t = 0.0;
  std::size_t time_step = 0;

  auto file_id = nsb::CreateHDF5File("output.h5");

  {
    auto grid_group = nsb::CreateHDF5Group(file_id, "grid");
    nsb::WriteHDF5(*grid, grid_group);
    nsb::CloseHDF5Group(grid_group);
  }

  auto time_steps_group = nsb::CreateHDF5Group(file_id, "time_step");

  auto WriteTimeStep2HDF5 = [&time_steps_group](const nsb::Field<1, double>& field,
                                          const std::size_t time_step,
                                          const double t) {
    auto this_time_step_group = nsb::CreateHDF5Group(time_steps_group, std::to_string(time_step));
    nsb::WriteHDF5(field, this_time_step_group);
    nsb::WriteHDF5Attribute(this_time_step_group, "time_step", time_step);
    nsb::WriteHDF5Attribute(this_time_step_group, "time", t);
    nsb::CloseHDF5Group(this_time_step_group);
  };

  // Write the initial condition to the HDF5 file.
  WriteTimeStep2HDF5(field, time_step, t);

  while (t < t_final) {
    t += dt;
    ++time_step;

    auto df_dx = nsb::Partial<0>(field, *grid, fd);
    // Simple forward Euler for an advection equation.
    for (std::size_t i : field.Indices()) {
      field(i) += -c * df_dx(i) * dt;
    }

    if (time_step % write_interval == 0) {
      WriteTimeStep2HDF5(field, time_step, t);
    }
  }

  nsb::CloseHDF5Group(time_steps_group);
  nsb::CloseHDF5File(file_id);

  /////////////////////////////////////////////////////////////////////////////
  // Post run printout — accessor demo over the field's Indices().
  /////////////////////////////////////////////////////////////////////////////
  std::vector<double> x_values(std::from_range,
                                field.Indices() | std::views::transform(
                                    [&field](std::size_t i) { return field.Location({i})[0]; }));
  std::vector<double> field_values(std::from_range,
                                    field.Indices() | std::views::transform(
                                        [&field](std::size_t i) { return field(i); }));
  std::vector<double> df_dx_values(std::from_range,
                                    df_dx.Indices() | std::views::transform(
                                        [&df_dx](std::size_t i) { return df_dx(i); }));

  return 0;
}
