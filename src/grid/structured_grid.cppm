module;
#include <array>
#include <cstddef>
#include <experimental/mdspan>
#include <stdexcept>
#include <string_view>
#include <utility>

export module structured_grid;

import grid;

namespace numerical_sandbox {

// Per-axis topology of a structured grid. Bounded is the zero/default state so
// a value-initialized array ({}) means "all axes bounded". A Periodic axis has
// its two ends identified rather than bounded: the grid stores n unique points
// (no duplicate endpoint), and the spacing at index n - 1 is the wrap cell
// (last point back around to the first).
export enum class AxisTopology { Bounded, Periodic };

// The canonical spelling of a topology, for anything that has to name one
// (HDF5 attributes, diagnostics). It lives next to the enum so every writer
// spells it the same way.
export constexpr std::string_view AxisTopologyName(AxisTopology topology) {
  std::string_view name = "bounded";
  if (topology == AxisTopology::Periodic) {
    name = "periodic";
  }
  return name;
}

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
  requires(SpatialDimension >= 1 && SpatialDimension <= 3)
class StructuredGrid : public Grid<SpatialDimension> {
 public:
  explicit StructuredGrid(
      std::array<std::size_t, SpatialDimension> num_points_per_axis,
      std::array<AxisTopology, SpatialDimension> topology = {})
      : num_points_per_axis_(num_points_per_axis), topology_(topology) {}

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
    requires(Axis < SpatialDimension)
  std::size_t NumPoints() const {
    return num_points_per_axis_[Axis];
  }

  // Coordinate-neutral per-axis count aliases (I/J/K — index labels, not
  // coordinate names). Cartesian-named X/Y/Z aliases live on CartesianGrid.
  std::size_t NumPointsI() const
    requires(SpatialDimension >= 1)
  {
    return num_points_per_axis_[0];
  }
  std::size_t NumPointsJ() const
    requires(SpatialDimension >= 2)
  {
    return num_points_per_axis_[1];
  }
  std::size_t NumPointsK() const
    requires(SpatialDimension >= 3)
  {
    return num_points_per_axis_[2];
  }

  // Distance between point i and point i+1 along Axis. Variable per-cell: a
  // uniform grid returns a constant ignoring i; a stretched grid uses i.
  // Bounded axis: i in [0, n - 2] (the last point has no next point).
  // Periodic axis: i in [0, n - 1], where i == n - 1 is the wrap cell (last
  // point back around to the first). Throws outside those ranges.
  template <std::size_t Axis>
    requires(Axis < SpatialDimension)
  double Spacing(std::size_t i) const {
    const std::size_t n = this->template NumPoints<Axis>();
    const bool out_of_range = IsPeriodic<Axis>() ? (i >= n) : ((i + 1) >= n);
    if (out_of_range) {
      throw std::out_of_range("Spacing: axis index out of range.");
    }
    return SpacingAlong(Axis, i);
  }

  // Coordinate-neutral spacing aliases (I/J/K). Cartesian-named Dx/Dy/Dz
  // aliases live on CartesianGrid.
  double SpacingI(std::size_t i) const
    requires(SpatialDimension >= 1)
  {
    return Spacing<0>(i);
  }
  double SpacingJ(std::size_t j) const
    requires(SpatialDimension >= 2)
  {
    return Spacing<1>(j);
  }
  double SpacingK(std::size_t k) const
    requires(SpatialDimension >= 3)
  {
    return Spacing<2>(k);
  }

  // Whether spacing along Axis is constant. Lets a numerical scheme (e.g. a
  // finite-difference stencil) take a cheap constant-spacing fast path and
  // know whether nominal order of accuracy is guaranteed. Dispatches through a
  // protected runtime-axis virtual so uniform leaves can short-circuit.
  template <std::size_t Axis>
    requires(Axis < SpatialDimension)
  bool IsUniform() const {
    return IsUniformAlong(Axis);
  }

