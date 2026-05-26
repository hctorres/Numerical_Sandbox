import uniform_cartesian_grid;
import field;
import field_io;
import grid_io;
import hdf5_helpers;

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

// 1D only: the derivative-construction expression `{field.Size()}` is a
// 1-element std::array, and the finite-difference body assumes a scalar
// coordinate per index. Generalizing to N-D would need a per-axis stencil.
template <std::size_t SpatialDimension, typename T>
  requires (SpatialDimension == 1)
numerical_sandbox::Field<SpatialDimension, T> d_dx(
    const numerical_sandbox::Field<SpatialDimension, T>& field) {
  numerical_sandbox::Field<SpatialDimension, T> derivative(
      "d" + field.Name() + "_dx", {field.Size()});
  derivative.SetLocationFunction(
      [&field](std::array<std::size_t, SpatialDimension> idx) {
        return field.Location(idx);
      });

  // Helper that pulls out the scalar x-coordinate from the array-typed
  // Location signature.
  const auto x = [&field](std::size_t i) {
    return field.Location({i})[0];
  };

  auto finite_difference = [&field, &x](std::size_t i) {
    if (i == 0) {
      // Forward difference at the left boundary.
      return (field(1) - field(0)) / (x(1) - x(0));
    } else if (i == field.Size() - 1) {
      // Backward difference at the right boundary.
      const std::size_t n = field.Size();
      return (field(n - 1) - field(n - 2)) / (x(n - 1) - x(n - 2));
    } else {
      // Central difference in the interior.
      return (field(i + 1) - field(i - 1)) / (x(i + 1) - x(i - 1));
    }
  };

  for (std::size_t i : field.Indices()) {
    derivative(i) = finite_difference(i);
  }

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

  auto start = std::chrono::high_resolution_clock::now();
  auto df_dx = d_dx(field);
  auto end = std::chrono::high_resolution_clock::now();

  std::chrono::duration<double> elapsed = end - start;
  std::cout << "d_dx(field) took " << elapsed.count() << " seconds.\n";

  /////////////////////////////////////////////////////////////////////////////
  // Time stepping
  /////////////////////////////////////////////////////////////////////////////
  double t = 0.0;
  std::size_t time_step = 0;

  auto file_id = nsb::CreateHDF5File("output.h5");

  auto grid_grp = nsb::CreateHDF5Group(file_id, "grid");
  nsb::WriteHDF5(*grid, grid_grp);
  nsb::CloseHDF5Group(grid_grp);

  auto time_steps = nsb::CreateHDF5Group(file_id, "time_step");

  auto WriteTimeStep2HDF5 = [&time_steps](const nsb::Field<1, double>& field,
                                          const std::size_t time_step,
                                          const double t) {
    auto step = nsb::CreateHDF5Group(time_steps, std::to_string(time_step));
    nsb::WriteHDF5(field, step);
    nsb::WriteHDF5Attribute(step, "time_step", time_step);
    nsb::WriteHDF5Attribute(step, "time", t);
    nsb::CloseHDF5Group(step);
  };
  WriteTimeStep2HDF5(field, time_step, t);

  while (t < t_final) {
    t += dt;
    ++time_step;

    auto df_dx = d_dx(field);
    // Simple forward Euler for an advection equation.
    for (std::size_t i : field.Indices()) {
      field(i) += -c * df_dx(i) * dt;
    }

    if (time_step % write_interval == 0) {
      WriteTimeStep2HDF5(field, time_step, t);
    }
  }

  nsb::CloseHDF5Group(time_steps);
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
