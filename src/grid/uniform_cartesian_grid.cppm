module;
#include <array>
#include <concepts>
#include <cstddef>
#include <ranges>
#include <stdexcept>
#include <utility>

export module uniform_cartesian_grid;

import grid_point;
import uniform_axis;
import cartesian_grid;

namespace numerical_sandbox {

export template <std::size_t N>
  requires (N >= 1 && N <= 3)
class UniformCartesianGrid : public CartesianGrid<N> {
 public:
  // Canonical constructor — takes one UniformAxis per dimension.
  explicit UniformCartesianGrid(std::array<UniformAxis, N> axes)
      : CartesianGrid<N>(ExtractNumPoints(axes)), uniform_axes_(std::move(axes)) {}

  // 1D convenience constructor.
  UniformCartesianGrid(double x_min, double x_max, std::size_t n_steps_x)
    requires (N == 1)
      : UniformCartesianGrid(std::array<UniformAxis, 1>{
            UniformAxis(x_min, x_max, n_steps_x)}) {}

  // 2D convenience constructor.
  UniformCartesianGrid(double x_min, double x_max, std::size_t n_steps_x,
                       double y_min, double y_max, std::size_t n_steps_y)
    requires (N == 2)
      : UniformCartesianGrid(std::array<UniformAxis, 2>{
            UniformAxis(x_min, x_max, n_steps_x),
            UniformAxis(y_min, y_max, n_steps_y)}) {}

  // Flat virtual override.
  GridPoint<N> Point(std::size_t flat_index) const override {
    if (!this->ValidIndex(flat_index)) {
      throw std::out_of_range("Index out of range.");
    }
    return PointFromIndices(this->MultiIndex(flat_index));
  }

  // Multi-index point. N >= 2 so it does not collide with the inherited flat
  // Point(std::size_t) at N == 1 (where the single structured index *is* the
  // flat index).
  template <std::convertible_to<std::size_t>... Is>
    requires (sizeof...(Is) == N && N >= 2)
  GridPoint<N> Point(Is... is) const {
    const std::array<std::size_t, N> indices{static_cast<std::size_t>(is)...};
    for (std::size_t k = 0; k < N; ++k) {
      if (!uniform_axes_[k].ValidIndex(indices[k])) {
        throw std::out_of_range("Index out of range.");
      }
    }
    return PointFromIndices(indices);
  }

  // Per-axis index range.
  template <std::size_t K>
    requires (K < N)
  auto IndicesAlong() const { return uniform_axes_[K].Indices(); }

  // Multi-index structured iteration — distinct from the flat Indices()
  // inherited from Grid<N>. At N == 1 this still yields 1-tuples; the flat
  // Indices() is what 1D call sites use.
  auto StructuredIndices() const {
    return [this]<std::size_t... K>(std::index_sequence<K...>) {
      return std::views::cartesian_product(this->template IndicesAlong<K>()...);
    }(std::make_index_sequence<N>{});
  }

 protected:
  double SpacingAlong(std::size_t axis) const override {
    return uniform_axes_[axis].StepSize();
  }

 private:
  static std::array<std::size_t, N> ExtractNumPoints(
      const std::array<UniformAxis, N>& axes) {
    std::array<std::size_t, N> out{};
    for (std::size_t k = 0; k < N; ++k) {
      out[k] = axes[k].NumPoints();
    }
    return out;
  }

  GridPoint<N> PointFromIndices(const std::array<std::size_t, N>& idx) const {
    return [&]<std::size_t... K>(std::index_sequence<K...>) {
      return GridPoint<N>(uniform_axes_[K].Point(idx[K])...);
    }(std::make_index_sequence<N>{});
  }

  std::array<UniformAxis, N> uniform_axes_;
};

}  // namespace numerical_sandbox
