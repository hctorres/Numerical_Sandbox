#include "vertex.h"

#include <gtest/gtest.h>

using namespace numerical_sandbox;

TEST(MeshTest, Vertex) {

  Vertex<1> vertex_1d = Vertex<1>(1);
  Vertex<2> vertex_2d = Vertex<2>(1, 2);
  Vertex<3> vertex_3d = Vertex<3>(1, 2, 3);

  SUCCEED();
}

TEST(MeshTest, VertexAccessors) {
  {
    Vertex<1> vertex = Vertex<1>(1);
    EXPECT_EQ(vertex.x(), 1);
  }

  {
    Vertex<2> vertex = Vertex<2>(1, 2);
    EXPECT_EQ(vertex.x(), 1);
    EXPECT_EQ(vertex.y(), 2);
  }

  {
    Vertex<3> vertex = Vertex<3>(1, 2, 3);
    EXPECT_EQ(vertex.x(), 1);
    EXPECT_EQ(vertex.y(), 2);
    EXPECT_EQ(vertex.z(), 3);
  }

  SUCCEED();
}