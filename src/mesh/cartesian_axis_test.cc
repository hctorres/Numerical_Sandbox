#include "cartesian_axis.h"

#include <gtest/gtest.h>

#include <vector>

using namespace numerical_sandbox;

TEST(MeshTest, CartesianAxis) {
  CartesianAxis({0, 1});
  SUCCEED();
}

TEST(MeshTest, CartesianAxisNVerts) {
  CartesianAxis axis = CartesianAxis({0, 1});
  EXPECT_EQ(axis.NVerts(), 2);

  EXPECT_EQ(CartesianAxis({0, 1, 2}).NVerts(), 3);
}

TEST(MeshTest, CartesianAxisNCells) {
  CartesianAxis axis = CartesianAxis({0, 1});
  EXPECT_EQ(axis.NCells(), 1);

  EXPECT_EQ(CartesianAxis({0, 1, 2}).NCells(), 2);
}

TEST(MeshTest, CartesianAxisVertex) {
  CartesianAxis axis = CartesianAxis({0, 1});
  EXPECT_EQ(axis.Vertex(0), 0);
  EXPECT_EQ(axis.Vertex(1), 1);
}