module;
#include <array>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

export module structured_domain;

import structured_grid;
import uniform_axis;
import uniform_cartesian_grid;

namespace numerical_sandbox {

// One side of an axis: the Lower face sits at the axis interval's min, the
// Upper face at its max.
export enum class Side { Lower, Upper };

// Closed coordinate interval [min, max] along one axis.
export struct Interval {
  double min;
  double max;
};

// One physical face of a domain — the Side end of the given axis. Periodic
// axes have no physical faces, so they never appear in a Boundary.
export struct Boundary {
  std::size_t axis;
  Side side;

  bool operator==(const Boundary&) const = default;
};

// The continuous problem region: a box in coordinate space (one Interval per
// axis) plus per-axis topology. Discretization-independent — one StructuredDomain can
// be discretized at many resolutions. Boundary conditions are NOT stored
// here: they bind per-field in the Case layer (slice 2 of
// doc/design/domain_and_case.md); the domain owns only the topology and the
// boundary inventory.
export template <std::size_t SpatialDimension>
  requires(SpatialDimension >= 1 && SpatialDimension <= 3)
class StructuredDomain {
 public:
  // Canonical constructor — one Interval per axis; topology defaults to
  // all-Bounded. Validates max > min per axis.
  explicit StructuredDomain(std::array<Interval, SpatialDimension> intervals,
                  std::array<AxisTopology, SpatialDimension> topology = {})
      : intervals_(intervals), topology_(topology) {
    for (const Interval& interval : intervals_) {
      if (interval.max <= interval.min) {
        throw std::invalid_argument(
            "StructuredDomain: interval max must be greater than min.");
      }
    }
  }

  // 1D convenience constructor.
  StructuredDomain(double x_min, double x_max,
         AxisTopology topology = AxisTopology::Bounded)
    requires(SpatialDimension == 1)
      : StructuredDomain(std::array<Interval, 1>{Interval{x_min, x_max}},
               std::array<AxisTopology, 1>{topology}) {}

  // 2D convenience constructor.
  StructuredDomain(double x_min, double x_max, double y_min, double y_max,
         std::array<AxisTopology, 2> topology = {})
    requires(SpatialDimension == 2)
      : StructuredDomain(std::array<Interval, 2>{Interval{x_min, x_max},
                                       Interval{y_min, y_max}},
               topology) {}

  template <std::size_t Axis>
    requires(Axis < SpatialDimension)
  Interval AxisInterval() const {
    return intervals_[Axis];
  }

  template <std::size_t Axis>
    requires(Axis < SpatialDimension)
  AxisTopology Topology() const {
    return topology_[Axis];
  }

  // Interval length along Axis. On a periodic axis this is the period (a
  // discretization's last stored point sits at max - h, but the domain itself
  // still spans the full interval).
  template <std::size_t Axis>
    requires(Axis < SpatialDimension)
  double Length() const {
    return intervals_[Axis].max - intervals_[Axis].min;
  }

  // Physical faces only — periodic axes contribute none, so a fully periodic
  // domain returns an empty inventory. (A future singular/pole face kind,
  // e.g. r = 0 in cylindrical coordinates, will also subtract from this.)
  std::vector<Boundary> Boundaries() const {
    std::vector<Boundary> boundaries;
    for (std::size_t axis = 0; axis < SpatialDimension; ++axis) {
      if (topology_[axis] == AxisTopology::Bounded) {
        boundaries.push_back(Boundary{axis, Side::Lower});
        boundaries.push_back(Boundary{axis, Side::Upper});
      }
    }
    return boundaries;
  }

  // Uniform structured discretization with n cells per axis; h = L / n on
  // every axis regardless of topology. A bounded axis stores n + 1 points; a
  // periodic axis stores n unique points — the duplicate endpoint is dropped,
  // so the stored axis spans [min, max - h] and the wrap cell closes the
  // period. Periodic axes require n >= 2 cells; operators impose their own
  // stencil-width minima on top of that.
  //
  // "Uniform" here means uniform on *every* axis — the result is a homogeneous
  // UniformCartesianGrid. Per-axis mixing (e.g. uniform in x, stretched in y
  // for a 2D/3D graded mesh) is a deliberate future addition, not expressible
  // through this method; see "Per-axis discretization" in
  // doc/design/domain_and_case.md. This stays the all-uniform shortcut.
  UniformCartesianGrid<SpatialDimension> DiscretizeUniform(
      std::array<std::size_t, SpatialDimension> cells_per_axis) const {
    const auto axes = [&]<std::size_t... Axis>(std::index_sequence<Axis...>) {
      return std::array<UniformAxis, SpatialDimension>{
          MakeAxis(intervals_[Axis], topology_[Axis], cells_per_axis[Axis])...};
    }(std::make_index_sequence<SpatialDimension>{});
    return UniformCartesianGrid<SpatialDimension>(axes, topology_);
  }

 private:
  // Builds the stored axis for one dimension. Bounded: [min, max] with n_cells
  // cells, i.e. n_cells + 1 stored points. Periodic: MakePeriodicAxis drops the
  // duplicate endpoint, so n_cells cells become n_cells stored points spanning
  // [min, max - h].
  //
  // Cell counts are validated here rather than deferred to UniformAxis so the
  // diagnostic speaks in the caller's units (cells) instead of the axis's
  // internal step count.
  static UniformAxis MakeAxis(Interval interval, AxisTopology topology,
                              std::size_t n_cells) {
    const bool periodic = (topology == AxisTopology::Periodic);
    if (n_cells == 0) {
      throw std::invalid_argument(
          "StructuredDomain: DiscretizeUniform needs at least 1 cell per axis.");
    }
    if (periodic && n_cells < 2) {
      throw std::invalid_argument(
          "StructuredDomain: a periodic axis needs at least 2 cells.");
    }
    // Cells -> stored points. This is the only place the two vocabularies meet:
    // a bounded axis of n cells stores n + 1 points (UniformAxis spans the
    // closed interval), while on a periodic axis the cell count and the stored
    // point count coincide — the seam point is not stored, so n cells give n
    // points.
    // h = L / n_cells either way, which is what makes the cells-based spec
    // topology-independent.
    return periodic ? MakePeriodicAxis(interval.min, interval.max, n_cells)
                    : UniformAxis(interval.min, interval.max, n_cells);
  }

  std::array<Interval, SpatialDimension> intervals_;
  std::array<AxisTopology, SpatialDimension> topology_;
};

}  // namespace numerical_sandbox
