import uniform_cartesian_grid;
import grid_point;

#include <gtest/gtest.h>

#include <ranges>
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
    static constexpr size_t spatial_dimension = 1;
    UniformCartesianGrid<spatial_dimension> grid;

    UniformCartesianGrid1DTest() : grid(x_min, x_max, n_steps_x) {}

    GridPoint<1> ExpectedPoint(std::size_t i) const {
        if (i > n_steps_x) {
            throw std::out_of_range("Index out of range.");
        }
        return GridPoint<1>{x_min + i * (x_max - x_min) / n_steps_x};
    }
};

TEST_F(UniformCartesianGrid1DTest, Grid) {
    EXPECT_EQ(spatial_dimension, grid.GetSpatialDimension());
    EXPECT_EQ(n_steps_x + 1, grid.NumPoints());
}

TEST_F(UniformCartesianGrid1DTest, StructuredGrid) {
    EXPECT_EQ(n_steps_x + 1, grid.NumPoints<0>());
    EXPECT_EQ(n_steps_x + 1, grid.NumPointsI());
    EXPECT_EQ(n_steps_x + 1, grid.NumPointsX());
}

TEST_F(UniformCartesianGrid1DTest, Indices) {
    std::vector<std::size_t> expected_indices(n_steps_x + 1);
    std::iota(expected_indices.begin(), expected_indices.end(), 0);

    const std::vector<std::size_t> actual_indices(std::from_range, grid.Indices());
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

TEST_F(UniformCartesianGrid1DTest, IsUniform) {
    EXPECT_TRUE(grid.IsUniform<0>());
}

TEST_F(UniformCartesianGrid1DTest, Point) {
    for (auto i : grid.Indices()) {
        const GridPoint<1> expected_point = ExpectedPoint(i);
        const GridPoint<1> actual_point = grid.Point(i);
        EXPECT_DOUBLE_EQ(expected_point.x(), actual_point.x());
    }
    EXPECT_THROW(grid.Point(-1), std::out_of_range);
    EXPECT_THROW(grid.Point(n_steps_x + 1), std::out_of_range);
}

//TEST_F(UniformCartesianGrid1DTest, Points) {
//
//    const std::vector<GridPoint<1>> expected_points =
//        std::views::iota(std::size_t{0}, n_steps_x + 1)
//        | std::views::transform([&](std::size_t i) { return ExpectedPoint(i); })
//        | std::ranges::to<std::vector<GridPoint<1>>>();
//
//    const std::vector<GridPoint<1>> actual_points(std::from_range, grid.Points());
//
//    for (auto [expected, actual] : std::views::zip(expected_points, actual_points)) {
//        EXPECT_DOUBLE_EQ(expected.x, actual.x);
//    }
//}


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
    static constexpr size_t spatial_dimension = 2;
    UniformCartesianGrid<spatial_dimension> grid;

    UniformCartesianGrid2DTest() : grid(x_min, x_max, n_steps_x, y_min, y_max, n_steps_y) {}

    GridPoint<spatial_dimension> ExpectedPoint(std::size_t i, std::size_t j) const {
        if (i > n_steps_x) {
            throw std::out_of_range("Index out of range.");
        }
        if (j > n_steps_y) {
            throw std::out_of_range("Index out of range.");
        }
        return GridPoint<spatial_dimension>{x_min + i * (x_max - x_min) / n_steps_x,
                                            y_min + j * (y_max - y_min) / n_steps_y};
    }
};

TEST_F(UniformCartesianGrid2DTest, Grid) {
    EXPECT_EQ(spatial_dimension, grid.GetSpatialDimension());
    EXPECT_EQ((n_steps_x + 1) * (n_steps_y + 1), grid.NumPoints());
}

