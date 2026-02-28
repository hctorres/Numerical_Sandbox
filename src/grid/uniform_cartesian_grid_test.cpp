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

TEST_F(UniformCartesianGrid1DTest, Indices) {
    std::vector<std::size_t> expected_indices(n_steps_x + 1);
    std::iota(expected_indices.begin(), expected_indices.end(), 0);

    //std::vector<std::size_t> actual_indices(grid.Indices().begin(), grid.Indices().end());
    std::vector<std::size_t> actual_indices(std::from_range, grid.Indices());
    EXPECT_EQ(expected_indices, actual_indices);
}

TEST_F(UniformCartesianGrid1DTest, ValidIndex) {
    for (auto i : grid.Indices()) {
        EXPECT_TRUE(grid.ValidIndex(i));
    }
    EXPECT_FALSE(grid.ValidIndex(-1));
    EXPECT_FALSE(grid.ValidIndex(n_steps_x + 1));
}

TEST_F(UniformCartesianGrid1DTest, Dx) {
    const double expected_dx = (x_max - x_min) / n_steps_x;

    EXPECT_DOUBLE_EQ(expected_dx, grid.Dx());

    for (auto i : grid.Indices()) {
        if (i < grid.NumPoints() - 1) {
            EXPECT_DOUBLE_EQ(expected_dx, grid.Dx(i));
        } else {
            EXPECT_THROW(grid.Dx(i), std::out_of_range);
        }
    }
}

TEST_F(UniformCartesianGrid1DTest, Point) {
    for (auto i : grid.Indices()) {
        GridPoint<1> point = grid.Point(i);
        EXPECT_DOUBLE_EQ(x_min + i * (x_max - x_min) / n_steps_x, point.x);
    }
    EXPECT_THROW(grid.Point(-1), std::out_of_range);
    EXPECT_THROW(grid.Point(n_steps_x + 1), std::out_of_range);
}


// 2D tests would be similar, but with additional checks for the y-dimension and the Point method would need to check both x and y coordinates.
TEST(UniformCartesianGrid, Constructor2D) {
    const double x_min = 0.0;
    const double x_max = 1.0;
    const std::size_t n_steps_x = 10;
    const double y_min = 0.0;
    const double y_max = 1.0;
    const std::size_t n_steps_y = 20;

    UniformCartesianGrid<2> grid(x_min, x_max, n_steps_x, y_min, y_max, n_steps_y);
    
    EXPECT_THROW(UniformCartesianGrid<2>(x_max, x_min, n_steps_x, y_min, y_max, n_steps_y), std::invalid_argument);
    EXPECT_THROW(UniformCartesianGrid<2>(x_min, x_max, 0, y_min, y_max, n_steps_y), std::invalid_argument);
    EXPECT_THROW(UniformCartesianGrid<2>(x_min, x_max, n_steps_x, y_max, y_min, n_steps_y), std::invalid_argument);
    EXPECT_THROW(UniformCartesianGrid<2>(x_min, x_max, n_steps_x, y_min, y_max, 0), std::invalid_argument);
}

class UniformCartesianGrid2DTest : public ::testing::Test {
protected:
    const double x_min = 0.0;
    const double x_max = 1.0;
    const std::size_t n_steps_x = 15;
    const double y_min = 0.0;
    const double y_max = 1.0;
    const std::size_t n_steps_y = 20;
    UniformCartesianGrid<2> grid;

    UniformCartesianGrid2DTest() : grid(x_min, x_max, n_steps_x, y_min, y_max, n_steps_y) {}
};

TEST_F(UniformCartesianGrid2DTest, Grid) {
    EXPECT_EQ(2, grid.GetSpatialDimension());
    EXPECT_EQ((n_steps_x + 1) * (n_steps_y + 1), grid.NumPoints());
}

TEST_F(UniformCartesianGrid2DTest, StructuredGrid) {
    EXPECT_EQ(n_steps_x + 1, grid.NumPointsI());
    EXPECT_EQ(n_steps_y + 1, grid.NumPointsJ());
}

TEST_F(UniformCartesianGrid2DTest, Indices) {
    std::vector<std::pair<std::size_t, std::size_t>> expected_indices;
    for (std::size_t i = 0; i <= n_steps_x; ++i) {
        for (std::size_t j = 0; j <= n_steps_y; ++j) {
            expected_indices.emplace_back(i, j);
        }
    }

    std::vector<std::pair<std::size_t, std::size_t>> actual_indices(std::from_range, grid.Indices());
    EXPECT_EQ(expected_indices, actual_indices);

    // test IndicesX and IndicesY separately
    for (auto [steps, indices_fn] : std::initializer_list<std::pair<std::size_t, decltype(&UniformCartesianGrid<2>::IndicesX)>>{
            {n_steps_x, &UniformCartesianGrid<2>::IndicesX},
            {n_steps_y, &UniformCartesianGrid<2>::IndicesY}}) {
        std::vector<std::size_t> expected(steps + 1);
        std::iota(expected.begin(), expected.end(), 0);
        std::vector<std::size_t> actual(std::from_range, (grid.*indices_fn)());
        EXPECT_EQ(expected, actual);
    }
}

TEST_F(UniformCartesianGrid2DTest, ValidIndex) {
    for (auto [i, j] : grid.Indices()) {
        EXPECT_TRUE(grid.ValidIndex(i, j));
    }
    EXPECT_FALSE(grid.ValidIndex(-1, 0));
    EXPECT_FALSE(grid.ValidIndex(n_steps_x + 1, 0));
    EXPECT_FALSE(grid.ValidIndex(0, -1));
    EXPECT_FALSE(grid.ValidIndex(0, n_steps_y + 1));
}

TEST_F(UniformCartesianGrid2DTest, DxDy) {
    const double expected_dx = (x_max - x_min) / n_steps_x;
    const double expected_dy = (y_max - y_min) / n_steps_y;

    EXPECT_DOUBLE_EQ(expected_dx, grid.Dx());
    EXPECT_DOUBLE_EQ(expected_dy, grid.Dy());

    for (auto [i, j] : grid.Indices()) {
        if (i < n_steps_x) {
            EXPECT_DOUBLE_EQ(expected_dx, grid.Dx(i));
        } else {
            EXPECT_THROW(grid.Dx(i), std::out_of_range);
        }
        if (j < n_steps_y) {
            EXPECT_DOUBLE_EQ(expected_dy, grid.Dy(j));
        } else {
            EXPECT_THROW(grid.Dy(j), std::out_of_range);
        }
    }
}