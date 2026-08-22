# Field differentiation: a high-level, extensible derivative interface

> **Status (2026-06-22):** Implemented — first vertical slice (`Partial<Axis>`
> via finite differences) is in `src/operators/`, with tests passing locally.
> This document records the design, the settled decisions and their rationale,
> and the seams intentionally left open. Gradient/Divergence/Laplacian, other
> schemes, and boundary topology are deferred (see the last section).

## Context

The original derivative in the codebase was a hand-rolled `d_dx` in
`src/examples/0_grid_with_field.cpp`: 1D-only (`requires SpatialDimension == 1`),
a hard-coded 2nd-order central / 1st-order one-sided scheme, pulling spacing from
`field.Location()` rather than the grid. It has been replaced by a proper
**high-level interface for differentiating fields** that:

1. is **method-agnostic** — finite difference now; finite volume / element /
   spectral later, behind the same call site;
2. supports **multiple orders of accuracy** via wider stencils;
3. is **dimension-generic** — the same call differentiates a `Field<1>`,
   `Field<2>`, or `Field<3>`.

The grid hierarchy was already built to support this: `StructuredGrid<SpatialDimension>`
exposes `Spacing<Axis>(i)` (correct for uniform *and* stretched grids via the
`SpacingAlong` virtual). The first cut delivers a single **partial derivative
along one axis**, which exercises every architectural decision so the approach
is validated before building out the vector operators.

## Decisions (settled with the user)

| Question | Decision | Rationale |
|---|---|---|
| Dispatch | **Compile-time policy** (concept + templated free fns) | Axis stays compile-time → binds to `grid.Spacing<Axis>`; one scheme works across N/T; each method pairs with its own geometry type; zero virtual overhead. |
| Geometry source | **From the grid** (`StructuredGrid<SpatialDimension>`) | Purpose-built `Spacing<Axis>(i)`; correct for uniform+stretched; the only source rich enough to extend to FV/FE/spectral. |
| Scope (first cut) | **`Partial<Axis>` only** | Smallest slice that proves the whole design. Gradient/Divergence/Laplacian are pure additions later. |
| Boundaries | **One-sided, order-preserving** | Falls out of the Fornberg engine for free; strict upgrade over the example's first-order edges. Periodic/physical BCs deferred to a grid/domain-level concept. |

## Architecture

Three layers, the third already present on the grid:

```
differential_operators (module)         <- stable high-level API
  - concept FieldDifferentiator<Scheme,SpatialDimension,T,Geometry>
  - Partial<Axis>(field, geometry, scheme)   (free fn; forwards to scheme)

finite_difference (module)              <- first concrete scheme
  - FornbergWeights(...)   (reusable numerical primitive)
  - class FiniteDifference { template<Axis> Partial(field, grid) }

structured_grid (existing module)
  - template<Axis> IsUniform()  + protected virtual IsUniformAlong(axis)
```

The free `Partial` is the interface; `FiniteDifference::Partial` is the
implementation. A future spectral/FV scheme is a sibling module that satisfies
the same concept with its own geometry type — no change to the API module.

## Implementation

### `src/operators/differential_operators.cppm` — the stable API

The seam and the entry point. The concept is generic over the geometry type, so
each scheme pairs with whatever geometry it consumes; the free `Partial` simply
forwards:

```cpp
export template <typename Scheme, std::size_t SpatialDimension, typename T,
                 typename Geometry>
concept FieldDifferentiator =
    requires (const Scheme s, const Field<SpatialDimension, T>& f,
              const Geometry& g) {
      { s.template Partial<0>(f, g) }
          -> std::convertible_to<Field<SpatialDimension, T>>;
    };

export template <std::size_t Axis, std::size_t SpatialDimension, typename T,
                 typename Scheme, typename Geometry>
  requires (Axis < SpatialDimension) &&
           FieldDifferentiator<Scheme, SpatialDimension, T, Geometry>
Field<SpatialDimension, T> Partial(const Field<SpatialDimension, T>& f,
                                   const Geometry& geom, const Scheme& scheme) {
  return scheme.template Partial<Axis>(f, geom);
}
```

