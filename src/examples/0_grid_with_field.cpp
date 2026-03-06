import uniform_cartesian_grid;
import field;

#include <cmath>
#include <iostream>
#include <numbers>
#include <vector>
#include <print>

int main() {
  namespace nsb = numerical_sandbox;

  const double x_min = 0;
  const double x_max = 2 * std::numbers::pi;
  const std::size_t n_points = 100;

  nsb::UniformCartesianGrid<1> uniform_cartesian_grid(x_min, x_max, n_points);

  nsb::Field<1, double> field("field_name", {uniform_cartesian_grid.NumPoints()});

  std::print("field.data = {}\n", field.data);

  return 0;
}