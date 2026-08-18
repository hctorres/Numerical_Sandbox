// Standard headers before the module imports: Clang + libstdc++ trip an
// asm-label redeclaration bug otherwise (doc/design/field_differentiation.md).
#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

import finite_difference;
import field;
import grid_point;
import structured_grid;
import uniform_axis;
import uniform_cartesian_grid;
import verification;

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

// Periodic uniform grid over [0, 2pi) with n_cells cells: n_cells unique
// points (duplicate endpoint dropped), h = 2pi / n_cells.
UniformCartesianGrid<1> MakePeriodicGrid(std::size_t n_cells) {
  return UniformCartesianGrid<1>(
      std::array<UniformAxis, 1>{MakePeriodicAxis(0.0, 2.0 * kPi, n_cells)},
      std::array<AxisTopology, 1>{AxisTopology::Periodic});
}

// The same physical domain [0, 2pi] under either topology. Bounded spans the
// closed interval (n_cells + 1 points); periodic drops the duplicate seam.
UniformCartesianGrid<1> MakeGrid(AxisTopology topology, std::size_t n_cells) {
  UniformCartesianGrid<1> grid = MakePeriodicGrid(n_cells);
  if (topology == AxisTopology::Bounded) {
    grid = UniformCartesianGrid<1>(0.0, 2.0 * kPi, n_cells);
  }
  return grid;
}

// Max-norm error of d/dx over the whole grid — boundary points included, so a
// one-sided edge stencil that dropped an order would show up here.
double MaxPartialError(const UniformCartesianGrid<1>& grid,
                       const AnalyticFunction<1>& function,
                       std::size_t accuracy_order) {
  const auto u = SampleField<double>("u", grid, function.value);
  const auto du = FiniteDifference(accuracy_order).Partial<0>(u, grid);
  const auto exact =
      SampleField<double>("exact", grid, function.first_derivative[0]);
  return MaxNorm(ErrorField(du, exact));
}

struct OrderCase {
  std::size_t accuracy_order;
  AxisTopology topology;
};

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

// --- Order of accuracy, measured by refinement study -------------------------
//
// One parameterized suite replaces the four hand-written convergence tests.
// The order comes from a least-squares fit over four levels rather than the
// ratio of the finest pair, so the bar is p - 0.1 instead of the +-0.4 the
// pairwise form needed, and R^2 catches "not in the asymptotic regime" — which
// no single ratio can.

class FirstDerivativeOrder : public ::testing::TestWithParam<OrderCase> {};

TEST_P(FirstDerivativeOrder, MatchesDesignOrder) {
  const OrderCase& test_case = GetParam();
  const AnalyticFunction<1> function = Sine1D();

  // Fourth order starts finer: 20 cells over a full period is not yet in the
  // asymptotic regime for a five-point stencil.
  const std::vector<std::size_t> resolutions =
      (test_case.accuracy_order <= 2)
          ? std::vector<std::size_t>{20, 40, 80, 160}
          : std::vector<std::size_t>{40, 80, 160, 320};

  const RefinementStudy study = RunRefinementStudy(
      resolutions, [&test_case, &function](std::size_t n) -> LevelResult {
        const UniformCartesianGrid<1> grid = MakeGrid(test_case.topology, n);
        RequirePeriodicSafe(function, grid);
        return LevelResult{
            grid.Spacing<0>(0),
            MaxPartialError(grid, function, test_case.accuracy_order)};
      });

  // A study refined past the round-off floor reports a falling order that
  // reads as a bug in the scheme. Check the precondition before the order.
  const RoundOffFloor floor = EstimateRoundOffFloor(study, 1.0, 1);
  EXPECT_FALSE(floor.limits_study)
      << "study is round-off limited (floor ~ " << floor.estimate << ")\n"
      << study.Table();

  EXPECT_TRUE(study.IsMonotone()) << study.Table();

  // Measured least-squares orders (R^2) as of the conversion:
  //   bounded  p=2 -> 1.9842 (0.999983)   periodic p=2 -> 1.9978 (1.000000)
  //   bounded  p=4 -> 3.9825 (0.999995)   periodic p=4 -> 3.9987 (1.000000)
  // The bounded cases sit further from the asymptote and fit less cleanly: the
  // one-sided edge stencils preserve the order but carry a larger error
  // constant, and the max norm is boundary-dominated. Separating interior from
  // boundary order is slice 2 (doc/design/verification.md).
  EXPECT_GE(study.ObservedOrder(),
            static_cast<double>(test_case.accuracy_order) - 0.1)
      << study.Table();
  EXPECT_GT(study.FitQuality(), 0.999) << study.Table();
}

INSTANTIATE_TEST_SUITE_P(
    Topologies, FirstDerivativeOrder,
    ::testing::Values(OrderCase{2, AxisTopology::Bounded},
                      OrderCase{4, AxisTopology::Bounded},
                      OrderCase{2, AxisTopology::Periodic},
                      OrderCase{4, AxisTopology::Periodic}),
    [](const ::testing::TestParamInfo<OrderCase>& info) {
      const std::string topology = info.param.topology == AxisTopology::Periodic
                                       ? "Periodic"
                                       : "Bounded";
      return topology + "Order" + std::to_string(info.param.accuracy_order);
    });

