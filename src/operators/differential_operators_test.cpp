#include <gtest/gtest.h>

#include <cstddef>

import differential_operators;
import finite_difference;
import field;
import uniform_cartesian_grid;

using namespace numerical_sandbox;

// The first concrete scheme satisfies the high-level seam.
static_assert(
    FieldDifferentiator<FiniteDifference, 1, double, UniformCartesianGrid<1>>);

// The free Partial<Axis>(field, grid, scheme) is a transparent forward to the
// scheme's member Partial — same result, same name, same data.
TEST(DifferentialOperators, FreeFunctionMatchesMember) {
  UniformCartesianGrid<1> grid(0.0, 1.0, 10);
  const std::size_t np = grid.NumPoints();
  Field<1, double> f("f", {np});
  for (std::size_t i = 0; i < np; ++i) {
    const double x = grid.Point(i).x();
    f(i) = x * x;
  }

  const FiniteDifference fd(2);
  const Field<1, double> via_free = Partial<0>(f, grid, fd);
  const Field<1, double> via_member = fd.Partial<0>(f, grid);

  EXPECT_EQ(via_free, via_member);
}
