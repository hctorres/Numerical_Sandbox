import rectangle;
import vertex;

#include <stdexcept>
#include <gtest/gtest.h>

using namespace numerical_sandbox;

TEST(Rectangle, Rectangle2D) {
    // Test where everything works
    {
      Vertex<2> a(0.0, 0.0);
      Vertex<2> b(2.0, 0.0);
      Vertex<2> c(2.0, 3.0);
      Vertex<2> d(0.0, 3.0);
      Rectangle<2> rect(a, b, c, d);
      EXPECT_DOUBLE_EQ(rect.Width(), 2.0);
      EXPECT_DOUBLE_EQ(rect.Height(), 3.0);
      EXPECT_DOUBLE_EQ(rect.Area(), 6.0);
      auto normal = rect.UnitNormal();
      EXPECT_NEAR(normal[0], 0.0, 1e-12);
      EXPECT_NEAR(normal[1], 0.0, 1e-12);
      EXPECT_NEAR(normal[2], 1.0, 1e-12);
    }

    // Test that non-perpendicular sides throw an exception
    {
      Vertex<2> a(0.0, 0.0);
      Vertex<2> b(1.0, 0.0);
      Vertex<2> c(1.0, 3.0); // Not perpendicular
      Vertex<2> d(0.0, 1.0);
      EXPECT_THROW(Rectangle<2> rect(a, b, c, d), std::invalid_argument);
    }

    // Test that zero-length sides throw an exception
    {
      Vertex<2> a(0.0, 0.0);
      Vertex<2> b(0.0, 0.0); // Zero-length side
      Vertex<2> c(2.0, 3.0);
      Vertex<2> d(0.0, 3.0);
      EXPECT_THROW(Rectangle<2> rect(a, b, c, d), std::invalid_argument);
    }   
}

TEST(Rectangle, Rectangle3D) {
    Vertex<3> a(0.0, 0.0, 0.0);
    Vertex<3> b(2.0, 0.0, 0.0);
    Vertex<3> c(2.0, 3.0, 0.0);
    Vertex<3> d(0.0, 3.0, 0.0);
    Rectangle<3> rect(a, b, c, d);
    EXPECT_DOUBLE_EQ(rect.Width(), 2.0);
    EXPECT_DOUBLE_EQ(rect.Height(), 3.0);
    EXPECT_DOUBLE_EQ(rect.Area(), 6.0);
    auto normal = rect.UnitNormal();
    EXPECT_NEAR(normal[0], 0.0, 1e-12);
    EXPECT_NEAR(normal[1], 0.0, 1e-12);
    EXPECT_NEAR(normal[2], 1.0, 1e-12);
}

TEST(Rectangle, Verticies) {
    Vertex<3> a(0.0, 0.0, 0.0);
    Vertex<3> b(2.0, 0.0, 0.0);
    Vertex<3> c(2.0, 3.0, 0.0);
    Vertex<3> d(0.0, 3.0, 0.0);
    Rectangle<3> rect(a, b, c, d);
    auto vertices = rect.Vertices();
    EXPECT_EQ(vertices.size(), 4);
    EXPECT_TRUE(vertices.contains(a));
    EXPECT_TRUE(vertices.contains(b));
    EXPECT_TRUE(vertices.contains(c));
    EXPECT_TRUE(vertices.contains(d));  
}