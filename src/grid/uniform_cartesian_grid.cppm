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
import structured_grid;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension>
  requires(SpatialDimension >= 1 && SpatialDimension <= 3)
class UniformCartesianGrid : public CartesianGrid<SpatialDimension> {
 public:
  // Canonical constructor — takes one UniformAxis per dimension. Topology
  // defaults to all-Bounded. A periodic axis's UniformAxis is expected to
  // already exclude the duplicate endpoint (Domain::DiscretizeUniform builds
  // it that way), so the point count needs no adjustment here.
  explicit UniformCartesianGrid(
      std::array<UniformAxis, SpatialDimension> axes,
      std::array<AxisTopology, SpatialDimension> topology = {})
      : CartesianGrid<SpatialDimension>(ExtractNumPoints(axes), topology),
        uniform_axes_(std::move(axes)) {}

  // 1D convenience constructor.
  UniformCartesianGrid(double x_min, double x_max, std::size_t n_steps_x)
    requires(SpatialDimension == 1)
      : UniformCartesianGrid(
            std::array<UniformAxis, 1>{UniformAxis(x_min, x_max, n_steps_x)}) {}

  // 2D convenience constructor.
  UniformCartesianGrid(double x_min, double x_max, std::size_t n_steps_x,
                       double y_min, double y_max, std::size_t n_steps_y)
    requires(SpatialDimension == 2)
      : UniformCartesianGrid(
            std::array<UniformAxis, 2>{UniformAxis(x_min, x_max, n_steps_x),
                                       UniformAxis(y_min, y_max, n_steps_y)}) {}

  // Flat virtual override.
  GridPoint<SpatialDimension> Point(std::size_t flat_index) const override {
    if (!this->ValidIndex(flat_index)) {
      throw std::out_of_range("Index out of range.");
    }
    return PointFromIndices(this->MultiIndex(flat_index));
  }

  // Multi-index point. SpatialDimension >= 2 so it does not collide with the
  // inherited flat Point(std::size_t) at SpatialDimension == 1 (where the
  // single structured index *is* the flat index).
  template <std::convertible_to<std::size_t>... Idx>
    requires(sizeof...(Idx) == SpatialDimension && SpatialDimension >= 2)
  GridPoint<SpatialDimension> Point(Idx... idx) const {
    const std::array<std::size_t, SpatialDimension> indices{
        static_cast<std::size_t>(idx)...};
    for (std::size_t k = 0; k < SpatialDimension; ++k) {
      if (!uniform_axes_[k].ValidIndex(indices[k])) {
        throw std::out_of_range("Index out of range.");
      }
    }
    return PointFromIndices(indices);
  }

  // Per-axis index range.
  template <std::size_t Axis>
    requires(Axis < SpatialDimension)
  auto IndicesAlong() const {
    return uniform_axes_[Axis].Indices();
  }

  // Multi-index structured iteration — distinct from the flat Indices()
  // inherited from Grid. At SpatialDimension == 1 this still yields 1-tuples;
  // the flat Indices() is what 1D call sites use.
  auto StructuredIndices() const {
    return [this]<std::size_t... Axis>(std::index_sequence<Axis...>) {
      return std::views::cartesian_product(
          this->template IndicesAlong<Axis>()...);
    }(std::make_index_sequence<SpatialDimension>{});
  }

  // Bring base (i)-form spacing into scope so the leaf's no-arg overloads
  // don't hide them. Callers can still use grid.Spacing<Axis>(i) etc.
  using StructuredGrid<SpatialDimension>::Spacing;
  using StructuredGrid<SpatialDimension>::SpacingI;
  using StructuredGrid<SpatialDimension>::SpacingJ;
  using StructuredGrid<SpatialDimension>::SpacingK;
  using CartesianGrid<SpatialDimension>::Dx;
  using CartesianGrid<SpatialDimension>::Dy;
  using CartesianGrid<SpatialDimension>::Dz;

  // Uniformity-specific no-arg conveniences. Constant per axis because the
  // underlying UniformAxis has constant step size.
  template <std::size_t Axis>
    requires(Axis < SpatialDimension)
  double Spacing() const {
    return uniform_axes_[Axis].StepSize();
  }

  double SpacingI() const
    requires(SpatialDimension >= 1)
  {
    return Spacing<0>();
  }
  double SpacingJ() const
    requires(SpatialDimension >= 2)
  {
    return Spacing<1>();
  }
  double SpacingK() const
    requires(SpatialDimension >= 3)
  {
    return Spacing<2>();
  }

  double Dx() const
    requires(SpatialDimension >= 1)
  {
    return Spacing<0>();
  }
  double Dy() const
    requires(SpatialDimension >= 2)
  {
    return Spacing<1>();
  }
  double Dz() const
    requires(SpatialDimension >= 3)
  {
    return Spacing<2>();
  }

 protected:
  double SpacingAlong(std::size_t axis, std::size_t /*i*/) const override {
    return uniform_axes_[axis].StepSize();
  }

  // Uniform by construction — short-circuit the base's spacing sniff.
  bool IsUniformAlong(std::size_t /*axis*/) const override { return true; }

 private:
  static std::array<std::size_t, SpatialDimension> ExtractNumPoints(
      const std::array<UniformAxis, SpatialDimension>& axes) {
    std::array<std::size_t, SpatialDimension> out{};
    for (std::size_t k = 0; k < SpatialDimension; ++k) {
      out[k] = axes[k].NumPoints();
    }
    return out;
  }

  GridPoint<SpatialDimension> PointFromIndices(
      const std::array<std::size_t, SpatialDimension>& idx) const {
    return [&]<std::size_t... Axis>(std::index_sequence<Axis...>) {
      return GridPoint<SpatialDimension>(
          uniform_axes_[Axis].Coordinate(idx[Axis])...);
    }(std::make_index_sequence<SpatialDimension>{});
  }

  std::array<UniformAxis, SpatialDimension> uniform_axes_;
};

}  // namespace numerical_sandbox
