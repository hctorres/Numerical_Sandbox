module;
#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <format>
#include <functional>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

export module verification;

import field;
import grid;
import grid_point;
import structured_grid;

// Verification tooling: measure how wrong a computed field is, and how that
// wrongness shrinks under refinement.
//
// "Verification" in the V&V sense — are we solving the equations right — as
// opposed to validation against physical measurement, which this project has no
// data for and no plans to do.
//
// This module deliberately does NOT import the operators. It measures fields
// and knows nothing about what produced them, which is what lets the same
// refinement study verify a finite-difference partial today and a whole solver
// run (method of manufactured solutions) later. See doc/design/verification.md.
namespace numerical_sandbox {

// ---------------------------------------------------------------------------
// Index helpers
// ---------------------------------------------------------------------------

// Row-major (layout_right) decode of a flat index, mirroring
// StructuredGrid::MultiIndex but keyed on a Field's extents rather than a
// grid's point counts — the masked norms below need the multi-index of a field
// element and are deliberately not given a grid.
//
// Hand-rolled because the standard provides no inverse of a layout mapping.
// Exported so a test can pin it against StructuredGrid::MultiIndex; the two
// must not be allowed to drift.
export template <std::size_t SpatialDimension>
std::array<std::size_t, SpatialDimension> DecodeRowMajor(
    std::array<std::size_t, SpatialDimension> extents, std::size_t flat_index) {
  std::array<std::size_t, SpatialDimension> idx{};
  for (std::size_t k = SpatialDimension; k-- > 0;) {
    idx[k] = flat_index % extents[k];
    flat_index /= extents[k];
  }
  return idx;
}

// Field extents must equal the grid's per-axis point counts, else every index
// below refers to a different lattice than the caller thinks. Same contract
// FiniteDifference::Partial enforces.
template <std::size_t SpatialDimension, typename T>
void RequireMatchingExtents(const Field<SpatialDimension, T>& field,
                            const StructuredGrid<SpatialDimension>& grid) {
  const bool matches = [&]<std::size_t... K>(std::index_sequence<K...>) {
    return ((field.Extent(K) == grid.template NumPoints<K>()) && ...);
  }(std::make_index_sequence<SpatialDimension>{});

  if (!matches) {
    throw std::invalid_argument(
        "verification: field extents do not match grid point counts.");
  }
}

// ---------------------------------------------------------------------------
// Sampling and error fields
// ---------------------------------------------------------------------------

// Evaluate `f` at every grid point into a fresh field. The grid's flat index
// order and the field's buffer order are both row-major (StructuredGrid
// delegates its encode to std::layout_right::mapping, which is the same mapping
// Field::View uses), so walking flat indices keeps the two in lockstep by
// construction rather than by a parallel hand-rolled loop.
//
// This cannot live in `field`: Field is deliberately dependency-free and must
// not learn about grids (see doc/design/domain_and_case.md).
export template <typename T, std::size_t SpatialDimension, typename F>
  requires std::invocable<F, const GridPoint<SpatialDimension>&>
Field<SpatialDimension, T> SampleField(
    std::string name, const StructuredGrid<SpatialDimension>& grid, F&& f) {
  const auto extents = [&]<std::size_t... K>(std::index_sequence<K...>) {
    return std::array<std::size_t, SpatialDimension>{
        grid.template NumPoints<K>()...};
  }(std::make_index_sequence<SpatialDimension>{});

  Field<SpatialDimension, T> out(std::move(name), extents);
  const std::span<T> data = out.Data();
  for (const std::size_t flat : grid.Indices()) {
    data[flat] = static_cast<T>(f(grid.Point(flat)));
  }
  return out;
}

// Pointwise `computed - exact`, as a field so it can be normed several ways,
// masked by region, or written to HDF5 and looked at. An error field that can
// be plotted answers "is the error boundary-localized or a checkerboard?",
// which no scalar can.
export template <std::size_t SpatialDimension, typename T>
Field<SpatialDimension, T> ErrorField(
    const Field<SpatialDimension, T>& computed,
    const Field<SpatialDimension, T>& exact) {
  if (computed.Extents() != exact.Extents()) {
    throw std::invalid_argument(
        "ErrorField: computed and exact extents differ.");
  }

  Field<SpatialDimension, T> out(computed.Name() + "_error",
                                 computed.Extents());
  const std::span<const T> computed_data = computed.Data();
  const std::span<const T> exact_data = exact.Data();
  const std::span<T> out_data = out.Data();
  for (std::size_t flat = 0; flat < out_data.size(); ++flat) {
    out_data[flat] = computed_data[flat] - exact_data[flat];
  }
  return out;
}

// ---------------------------------------------------------------------------
// Grid measure
// ---------------------------------------------------------------------------

// Dual-cell width along one axis at point i: half a cell at a bounded end, the
// mean of the two adjacent cells in the interior, and the wrapped form on a
// periodic axis (where the widths sum to the period).
template <std::size_t Axis, std::size_t SpatialDimension>
  requires(Axis < SpatialDimension)
double DualCellWidth(const StructuredGrid<SpatialDimension>& grid,
                     std::size_t i) {
  const std::size_t n = grid.template NumPoints<Axis>();
  if (n < 2) {
    throw std::invalid_argument(
        "DualCellVolume: axis needs at least 2 points to have a measure.");
  }
  if (i >= n) {
    throw std::out_of_range("DualCellVolume: point index out of range.");
  }

  double width = 0.0;
  if (grid.template IsPeriodic<Axis>()) {
    const std::size_t previous = (i + n - 1) % n;
    width = 0.5 * (grid.template Spacing<Axis>(previous) +
                   grid.template Spacing<Axis>(i));
  } else if (i == 0) {
    width = 0.5 * grid.template Spacing<Axis>(0);
  } else if (i == n - 1) {
    width = 0.5 * grid.template Spacing<Axis>(n - 2);
  } else {
    width = 0.5 * (grid.template Spacing<Axis>(i - 1) +
                   grid.template Spacing<Axis>(i));
  }
  return width;
}

// Volume of the dual cell around a grid point — the quadrature weight for the
// integral norms below. Summed over every point it recovers the domain volume,
// on both topologies and for stretched axes.
export template <std::size_t SpatialDimension>
double DualCellVolume(const StructuredGrid<SpatialDimension>& grid,
                      std::array<std::size_t, SpatialDimension> idx) {
  return [&]<std::size_t... K>(std::index_sequence<K...>) {
    return (DualCellWidth<K, SpatialDimension>(grid, idx[K]) * ...);
  }(std::make_index_sequence<SpatialDimension>{});
}

// ---------------------------------------------------------------------------
// Regions
// ---------------------------------------------------------------------------

// Selects a subset of points by multi-index. An empty predicate means "every
// point"; the norms treat a predicate that selects nothing as an error, not as
// a perfect score.
export template <std::size_t SpatialDimension>
using PointPredicate =
    std::function<bool(std::array<std::size_t, SpatialDimension>)>;

// Points at least `depth` away from every bounded edge. A periodic axis has no
// edge, so it never excludes anything — which makes InteriorMask on a fully
// periodic grid select the whole grid, and BoundaryLayerMask select nothing.
//
// Both capture the grid's counts and topology by value: a predicate routinely
// outlives the expression that built it, and capturing the grid by reference
// would make that a dangling read.
export template <std::size_t SpatialDimension>
PointPredicate<SpatialDimension> InteriorMask(
    const StructuredGrid<SpatialDimension>& grid, std::size_t depth) {
  const auto counts = [&]<std::size_t... K>(std::index_sequence<K...>) {
    return std::array<std::size_t, SpatialDimension>{
        grid.template NumPoints<K>()...};
  }(std::make_index_sequence<SpatialDimension>{});
  const auto periodic = [&]<std::size_t... K>(std::index_sequence<K...>) {
    return std::array<bool, SpatialDimension>{grid.template IsPeriodic<K>()...};
  }(std::make_index_sequence<SpatialDimension>{});

  return
      [counts, periodic, depth](std::array<std::size_t, SpatialDimension> idx) {
        bool interior = true;
        for (std::size_t k = 0; k < SpatialDimension; ++k) {
          if (!periodic[k]) {
            if (idx[k] < depth || idx[k] + depth >= counts[k]) {
              interior = false;
            }
          }
        }
        return interior;
      };
}

// The complement of InteriorMask: points within `depth` of a bounded edge.
// Empty on a fully periodic grid, which is correct and is exactly why the norms
// must report NaN rather than 0.0 for an empty region.
export template <std::size_t SpatialDimension>
PointPredicate<SpatialDimension> BoundaryLayerMask(
    const StructuredGrid<SpatialDimension>& grid, std::size_t depth) {
  return [interior = InteriorMask(grid, depth)](
             std::array<std::size_t, SpatialDimension> idx) {
    return !interior(idx);
  };
}

// ---------------------------------------------------------------------------
// Norms
// ---------------------------------------------------------------------------
//
// All three return NaN when the selected region is empty. Returning 0.0 would
// read as a perfect result and would silently pass every assertion written
// against it — the single most likely way to build a harness that lies.

export template <std::size_t SpatialDimension, typename T>
double MaxNorm(const Field<SpatialDimension, T>& error,
               const PointPredicate<SpatialDimension>& mask = {}) {
  const auto extents = error.Extents();
  const std::span<const T> data = error.Data();

  double largest = 0.0;
  std::size_t selected_points = 0;
  for (std::size_t flat = 0; flat < data.size(); ++flat) {
    bool selected = true;
    if (mask) {
      selected = mask(DecodeRowMajor<SpatialDimension>(extents, flat));
    }
    if (selected) {
      largest = std::max(largest, std::abs(static_cast<double>(data[flat])));
      ++selected_points;
    }
  }

  if (selected_points == 0) {
    largest = std::numeric_limits<double>::quiet_NaN();
  }
  return largest;
}

// Weighted mean of |e| over the selected region: sum(w |e|) / sum(w).
export template <std::size_t SpatialDimension, typename T>
double L1Norm(const Field<SpatialDimension, T>& error,
              const StructuredGrid<SpatialDimension>& grid,
              const PointPredicate<SpatialDimension>& mask = {}) {
  RequireMatchingExtents(error, grid);
  const auto extents = error.Extents();
  const std::span<const T> data = error.Data();

  double weighted_sum = 0.0;
  double weight_total = 0.0;
  for (std::size_t flat = 0; flat < data.size(); ++flat) {
    const auto idx = DecodeRowMajor<SpatialDimension>(extents, flat);
    bool selected = true;
    if (mask) {
      selected = mask(idx);
    }
    if (selected) {
      const double weight = DualCellVolume(grid, idx);
      weighted_sum += weight * std::abs(static_cast<double>(data[flat]));
      weight_total += weight;
    }
  }

  double result = std::numeric_limits<double>::quiet_NaN();
  if (weight_total > 0.0) {
    result = weighted_sum / weight_total;
  }
  return result;
}

// sqrt(sum(w e^2) / sum(w)) — grid-weighted, so a stretched axis does not
// over-count its clustered region and report a wrong convergence order. On a
// uniform periodic axis this is exactly RMS; on a uniform bounded axis the two
// end points carry half weight, which *down-weights* the boundary. That is why
// a boundary-region MaxNorm is a necessary companion rather than a redundant
// view of the same number.
export template <std::size_t SpatialDimension, typename T>
double L2Norm(const Field<SpatialDimension, T>& error,
              const StructuredGrid<SpatialDimension>& grid,
              const PointPredicate<SpatialDimension>& mask = {}) {
  RequireMatchingExtents(error, grid);
  const auto extents = error.Extents();
  const std::span<const T> data = error.Data();

  double weighted_sum = 0.0;
  double weight_total = 0.0;
  for (std::size_t flat = 0; flat < data.size(); ++flat) {
    const auto idx = DecodeRowMajor<SpatialDimension>(extents, flat);
    bool selected = true;
    if (mask) {
      selected = mask(idx);
    }
    if (selected) {
      const double weight = DualCellVolume(grid, idx);
      const double value = static_cast<double>(data[flat]);
      weighted_sum += weight * value * value;
      weight_total += weight;
    }
  }

  double result = std::numeric_limits<double>::quiet_NaN();
  if (weight_total > 0.0) {
    result = std::sqrt(weighted_sum / weight_total);
  }
  return result;
}

// ---------------------------------------------------------------------------
// Refinement studies
// ---------------------------------------------------------------------------

// What one level of a study reports back. `h` is the refinement parameter —
// grid spacing for a spatial study, dt for a temporal one.
export struct LevelResult {
  double h;
  double error;
};

export struct RefinementLevel {
  std::size_t resolution;
  double h;
  double error;
};

// A sequence of (resolution, h, error) triples and the order of accuracy they
// imply.
//
// The order comes from a least-squares fit of log(error) against log(h) over
// *every* level, not from the ratio of the finest pair: the fit uses all the
// data, and its R^2 is the only thing that distinguishes "converging at order
// p" from "not in the asymptotic regime at all".
export class RefinementStudy {
 public:
  explicit RefinementStudy(std::vector<RefinementLevel> levels)
      : levels_(std::move(levels)) {}

