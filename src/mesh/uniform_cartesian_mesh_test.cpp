import uniform_cartesian_mesh;
import grid_point;

#include <gtest/gtest.h>

#include <cstddef>
#include <numeric>
#include <ranges>
#include <stdexcept>
#include <vector>

using namespace numerical_sandbox;

namespace {

void ExpectIotaContents(std::size_t expected_size,
                        std::ranges::range auto range) {
    std::vector<std::size_t> expected(expected_size);
    std::iota(expected.begin(), expected.end(), 0);
    EXPECT_EQ(expected,
              std::vector<std::size_t>(std::from_range, range));
}

}  // namespace

TEST(UniformCartesianMesh, Constructor) {
    const double x_min = 0.0;
    const double x_max = 1.0;
    const std::size_t n_cells = 10;

    UniformCartesianMesh<1> mesh(x_min, x_max, n_cells);

    EXPECT_THROW(UniformCartesianMesh<1>(x_max, x_min, n_cells), std::invalid_argument);
    EXPECT_THROW(UniformCartesianMesh<1>(x_min, x_max, 0), std::invalid_argument);
}

class UniformCartesianMesh1DTest : public ::testing::Test {
protected:
    const double x_min = 0.0;
    const double x_max = 1.0;
    const std::size_t n_cells = 15;
    UniformCartesianMesh<1> mesh;
    UniformCartesianMesh1DTest() : mesh(x_min, x_max, n_cells) {}
};

TEST_F(UniformCartesianMesh1DTest, Mesh) {
    EXPECT_EQ(1, mesh.GetSpatialDimension());
    EXPECT_EQ(n_cells, mesh.NCells());
    EXPECT_EQ(n_cells + 1, mesh.NVerts());
    EXPECT_EQ(n_cells + 1, mesh.NFaces());
}

TEST_F(UniformCartesianMesh1DTest, StructuredMesh) {
    EXPECT_EQ(n_cells, mesh.NCellX());
    EXPECT_EQ(n_cells + 1, mesh.NVertX());
    EXPECT_EQ(n_cells + 1, mesh.NFaceX());

    for (std::size_t i = 0; i < mesh.NCellX(); ++i) {
        EXPECT_TRUE(mesh.ValidCellIndex(i));
    }
    EXPECT_FALSE(mesh.ValidCellIndex(mesh.NCells()));

    for (std::size_t i = 0; i < mesh.NFaceX(); ++i) {
        EXPECT_TRUE(mesh.ValidFaceIndex(i));
    }
    EXPECT_FALSE(mesh.ValidFaceIndex(mesh.NFaces()));

    for (std::size_t i = 0; i < mesh.NVertX(); ++i) {
        EXPECT_TRUE(mesh.ValidVertexIndex(i));
    }
    EXPECT_FALSE(mesh.ValidVertexIndex(mesh.NVerts()));
}

TEST_F(UniformCartesianMesh1DTest, FlatIndices) {
    ExpectIotaContents(n_cells, mesh.CellIndices());
    ExpectIotaContents(n_cells + 1, mesh.VertIndices());
    ExpectIotaContents(n_cells + 1, mesh.FaceIndices());
}

TEST_F(UniformCartesianMesh1DTest, Vertex) {
    for (std::size_t i = 0; i <= n_cells; ++i) {
        GridPoint<1> vertex = mesh.Vertex(i);
        EXPECT_DOUBLE_EQ(x_min + i * (x_max - x_min) / n_cells, vertex.x());
    }
    EXPECT_THROW(mesh.Vertex(n_cells + 1), std::out_of_range);
}

TEST(UniformCartesianMesh, Constructor2D) {
    const double x_min = 0.0;
    const double x_max = 1.0;
    const std::size_t n_cells_x = 10;
    const double y_min = 0.0;
    const double y_max = 1.0;
    const std::size_t n_cells_y = 20;

    UniformCartesianMesh<2> mesh(x_min, x_max, n_cells_x, y_min, y_max, n_cells_y);

    EXPECT_THROW(UniformCartesianMesh<2>(x_max, x_min, n_cells_x, y_min, y_max, n_cells_y),
                 std::invalid_argument);
    EXPECT_THROW(UniformCartesianMesh<2>(x_min, x_max, 0, y_min, y_max, n_cells_y),
                 std::invalid_argument);
    EXPECT_THROW(UniformCartesianMesh<2>(x_min, x_max, n_cells_x, y_max, y_min, n_cells_y),
                 std::invalid_argument);
    EXPECT_THROW(UniformCartesianMesh<2>(x_min, x_max, n_cells_x, y_min, y_max, 0),
                 std::invalid_argument);
}

