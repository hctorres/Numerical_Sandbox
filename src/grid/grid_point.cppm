module;
#include <cstddef>

export module grid_point;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension>
class GridPoint {
  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "Grid only supports dimensions 1, 2, or 3.");
 public:
  virtual ~GridPoint() = default;
};

export template <>
class GridPoint<1> {
 public:
  GridPoint(const double x) : x(x) {}
  double x;
};

export template <>
class GridPoint<2> {
 public:
  GridPoint(const double x, const double y) : x(x), y(y) {}
  double x, y;
};

export template <>
class GridPoint<3> {
 public:
  GridPoint(const double x, const double y, const double z) : x(x), y(y), z(z) {}
  double x, y, z;
};

} // namespace numerical_sandbox
