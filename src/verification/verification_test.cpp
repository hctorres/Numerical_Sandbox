// Tests for the verification harness itself.
//
// The harness judges the operators, so it has to be judged first — against
// synthetic data whose answer is known in closed form. An order-of-accuracy
// fit that is subtly wrong would quietly bless a broken scheme.
//
// Standard headers before the module imports: Clang + libstdc++ trip an
// asm-label redeclaration bug otherwise (doc/design/field_differentiation.md).
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

import verification;
import field;
import grid_point;
import structured_grid;
import uniform_axis;
import uniform_cartesian_grid;

using namespace numerical_sandbox;

namespace {

constexpr double kPi = std::numbers::pi;

// Periodic uniform grid over [0, 2pi) with n points (duplicate seam dropped).
UniformCartesianGrid<1> MakePeriodicGrid(std::size_t n_points) {
  return UniformCartesianGrid<1>(
      std::array<UniformAxis, 1>{MakePeriodicAxis(0.0, 2.0 * kPi, n_points)},
      std::array<AxisTopology, 1>{AxisTopology::Periodic});
}

// A study over a synthetic error law error = amplitude * h^order, with
// h = 1 / n. The recovered order must be the one we put in.
RefinementStudy SyntheticStudy(std::span<const std::size_t> resolutions,
                               double amplitude, double order) {
  return RunRefinementStudy(
      resolutions, [amplitude, order](std::size_t n) -> LevelResult {
        const double h = 1.0 / static_cast<double>(n);
        return LevelResult{h, amplitude * std::pow(h, order)};
      });
}

template <std::size_t SpatialDimension>
double TotalDualVolume(const StructuredGrid<SpatialDimension>& grid) {
  double total = 0.0;
  for (const std::size_t flat : grid.Indices()) {
    total += DualCellVolume(grid, grid.MultiIndex(flat));
  }
  return total;
}

}  // namespace

// --- Order recovery on a synthetic error law ---------------------------------

TEST(RefinementStudy, RecoversSyntheticOrder) {
  const std::array<std::size_t, 4> resolutions = {10, 20, 40, 80};

  for (const double order : {1.0, 2.0, 4.0, 6.0}) {
    const RefinementStudy study = SyntheticStudy(resolutions, 3.0, order);
    EXPECT_NEAR(study.ObservedOrder(), order, 1e-10) << study.Table();
    EXPECT_NEAR(study.FitQuality(), 1.0, 1e-12) << study.Table();
    EXPECT_TRUE(study.IsMonotone()) << study.Table();
  }
}

// The fit is over log h, so nothing requires a refinement ratio of 2.
TEST(RefinementStudy, RecoversOrderWithNonPowerOfTwoRatios) {
  const std::array<std::size_t, 3> resolutions = {20, 30, 45};
  const RefinementStudy study = SyntheticStudy(resolutions, 0.7, 2.0);

  EXPECT_NEAR(study.ObservedOrder(), 2.0, 1e-10) << study.Table();
  EXPECT_NEAR(study.FitQuality(), 1.0, 1e-12) << study.Table();
}

TEST(RefinementStudy, PairwiseOrdersMatchTheFitOnACleanLaw) {
  const std::array<std::size_t, 4> resolutions = {10, 20, 40, 80};
  const RefinementStudy study = SyntheticStudy(resolutions, 3.0, 2.0);

  const std::vector<double> pairwise = study.PairwiseOrders();
  ASSERT_EQ(pairwise.size(), 3u);
  for (const double order : pairwise) {
    EXPECT_NEAR(order, 2.0, 1e-10) << study.Table();
  }
}

TEST(RefinementStudy, DetectsNonMonotoneError) {
  const std::vector<RefinementLevel> levels = {
      {10, 0.1, 1e-2}, {20, 0.05, 1e-3}, {40, 0.025, 5e-3}};
  const RefinementStudy study(levels);

  EXPECT_FALSE(study.IsMonotone()) << study.Table();
}

// Two points fit a line exactly, so an R^2 of 1.0 would mean nothing.
TEST(RefinementStudy, FitQualityIsNaNBelowThreeLevels) {
  const std::array<std::size_t, 2> resolutions = {10, 20};
  const RefinementStudy study = SyntheticStudy(resolutions, 3.0, 2.0);

  EXPECT_NEAR(study.ObservedOrder(), 2.0, 1e-10);
  EXPECT_TRUE(std::isnan(study.FitQuality()));
}

