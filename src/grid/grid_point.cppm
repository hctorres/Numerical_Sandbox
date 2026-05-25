module;
#include <array>
#include <concepts>
#include <cstddef>

export module grid_point;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension>
  requires (SpatialDimension >= 1 && SpatialDimension <= 3)
class GridPoint {
 public:
  template <std::convertible_to<double>... Args>
    requires (sizeof...(Args) == SpatialDimension)
  constexpr GridPoint(Args... args) : coordinates_{static_cast<double>(args)...} {}

  constexpr explicit GridPoint(std::array<double, SpatialDimension> coords) : coordinates_(coords) {}

  constexpr double x() const requires (SpatialDimension >= 1) { return coordinates_[0]; }
  constexpr double y() const requires (SpatialDimension >= 2) { return coordinates_[1]; }
  constexpr double z() const requires (SpatialDimension >= 3) { return coordinates_[2]; }

  // Coordinate-neutral component accessors — keep future non-Cartesian grids open.
  constexpr double operator[](std::size_t k) const { return coordinates_[k]; }

  template <std::size_t Axis>
    requires (Axis < SpatialDimension)
  constexpr double get() const { return coordinates_[Axis]; }

  constexpr const std::array<double, SpatialDimension>& coords() const { return coordinates_; }

 private:
  std::array<double, SpatialDimension> coordinates_;
};

} // namespace numerical_sandbox
