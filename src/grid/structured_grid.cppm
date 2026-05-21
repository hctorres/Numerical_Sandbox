module;
#include <array>
#include <cstddef>

export module structured_grid;

import grid;

namespace numerical_sandbox {

// Coordinate-agnostic structured topology. Stores per-axis point counts;
// implements the flat NumPoints() and ValidIndex(flat) virtuals from Grid<N>.
// Point(flat) is left pure virtual — coordinate mapping lives downstream
// (Cartesian / spherical / cylindrical structured grids).
export template <std::size_t N>
  requires (N >= 1 && N <= 3)
class StructuredGrid : public Grid<N> {
 public:
  explicit StructuredGrid(std::array<std::size_t, N> num_points_per_axis)
      : num_points_per_axis_(num_points_per_axis) {}

  std::size_t NumPoints() const override {
    std::size_t total = 1;
    for (std::size_t n : num_points_per_axis_) {
      total *= n;
    }
    return total;
  }

  bool ValidIndex(std::size_t flat_index) const override {
    return flat_index < NumPoints();
  }

  // Per-axis point count.
  template <std::size_t K>
    requires (K < N)
  std::size_t NumPoints() const { return num_points_per_axis_[K]; }

  // Coordinate-neutral per-axis aliases (I/J/K — index labels, not coordinate
  // names). Cartesian-named X/Y/Z aliases live on CartesianGrid<N>.
  std::size_t NumPointsI() const requires (N >= 1) { return num_points_per_axis_[0]; }
  std::size_t NumPointsJ() const requires (N >= 2) { return num_points_per_axis_[1]; }
  std::size_t NumPointsK() const requires (N >= 3) { return num_points_per_axis_[2]; }

  // Row-major decode of a flat index into a per-axis multi-index. Last axis
  // varies fastest. Coordinate-agnostic — identical for Cartesian, spherical,
  // and cylindrical structured grids.
  std::array<std::size_t, N> MultiIndex(std::size_t flat_index) const {
    std::array<std::size_t, N> idx{};
    for (std::size_t k = N; k-- > 0;) {
      idx[k] = flat_index % num_points_per_axis_[k];
      flat_index /= num_points_per_axis_[k];
    }
    return idx;
  }

 private:
  std::array<std::size_t, N> num_points_per_axis_;
};

}  // namespace numerical_sandbox
