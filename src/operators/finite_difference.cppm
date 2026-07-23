module;
#include <array>
#include <cstddef>
#include <experimental/mdspan>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

export module finite_difference;

import field;
import structured_grid;

namespace numerical_sandbox {

// Fornberg (1988), "Generation of Finite Difference Formulas on Arbitrarily
// Spaced Grids". Returns weights w such that
//
//   f^(deriv_order)(x0) ~= sum_k w[k] * f(sample_points[k]).
//
// Works for arbitrary (uniform or stretched) sample positions; the 1/h^d
// scaling is folded into the weights, so callers need no separate division.
// Centered vs one-sided is purely a choice of which sample_points are passed:
// a window straddling x0 is centered, a window to one side is one-sided. A
// width-W stencil is exact for polynomials up to degree W - 1.
export std::vector<double> FornbergWeights(
    double x0, std::span<const double> sample_points, std::size_t deriv_order) {
  const std::size_t n = sample_points.size();
  if (n == 0) {
    throw std::invalid_argument(
        "FornbergWeights: need at least one sample point.");
  }

  const std::size_t m = deriv_order;
  // c is an n x (m + 1) table; c(j, k) is the weight of node j for the k-th
  // derivative. We return the final column (k == m).
  std::vector<double> c(n * (m + 1), 0.0);
  const auto at = [&c, m](std::size_t j, std::size_t k) -> double& {
    return c[j * (m + 1) + k];
  };

  double c1 = 1.0;
  double c4 = sample_points[0] - x0;
  at(0, 0) = 1.0;
  for (std::size_t i = 1; i < n; ++i) {
    const std::size_t mn = (i < m) ? i : m;
    double c2 = 1.0;
    const double c5 = c4;
    c4 = sample_points[i] - x0;
    for (std::size_t j = 0; j < i; ++j) {
      const double c3 = sample_points[i] - sample_points[j];
      c2 *= c3;
      if (j == i - 1) {
        for (std::size_t k = mn; k >= 1; --k) {
          at(i, k) =
              c1 *
              (static_cast<double>(k) * at(i - 1, k - 1) - c5 * at(i - 1, k)) /
              c2;
        }
        at(i, 0) = -c1 * c5 * at(i - 1, 0) / c2;
      }
      for (std::size_t k = mn; k >= 1; --k) {
        at(j, k) = (c4 * at(j, k) - static_cast<double>(k) * at(j, k - 1)) / c3;
      }
      at(j, 0) = c4 * at(j, 0) / c3;
    }
    c1 = c2;
  }

  std::vector<double> weights(n);
  for (std::size_t j = 0; j < n; ++j) {
    weights[j] = at(j, m);
  }
  return weights;
}

// First concrete differentiation scheme: structured finite differences sourced
// from the grid's geometry. Accuracy order is a constructor argument; a wider
// stencil buys higher order. On bounded axes, boundaries use one-sided,
// order-preserving windows (the same Fornberg machinery as the interior, just
// shifted), so there is no boundary order drop as the stencil width would go
// over the edge of the grid. On periodic axes (grid.IsPeriodic<Axis>()) the
// window wraps around the seam instead and every point is centered.
//
// The wrap indexing here is the *serial* expression of periodicity. Under a
// future decomposed/parallel execution model, periodicity is enforced by a
// halo-exchange fill and this loop becomes always-centered over owned points
// (see doc/design/domain_and_case.md, deferred seams) — the numerics are
// identical, only the mechanism moves.
export class FiniteDifference {
 public:
  explicit FiniteDifference(std::size_t accuracy_order = 2)
      : accuracy_order_(accuracy_order) {
    if (accuracy_order_ == 0) {
      throw std::invalid_argument(
          "FiniteDifference: accuracy order must be >= 1.");
    }
  }

  std::size_t AccuracyOrder() const noexcept { return accuracy_order_; }

