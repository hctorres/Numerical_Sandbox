import grid_point;

#include <gtest/gtest.h>

#include <array>
#include <type_traits>

using namespace numerical_sandbox;

TEST(GridPoint, Constructor) {
    const double x = 0.0;
    const double y = 0.5;
    const double z = 1.0;

    GridPoint<1> point1d(x);
    EXPECT_DOUBLE_EQ(x, point1d.x());

    GridPoint<2> point2d(x, y);
    EXPECT_DOUBLE_EQ(x, point2d.x());
    EXPECT_DOUBLE_EQ(y, point2d.y());

    GridPoint<3> point3d(x, y, z);
    EXPECT_DOUBLE_EQ(x, point3d.x());
    EXPECT_DOUBLE_EQ(y, point3d.y());
    EXPECT_DOUBLE_EQ(z, point3d.z());
}

TEST(GridPoint, ArrayConstructor) {
    std::array<double, 3> coords{1.0, 2.0, 3.0};
    GridPoint<3> p(coords);
    EXPECT_DOUBLE_EQ(1.0, p.x());
    EXPECT_DOUBLE_EQ(2.0, p.y());
    EXPECT_DOUBLE_EQ(3.0, p.z());
}

TEST(GridPoint, SubscriptOperator) {
    GridPoint<3> p(1.5, 2.5, 3.5);
    EXPECT_DOUBLE_EQ(1.5, p[0]);
    EXPECT_DOUBLE_EQ(2.5, p[1]);
    EXPECT_DOUBLE_EQ(3.5, p[2]);
}

TEST(GridPoint, GetByIndex) {
    GridPoint<3> p(7.0, 8.0, 9.0);
    EXPECT_DOUBLE_EQ(7.0, p.get<0>());
    EXPECT_DOUBLE_EQ(8.0, p.get<1>());
    EXPECT_DOUBLE_EQ(9.0, p.get<2>());
}

TEST(GridPoint, CoordsView) {
    GridPoint<2> p(4.0, 5.0);
    const auto& coords = p.coords();
    EXPECT_DOUBLE_EQ(4.0, coords[0]);
    EXPECT_DOUBLE_EQ(5.0, coords[1]);
}

// G1a intentionally drops the virtual destructor: GridPoint is a pure value
// type and should be trivially copyable so it can flow through views/spans
// without a vtable.
TEST(GridPoint, IsTriviallyCopyable) {
    static_assert(std::is_trivially_copyable_v<GridPoint<1>>);
    static_assert(std::is_trivially_copyable_v<GridPoint<2>>);
    static_assert(std::is_trivially_copyable_v<GridPoint<3>>);
}