  // The topology of Axis as stored. Plain stored data — unlike IsUniform
  // this is not leaf-dependent behavior, so there is no virtual dispatch.
  // IsPeriodic below is the predicate form; this is the form a writer needs,
  // which has to name the topology rather than test it.
  template <std::size_t Axis>
    requires(Axis < SpatialDimension)
  AxisTopology Topology() const {
    return topology_[Axis];
  }

  // Whether Axis is periodic.
  template <std::size_t Axis>
    requires(Axis < SpatialDimension)
  bool IsPeriodic() const {
    return Topology<Axis>() == AxisTopology::Periodic;
  }

  // Row-major decode of a flat index into a per-axis multi-index. Last axis
  // varies fastest. Coordinate-agnostic — identical for Cartesian, spherical,
  // and cylindrical structured grids. Hand-rolled div/mod only because the
  // standard provides no inverse of a layout mapping; FlatIndex below is the
  // mapping-backed encode and the pair is roundtrip-tested.
  std::array<std::size_t, SpatialDimension> MultiIndex(
      std::size_t flat_index) const {
    std::array<std::size_t, SpatialDimension> idx{};
    for (std::size_t k = SpatialDimension; k-- > 0;) {
      idx[k] = flat_index % num_points_per_axis_[k];
      flat_index /= num_points_per_axis_[k];
    }
    return idx;
  }

  // Row-major encode of a per-axis multi-index into a flat index — the
  // inverse of MultiIndex. Delegates to the same layout mapping
  // (std::layout_right) that Field's mdspan views use, so grid flat indices
  // and field buffer offsets agree by construction rather than by parallel
  // hand-rolled arithmetic.
  std::size_t FlatIndex(std::array<std::size_t, SpatialDimension> idx) const {
    const std::layout_right::mapping<
        std::dextents<std::size_t, SpatialDimension>>
        mapping{
            std::dextents<std::size_t, SpatialDimension>{num_points_per_axis_}};
    return [&]<std::size_t... K>(std::index_sequence<K...>) {
      return mapping(idx[K]...);
    }(std::make_index_sequence<SpatialDimension>{});
  }

 protected:
  // Runtime-axis virtual: keeps the per-axis surface non-virtual at the
  // template level while still dispatching to the concrete leaf. Takes the
  // cell index (between points i and i+1) so non-uniform leaves can use it;
  // uniform leaves ignore it.
  //
  // Valid cell indices depend on topology, and implementors must honour both:
  // on a bounded axis i is in [0, n - 2]; on a periodic axis i is in
  // [0, n - 1], where i == n - 1 is the wrap cell (the closing gap from the
  // last point back around to the first). Callers reaching this through the
  // public Spacing<Axis>(i) have already been range-checked, but the default
  // IsUniformAlong below also samples the wrap cell directly.
  virtual double SpacingAlong(std::size_t axis, std::size_t i) const = 0;

  // Default sniffs the spacings; uniform leaves override to a cheap `true`.
  // On a periodic axis the wrap cell (index n - 1) is included in the sniff —
  // equal interior spacings with a different closing gap are not uniform.
  // Exact != is safe here — the current strict flags don't include
  // -Wfloat-equal, and a uniform grid returns the identical step each call.
  virtual bool IsUniformAlong(std::size_t axis) const {
    const std::size_t n = num_points_per_axis_[axis];
    std::size_t n_spacings = 0;
    if (topology_[axis] == AxisTopology::Periodic) {
      n_spacings = n;
    } else if (n > 0) {
      n_spacings = n - 1;
    }
    bool uniform = true;
    if (n_spacings >= 2) {
      const double h0 = SpacingAlong(axis, 0);
      for (std::size_t i = 1; i < n_spacings; ++i) {
        if (SpacingAlong(axis, i) != h0) {
          uniform = false;
        }
      }
    }
    return uniform;
  }

 private:
  std::array<std::size_t, SpatialDimension> num_points_per_axis_;
  std::array<AxisTopology, SpatialDimension> topology_;
};

}  // namespace numerical_sandbox
