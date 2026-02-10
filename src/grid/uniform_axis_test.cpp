#include <gtest/gtest.h>

#include "uniform_axis.h"

using namespace numerical_sandbox;

//##############################################################################
// Axis tests
//##############################################################################
TEST(UniformAxis, Constructor) {
  UniformAxis axis(0.0, 1.0, 10);
  EXPECT_THROW(UniformAxis(1.0, 0.0, 10), std::invalid_argument);
  EXPECT_THROW(UniformAxis(0.0, 1.0, 0), std::invalid_argument);
}

TEST(UniformAxis, ValidIndex) {
  UniformAxis axis(0.0, 1.0, 10);
  for (std::size_t i = 0; i <= 10; ++i) {
    EXPECT_TRUE(axis.ValidIndex(i));
  }
  EXPECT_FALSE(axis.ValidIndex(-1));
  EXPECT_FALSE(axis.ValidIndex(11));
}

TEST(UniformAxis, NumPoints) {
  UniformAxis axis(0.0, 1.0, 10);
  EXPECT_EQ(11, axis.NumPoints());
}

TEST(UniformAxis, StepSize) {
  UniformAxis axis(0.0, 1.0, 10);
  EXPECT_DOUBLE_EQ(0.1, axis.StepSize());
}

TEST(UniformAxis, Coordinate) {
  UniformAxis axis(0.0, 1.0, 10);
  EXPECT_DOUBLE_EQ(0.0, axis.Point(0));
  EXPECT_DOUBLE_EQ(0.1, axis.Point(1));
  EXPECT_DOUBLE_EQ(0.2, axis.Point(2));
  EXPECT_DOUBLE_EQ(0.5, axis.Point(5));
  EXPECT_DOUBLE_EQ(1.0, axis.Point(10));
}