module;
#include <array>
#include <concepts>
#include <cstddef>

export module grid_point;

namespace numerical_sandbox {

export template <std::size_t N>
  requires (N >= 1 && N <= 3)
class GridPoint {
 public:
  template <std::convertible_to<double>... Args>
    requires (sizeof...(Args) == N)
  constexpr GridPoint(Args... args) : coords_{static_cast<double>(args)...} {}

  constexpr explicit GridPoint(std::array<double, N> coords) : coords_(coords) {}

  constexpr double x() const requires (N >= 1) { return coords_[0]; }
  constexpr double y() const requires (N >= 2) { return coords_[1]; }
  constexpr double z() const requires (N >= 3) { return coords_[2]; }

  // Coordinate-neutral component accessors — keep future non-Cartesian grids open.
  constexpr double operator[](std::size_t k) const { return coords_[k]; }

  template <std::size_t K>
    requires (K < N)
  constexpr double get() const { return coords_[K]; }

  constexpr const std::array<double, N>& coords() const { return coords_; }

 private:
  std::array<double, N> coords_;
};

} // namespace numerical_sandbox
