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