// An exactly-zero error means the scheme is exact for this function — a
// different property from having an order of accuracy, and log(0) is not it.
TEST(RefinementStudy, ZeroErrorYieldsNaNOrderRatherThanInfinity) {
  const std::vector<RefinementLevel> levels = {
      {10, 0.1, 0.0}, {20, 0.05, 0.0}, {40, 0.025, 0.0}};
  const RefinementStudy study(levels);

  EXPECT_TRUE(std::isnan(study.ObservedOrder()));
  EXPECT_TRUE(std::isnan(study.FitQuality()));
}

TEST(RefinementStudy, TableReportsEveryLevel) {
  const std::array<std::size_t, 3> resolutions = {10, 20, 40};
  const RefinementStudy study = SyntheticStudy(resolutions, 3.0, 2.0);

  const std::string table = study.Table();
  EXPECT_NE(table.find("level"), std::string::npos);
  EXPECT_NE(table.find("least-squares order"), std::string::npos);
  // Header, one row per level, and the summary line.
  EXPECT_EQ(std::count(table.begin(), table.end(), '\n'), 5);
}

// --- Round-off floor ---------------------------------------------------------

TEST(RoundOffFloorTest, FlagsAStudyRefinedIntoNoise) {
  // Error already at the floor: eps/h with h = 1e-6 is ~2e-10.
  const std::vector<RefinementLevel> levels = {
      {100, 1e-4, 1e-12}, {1000, 1e-5, 1e-12}, {10000, 1e-6, 1e-12}};
  const RefinementStudy study(levels);

  const RoundOffFloor floor = EstimateRoundOffFloor(study, 1.0, 1);
  EXPECT_TRUE(floor.limits_study);
  EXPECT_GT(floor.estimate, 0.0);
}

TEST(RoundOffFloorTest, LeavesAHealthyStudyAlone) {
  const std::array<std::size_t, 4> resolutions = {20, 40, 80, 160};
  const RefinementStudy study = SyntheticStudy(resolutions, 1.0, 2.0);

  const RoundOffFloor floor = EstimateRoundOffFloor(study, 1.0, 1);
  EXPECT_FALSE(floor.limits_study);
}

// --- Richardson --------------------------------------------------------------

TEST(Richardson, RecoversOrderAndExactValue) {
  // f(h) = 7 + 0.5 h^2 sampled at h = 4, 2, 1.
  const RichardsonResult result = RichardsonEstimate(15.0, 9.0, 7.5, 2.0);

  EXPECT_TRUE(result.in_asymptotic_range);
  EXPECT_NEAR(result.observed_order, 2.0, 1e-12);
  EXPECT_NEAR(result.extrapolated, 7.0, 1e-12);
}

TEST(Richardson, ReportsOscillatorySequenceRatherThanReturningNaN) {
  const RichardsonResult result = RichardsonEstimate(1.0, 2.0, 1.0, 2.0);

  EXPECT_FALSE(result.in_asymptotic_range);
  EXPECT_TRUE(std::isnan(result.observed_order));
}

TEST(Richardson, ConvergedSequenceIsNotAsymptotic) {
  const RichardsonResult result = RichardsonEstimate(5.0, 5.0, 5.0, 2.0);

  EXPECT_FALSE(result.in_asymptotic_range);
}

TEST(Richardson, RejectsRatioAtOrBelowOne) {
  EXPECT_THROW(RichardsonEstimate(15.0, 9.0, 7.5, 1.0), std::invalid_argument);
}

// --- Index decode ------------------------------------------------------------

