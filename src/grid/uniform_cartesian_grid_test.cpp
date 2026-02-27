#include <gtest/gtest.h>

#include <ranges>

#include "grid_point.h"
#include "uniform_cartesian_grid.h"
#include <numeric>

using namespace numerical_sandbox;

TEST(UniformCartesianGrid, Constructor) {
    const double x_min = 0.0;
    const double x_max = 1.0;
    const std::size_t n_steps_x = 10;

    UniformCartesianGrid<1> grid(x_min, x_max, n_steps_x);
    
    EXPECT_THROW(UniformCartesianGrid<1>(x_max, x_min, n_steps_x), std::invalid_argument);
    EXPECT_THROW(UniformCartesianGrid<1>(x_min, x_max, 0), std::invalid_argument);
}

class UniformCartesianGrid1DTest : public ::testing::Test {
protected:
    const double x_min = 0.0;
    const double x_max = 1.0;
    const std::size_t n_steps_x = 15;
    UniformCartesianGrid<1> grid;
    UniformCartesianGrid1DTest() : grid(x_min, x_max, n_steps_x) {}
};

TEST_F(UniformCartesianGrid1DTest, Grid) {
    EXPECT_EQ(1, grid.GetSpatialDimension());
    EXPECT_EQ(n_steps_x + 1, grid.NumPoints());
}

TEST_F(UniformCartesianGrid1DTest, StructuredGrid) {
    EXPECT_EQ(n_steps_x + 1, grid.NumPointsI());
}

TEST_F(UniformCartesianGrid1DTest, ValidIndex) {
    for (std::size_t i = 0; i <= n_steps_x; ++i) {
        EXPECT_TRUE(grid.ValidIndex(i));
    }
    EXPECT_FALSE(grid.ValidIndex(-1));
    EXPECT_FALSE(grid.ValidIndex(n_steps_x + 1));
}

TEST_F(UniformCartesianGrid1DTest, Dx) {
    const double expected_dx = (x_max - x_min) / n_steps_x;

    EXPECT_DOUBLE_EQ(expected_dx, grid.Dx());

    for (std::size_t i = 0; i < (grid.NumPoints()-1); ++i) {
        EXPECT_DOUBLE_EQ(expected_dx, grid.Dx(i));
    }
}

TEST_F(UniformCartesianGrid1DTest, Point) {
    for (std::size_t i = 0; i < grid.NumPoints(); ++i) {
        GridPoint<1> point = grid.Point(i);
        EXPECT_DOUBLE_EQ(x_min + i * (x_max - x_min) / n_steps_x, point.x);
    }
    EXPECT_THROW(grid.Point(-1), std::out_of_range);
    EXPECT_THROW(grid.Point(n_steps_x + 1), std::out_of_range);
}

TEST_F(UniformCartesianGrid1DTest, Indices) {
    std::vector<std::size_t> expected_indices(n_steps_x + 1);
    std::iota(expected_indices.begin(), expected_indices.end(), 0);

    //std::vector<std::size_t> actual_indices(grid.Indices().begin(), grid.Indices().end());
    std::vector<std::size_t> actual_indices(std::from_range, grid.Indices());

    EXPECT_EQ(expected_indices, actual_indices);
}