  const std::vector<RefinementLevel>& Levels() const noexcept {
    return levels_;
  }

  // Least-squares slope of log(error) vs log(h). NaN with fewer than two
  // levels, or if any error is non-positive — an exactly-zero error means the
  // scheme is exact for this function, which is a different (and separately
  // tested) property from having an order of accuracy.
  double ObservedOrder() const {
    double order = std::numeric_limits<double>::quiet_NaN();
    if (levels_.size() >= 2 && AllLevelsPositive()) {
      double sum_x = 0.0;
      double sum_y = 0.0;
      for (const RefinementLevel& level : levels_) {
        sum_x += std::log(level.h);
        sum_y += std::log(level.error);
      }
      const double count = static_cast<double>(levels_.size());
      const double mean_x = sum_x / count;
      const double mean_y = sum_y / count;

      double covariance = 0.0;
      double variance = 0.0;
      for (const RefinementLevel& level : levels_) {
        const double dx = std::log(level.h) - mean_x;
        covariance += dx * (std::log(level.error) - mean_y);
        variance += dx * dx;
      }
      if (variance > 0.0) {
        order = covariance / variance;
      }
    }
    return order;
  }

  // R^2 of that fit. NaN with fewer than three levels (two points fit a line
  // exactly, so R^2 would be a meaningless 1.0).
  double FitQuality() const {
    double quality = std::numeric_limits<double>::quiet_NaN();
    const double order = ObservedOrder();
    if (levels_.size() >= 3 && AllLevelsPositive() && std::isfinite(order)) {
      double sum_x = 0.0;
      double sum_y = 0.0;
      for (const RefinementLevel& level : levels_) {
        sum_x += std::log(level.h);
        sum_y += std::log(level.error);
      }
      const double count = static_cast<double>(levels_.size());
      const double mean_x = sum_x / count;
      const double mean_y = sum_y / count;
      const double intercept = mean_y - order * mean_x;

      double residual_sum = 0.0;
      double total_sum = 0.0;
      for (const RefinementLevel& level : levels_) {
        const double y = std::log(level.error);
        const double predicted = intercept + order * std::log(level.h);
        residual_sum += (y - predicted) * (y - predicted);
        total_sum += (y - mean_y) * (y - mean_y);
      }
      if (total_sum > 0.0) {
        quality = 1.0 - residual_sum / total_sum;
      }
    }
    return quality;
  }