// DecodeRowMajor duplicates StructuredGrid::MultiIndex's arithmetic (the
// standard has no inverse of a layout mapping). Pin them together so they
// cannot drift.
TEST(DecodeRowMajorTest, AgreesWithStructuredGridMultiIndex) {
  const UniformCartesianGrid<2> grid_2d(0.0, 1.0, 4, 0.0, 2.0, 7);
  const std::array<std::size_t, 2> extents_2d = {grid_2d.NumPoints<0>(),
                                                 grid_2d.NumPoints<1>()};
  for (const std::size_t flat : grid_2d.Indices()) {
    EXPECT_EQ(DecodeRowMajor<2>(extents_2d, flat), grid_2d.MultiIndex(flat));
  }

  const UniformCartesianGrid<3> grid_3d(std::array<UniformAxis, 3>{
      UniformAxis(0.0, 1.0, 3), UniformAxis(0.0, 1.0, 4),
      UniformAxis(0.0, 1.0, 5)});
  const std::array<std::size_t, 3> extents_3d = {
      grid_3d.NumPoints<0>(), grid_3d.NumPoints<1>(), grid_3d.NumPoints<2>()};
  for (const std::size_t flat : grid_3d.Indices()) {
    EXPECT_EQ(DecodeRowMajor<3>(extents_3d, flat), grid_3d.MultiIndex(flat));
  }
}

// --- Sampling and error fields -----------------------------------------------

TEST(SampleFieldTest, EvaluatesAtEveryGridPoint) {
  const UniformCartesianGrid<1> grid(0.0, 1.0, 4);  // 5 points, h = 0.25.
  const auto f = SampleField<double>(
      "f", grid, [](const GridPoint<1>& p) { return 2.0 * p.x(); });

  ASSERT_EQ(f.Size(), grid.NumPoints());
  for (const std::size_t i : grid.Indices()) {
    EXPECT_NEAR(f(i), 2.0 * grid.Point(i).x(), 1e-15) << "at i = " << i;
  }
}

TEST(SampleFieldTest, MatchesGridOrderingIn2D) {
  const UniformCartesianGrid<2> grid(0.0, 1.0, 3, 0.0, 1.0, 4);
  const auto f = SampleField<double>(
      "f", grid, [](const GridPoint<2>& p) { return p.x() + 10.0 * p.y(); });

  for (const std::size_t flat : grid.Indices()) {
    const auto idx = grid.MultiIndex(flat);
    const auto p = grid.Point(idx[0], idx[1]);
    EXPECT_NEAR(f(idx[0], idx[1]), p.x() + 10.0 * p.y(), 1e-15);
  }
}

TEST(ErrorFieldTest, IsThePointwiseDifference) {
  Field<1, double> computed("u", {3});
  Field<1, double> exact("u_exact", {3});
  computed(0) = 1.0;
  computed(1) = 2.0;
  computed(2) = 3.0;
  exact(0) = 1.5;
  exact(1) = 2.0;
  exact(2) = 1.0;

  const auto error = ErrorField(computed, exact);
  EXPECT_NEAR(error(0), -0.5, 1e-15);
  EXPECT_NEAR(error(1), 0.0, 1e-15);
  EXPECT_NEAR(error(2), 2.0, 1e-15);
}

TEST(ErrorFieldTest, ExtentMismatchThrows) {
  const Field<1, double> computed("u", {3});
  const Field<1, double> exact("u_exact", {4});

  EXPECT_THROW(ErrorField(computed, exact), std::invalid_argument);
}

// --- Dual-cell measure -------------------------------------------------------

TEST(DualCellVolumeTest, WeightsSumToTheDomainLengthWhenBounded) {
  const UniformCartesianGrid<1> grid(0.0, 3.0, 10);
  EXPECT_NEAR(TotalDualVolume(grid), 3.0, 1e-12);
}

TEST(DualCellVolumeTest, WeightsSumToThePeriodWhenPeriodic) {
  const UniformCartesianGrid<1> grid = MakePeriodicGrid(8);
  EXPECT_NEAR(TotalDualVolume(grid), 2.0 * kPi, 1e-12);
}

TEST(DualCellVolumeTest, WeightsSumToTheAreaIn2D) {
  const UniformCartesianGrid<2> grid(0.0, 1.0, 5, 0.0, 2.0, 7);
  EXPECT_NEAR(TotalDualVolume(grid), 2.0, 1e-12);
}

TEST(DualCellVolumeTest, WeightsSumToTheAreaOnMixedTopology) {
  const UniformCartesianGrid<2> grid(
      std::array<UniformAxis, 2>{MakePeriodicAxis(0.0, 2.0 * kPi, 8),
                                 UniformAxis(0.0, 2.0, 6)},
      std::array<AxisTopology, 2>{AxisTopology::Periodic,
                                  AxisTopology::Bounded});
  EXPECT_NEAR(TotalDualVolume(grid), 2.0 * kPi * 2.0, 1e-12);
}