Call site: `Partial<0>(field, grid, fd)` — `Axis` explicit, rest deduced. The
module imports only `field` (the concept is generic in `Geometry`, so it does
not name `structured_grid`).

### `src/operators/finite_difference.cppm` — first concrete scheme

Exports `FornbergWeights` and `FiniteDifference`.

```cpp
// Fornberg (1988) weights: returns w such that
//   f^(deriv_order)(x0) ~= sum_k w[k] * f(sample_points[k]).
// Works for arbitrary (uniform or not) sample positions; the 1/h^d scaling is
// baked into the weights, so no separate division is needed. Centered vs
// one-sided is purely a choice of which sample_points are passed.
export std::vector<double> FornbergWeights(
    double x0, std::span<const double> sample_points, std::size_t deriv_order);

export class FiniteDifference {
 public:
  explicit FiniteDifference(std::size_t accuracy_order = 2);  // throws if 0
  std::size_t AccuracyOrder() const noexcept;

  template <std::size_t Axis, std::size_t SpatialDimension, typename T>
    requires (Axis < SpatialDimension)
  Field<SpatialDimension, T> Partial(
      const Field<SpatialDimension, T>& field,
      const StructuredGrid<SpatialDimension>& grid) const;
 private:
  std::size_t accuracy_order_;
};
```

`FiniteDifference::Partial<Axis>` algorithm (N-generic), `width =
accuracy_order_ + 1` (derivative order 1):

1. **Validate**: for every axis `k`, `field.Extent(k) == grid.NumPoints<k>()`
   (`index_sequence` fold); and `field.Extent(Axis) >= width`. Throw
   `std::invalid_argument` otherwise.
2. **Build output** `Field<SpatialDimension, T>` with the same extents; forward
   the input's location function (a lambda capturing `field` by reference — the
   result borrows `field`, valid as long as `field` outlives it); default name
   `field.Name() + "_d" + std::to_string(Axis)` (coordinate-neutral).
3. **Iterate** `field.Indices()` (flat), decoding each flat index to a
   multi-index with `grid.MultiIndex(flat)`; the axis index is `i = idx[Axis]`.
   Reads and writes go through row-major (`layout_right`) mdspan views
   (`field.View()` / `out.View()`), so the flat-offset arithmetic is the layout
   mapping's job rather than a hand-rolled stride:
   - **stencil window** of `width` points: centered in the interior, shifted to
     stay in bounds near either edge (`start` clamped to `[0, n_points - width]`) — this
     *is* the one-sided order-preserving behaviour;
   - **relative positions**: signed positions of the window points relative to
     point `i` (which sits at the origin), accumulated from `grid.Spacing<Axis>`;
   - **weights** `= FornbergWeights(0, pos, 1)`;
   - accumulate `sum_k weights[k] * in_view[sample]`, where `sample` is `idx`
     with its `Axis` component set to `start + k`; write to `out_view[idx]`.
4. **Uniform fast path**: if `grid.IsUniform<Axis>()`, spacing is constant, so
   the centered interior weights are identical at every interior point — compute
   them **once** and reuse; only the `<= half` boundary points per end need their
   own (shifted) weights. Correctness is identical to the general path; this just
   avoids recomputing Fornberg per point in the common case (the example calls
   the derivative every timestep).

### `src/grid/` — the `IsUniform` query (committed separately as `b9d04d9`)

`StructuredGrid<SpatialDimension>` exposes a per-axis uniformity query mirroring the existing
`Spacing<Axis>(i)` / `SpacingAlong(axis,i)` pairing:

```cpp
// public:
template <std::size_t Axis> requires (Axis < SpatialDimension)
bool IsUniform() const { return IsUniformAlong(Axis); }

// protected: base default sniffs the spacings; UniformCartesianGrid overrides
// IsUniformAlong(axis) to a cheap `true`.
```

This lets a scheme take the constant-spacing fast path and honestly report
whether nominal order of accuracy is guaranteed. (Exact `!=` in the default
sniff is safe under the current strict flags — `-Wfloat-equal` is not in
`-Wall`/`-Wextra`, and a uniform grid returns the identical `step_size_`.)

### Tests

