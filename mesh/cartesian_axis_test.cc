#include <vector>

#include <gtest/gtest.h>


#include "cartesian_axis.h"

using namespace numerical_sandbox;

TEST(MeshTest, CartesianAxis) {

  CartesianAxis({0,1});
  SUCCEED();
}