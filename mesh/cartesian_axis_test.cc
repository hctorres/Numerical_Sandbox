#include <vector>

#include <gtest/gtest.h>


#include "cartesian_axis.h"

using namespace numerical_sandbox;

TEST(MeshTest, CartesianAxis) {
  CartesianAxis({0,1});
  SUCCEED();
}

TEST(MeshTest, CartesianAxisNVerts) {
  CartesianAxis axis = CartesianAxis({0,1});
  EXPECT_EQ(axis.NVerts(), 2);
}