`src/operators/finite_difference_test.cpp`:
- **FornbergWeights** against known tables: `({-1,0,1}, d=1) -> {-1/2,0,1/2}`,
  `({-2,-1,0,1,2}, d=1) -> {1/12,-2/3,0,2/3,-1/12}`, `({-1,0,1}, d=2) -> {1,-2,1}`.
- **1D convergence / order**: differentiate `sin(x)` on `[0,2pi]` for refined
  grids, `p in {2,4}`; assert observed order `log2(err_n / err_2n) ~= p` (max
  error over **all** points, so it covers the order-preserving boundaries).
- **Polynomial exactness**: `x^2` differentiated by `p=2` gives `2x` to round-off.
- **2D** (`f = sin(x)cos(y)`): `Partial<0> ~= cos(x)cos(y)`,
  `Partial<1> ~= -sin(x)sin(y)` — per-axis correctness + N-genericity.
- **3D** (`f = x + 2y + 3z`, linear): `Partial<0/1/2> = 1/2/3` exactly.
- **Validation**: extents/grid mismatch throws; `accuracy_order` too high for the
  grid (`n_points < width`) throws; zero accuracy order throws in the constructor.

`src/operators/differential_operators_test.cpp`:
- `static_assert(FieldDifferentiator<FiniteDifference, 1, double, UniformCartesianGrid<1>>)`.
- The free `Partial<0>(f, grid, fd)` equals the member `fd.Partial<0>(f, grid)`.

### Wiring and the example

`src/CMakeLists.txt` gains `add_subdirectory(operators)`. `src/operators/`
builds two module libraries (`differential_operators` links `field`;
`finite_difference` links `field grid`) plus the two `add_gtest` targets. The
example `0_grid_with_field.cpp` uses the new API for both the timing demo and
the time loop:

```cpp
nsb::FiniteDifference fd{2};
auto df_dx = nsb::Partial<0>(field, *grid, fd);   // grid is shared_ptr<UniformCartesianGrid<1>>
```

Its boundaries are now 2nd-order order-preserving instead of 1st-order; the HDF5
output layout is unchanged.

### Build gotcha: include order in module-consumer TUs

In a TU that `import`s these modules **and** textually `#include`s glibc-backed
standard headers (e.g. `<chrono>` → `<cstdio>`), the `#include`s must come
**before** the `import`s. Clang + libstdc++ otherwise trip an asm-label
redeclaration bug (`error: cannot apply asm label to function after its first
use` on `__REDIRECT(fseeko, ...)`). The example and the operator tests are
ordered includes-first for this reason; module interface units (`.cppm`) are
unaffected.

## Verification

```bash
# CMake wiring changed -> verify BOTH paths per the repo protocol.
NSB_ROOT=$(pwd) bash local_build_and_run.sh         # configure, build, ctest, run example
NSB_ROOT=$(pwd) bash container_build_and_run.sh     # the path CI runs
# single test focus while iterating:
ctest --test-dir ~/nsb_build -R finite_difference --output-on-failure
```

Done when: both builds are green, the new tests pass (convergence confirms order
2 and 4), and `0_grid_with_field` runs and writes `output.h5`. The local path is
confirmed green; the container path is exercised by CI (`ci_spack.yml`).

## Deferred (seams left open, intentionally not built now)

- **Vector operators**: `Gradient` (array of partials via `index_sequence`),
  `Divergence`, `Laplacian` (derivative order 2 — the Fornberg engine already
  supports it). They slot into `differential_operators` next to `Partial`.
- **Boundary topology / physical BCs**: periodic wrap and Dirichlet/Neumann are
  a *grid/domain-level* concept (a periodic axis applies to every operator, not
  just FD), to be modeled on the grid later. Not a per-call scheme flag.
- **Other schemes** (FV/FE/spectral): sibling modules satisfying
  `FieldDifferentiator` with their own geometry types.
- **Runtime scheme selection**: add a thin type-erasing `AnyFieldDifferentiator`
  only if a config-driven use case appears (compile-time core stays the default).
- **Non-uniform high-order accuracy**: already correct (Fornberg on actual
  positions); realized order on stretched grids depends on grid smoothness, and
  `IsUniform<Axis>()` lets a scheme report whether nominal order is guaranteed.