TEST(DualCellVolumeTest, BoundedEndPointsCarryHalfWeight) {
  const UniformCartesianGrid<1> grid(0.0, 1.0, 4);  // h = 0.25.
  EXPECT_NEAR(DualCellVolume(grid, {0}), 0.125, 1e-15);
  EXPECT_NEAR(DualCellVolume(grid, {2}), 0.25, 1e-15);
  EXPECT_NEAR(DualCellVolume(grid, {4}), 0.125, 1e-15);
}

TEST(DualCellVolumeTest, PeriodicPointsAllCarryFullWeight) {
  const UniformCartesianGrid<1> grid = MakePeriodicGrid(8);
  const double h = 2.0 * kPi / 8.0;
  EXPECT_NEAR(DualCellVolume(grid, {0}), h, 1e-15);
  EXPECT_NEAR(DualCellVolume(grid, {7}), h, 1e-15);
}

TEST(DualCellVolumeTest, IndexOutOfRangeThrows) {
  const UniformCartesianGrid<1> grid(0.0, 1.0, 4);  // 5 points.
  EXPECT_THROW(DualCellVolume(grid, {5}), std::out_of_range);
}

// --- Norms -------------------------------------------------------------------

TEST(Norms, ConstantErrorFieldNormsToItsMagnitude) {
  const UniformCartesianGrid<1> bounded(0.0, 1.0, 10);
  const auto constant_bounded = SampleField<double>(
      "e", bounded, [](const GridPoint<1>&) { return -0.75; });
  EXPECT_NEAR(MaxNorm(constant_bounded), 0.75, 1e-15);
  EXPECT_NEAR(L1Norm(constant_bounded, bounded), 0.75, 1e-15);
  EXPECT_NEAR(L2Norm(constant_bounded, bounded), 0.75, 1e-15);

  const UniformCartesianGrid<1> periodic = MakePeriodicGrid(16);
  const auto constant_periodic = SampleField<double>(
      "e", periodic, [](const GridPoint<1>&) { return 2.0; });
  EXPECT_NEAR(L2Norm(constant_periodic, periodic), 2.0, 1e-15);
}

TEST(Norms, MaxNormReducesOverMaskedPointsOnly) {
  Field<1, double> error("e", {5});
  error(0) = 1.0;
  error(1) = -10.0;
  error(2) = 2.0;
  error(3) = 20.0;
  error(4) = 3.0;

  EXPECT_NEAR(MaxNorm(error), 20.0, 1e-15);

  const PointPredicate<1> even = [](std::array<std::size_t, 1> idx) {
    return idx[0] % 2 == 0;
  };
  EXPECT_NEAR(MaxNorm(error, even), 3.0, 1e-15);
}

TEST(Norms, ExtentMismatchAgainstTheGridThrows) {
  const UniformCartesianGrid<1> grid(0.0, 1.0, 10);  // 11 points.
  const Field<1, double> error("e", {5});

  EXPECT_THROW(L2Norm(error, grid), std::invalid_argument);
  EXPECT_THROW(L1Norm(error, grid), std::invalid_argument);
}

// --- Regions -----------------------------------------------------------------

TEST(Regions, InteriorMaskExcludesTheBoundedEdgeLayer) {
  const UniformCartesianGrid<1> grid(0.0, 1.0, 10);  // 11 points.
  const PointPredicate<1> interior = InteriorMask(grid, 2);

  EXPECT_FALSE(interior({0}));
  EXPECT_FALSE(interior({1}));
  EXPECT_TRUE(interior({2}));
  EXPECT_TRUE(interior({8}));
  EXPECT_FALSE(interior({9}));
  EXPECT_FALSE(interior({10}));
}

TEST(Regions, PeriodicAxisContributesNoBoundary) {
  const UniformCartesianGrid<1> grid = MakePeriodicGrid(8);
  const PointPredicate<1> interior = InteriorMask(grid, 2);
  const PointPredicate<1> boundary = BoundaryLayerMask(grid, 2);

  for (const std::size_t i : grid.Indices()) {
    EXPECT_TRUE(interior({i})) << "at i = " << i;
    EXPECT_FALSE(boundary({i})) << "at i = " << i;
  }
}