  // Order implied by each consecutive pair, for reading the table by eye.
  std::vector<double> PairwiseOrders() const {
    std::vector<double> orders;
    if (levels_.size() >= 2) {
      orders.reserve(levels_.size() - 1);
      for (std::size_t k = 1; k < levels_.size(); ++k) {
        const RefinementLevel& coarse = levels_[k - 1];
        const RefinementLevel& fine = levels_[k];
        double order = std::numeric_limits<double>::quiet_NaN();
        const bool usable = coarse.error > 0.0 && fine.error > 0.0 &&
                            coarse.h > 0.0 && fine.h > 0.0 &&
                            coarse.h != fine.h;
        if (usable) {
          order =
              std::log(coarse.error / fine.error) / std::log(coarse.h / fine.h);
        }
        orders.push_back(order);
      }
    }
    return orders;
  }

  bool IsMonotone() const {
    bool monotone = true;
    for (std::size_t k = 1; k < levels_.size(); ++k) {
      if (!(levels_[k].error < levels_[k - 1].error)) {
        monotone = false;
      }
    }
    return monotone;
  }

  // The whole study as a readable table. Streamed into a failing assertion this
  // is the difference between "tolerance exceeded" and seeing which level broke
  // the trend.
  std::string Table() const {
    const std::vector<double> pairwise = PairwiseOrders();
    std::string out =
        std::format("{:>5} {:>7} {:>13} {:>13} {:>9} {:>9}\n", "level", "n",
                    "h", "error", "ratio", "p_pair");
    for (std::size_t k = 0; k < levels_.size(); ++k) {
      const RefinementLevel& level = levels_[k];
      std::string ratio = "-";
      std::string order = "-";
      if (k > 0) {
        ratio = std::format("{:.3f}", levels_[k - 1].error / level.error);
        order = std::format("{:.3f}", pairwise[k - 1]);
      }
      out += std::format("{:>5} {:>7} {:>13.4e} {:>13.4e} {:>9} {:>9}\n", k,
                         level.resolution, level.h, level.error, ratio, order);
    }
    out += std::format("least-squares order {:.4f}   R^2 = {:.6f}\n",
                       ObservedOrder(), FitQuality());
    return out;
  }

