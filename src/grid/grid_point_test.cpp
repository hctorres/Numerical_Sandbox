#include <gtest/gtest.h>

#include "grid_point.h"

using namespace numerical_sandbox;

TEST(GridPoint, Constructor) {
    const double x = 0.0;
    const double y = 0.5;
    const double z = 1.0;

    GridPoint<1> point1d(x);
    EXPECT_DOUBLE_EQ(x, point1d.x);

    GridPoint<2> point2d(x, y);
    EXPECT_DOUBLE_EQ(x, point2d.x);
    EXPECT_DOUBLE_EQ(y, point2d.y);

    GridPoint<3> point3d(x, y, z);
    EXPECT_DOUBLE_EQ(x, point3d.x);
    EXPECT_DOUBLE_EQ(y, point3d.y);
    EXPECT_DOUBLE_EQ(z, point3d.z);
}