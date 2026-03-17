import uniform_cartesian_grid;
import field;

#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>
#include <print>
#include <ranges>
#include <memory>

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

  auto grid = std::make_shared<nsb::UniformCartesianGrid<1>>(x_min, x_max, n_points);

  nsb::Field<1, double> field("field_name", {grid->NumPoints()});
  field.SetLocationFunction([grid](std::size_t i) { return grid->Point(i).x; });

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
    double x = field.Location(i);  // Get the x-coordinate corresponding to index i.
    field(i) = std::sin(x);  // Example: field value is sin(x) at each grid point.
  }

  // Generator for putting x values in a vector for printing. This is just an example and does not perform any actual computation.
  //std::vector<double> x(std::from_range, grid->Indices() | std::views::transform([grid](std::size_t i) { return grid->Point(i).x; }));

  std::vector<double> x_values(    std::from_range, field.Indices() | std::views::transform([&field](std::size_t i) { return field.Location(i); }));
  std::vector<double> field_values(std::from_range, field.Indices() | std::views::transform([&field](std::size_t i) { return field(i); }));

  std::print("x = {}\n", x_values);
  std::print("field.data = {}\n", field_values);

  return 0;
}