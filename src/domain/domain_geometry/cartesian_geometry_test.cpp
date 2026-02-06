#include "cartesian_geometry.h"

#include <gtest/gtest.h>


using namespace numerical_sandbox;

TEST(CartesianGeometry, Constructor) {

  EXPECT_THROW(CartesianGeometry<1>(1.0, 0.0), std::invalid_argument);

  CartesianGeometry<1>(0.0, 1.0);

}

TEST(CartesianGeometry, MinMax) {
  const double x_min = 0.0;
  const double x_max = 1.0;
  CartesianGeometry<1> cartesian_geometry(x_min, x_max);
  EXPECT_DOUBLE_EQ(x_min, cartesian_geometry.XMin());
  EXPECT_DOUBLE_EQ(x_max, cartesian_geometry.XMax());
}