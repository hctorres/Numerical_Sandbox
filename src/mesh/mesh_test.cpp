#include "mesh.h"
#include "cartesian_geometry.h"

#include <gtest/gtest.h>

using namespace numerical_sandbox;

TEST(CartesianMesh1D, Constructor) {

  auto geometry = std::make_shared<CartesianGeometry<1>>(0.0, 1.0);
  CartesianMesh<1> mesh(geometry, 10);

  EXPECT_THROW(CartesianMesh<1>(nullptr, 10), std::invalid_argument);
  EXPECT_THROW(CartesianMesh<1>(geometry, 0), std::invalid_argument);
}

class CartesianMesh1DTest : public ::testing::Test {
protected:
    std::shared_ptr<CartesianGeometry<1>> geometry;
    std::size_t n_cells_x;
    CartesianMesh<1> mesh;

    CartesianMesh1DTest()
        : geometry(std::make_shared<CartesianGeometry<1>>(0.0, 1.0)),
          n_cells_x(10),
          mesh(geometry, n_cells_x) {}
};

TEST_F(CartesianMesh1DTest, NVert) {
    EXPECT_EQ(n_cells_x + 1, mesh.NVertX());
    EXPECT_EQ(n_cells_x + 1, mesh.NVert());
}

TEST_F(CartesianMesh1DTest, NFace) {
    EXPECT_EQ(n_cells_x + 1, mesh.NFaceX());
    EXPECT_EQ(n_cells_x + 1, mesh.NFace());
}

TEST_F(CartesianMesh1DTest, NCell) {
    EXPECT_EQ(n_cells_x, mesh.NCellX());
    EXPECT_EQ(n_cells_x, mesh.NCell());
}

//#################################
// UniformCartesianMesh tests
TEST(UniformCartesianMesh1D, Constructor) { 

  auto geometry = std::make_shared<CartesianGeometry<1>>(0.0, 1.0);
  UniformCartesianMesh<1> uniform_mesh(geometry, 10);

  EXPECT_THROW(UniformCartesianMesh<1>(nullptr, 10), std::invalid_argument);
  EXPECT_THROW(UniformCartesianMesh<1>(geometry, 0), std::invalid_argument);
}

class UniformCartesianMesh1DTest : public ::testing::Test {
protected:    std::shared_ptr<CartesianGeometry<1>> geometry;
    std::size_t n_cells_x;
    UniformCartesianMesh<1> uniform_mesh; 

    UniformCartesianMesh1DTest()
        : geometry(std::make_shared<CartesianGeometry<1>>(0.0, 1.0)),
          n_cells_x(10),
          uniform_mesh(geometry, n_cells_x) {}
};

TEST_F(UniformCartesianMesh1DTest, NVert) {
    EXPECT_EQ(n_cells_x + 1, uniform_mesh.NVertX());
    EXPECT_EQ(n_cells_x + 1, uniform_mesh.NVert());
}

TEST_F(UniformCartesianMesh1DTest, NFace) {
    EXPECT_EQ(n_cells_x + 1, uniform_mesh.NFaceX());
    EXPECT_EQ(n_cells_x + 1, uniform_mesh.NFace());
}

TEST_F(UniformCartesianMesh1DTest, NCell) {
    EXPECT_EQ(n_cells_x, uniform_mesh.NCellX());
    EXPECT_EQ(n_cells_x, uniform_mesh.NCell());
}

TEST_F(UniformCartesianMesh1DTest, ValidVertexIndex) {
    for (std::size_t i = 0; i < uniform_mesh.NVert(); ++i) {
        EXPECT_TRUE(uniform_mesh.ValidVertexIndex(i));
    }
    EXPECT_FALSE(uniform_mesh.ValidVertexIndex(-1));
    EXPECT_FALSE(uniform_mesh.ValidVertexIndex(uniform_mesh.NVert()));
}

TEST_F(UniformCartesianMesh1DTest, ValidFaceIndex) {
    for (std::size_t i = 0; i < uniform_mesh.NFace(); ++i) {
        EXPECT_TRUE(uniform_mesh.ValidFaceIndex(i));
    }
    EXPECT_FALSE(uniform_mesh.ValidFaceIndex(-1));
    EXPECT_FALSE(uniform_mesh.ValidFaceIndex(uniform_mesh.NFace()));
}

TEST_F(UniformCartesianMesh1DTest, ValidCellIndex) {
    for (std::size_t i = 0; i < uniform_mesh.NCell(); ++i) {
        EXPECT_TRUE(uniform_mesh.ValidCellIndex(i));
    }
    EXPECT_FALSE(uniform_mesh.ValidCellIndex(-1));
    EXPECT_FALSE(uniform_mesh.ValidCellIndex(uniform_mesh.NCell()));
}

TEST_F(UniformCartesianMesh1DTest, Dx) {
    const double expected_dx = (geometry->XMax() - geometry->XMin()) / n_cells_x;

    EXPECT_DOUBLE_EQ(expected_dx, uniform_mesh.Dx());

    for (std::size_t i = 0; i < uniform_mesh.NCell(); ++i) {
        EXPECT_DOUBLE_EQ(expected_dx, uniform_mesh.Dx(i));
    }

    EXPECT_THROW(uniform_mesh.Dx(-1), std::out_of_range);
    EXPECT_THROW(uniform_mesh.Dx(n_cells_x + 1), std::out_of_range);
}

TEST_F(UniformCartesianMesh1DTest, Vertex) {
    const double dx = geometry->Length() / n_cells_x;
    for (std::size_t i = 0; i <= n_cells_x; ++i) {
        const double expected_x = geometry->XMin() + i * dx;
        EXPECT_DOUBLE_EQ(expected_x, uniform_mesh.Vertex(i).x);
    }
}

TEST_F(UniformCartesianMesh1DTest, Face) {
    const double dx = geometry->Length() / n_cells_x;
    for (std::size_t i = 0; i <= n_cells_x; ++i) {
        const double expected_x = geometry->XMin() + i * dx;
        EXPECT_DOUBLE_EQ(expected_x, uniform_mesh.Face(i).x);
    }
}

TEST_F(UniformCartesianMesh1DTest, CellCenter) {
    const double dx = geometry->Length() / n_cells_x;
    for (std::size_t i = 0; i < n_cells_x; ++i) {
        const double expected_x = geometry->XMin() + (i + 0.5) * dx;
        EXPECT_DOUBLE_EQ(expected_x, uniform_mesh.CellCenter(i).x);
    }
}