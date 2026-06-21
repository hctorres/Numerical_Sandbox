module;
#include <array>
#include <cstddef>
#include <stdexcept>

export module structured_grid;

import grid;

namespace numerical_sandbox {

// Coordinate-agnostic structured topology. Stores per-axis point counts;
// implements the flat NumPoints() and ValidIndex(flat) virtuals from
// Grid<SpatialDimension>. Point(flat) is left pure virtual — coordinate
// mapping lives downstream (Cartesian / spherical / cylindrical structured
// grids).
//
// Also owns the per-axis variable-spacing surface: Spacing<Axis>(i) returns
// the distance between point i and point i+1 along Axis. Spacing is a
// structured-grid concept (spherical / cylindrical grids have spacing too);
// only the coordinate-family-specific names (Dx/Dy/Dz vs Dr/Dtheta/...) live
// downstream as aliases. NOTE: there is intentionally no no-arg Spacing<Axis>()
// here — that form presumes uniformity and lives only on uniform leaves.
export template <std::size_t SpatialDimension>
  requires (SpatialDimension >= 1 && SpatialDimension <= 3)
class StructuredGrid : public Grid<SpatialDimension> {
 public:
  explicit StructuredGrid(std::array<std::size_t, SpatialDimension> num_points_per_axis)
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
  template <std::size_t Axis>
    requires (Axis < SpatialDimension)
  std::size_t NumPoints() const { return num_points_per_axis_[Axis]; }

  // Coordinate-neutral per-axis count aliases (I/J/K — index labels, not
  // coordinate names). Cartesian-named X/Y/Z aliases live on CartesianGrid.
  std::size_t NumPointsI() const requires (SpatialDimension >= 1) { return num_points_per_axis_[0]; }
  std::size_t NumPointsJ() const requires (SpatialDimension >= 2) { return num_points_per_axis_[1]; }
  std::size_t NumPointsK() const requires (SpatialDimension >= 3) { return num_points_per_axis_[2]; }

  // Distance between point i and point i+1 along Axis. Variable per-cell: a
  // uniform grid returns a constant ignoring i; a stretched grid uses i.
  // Throws if (i + 1) is not a valid index along Axis (no "next point").
  template <std::size_t Axis>
    requires (Axis < SpatialDimension)
  double Spacing(std::size_t i) const {
    if ((i + 1) >= this->template NumPoints<Axis>()) {
      throw std::out_of_range("Spacing: axis index out of range.");
    }
    return SpacingAlong(Axis, i);
  }

  // Coordinate-neutral spacing aliases (I/J/K). Cartesian-named Dx/Dy/Dz
  // aliases live on CartesianGrid.
  double SpacingI(std::size_t i) const requires (SpatialDimension >= 1) { return Spacing<0>(i); }
  double SpacingJ(std::size_t j) const requires (SpatialDimension >= 2) { return Spacing<1>(j); }
  double SpacingK(std::size_t k) const requires (SpatialDimension >= 3) { return Spacing<2>(k); }

  // Whether spacing along Axis is constant. Lets a numerical scheme (e.g. a
  // finite-difference stencil) take a cheap constant-spacing fast path and
  // know whether nominal order of accuracy is guaranteed. Dispatches through a
  // protected runtime-axis virtual so uniform leaves can short-circuit.
  template <std::size_t Axis>
    requires (Axis < SpatialDimension)
  bool IsUniform() const { return IsUniformAlong(Axis); }

  // Row-major decode of a flat index into a per-axis multi-index. Last axis
  // varies fastest. Coordinate-agnostic — identical for Cartesian, spherical,
  // and cylindrical structured grids.
  std::array<std::size_t, SpatialDimension> MultiIndex(std::size_t flat_index) const {
    std::array<std::size_t, SpatialDimension> idx{};
    for (std::size_t k = SpatialDimension; k-- > 0;) {
      idx[k] = flat_index % num_points_per_axis_[k];
      flat_index /= num_points_per_axis_[k];
    }
    return idx;
  }

 protected:
  // Runtime-axis virtual: keeps the per-axis surface non-virtual at the
  // template level while still dispatching to the concrete leaf. Takes the
  // cell index (between points i and i+1) so non-uniform leaves can use it;
  // uniform leaves ignore it.
  virtual double SpacingAlong(std::size_t axis, std::size_t i) const = 0;

  // Default sniffs the spacings; uniform leaves override to a cheap `true`.
  // Exact != is safe here — the current strict flags don't include
  // -Wfloat-equal, and a uniform grid returns the identical step each call.
  virtual bool IsUniformAlong(std::size_t axis) const {
    const std::size_t n = num_points_per_axis_[axis];
    if (n < 3) {  // 0 or 1 spacing: trivially uniform.
      return true;
    }
    const double h0 = SpacingAlong(axis, 0);
    bool uniform = true;
    for (std::size_t i = 1; i + 1 < n; ++i) {
      if (SpacingAlong(axis, i) != h0) {
        uniform = false;
      }
    }
    return uniform;
  }

 private:
  std::array<std::size_t, SpatialDimension> num_points_per_axis_;
};

}  // namespace numerical_sandbox
