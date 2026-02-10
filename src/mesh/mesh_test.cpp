#include "cartesian_geometry.h"
#include "mesh.h"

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

TEST_F(UniformCartesianMesh1DTest, UniformNVert) {
    EXPECT_EQ(n_cells_x + 1, uniform_mesh.NVertX());
    EXPECT_EQ(n_cells_x + 1, uniform_mesh.NVert());
}

TEST_F(UniformCartesianMesh1DTest, UniformNFace) {
    EXPECT_EQ(n_cells_x + 1, uniform_mesh.NFaceX());
    EXPECT_EQ(n_cells_x + 1, uniform_mesh.NFace());
}

TEST_F(UniformCartesianMesh1DTest, UniformNCell) {
    EXPECT_EQ(n_cells_x, uniform_mesh.NCellX());
    EXPECT_EQ(n_cells_x, uniform_mesh.NCell());
}

TEST_F(UniformCartesianMesh1DTest, UniformVertexCoordinates) {
    const double dx = geometry->Length() / n_cells_x;
    for (std::size_t i = 0; i <= n_cells_x; ++i) {
        const double expected_x = geometry->XMin() + i * dx;
        EXPECT_DOUBLE_EQ(expected_x, uniform_mesh.Vertex(i).x());
    }
}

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