TEST_F(UniformCartesianGrid2DTest, StructuredGrid) {
    EXPECT_EQ(n_steps_x + 1, grid.NumPoints<0>());
    EXPECT_EQ(n_steps_y + 1, grid.NumPoints<1>());
    EXPECT_EQ(n_steps_x + 1, grid.NumPointsI());
    EXPECT_EQ(n_steps_y + 1, grid.NumPointsJ());
    EXPECT_EQ(n_steps_x + 1, grid.NumPointsX());
    EXPECT_EQ(n_steps_y + 1, grid.NumPointsY());
}

TEST_F(UniformCartesianGrid2DTest, FlatIndices) {
    const std::size_t total = (n_steps_x + 1) * (n_steps_y + 1);
    std::vector<std::size_t> expected(total);
    std::iota(expected.begin(), expected.end(), 0);

    const std::vector<std::size_t> actual(std::from_range, grid.Indices());
    EXPECT_EQ(expected, actual);
}

TEST_F(UniformCartesianGrid2DTest, StructuredIndices) {
    std::vector<std::pair<std::size_t, std::size_t>> expected;
    for (std::size_t i = 0; i <= n_steps_x; ++i) {
        for (std::size_t j = 0; j <= n_steps_y; ++j) {
            expected.emplace_back(i, j);
        }
    }

    std::vector<std::pair<std::size_t, std::size_t>> actual;
    for (auto [i, j] : grid.StructuredIndices()) {
        actual.emplace_back(i, j);
    }
    EXPECT_EQ(expected, actual);
}

TEST_F(UniformCartesianGrid2DTest, IndicesAlong) {
    {
        std::vector<std::size_t> expected(n_steps_x + 1);
        std::iota(expected.begin(), expected.end(), 0);
        const std::vector<std::size_t> actual(std::from_range, grid.IndicesAlong<0>());
        EXPECT_EQ(expected, actual);
    }
    {
        std::vector<std::size_t> expected(n_steps_y + 1);
        std::iota(expected.begin(), expected.end(), 0);
        const std::vector<std::size_t> actual(std::from_range, grid.IndicesAlong<1>());
        EXPECT_EQ(expected, actual);
    }
}

TEST_F(UniformCartesianGrid2DTest, ValidIndex) {
    for (std::size_t flat : grid.Indices()) {
        EXPECT_TRUE(grid.ValidIndex(flat));
    }
    EXPECT_FALSE(grid.ValidIndex(grid.NumPoints()));
    EXPECT_FALSE(grid.ValidIndex(grid.NumPoints() + 100));
}

TEST_F(UniformCartesianGrid2DTest, DxDy) {
    const double expected_dx = (x_max - x_min) / n_steps_x;
    const double expected_dy = (y_max - y_min) / n_steps_y;

    EXPECT_DOUBLE_EQ(expected_dx, grid.Dx());
    EXPECT_DOUBLE_EQ(expected_dy, grid.Dy());

    for (auto [i, j] : grid.StructuredIndices()) {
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

TEST_F(UniformCartesianGrid2DTest, IsUniform) {
    EXPECT_TRUE(grid.IsUniform<0>());
    EXPECT_TRUE(grid.IsUniform<1>());
}

TEST_F(UniformCartesianGrid2DTest, Point) {
    for (auto [i, j] : grid.StructuredIndices()) {
        const GridPoint<spatial_dimension> expected_point = ExpectedPoint(i, j);
        const GridPoint<spatial_dimension> actual_point = grid.Point(i, j);
        EXPECT_DOUBLE_EQ(expected_point.x(), actual_point.x());
        EXPECT_DOUBLE_EQ(expected_point.y(), actual_point.y());
    }
    EXPECT_THROW(grid.Point(-1, 0), std::out_of_range);
    EXPECT_THROW(grid.Point(n_steps_x + 1, 0), std::out_of_range);
    EXPECT_THROW(grid.Point(0, -1), std::out_of_range);
    EXPECT_THROW(grid.Point(0, n_steps_y + 1), std::out_of_range);
}