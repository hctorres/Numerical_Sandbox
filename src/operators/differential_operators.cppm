module;
#include <concepts>
#include <cstddef>

export module differential_operators;

import field;

namespace numerical_sandbox {

// The seam between the stable high-level API and the concrete schemes. Any
// scheme that can take a partial derivative of a field along a compile-time
// axis, given some geometry, satisfies this. Axis 0 is a structural proxy for
// "has a per-axis Partial"; the geometry type is the scheme's own (a
// finite-difference scheme consumes a StructuredGrid, a future spectral/finite-
// volume scheme its own type) — that is why Geometry is a free parameter rather
// than fixed here.
export template <typename Scheme, std::size_t SpatialDimension, typename T,
                 typename Geometry>
concept FieldDifferentiator =
    requires(const Scheme s, const Field<SpatialDimension, T>& f,
             const Geometry& g) {
      { s.template Partial<0>(f, g) }
          -> std::convertible_to<Field<SpatialDimension, T>>;
    };

// Stable high-level entry point. Method- and geometry-agnostic; it just forwards
// to the scheme so the call site never names a concrete method. Gradient /
// Divergence / Laplacian will join this module next to Partial later.
export template <std::size_t Axis, std::size_t SpatialDimension, typename T,
                 typename Scheme, typename Geometry>
  requires(Axis < SpatialDimension) &&
          FieldDifferentiator<Scheme, SpatialDimension, T, Geometry>
Field<SpatialDimension, T> Partial(const Field<SpatialDimension, T>& f,
                                   const Geometry& geom, const Scheme& scheme) {
  return scheme.template Partial<Axis>(f, geom);
}

}  // namespace numerical_sandbox
