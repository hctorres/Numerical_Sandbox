import uniform_cartesian_grid;
import field;

#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>
#include <print>
#include <ranges>

//template <std::size_t SpatialDimension, typename T>
//void d_dx(const numerical_sandbox::Field<SpatialDimension, T>& field) {
//  // Placeholder for a function that computes the derivative of the field with respect to x.
//  // This is just an example and does not perform any actual computation.
//  std::vector<T> derivative(field.data.size(), static_cast<T>(0));
//
//  // Compute the derivative here (not implemented).
//  std::print("Computed derivative (placeholder): {}\n", derivative);
//}

int main() {
  namespace nsb = numerical_sandbox;

  const double x_min = 0;
  const double x_max = 2 * std::numbers::pi;
  const std::size_t n_points = 100;

  nsb::UniformCartesianGrid<1> uniform_cartesian_grid(x_min, x_max, n_points);

  nsb::Field<1, double> field("field_name", {uniform_cartesian_grid.NumPoints()});

  //// Associate each index in the fild with a value based on the grid point's x-coordinate.
  //for (std::size_t i = 0; i < uniform_cartesian_grid.NumPoints(); ++i) {
  //  double x = uniform_cartesian_grid.GetPoint(i).x;
  //  field.data[i] = std::sin(x);  // Example: field value is sin(x) at each grid point.
  //}

  for (const std::size_t i : uniform_cartesian_grid.Indices()) {
    const double x = uniform_cartesian_grid.Point(i).x;
    field(i) = std::sin(x);  // Example: field value is sin(x) at each grid point.
  }

  //for (const auto&& [i, grid_point] : std::views::zip(uniform_cartesian_grid.Indices(), uniform_cartesian_grid.Points())) {
  //  field(i) = std::sin(grid_point.x);  // Example: field value is sin(x) at each grid point.
  //}

  //for (auto&& [index, value] : std::views::enumerate(uniform_cartesian_grid.Points() | std::views::transform([](const auto& point) { return std::sin(point.x); }))) {
  //    field(index) = value;  // Example: field value is sin(x) at each grid point.
  //}

  //// Zip indices and points together to set field values based on the grid points.
  //for (auto [i, grid_point] : std::views::zip(uniform_cartesian_grid.Indices(), uniform_cartesian_grid.Points())) {
  //  field(i) = std::sin(grid_point.x);  
  //}
  //for (const GridPoint<1>& grid_point : uniform_cartesian_grid.Points()) {
  //  field.data[i] = std::sin(grid_point.x);  
  //}

  std::vector<double> x;
  for (std::size_t i : uniform_cartesian_grid.Indices()) {
    x.push_back(uniform_cartesian_grid.Point(i).x);
  }

  std::print("x = {}\n", x);
  std::print("field.data = {}\n", field.data);

  return 0;
}