 private:
  bool AllLevelsPositive() const {
    bool positive = true;
    for (const RefinementLevel& level : levels_) {
      if (!(level.error > 0.0) || !(level.h > 0.0)) {
        positive = false;
      }
    }
    return positive;
  }

  std::vector<RefinementLevel> levels_;
};

// Runs `run(resolution)` once per resolution and collects the results.
//
// The callable hands back `h` rather than the study deriving it: only the
// caller knows whether a level means "100 cells in x" or "dt = 1e-3", and
// reading the realized spacing off the grid is what keeps a periodic axis
// honest (n points span n cells there, not n - 1). Refinement ratios need not
// be 2 — the fit is over log h, so 20/30/45 is as valid as 20/40/80.
export template <typename Run>
  requires std::invocable<Run, std::size_t> &&
           std::convertible_to<std::invoke_result_t<Run, std::size_t>,
                               LevelResult>
RefinementStudy RunRefinementStudy(std::span<const std::size_t> resolutions,
                                   Run&& run) {
  std::vector<RefinementLevel> levels;
  levels.reserve(resolutions.size());
  for (const std::size_t resolution : resolutions) {
    const LevelResult result = run(resolution);
    levels.push_back(RefinementLevel{resolution, result.h, result.error});
  }
  return RefinementStudy(std::move(levels));
}

// ---------------------------------------------------------------------------
// Round-off floor
// ---------------------------------------------------------------------------

export struct RoundOffFloor {
  double estimate;
  bool limits_study;
};

// Truncation error falls like h^p while floating-point error in a weighted
// stencil sum grows like eps/h^deriv_order, so every study has a finest useful
// level. Past it the observed order *falls* and reads as a bug in the scheme.
//
// Check this as a study precondition: failing with "round-off limited, use
// coarser levels" is worth far more than a mysterious near-miss on the order.
export RoundOffFloor EstimateRoundOffFloor(const RefinementStudy& study,
                                           double field_scale,
                                           std::size_t deriv_order,
                                           double margin = 100.0) {
  RoundOffFloor floor{std::numeric_limits<double>::quiet_NaN(), false};

  const std::vector<RefinementLevel>& levels = study.Levels();
  if (!levels.empty()) {
    const RefinementLevel* finest = &levels.front();
    for (const RefinementLevel& level : levels) {
      if (level.h < finest->h) {
        finest = &level;
      }
    }
    if (finest->h > 0.0) {
      const double eps = std::numeric_limits<double>::epsilon();
      floor.estimate = eps * std::abs(field_scale) /
                       std::pow(finest->h, static_cast<double>(deriv_order));
      floor.limits_study = finest->error < margin * floor.estimate;
    }
  }
  return floor;
}

// ---------------------------------------------------------------------------
// Richardson extrapolation
// ---------------------------------------------------------------------------

export struct RichardsonResult {
  double extrapolated;
  double observed_order;
  bool in_asymptotic_range;
};

// Estimates the exact value and the observed order from three solutions on
// grids refined by a constant `ratio`, without knowing the exact answer.
//
// Weaker than an exact-solution study and not needed for the operators, which
// have analytic derivatives. It is here because it is the tool the solver tier
// needs — where space and time error mix and no clean exact solution exists —
// and because it cross-checks the exact-error path: both must agree on p.
//
// Guards the trap: when the successive differences do not share a sign the
// sequence is oscillatory or has converged into noise, and log of their ratio
// is NaN or negative. That is reported, not returned as a number.
export RichardsonResult RichardsonEstimate(double coarse, double medium,
                                           double fine, double ratio) {
  if (ratio <= 1.0) {
    throw std::invalid_argument(
        "RichardsonEstimate: refinement ratio must be > 1.");
  }

  RichardsonResult result{fine, std::numeric_limits<double>::quiet_NaN(),
                          false};
  const double coarse_difference = coarse - medium;
  const double fine_difference = medium - fine;
  if (fine_difference != 0.0) {
    const double difference_ratio = coarse_difference / fine_difference;
    if (difference_ratio > 0.0) {
      result.observed_order = std::log(difference_ratio) / std::log(ratio);
      result.in_asymptotic_range = true;
      const double scale = std::pow(ratio, result.observed_order) - 1.0;
      if (scale != 0.0) {
        result.extrapolated = fine + (fine - medium) / scale;
      }
    }
  }
  return result;
}

// ---------------------------------------------------------------------------
// Analytic functions
// ---------------------------------------------------------------------------

// A test function paired with its exact derivatives. std::function rather than
// a concept so a catalogue of differently-shaped functions can sit in one
// value-parameterized test list; Field's location function sets the precedent,
// and the cost is measured against a whole grid sweep.
//
// Derivative orders stop at two because that is what the operators reach.
// Higher orders and mixed partials would want a Derivative(axis, order) lookup
// rather than named members.
export template <std::size_t SpatialDimension>
struct AnalyticFunction {
  std::string name;
  std::function<double(const GridPoint<SpatialDimension>&)> value;
  std::array<std::function<double(const GridPoint<SpatialDimension>&)>,
             SpatialDimension>
      first_derivative;
  std::array<std::function<double(const GridPoint<SpatialDimension>&)>,
             SpatialDimension>
      second_derivative;
  // Whether the function and its derivatives are smooth across an identified
  // seam, i.e. safe to use on a periodic axis.
  bool periodic_safe = false;
};

// A non-periodic function sampled on a periodic grid makes wrap-around stencils
// straddle a jump discontinuity: the study then measures the test's own mistake
// and reports it as a catastrophic order failure at the seam. Reject it up
// front instead.
export template <std::size_t SpatialDimension>
void RequirePeriodicSafe(const AnalyticFunction<SpatialDimension>& function,
                         const StructuredGrid<SpatialDimension>& grid) {
  const bool any_periodic = [&]<std::size_t... K>(std::index_sequence<K...>) {
    return (grid.template IsPeriodic<K>() || ...);
  }(std::make_index_sequence<SpatialDimension>{});

  if (any_periodic && !function.periodic_safe) {
    throw std::invalid_argument("RequirePeriodicSafe: function '" +
                                function.name +
                                "' is not periodic; it cannot be used on a "
                                "grid with a periodic axis.");
  }
}

// sin(x) on a 1D grid. Periodic-safe on any interval spanning a whole number of
// periods.
export AnalyticFunction<1> Sine1D() {
  return AnalyticFunction<1>{
      "sin(x)",
      [](const GridPoint<1>& p) { return std::sin(p.x()); },
      {[](const GridPoint<1>& p) { return std::cos(p.x()); }},
      {[](const GridPoint<1>& p) { return -std::sin(p.x()); }},
      true};
}

// sin(x) cos(y) — separable, so each partial is non-trivial in both variables.
export AnalyticFunction<2> SineCosine2D() {
  return AnalyticFunction<2>{
      "sin(x)cos(y)",
      [](const GridPoint<2>& p) { return std::sin(p.x()) * std::cos(p.y()); },
      {[](const GridPoint<2>& p) { return std::cos(p.x()) * std::cos(p.y()); },
       [](const GridPoint<2>& p) {
         return -std::sin(p.x()) * std::sin(p.y());
       }},
      {[](const GridPoint<2>& p) { return -std::sin(p.x()) * std::cos(p.y()); },
       [](const GridPoint<2>& p) {
         return -std::sin(p.x()) * std::cos(p.y());
       }},
      true};
}

// x^degree. Not periodic-safe. Used for exactness — a stencil of width W is
// exact for degree <= W - 1 — which is a different property from order of
// accuracy and belongs in a different test.
export AnalyticFunction<1> Monomial1D(std::size_t degree) {
  const double d = static_cast<double>(degree);
  return AnalyticFunction<1>{
      std::format("x^{}", degree),
      [degree](const GridPoint<1>& p) {
        return std::pow(p.x(), static_cast<double>(degree));
      },
      {[degree, d](const GridPoint<1>& p) {
        double value = 0.0;
        if (degree >= 1) {
          value = d * std::pow(p.x(), d - 1.0);
        }
        return value;
      }},
      {[degree, d](const GridPoint<1>& p) {
        double value = 0.0;
        if (degree >= 2) {
          value = d * (d - 1.0) * std::pow(p.x(), d - 2.0);
        }
        return value;
      }},
      false};
}

// sum_k coefficients[k] * x_k. Every scheme of order >= 1 is exact on it, which
// makes it the cheap N-generic smoke test.
export template <std::size_t SpatialDimension>
AnalyticFunction<SpatialDimension> Linear(
    std::array<double, SpatialDimension> coefficients) {
  AnalyticFunction<SpatialDimension> function;
  function.name = "linear";
  function.value = [coefficients](const GridPoint<SpatialDimension>& p) {
    double sum = 0.0;
    for (std::size_t k = 0; k < SpatialDimension; ++k) {
      sum += coefficients[k] * p[k];
    }
    return sum;
  };
  for (std::size_t k = 0; k < SpatialDimension; ++k) {
    function.first_derivative[k] = [coefficients,
                                    k](const GridPoint<SpatialDimension>&) {
      return coefficients[k];
    };
    function.second_derivative[k] = [](const GridPoint<SpatialDimension>&) {
      return 0.0;
    };
  }
  function.periodic_safe = false;
  return function;
}

}  // namespace numerical_sandbox
