#include "vertex.h"

#include <gtest/gtest.h>

using namespace numerical_sandbox;

TEST(MeshTest, Vertex) {
  Vertex(0, 0, 0);
  SUCCEED();
}
