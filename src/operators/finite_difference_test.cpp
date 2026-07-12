#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <vector>

import finite_difference;
import field;
import uniform_axis;
import uniform_cartesian_grid;

using namespace numerical_sandbox;

namespace {

constexpr double kPi = std::numbers::pi;

void ExpectWeightsNear(const std::vector<double>& expected,
                       const std::vector<double>& actual) {
  ASSERT_EQ(expected.size(), actual.size());
  for (std::size_t k = 0; k < expected.size(); ++k) {
    EXPECT_NEAR(expected[k], actual[k], 1e-12) << "at k = " << k;
  }
}

// Max-norm error of d/dx sin(x) over [0, 2pi] on a uniform grid with n_steps
// intervals, differentiated at accuracy order p. Covers boundaries too, so the
// observed order reflects the one-sided edge stencils as well.
double MaxDerivErrorSin(std::size_t n_steps, std::size_t p) {
  UniformCartesianGrid<1> grid(0.0, 2.0 * kPi, n_steps);
  const std::size_t np = grid.NumPoints();
  Field<1, double> f("f", {np});
  for (std::size_t i = 0; i < np; ++i) {
    f(i) = std::sin(grid.Point(i).x());
  }

  const FiniteDifference fd(p);
  const Field<1, double> df = fd.Partial<0>(f, grid);

  double max_err = 0.0;
  for (std::size_t i = 0; i < np; ++i) {
    const double exact = std::cos(grid.Point(i).x());
    max_err = std::max(max_err, std::abs(df(i) - exact));
  }
  return max_err;
}

}  // namespace

// --- Fornberg weight engine against known coefficient tables -----------------

TEST(FornbergWeights, FirstDerivativeCentered3Point) {
  const std::vector<double> x = {-1.0, 0.0, 1.0};
  ExpectWeightsNear({-0.5, 0.0, 0.5}, FornbergWeights(0.0, x, 1));
}

TEST(FornbergWeights, FirstDerivativeCentered5Point) {
  const std::vector<double> x = {-2.0, -1.0, 0.0, 1.0, 2.0};
  ExpectWeightsNear({1.0 / 12.0, -2.0 / 3.0, 0.0, 2.0 / 3.0, -1.0 / 12.0},
                    FornbergWeights(0.0, x, 1));
}

TEST(FornbergWeights, SecondDerivativeCentered3Point) {
  const std::vector<double> x = {-1.0, 0.0, 1.0};
  ExpectWeightsNear({1.0, -2.0, 1.0}, FornbergWeights(0.0, x, 2));
}

TEST(FornbergWeights, EmptyThrows) {
  const std::vector<double> x;
  EXPECT_THROW(FornbergWeights(0.0, x, 1), std::invalid_argument);
}

// --- 1D convergence: the realized order matches the requested order ----------

TEST(FiniteDifference, SecondOrderConverges) {
  const double e1 = MaxDerivErrorSin(20, 2);
  const double e2 = MaxDerivErrorSin(40, 2);
  const double e3 = MaxDerivErrorSin(80, 2);

  EXPECT_LT(e2, e1);
  EXPECT_LT(e3, e2);
  EXPECT_NEAR(std::log2(e2 / e3), 2.0, 0.4);
}

TEST(FiniteDifference, FourthOrderConverges) {
  const double e1 = MaxDerivErrorSin(40, 4);
  const double e2 = MaxDerivErrorSin(80, 4);
  const double e3 = MaxDerivErrorSin(160, 4);

  EXPECT_LT(e2, e1);
  EXPECT_LT(e3, e2);
  EXPECT_NEAR(std::log2(e2 / e3), 4.0, 0.5);
}

// --- Polynomial exactness: a width-3 stencil is exact for quadratics ---------

TEST(FiniteDifference, QuadraticIsExact) {
  UniformCartesianGrid<1> grid(0.0, 2.0 * kPi, 50);
  const std::size_t np = grid.NumPoints();
  Field<1, double> f("f", {np});
  for (std::size_t i = 0; i < np; ++i) {
    const double x = grid.Point(i).x();
    f(i) = x * x;
  }

  const FiniteDifference fd(2);
  const Field<1, double> df = fd.Partial<0>(f, grid);

  for (std::size_t i = 0; i < np; ++i) {
    EXPECT_NEAR(df(i), 2.0 * grid.Point(i).x(), 1e-9) << "at i = " << i;
  }
}