class UniformCartesianMesh2DTest : public ::testing::Test {
protected:
    const double x_min = 0.0;
    const double x_max = 1.0;
    const std::size_t n_cells_x = 15;
    const double y_min = 0.0;
    const double y_max = 1.0;
    const std::size_t n_cells_y = 20;
    UniformCartesianMesh<2> mesh;
    UniformCartesianMesh2DTest()
        : mesh(x_min, x_max, n_cells_x, y_min, y_max, n_cells_y) {}
};

TEST_F(UniformCartesianMesh2DTest, Mesh) {
    EXPECT_EQ(2, mesh.GetSpatialDimension());
    EXPECT_EQ(n_cells_x * n_cells_y, mesh.NCells());
    EXPECT_EQ((n_cells_x + 1) * (n_cells_y + 1), mesh.NVerts());
    EXPECT_EQ((n_cells_x + 1) * n_cells_y + n_cells_x * (n_cells_y + 1),
              mesh.NFaces());
}

TEST_F(UniformCartesianMesh2DTest, StructuredMesh) {
    EXPECT_EQ(n_cells_x, mesh.NCellX());
    EXPECT_EQ(n_cells_y, mesh.NCellY());
    EXPECT_EQ(n_cells_x + 1, mesh.NVertX());
    EXPECT_EQ(n_cells_y + 1, mesh.NVertY());
    EXPECT_EQ((n_cells_x + 1) * n_cells_y, mesh.NFaceX());
    EXPECT_EQ(n_cells_x * (n_cells_y + 1), mesh.NFaceY());
}

TEST_F(UniformCartesianMesh2DTest, FlatIndices) {
    const std::size_t n_cells_total = n_cells_x * n_cells_y;
    const std::size_t n_verts_total = (n_cells_x + 1) * (n_cells_y + 1);
    const std::size_t n_faces_total =
        (n_cells_x + 1) * n_cells_y + n_cells_x * (n_cells_y + 1);

    ExpectIotaContents(n_cells_total, mesh.CellIndices());
    ExpectIotaContents(n_verts_total, mesh.VertIndices());
    ExpectIotaContents(n_faces_total, mesh.FaceIndices());

    EXPECT_TRUE(mesh.ValidCellIndex(n_cells_total - 1));
    EXPECT_FALSE(mesh.ValidCellIndex(n_cells_total));
    EXPECT_TRUE(mesh.ValidVertexIndex(n_verts_total - 1));
    EXPECT_FALSE(mesh.ValidVertexIndex(n_verts_total));
    EXPECT_TRUE(mesh.ValidFaceIndex(n_faces_total - 1));
    EXPECT_FALSE(mesh.ValidFaceIndex(n_faces_total));
}

TEST_F(UniformCartesianMesh2DTest, Vertex) {
    // Multi-index variadic form.
    for (std::size_t i = 0; i <= n_cells_x; ++i) {
        for (std::size_t j = 0; j <= n_cells_y; ++j) {
            const GridPoint<2> vertex = mesh.Vertex(i, j);
            EXPECT_DOUBLE_EQ(x_min + i * (x_max - x_min) / n_cells_x,
                             vertex.x());
            EXPECT_DOUBLE_EQ(y_min + j * (y_max - y_min) / n_cells_y,
                             vertex.y());
        }
    }
    EXPECT_THROW(mesh.Vertex(n_cells_x + 1, 0), std::out_of_range);
    EXPECT_THROW(mesh.Vertex(0, n_cells_y + 1), std::out_of_range);

    // Flat form delegates to the grid's row-major decode.
    const GridPoint<2> origin = mesh.Vertex(std::size_t{0});
    EXPECT_DOUBLE_EQ(x_min, origin.x());
    EXPECT_DOUBLE_EQ(y_min, origin.y());
    EXPECT_THROW(mesh.Vertex(mesh.NVerts()), std::out_of_range);
}
