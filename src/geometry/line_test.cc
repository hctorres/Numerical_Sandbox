#include <array>
#include <cmath>
#include <gtest/gtest.h>

#include "line.h"
#include "vertex.h"

using namespace numerical_sandbox;

namespace nsb = numerical_sandbox;

TEST(LineTest, Length1D) {
  {
    nsb::Vertex<1> v1(1.0);
    nsb::Vertex<1> v2(3.0);
    nsb::Line<1> line(v1, v2);
    EXPECT_DOUBLE_EQ(line.length(), 2.0);
  }

  {
    nsb::Vertex<1> v1(3.0);
    nsb::Vertex<1> v2(1.0);
    nsb::Line<1> line(v1, v2);
    EXPECT_DOUBLE_EQ(line.length(), 2.0);
  }
}

TEST(LineTest, Length2D) {
  nsb::Vertex<2> v1(0.0, 0.0);
  nsb::Vertex<2> v2(1.0, 1.0);
  Line<2> line(v1, v2);
  EXPECT_DOUBLE_EQ(line.length(), sqrt(2.0));
}

TEST(LineTest, Length3D) {
  nsb::Vertex<3> v1(0.0, 0.0, 0.0);
  nsb::Vertex<3> v2(1.0, 1.0, 1.0);
  Line<3> line(v1, v2);
  EXPECT_DOUBLE_EQ(line.length(), sqrt(3.0));
}

TEST(LineTest, Direction1D) {
  {
    nsb::Vertex<1> v1(0.0);
    nsb::Vertex<1> v2(5.0);
    Line<1> line(v1, v2);
    std::array<double, 1> expected = {1.0};
    auto dir = line.direction();
    EXPECT_DOUBLE_EQ(dir[0], expected[0]);
  }

  {
    nsb::Vertex<1> v1(5.0);
    nsb::Vertex<1> v2(1.0);
    Line<1> line(v1, v2);
    std::array<double, 1> expected = {-1.0};
    auto dir = line.direction();
    EXPECT_DOUBLE_EQ(dir[0], expected[0]);
  }
}

TEST(LineTest, Direction2D) {
  nsb::Vertex<2> v1(0.0, 0.0);
  nsb::Vertex<2> v2(5.0, 5.0);
  Line<2> line(v1, v2);
  auto dir = line.direction();
  EXPECT_NEAR(dir[0], 1.0 / std::sqrt(2.0), 1e-12);
  EXPECT_NEAR(dir[1], 1.0 / std::sqrt(2.0), 1e-12);
}

TEST(LineTest, Direction3D) {
  nsb::Vertex<3> v1(0.0, 0.0, 0.0);
  nsb::Vertex<3> v2(5.0, 5.0, 5.0);
  Line<3> line(v1, v2);
  auto dir = line.direction();
  EXPECT_NEAR(dir[0], 1.0 / std::sqrt(3.0), 1e-12);
  EXPECT_NEAR(dir[1], 1.0 / std::sqrt(3.0), 1e-12);
  EXPECT_NEAR(dir[2], 1.0 / std::sqrt(3.0), 1e-12);
}