// --- 2D: per-axis correctness and N-genericity -------------------------------

TEST(FiniteDifference, TwoDimensionalPerAxis) {
  UniformCartesianGrid<2> grid(0.0, 2.0 * kPi, 32, 0.0, 2.0 * kPi, 32);
  const std::size_t nx = grid.NumPoints<0>();
  const std::size_t ny = grid.NumPoints<1>();
  Field<2, double> f("f", {nx, ny});
  for (std::size_t i = 0; i < nx; ++i) {
    for (std::size_t j = 0; j < ny; ++j) {
      const auto p = grid.Point(i, j);
      f(i, j) = std::sin(p.x()) * std::cos(p.y());
    }
  }

  const FiniteDifference fd(4);
  const Field<2, double> dfdx = fd.Partial<0>(f, grid);
  const Field<2, double> dfdy = fd.Partial<1>(f, grid);

  double max_err_x = 0.0;
  double max_err_y = 0.0;
  for (std::size_t i = 0; i < nx; ++i) {
    for (std::size_t j = 0; j < ny; ++j) {
      const auto p = grid.Point(i, j);
      max_err_x = std::max(max_err_x,
                           std::abs(dfdx(i, j) - std::cos(p.x()) * std::cos(p.y())));
      max_err_y = std::max(max_err_y,
                           std::abs(dfdy(i, j) + std::sin(p.x()) * std::sin(p.y())));
    }
  }
  EXPECT_LT(max_err_x, 1e-2);
  EXPECT_LT(max_err_y, 1e-2);
}

// --- 3D: cheap N=3 path on a linear field (exact for any axis) ---------------

TEST(FiniteDifference, ThreeDimensionalLinear) {
  UniformCartesianGrid<3> grid(std::array<UniformAxis, 3>{
      UniformAxis(0.0, 1.0, 4), UniformAxis(0.0, 1.0, 4), UniformAxis(0.0, 1.0, 4)});
  const std::size_t nx = grid.NumPoints<0>();
  const std::size_t ny = grid.NumPoints<1>();
  const std::size_t nz = grid.NumPoints<2>();
  Field<3, double> f("f", {nx, ny, nz});
  for (std::size_t i = 0; i < nx; ++i) {
    for (std::size_t j = 0; j < ny; ++j) {
      for (std::size_t k = 0; k < nz; ++k) {
        const auto p = grid.Point(i, j, k);
        f(i, j, k) = p.x() + 2.0 * p.y() + 3.0 * p.z();
      }
    }
  }

  const FiniteDifference fd(2);
  const Field<3, double> dfdx = fd.Partial<0>(f, grid);
  const Field<3, double> dfdy = fd.Partial<1>(f, grid);
  const Field<3, double> dfdz = fd.Partial<2>(f, grid);

  for (std::size_t i = 0; i < nx; ++i) {
    for (std::size_t j = 0; j < ny; ++j) {
      for (std::size_t k = 0; k < nz; ++k) {
        EXPECT_NEAR(dfdx(i, j, k), 1.0, 1e-9);
        EXPECT_NEAR(dfdy(i, j, k), 2.0, 1e-9);
        EXPECT_NEAR(dfdz(i, j, k), 3.0, 1e-9);
      }
    }
  }
}

// --- Validation --------------------------------------------------------------

TEST(FiniteDifference, ConstructorRejectsZeroOrder) {
  EXPECT_THROW(FiniteDifference{0}, std::invalid_argument);
}

TEST(FiniteDifference, ExtentMismatchThrows) {
  UniformCartesianGrid<1> grid(0.0, 1.0, 10);  // 11 points.
  Field<1, double> f("f", {5});                // deliberately wrong.
  const FiniteDifference fd(2);
  EXPECT_THROW(fd.Partial<0>(f, grid), std::invalid_argument);
}

TEST(FiniteDifference, AccuracyOrderTooHighThrows) {
  UniformCartesianGrid<1> grid(0.0, 1.0, 2);  // 3 points.
  const std::size_t np = grid.NumPoints();
  Field<1, double> f("f", {np});
  const FiniteDifference fd(4);  // width 5 > 3 points.
  EXPECT_THROW(fd.Partial<0>(f, grid), std::invalid_argument);
}
