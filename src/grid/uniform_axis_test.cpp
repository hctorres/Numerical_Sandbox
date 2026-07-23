import uniform_axis;

#include <gtest/gtest.h>

#include <cstddef>
#include <ranges>
#include <stdexcept>
#include <vector>

using namespace numerical_sandbox;

TEST(UniformAxis, Constructor) {
  UniformAxis axis(0.0, 1.0, 10);
  EXPECT_THROW(UniformAxis(1.0, 0.0, 10), std::invalid_argument);
  EXPECT_THROW(UniformAxis(0.0, 1.0, 0), std::invalid_argument);
}

TEST(UniformAxis, ValidIndex) {
  UniformAxis axis(0.0, 1.0, 10);
  for (std::size_t i = 0; i <= 10; ++i) {
    EXPECT_TRUE(axis.ValidIndex(i));
  }
  EXPECT_FALSE(axis.ValidIndex(-1));
  EXPECT_FALSE(axis.ValidIndex(11));
}

TEST(UniformAxis, NumPoints) {
  UniformAxis axis(0.0, 1.0, 10);
  EXPECT_EQ(11, axis.NumPoints());
}

TEST(UniformAxis, StepSize) {
  UniformAxis axis(0.0, 1.0, 10);
  EXPECT_DOUBLE_EQ(0.1, axis.StepSize());
}

TEST(UniformAxis, MinMax) {
  UniformAxis axis(-2.5, 7.5, 10);
  EXPECT_DOUBLE_EQ(-2.5, axis.Min());
  EXPECT_DOUBLE_EQ(7.5, axis.Max());
}

TEST(UniformAxis, Coordinate) {
  UniformAxis axis(0.0, 1.0, 10);
  EXPECT_DOUBLE_EQ(0.0, axis.Coordinate(0));
  EXPECT_DOUBLE_EQ(0.1, axis.Coordinate(1));
  EXPECT_DOUBLE_EQ(0.2, axis.Coordinate(2));
  EXPECT_DOUBLE_EQ(0.5, axis.Coordinate(5));
  EXPECT_DOUBLE_EQ(1.0, axis.Coordinate(10));
  EXPECT_THROW(axis.Coordinate(11), std::out_of_range);
}

TEST(UniformAxis, Indices) {
  UniformAxis axis(0.0, 1.0, 10);
  const std::vector<std::size_t> expected_indices = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  const std::vector<std::size_t> actual_indices(std::from_range, axis.Indices());
  EXPECT_EQ(expected_indices, actual_indices);
}

TEST(UniformAxis, Coordinates) {
  UniformAxis axis(0.0, 1.0, 10);
  const std::vector<double> expected_points = {0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0};
  const std::vector<double> actual_points(std::from_range, axis.Coordinates());

  constexpr double tol = 1e-12;
  for (auto [expected, actual] : std::views::zip(expected_points, actual_points)) {
    EXPECT_NEAR(expected, actual, tol);
  }
}

// Lock in the compile-time guarantee: constexpr construction + queries.
TEST(UniformAxis, Constexpr) {
  constexpr UniformAxis axis(0.0, 1.0, 10);
  static_assert(axis.NumPoints() == 11);
  static_assert(axis.Min() == 0.0);
  static_assert(axis.Max() == 1.0);
  static_assert(axis.StepSize() == (1.0 - 0.0) / 10);
  static_assert(axis.ValidIndex(0));
  static_assert(axis.ValidIndex(10));
  static_assert(!axis.ValidIndex(11));
  static_assert(axis.Coordinate(0) == 0.0);
  static_assert(axis.Coordinate(10) == 1.0);
  SUCCEED();
}

// --- MakePeriodicAxis: n points over the half-open [min, max) ---------------

// The requested point count is exactly what is stored, and the axis stops one
// step short of max: the endpoint is excluded, not duplicated.
TEST(MakePeriodicAxis, ExcludesTheEndpoint) {
  const std::size_t n_points = 8;
  const double h = 1.0 / static_cast<double>(n_points);
  const UniformAxis axis = MakePeriodicAxis(0.0, 1.0, n_points);

  EXPECT_EQ(n_points, axis.NumPoints());
  EXPECT_DOUBLE_EQ(h, axis.StepSize());
  EXPECT_DOUBLE_EQ(0.0, axis.Min());
  EXPECT_DOUBLE_EQ(1.0 - h, axis.Max());
  EXPECT_DOUBLE_EQ(1.0 - h, axis.Coordinate(n_points - 1));
}

// h = L / n_points, which is the same step a closed axis of n_points *steps*
// spans the same interval with. That identity is what lets the Domain layer
// spec a discretization in cells without branching on topology.
TEST(MakePeriodicAxis, StepIsIntervalOverPointCount) {
  const std::size_t n_points = 10;
  EXPECT_DOUBLE_EQ(0.5, MakePeriodicAxis(2.0, 7.0, n_points).StepSize());
  EXPECT_DOUBLE_EQ(UniformAxis(2.0, 7.0, n_points).StepSize(),
                   MakePeriodicAxis(2.0, 7.0, n_points).StepSize());
}

TEST(MakePeriodicAxis, RejectsFewerThanTwoPoints) {
  EXPECT_THROW(MakePeriodicAxis(0.0, 1.0, 1), std::invalid_argument);
  EXPECT_THROW(MakePeriodicAxis(0.0, 1.0, 0), std::invalid_argument);
}

// An inverted interval still fails, via UniformAxis's own validation.
TEST(MakePeriodicAxis, RejectsInvertedInterval) {
  EXPECT_THROW(MakePeriodicAxis(1.0, 0.0, 8), std::invalid_argument);
}

TEST(MakePeriodicAxis, Constexpr) {
  constexpr UniformAxis axis = MakePeriodicAxis(0.0, 1.0, 4);
  static_assert(axis.NumPoints() == 4);
  static_assert(axis.StepSize() == 0.25);
  static_assert(axis.Coordinate(3) == 0.75);
  SUCCEED();
}