  // First partial derivative of field along Axis, evaluated at every point. N-
  // generic: the same call differentiates a Field<1>, Field<2>, or Field<3>.
  template <std::size_t Axis, std::size_t SpatialDimension, typename T>
    requires(Axis < SpatialDimension)
  Field<SpatialDimension, T> Partial(
      const Field<SpatialDimension, T>& field,
      const StructuredGrid<SpatialDimension>& grid) const {
    // Field/grid must describe the same lattice, else indexing reads garbage.
    const bool extents_match =
        [&]<std::size_t... K>(std::index_sequence<K...>) {
          return ((field.Extent(K) == grid.template NumPoints<K>()) && ...);
        }(std::make_index_sequence<SpatialDimension>{});

    if (!extents_match) {
      throw std::invalid_argument(
          "FiniteDifference: field extents do not match grid point counts.");
    }

    const std::size_t n_points_along_axis = field.Extent(Axis);
    const std::size_t stencil_width = accuracy_order_ + 1;  // first derivative.
    if (n_points_along_axis < stencil_width) {
      throw std::invalid_argument(
          "FiniteDifference: accuracy order too high for grid extent along "
          "axis.");
    }
    // the radius of the stencil window on either side of the central point
    // for example if 3 point stencil then stencil radius = 1, if 5 point
    // stencil then stencil radius = 2, etc.
    const std::size_t stencil_radius = (stencil_width - 1) / 2;

    Field<SpatialDimension, T> out(field.Name() + "_d" + std::to_string(Axis),
                                   field.Extents());
    // The derivative lives at the same points as the input, so it borrows the
    // input's location function. This is a non-owning reference to field, valid
    // as long as field outlives it (the same contract the original example's
    // d_dx relied on).
    out.SetLocationFunction(
        [&field](std::array<std::size_t, SpatialDimension> idx) {
          return field.Location(idx);
        });

    // Whether stencil windows wrap the seam (periodic) or shift one-sided at
    // the edges (bounded) is fixed per axis, outside the point loop.
    const bool periodic = grid.template IsPeriodic<Axis>();

    // Uniform fast path: spacing is constant, so the centered stencil has
    // identical weights at every centered point — compute them once. On a
    // bounded axis only the <= stencil_radius points at each end need their
    // own shifted weights; on a periodic axis every point is centered, so
    // these weights are the only ones needed at all.
    const bool uniform = grid.template IsUniform<Axis>();
    std::vector<double> interior_weights;
    if (uniform) {
      const double h = grid.template Spacing<Axis>(0);
      std::vector<double> pos(stencil_width);
      for (std::size_t k = 0; k < stencil_width; ++k) {
        pos[k] =
            (static_cast<double>(k) - static_cast<double>(stencil_radius)) * h;
      }
      interior_weights = FornbergWeights(0.0, pos, 1);
    }

    // Row-major (layout_right) mdspan views over both buffers. Indexing by
    // multi-index lets mdspan's layout mapping compute the flat offsets, so the
    // stencil just slides the Axis coordinate instead of doing manual stride
    // arithmetic.
    const auto in_view = field.View();
    const auto out_view = out.View();

    for (const std::size_t flat : field.Indices()) {
      const std::array<std::size_t, SpatialDimension> idx =
          grid.MultiIndex(flat);
      const std::size_t i = idx[Axis];

      // Stencil window of `stencil_width` points. Periodic axis: always
      // centered, indices taken modulo n. Bounded axis: centered in the
      // interior, shifted to stay in bounds near either edge (one-sided,
      // order-preserving).
      std::size_t start = 0;
      bool centered = false;
      if (periodic) {
        start =
            (i + n_points_along_axis - stencil_radius) % n_points_along_axis;
        centered = true;
      } else if (i < stencil_radius) {
        start = 0;
      } else if (i - stencil_radius > n_points_along_axis - stencil_width) {
        start = n_points_along_axis - stencil_width;
      } else {
        start = i - stencil_radius;
        centered = true;
      }
      // Index of point i within the window (the wrap offsets cancel out on a
      // periodic axis).
      const std::size_t k_i = periodic ? stencil_radius : i - start;

      std::vector<double> local_weights;
      std::span<const double> weights;
      if (uniform && centered) {
        weights = interior_weights;
      } else {
        std::vector<double> pos(stencil_width);
        if (uniform) {
          const double h = grid.template Spacing<Axis>(0);
          for (std::size_t k = 0; k < stencil_width; ++k) {
            pos[k] = (static_cast<double>(k) - static_cast<double>(k_i)) * h;
          }
        } else {
          // Signed positions relative to point i (which sits at the origin),
          // accumulated from real grid spacings so stretched grids stay exact.
          // On a periodic axis the accumulation runs through the wrap cell
          // (Spacing<Axis>(n - 1), the gap closing the period).
          pos[0] = 0.0;
          for (std::size_t k = 1; k < stencil_width; ++k) {
            const std::size_t cell = periodic
                                         ? (start + k - 1) % n_points_along_axis
                                         : start + k - 1;
            pos[k] = pos[k - 1] + grid.template Spacing<Axis>(cell);
          }
          const double origin = pos[k_i];
          for (double& p : pos) {
            p -= origin;
          }
        }
        local_weights = FornbergWeights(0.0, pos, 1);
        weights = local_weights;
      }

      // Sum over the stencil, sliding only the Axis coordinate of the index.
      std::array<std::size_t, SpatialDimension> sample = idx;
      T sum{};
      for (std::size_t k = 0; k < stencil_width; ++k) {
        sample[Axis] = periodic ? (start + k) % n_points_along_axis : start + k;
        sum += static_cast<T>(weights[k]) * in_view[sample];
      }
      out_view[idx] = sum;
    }

    return out;
  }

 private:
  std::size_t accuracy_order_;
};

}  // namespace numerical_sandbox
