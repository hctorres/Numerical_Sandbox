#include "cartesian_geometry.h"

#include <gtest/gtest.h>


using namespace numerical_sandbox;

TEST(CartesianGeometry, Constructor) {
  CartesianGeometry<1>(0.0, 1.0);
  SUCCEED();
}