TEST(Regions, MixedTopologyMasksOnlyTheBoundedAxis) {
  const UniformCartesianGrid<2> grid(
      std::array<UniformAxis, 2>{MakePeriodicAxis(0.0, 2.0 * kPi, 8),
                                 UniformAxis(0.0, 1.0, 6)},
      std::array<AxisTopology, 2>{AxisTopology::Periodic,
                                  AxisTopology::Bounded});
  const PointPredicate<2> boundary = BoundaryLayerMask(grid, 1);

  // Every x is interior; only the first and last y rows are boundary.
  EXPECT_TRUE(boundary({0, 0}));
  EXPECT_TRUE(boundary({4, 0}));
  EXPECT_FALSE(boundary({0, 3}));
  EXPECT_TRUE(boundary({0, 6}));
}

// An empty region must not read as a perfect score.
TEST(Regions, EmptyRegionNormsToNaNRatherThanZero) {
  const UniformCartesianGrid<1> grid = MakePeriodicGrid(8);
  const auto error = SampleField<double>(
      "e", grid, [](const GridPoint<1>& p) { return std::sin(p.x()); });
  const PointPredicate<1> boundary = BoundaryLayerMask(grid, 1);

  EXPECT_TRUE(std::isnan(MaxNorm(error, boundary)));
  EXPECT_TRUE(std::isnan(L1Norm(error, grid, boundary)));
  EXPECT_TRUE(std::isnan(L2Norm(error, grid, boundary)));
}

// --- Analytic function catalogue ---------------------------------------------

TEST(AnalyticFunctions, SineDerivativesAreConsistent) {
  const AnalyticFunction<1> sine = Sine1D();
  const GridPoint<1> p(0.3);

  EXPECT_NEAR(sine.value(p), std::sin(0.3), 1e-15);
  EXPECT_NEAR(sine.first_derivative[0](p), std::cos(0.3), 1e-15);
  EXPECT_NEAR(sine.second_derivative[0](p), -std::sin(0.3), 1e-15);
  EXPECT_TRUE(sine.periodic_safe);
}

TEST(AnalyticFunctions, MonomialHandlesLowDegreesWithoutNaN) {
  const AnalyticFunction<1> constant = Monomial1D(0);
  const AnalyticFunction<1> linear = Monomial1D(1);
  const AnalyticFunction<1> quadratic = Monomial1D(2);
  const GridPoint<1> origin(0.0);

  EXPECT_NEAR(constant.first_derivative[0](origin), 0.0, 1e-15);
  EXPECT_NEAR(constant.second_derivative[0](origin), 0.0, 1e-15);
  EXPECT_NEAR(linear.first_derivative[0](origin), 1.0, 1e-15);
  EXPECT_NEAR(linear.second_derivative[0](origin), 0.0, 1e-15);
  EXPECT_NEAR(quadratic.second_derivative[0](origin), 2.0, 1e-15);
}

TEST(AnalyticFunctions, LinearIsNGeneric) {
  const AnalyticFunction<3> linear = Linear<3>({1.0, 2.0, 3.0});
  const GridPoint<3> p(0.5, 0.25, 0.125);

  EXPECT_NEAR(linear.value(p), 0.5 + 0.5 + 0.375, 1e-15);
  EXPECT_NEAR(linear.first_derivative[0](p), 1.0, 1e-15);
  EXPECT_NEAR(linear.first_derivative[2](p), 3.0, 1e-15);
  EXPECT_NEAR(linear.second_derivative[1](p), 0.0, 1e-15);
}

// A non-periodic function on a periodic grid measures the test's own jump
// discontinuity, not the scheme. Reject it up front.
TEST(AnalyticFunctions, NonPeriodicFunctionOnAPeriodicGridThrows) {
  const UniformCartesianGrid<1> periodic = MakePeriodicGrid(8);
  const UniformCartesianGrid<1> bounded(0.0, 1.0, 8);

  EXPECT_THROW(RequirePeriodicSafe(Monomial1D(2), periodic),
               std::invalid_argument);
  EXPECT_NO_THROW(RequirePeriodicSafe(Monomial1D(2), bounded));
  EXPECT_NO_THROW(RequirePeriodicSafe(Sine1D(), periodic));
}
