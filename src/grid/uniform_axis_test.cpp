import uniform_axis;

#include <gtest/gtest.h>

#include <vector>
#include <ranges>

using namespace numerical_sandbox;

//##############################################################################
// Axis tests
//##############################################################################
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

TEST(UniformAxis, Coordinate) {
  UniformAxis axis(0.0, 1.0, 10);
  EXPECT_DOUBLE_EQ(0.0, axis.Point(0));
  EXPECT_DOUBLE_EQ(0.1, axis.Point(1));
  EXPECT_DOUBLE_EQ(0.2, axis.Point(2));
  EXPECT_DOUBLE_EQ(0.5, axis.Point(5));
  EXPECT_DOUBLE_EQ(1.0, axis.Point(10));
}

TEST(UniformAxis, Indices) {
    UniformAxis axis(0.0, 1.0, 10);
    const std::vector<std::size_t> expected_indices = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    //std::vector<std::size_t> actual_indices(axis.Indices().begin(), axis.Indices().end());
    const std::vector<std::size_t> actual_indices(std::from_range, axis.Indices());
    EXPECT_EQ(expected_indices, actual_indices);
}

TEST(UniformAxis, Points) {
    UniformAxis axis(0.0, 1.0, 10);
    const std::vector<double> expected_points = {0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0};
    //std::vector<double> actual_points(axis.Points().begin(), axis.Points().end());
    const std::vector<double> actual_points(std::from_range, axis.Points());

    constexpr double tol = 1e-12;
    for (auto [expected, actual] : std::views::zip(expected_points, actual_points)) {
        EXPECT_NEAR(expected, actual, tol);
    }

}