// --- Polynomial exactness: a width-3 stencil is exact for quadratics ---------
//
// Exactness, not order: the error is at round-off on every grid, so a
// refinement study over it would fit noise. Deliberately a separate test kind.

TEST(FiniteDifference, QuadraticIsExact) {
  const UniformCartesianGrid<1> grid(0.0, 2.0 * kPi, 50);
  EXPECT_LT(MaxPartialError(grid, Monomial1D(2), 2), 1e-9);
}

// --- 2D: per-axis correctness and N-genericity -------------------------------

TEST(FiniteDifference, TwoDimensionalPerAxis) {
  const UniformCartesianGrid<2> grid(0.0, 2.0 * kPi, 32, 0.0, 2.0 * kPi, 32);
  const AnalyticFunction<2> function = SineCosine2D();

  const auto f = SampleField<double>("f", grid, function.value);
  const FiniteDifference fd(4);
  const auto dfdx = fd.Partial<0>(f, grid);
  const auto dfdy = fd.Partial<1>(f, grid);

  const auto exact_x =
      SampleField<double>("exact_x", grid, function.first_derivative[0]);
  const auto exact_y =
      SampleField<double>("exact_y", grid, function.first_derivative[1]);

  EXPECT_LT(MaxNorm(ErrorField(dfdx, exact_x)), 1e-2);
  EXPECT_LT(MaxNorm(ErrorField(dfdy, exact_y)), 1e-2);
}

// --- 3D: cheap N=3 path on a linear field (exact for any axis) ---------------

TEST(FiniteDifference, ThreeDimensionalLinear) {
  const UniformCartesianGrid<3> grid(std::array<UniformAxis, 3>{
      UniformAxis(0.0, 1.0, 4), UniformAxis(0.0, 1.0, 4),
      UniformAxis(0.0, 1.0, 4)});
  const AnalyticFunction<3> function = Linear<3>({1.0, 2.0, 3.0});

  const auto f = SampleField<double>("f", grid, function.value);
  const FiniteDifference fd(2);

  EXPECT_LT(MaxNorm(ErrorField(
                fd.Partial<0>(f, grid),
                SampleField<double>("e", grid, function.first_derivative[0]))),
            1e-9);
  EXPECT_LT(MaxNorm(ErrorField(
                fd.Partial<1>(f, grid),
                SampleField<double>("e", grid, function.first_derivative[1]))),
            1e-9);
  EXPECT_LT(MaxNorm(ErrorField(
                fd.Partial<2>(f, grid),
                SampleField<double>("e", grid, function.first_derivative[2]))),
            1e-9);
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

// --- Periodic axes: stencils wrap the seam -----------------------------------

TEST(FiniteDifferencePeriodic, SeamUsesWrapNeighbors) {
  const std::size_t n = 8;
  const UniformCartesianGrid<1> grid = MakePeriodicGrid(n);
  const auto f = SampleField<double>("f", grid, Sine1D().value);

  const FiniteDifference fd(2);
  const Field<1, double> df = fd.Partial<0>(f, grid);

  // The p = 2 stencil at the seam must be the plain centered difference with
  // the wrapped neighbor, not a one-sided window.
  const double h = grid.Spacing<0>();
  EXPECT_NEAR((f(1) - f(n - 1)) / (2.0 * h), df(0), 1e-12);
  EXPECT_NEAR((f(0) - f(n - 2)) / (2.0 * h), df(n - 1), 1e-12);
}

// Mixed topology in 2D: periodic in x, bounded in y — the modulo remapping
// must touch only the differentiated axis.
TEST(FiniteDifferencePeriodic, TwoDimensionalMixedTopology) {
  const std::size_t nx_cells = 32;
  const UniformCartesianGrid<2> grid(
      std::array<UniformAxis, 2>{MakePeriodicAxis(0.0, 2.0 * kPi, nx_cells),
                                 UniformAxis(0.0, 2.0 * kPi, 32)},
      std::array<AxisTopology, 2>{AxisTopology::Periodic,
                                  AxisTopology::Bounded});
  const AnalyticFunction<2> function = SineCosine2D();
  RequirePeriodicSafe(function, grid);

  const auto f = SampleField<double>("f", grid, function.value);
  const FiniteDifference fd(4);

  EXPECT_LT(MaxNorm(ErrorField(
                fd.Partial<0>(f, grid),
                SampleField<double>("e", grid, function.first_derivative[0]))),
            1e-2);
  EXPECT_LT(MaxNorm(ErrorField(
                fd.Partial<1>(f, grid),
                SampleField<double>("e", grid, function.first_derivative[1]))),
            1e-2);
}

// The stencil-width validation is topology-independent: wrapping does not
// manufacture extra points.
TEST(FiniteDifferencePeriodic, AccuracyOrderTooHighThrows) {
  const UniformCartesianGrid<1> grid = MakePeriodicGrid(3);  // 3 points.
  Field<1, double> f("f", {3});
  const FiniteDifference fd(4);  // width 5 > 3 points.
  EXPECT_THROW(fd.Partial<0>(f, grid), std::invalid_argument);
}
