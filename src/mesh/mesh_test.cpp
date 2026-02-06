#include "cartesian_geometry.h"
#include "mesh.h"

#include <gtest/gtest.h>

using namespace numerical_sandbox;

TEST(CartesianMesh, Constructor) {
  auto geometry = std::make_shared<CartesianGeometry<1>>(0.0, 1.0);
  CartesianMesh<1> mesh(geometry, 10);
  SUCCEED();
}