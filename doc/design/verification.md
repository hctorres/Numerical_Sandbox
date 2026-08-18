# Verification: measuring whether the operators are right

> **Status (2026-08-16):** Slice 1 implemented — the `verification` module
> (error fields, grid-weighted norms, region masks, refinement studies, observed
> order of accuracy, round-off floor, Richardson, analytic catalogue) is in
> `src/verification/`, and the operator convergence tests are converted onto it.
> 197 tests green via `local_build_and_run.sh`; the container/CI path could not
> be run locally (no docker on this box) and is unconfirmed.
>
> Measured on conversion, replacing a ±0.4 pairwise bar with `p - 0.1` and
> `R² > 0.999`:
>
> | case | least-squares order | R² |
> |---|---|---|
> | bounded, `p = 2` | 1.9842 | 0.999983 |
> | bounded, `p = 4` | 3.9825 | 0.999995 |
> | periodic, `p = 2` | 1.9978 | 1.000000 |
> | periodic, `p = 4` | 3.9987 | 1.000000 |
>
> The bounded cases sit measurably further from the asymptote than the periodic
> ones — the one-sided edge stencils preserve the order but carry a larger error
> constant, and the max norm is boundary-dominated. Separating interior from
> boundary order is slice 2.
>
> This document records the design, the decisions, and the traps the harness
> exists to avoid. It is a prerequisite for the native second-derivative
> operator: the stencil-width rule that is correct for `d = 1` is off by one at
> the boundary for `d = 2` (see *The width rule*), and the tests it replaces
> could not tell the difference.

## Context

*Verification* is "are we solving the equations right" — the discrete operator
against the mathematics it claims to implement. *Validation* is "are we solving
the right equations" — the model against physical reality. This document and the
module it proposes are strictly verification; there is no experimental data in
this project and no validation tier is planned.

`FiniteDifference::Partial` is currently exercised by `finite_difference_test.cpp`.
That file establishes real things: Fornberg weights match published tables for
three centered cases, `sin(x)` differentiated at `p ∈ {2, 4}` shows roughly the
right error ratio on bounded and periodic 1D grids, `x²` is exact at `p = 2`, and
2D/3D calls produce per-axis-correct answers. What it does **not** establish:

- **The order estimate is one pairwise ratio.** `EXPECT_NEAR(std::log2(e2/e3), 2.0, 0.4)`
  uses the finest two of three levels and admits ~32 % slack in the exponent. It
  cannot distinguish "second order" from "not yet in the asymptotic regime", and
  it discards `e1` except as a monotonicity check.
- **Only even accuracy orders are covered.** `p ∈ {2, 4}` only. At odd `p` the
  stencil width is even, so `stencil_radius = (width - 1) / 2` produces an
  *off-centre* window — `p = 3` gives `[i-1 … i+2]`. That path is live in the
  periodic branch and has no test.
- **2D and 3D measure a fixed tolerance at a single resolution.**
  `EXPECT_LT(max_err_x, 1e-2)` at `p = 4`, `n = 32` is loose enough for a
  sign-flipped weight to survive. No order is measured off-axis.
- **Interior and boundary order are not separated.** The max norm is
  boundary-dominated, so an interior regression hides behind an edge that is
  already the maximum. "One-sided, order-preserving boundaries" is a load-bearing
  claim of the differentiation design and it is only ever checked in aggregate.
- **The stretched-grid path is unreachable.** `UniformCartesianGrid::IsUniformAlong`
  returns `true` unconditionally and is the only concrete leaf, so the non-uniform
  position accumulation in `Partial` is dead code. The entire reason Fornberg is
  in the codebase is untested.
- **Nothing guards the round-off floor.** Truncation error falls like `h^p`;
  floating-point error in the weighted sum grows like `ε/h^d`. A study refined
  past the crossover reports a *falling* observed order and reads as a bug in the
  scheme. At `p = 6`, `d = 1` on `[0, 2π]` this bites by `n = 640`: truncation
  `≈ h⁶|f⁽⁷⁾|/140 ≈ 6e-15` against round-off `≈ ε/h ≈ 2e-14`.

The fix is not more hand-written tests. `MaxDerivErrorSin` and
`MaxDerivErrorSinPeriodic` are already near-duplicates in an anonymous namespace;
adding a second derivative across {bounded, periodic} × {1, 2, 3}D × several
orders triples that duplication. The measurement itself should be a reusable
component.

## The width rule

The concrete reason this comes before the second-derivative operator.

`finite_difference.cppm` sets `stencil_width = accuracy_order + 1; // first derivative.`
A width-`W` stencil is exact for polynomials of degree `W - 1`, so it approximates
the `d`-th derivative to order `W - d`, **plus one bonus order** when the stencil
is symmetric about the evaluation point (requiring odd `W`) and `W - d` is odd —
the leading error term vanishes by parity. Working that through:

| `d` | window | width for order `p` | why |
|---|---|---|---|
| 1 | centred | `p + 1` | `W - d = p`, even for even `p` → no bonus |
| 1 | one-sided | `p + 1` | no bonus available; `W - d = p` directly |
| 2 | centred | `p + 1` (even `p`) | `W - d = p - 1`, odd → bonus → order `p` |
| 2 | one-sided | `p + 2` | no bonus; needs `W - d = p` |

The two columns coincide **only at `d = 1`**, which is exactly why a single
`stencil_width` is correct today. For the second derivative, a one-sided window
of width `p + 1` yields order `p - 1` at the boundary against `p` in the
interior — a one-order boundary drop inside an otherwise-correct implementation.
A boundary-dominated max norm at a single resolution with ±0.4 slack either
misses that or reports it as a mystery. A study that fits interior and boundary
order separately names it on the first run.

(For odd `p` with `d = 2` the centred window cannot be symmetric either, so both
windows need `p + 2`. The general statement: bonus applies iff `W` is odd, the
window is symmetric, and `W - d` is odd.)

## Decisions

| Question | Decision | Rationale |
|---|---|---|
| Primitive | An **error `Field<N,T>`**, reduced by norms — not an error scalar | Writable to HDF5 and visualizable (boundary-localized vs checkerboard error is diagnostic); one computation feeds every norm; region masking becomes a reduction argument, not a second code path |
| Placement | A real module, `src/verification/verification.cppm` | A convergence study is a legitimate library feature for a numerical sandbox, not test scaffolding; `grid_io` sets the precedent of a module with one consumer; `add_gtest` already links module targets |
| Order estimate | **Least-squares slope of `log e` vs `log h`** over all levels, plus the fit `R²` | Uses every level instead of the finest pair; the `R²` is what detects "not in the asymptotic regime", which no pairwise ratio can |
| Refinement seam | The study takes a callable `resolution → {h, error}` | The only assumption that survives to the solver tier — an MMS run over `dt` returns the same pair. Bounded/periodic, 1/2/3D, and temporal studies all fit unchanged |
| `L2` weighting | **Grid dual-cell weights**, degenerating to (endpoint-halved) RMS on a uniform grid | An unweighted RMS on a stretched grid over-weights the clustered region and reports a wrong order. ~20 lines now versus a silent wrong answer when a stretched leaf lands |
| Region selection | Norms take an optional **point predicate**; the module ships `InteriorMask` / `BoundaryLayerMask` factories | Separates interior order from boundary order without a second API; odd cases (one axis's edge, a corner) stay expressible |
| Catalogue representation | `std::function`-based `AnalyticFunction<N>` struct | `Field`'s location function sets the precedent; value-parameterized gtest suites need type erasure to hold a catalogue in one list; cost is measured against a grid sweep |
| GTest coupling | The module stays **GTest-free**; tests use `EXPECT_GE(study.ObservedOrder(), …) << study.Table()` | Keeps a library target off the GTest dependency for one macro's worth of convenience |
| Exactness vs order | Separate test kinds, never one assertion | A polynomial of degree ≤ `W-1` is exact to round-off at every level, so an order fit over it measures noise |

## Architecture

```
verification (module)                       <- proposed, this document
  - SampleField(name, grid, f)                 build a Field by evaluating f at grid points
  - ErrorField(computed, exact)                pointwise difference
  - MaxNorm / L1Norm / L2Norm(error, grid[, mask])
  - InteriorMask(grid, depth) / BoundaryLayerMask(grid, depth)
  - RunRefinementStudy(resolutions, run) -> RefinementStudy
      ObservedOrder() / FitQuality() / PairwiseOrders() / Table()
  - RichardsonEstimate(coarse, medium, fine, ratio)
  - AnalyticFunction<N> + a catalogue of entries
      │ imports
      ▼
  field, grid (structured_grid, grid_point)
```

`verification` imports `field` and `grid`; it does **not** import `operators` —
it measures fields, and knows nothing about how they were produced. That is what
lets the same study verify a finite-difference partial today and a spectral one
or a whole solver run later.

`SampleField` needs both a field and a grid, so it cannot live in `field`: "`Field`
stays dependency-free" is a settled decision of the domain/case layer. It also
cannot live in `simulation_case` without inverting the dependency. `verification`
is the right home, and it removes the hand-rolled sampling loop currently repeated
in every operator test and example.

## Design

### Sampling and error fields

```cpp
// Evaluate `f` at every grid point, row-major, into a fresh field.
export template <std::size_t SpatialDimension, typename T, typename F>
Field<SpatialDimension, T> SampleField(
    std::string name, const StructuredGrid<SpatialDimension>& grid, F&& f);

// Pointwise `computed - exact`. Throws if extents disagree.
export template <std::size_t SpatialDimension, typename T>
Field<SpatialDimension, T> ErrorField(const Field<SpatialDimension, T>& computed,
                                      const Field<SpatialDimension, T>& exact);
```

`SampleField` iterates `grid.Indices()` and decodes with `grid.MultiIndex(flat)`,
matching how `Partial` walks a field, so sampled and computed fields are
guaranteed index-compatible. The callable takes a `GridPoint<N>` so entries stay
coordinate-neutral.

### Norms and regions

```cpp
export using PointPredicate =
    std::function<bool(std::array<std::size_t, SpatialDimension>)>;  // per N

export template <std::size_t SpatialDimension, typename T>
double MaxNorm(const Field<SpatialDimension, T>& error,
               const PointPredicate<SpatialDimension>& mask = {});

export template <std::size_t SpatialDimension, typename T>
double L2Norm(const Field<SpatialDimension, T>& error,
              const StructuredGrid<SpatialDimension>& grid,
              const PointPredicate<SpatialDimension>& mask = {});
```

`L2Norm` is `sqrt(Σ wᵢ eᵢ² / Σ wᵢ)` with `wᵢ` the product over axes of the dual-cell
width at that point: `(h_{i-1} + h_i)/2` in the interior, `h/2` at a bounded end,
and the wrapped form on a periodic axis (where the weights sum to the period).
On a uniform periodic axis this is exactly RMS; on a uniform bounded axis the two
end points carry half weight, which **down-weights the boundary** — the reason the
boundary-region max norm is a necessary companion rather than a redundant view.

Region factories consult topology, not just index position:

```cpp
export template <std::size_t SpatialDimension>
PointPredicate<SpatialDimension> InteriorMask(
    const StructuredGrid<SpatialDimension>& grid, std::size_t depth);
```

A **periodic axis has no boundary**, so it contributes no layer: on a fully
periodic grid `BoundaryLayerMask` selects nothing. An empty region must yield
`NaN` (or throw), never `0.0` — a zero error norm over an empty set reads as a
perfect result and would quietly pass every assertion written against it. This is
the single most likely way to build a harness that lies.

The natural `depth` is the scheme's stencil radius, which the caller knows.
Exposing `StencilRadius()` on `FiniteDifference` (the value is already computed
inline) makes that explicit rather than duplicated arithmetic at the call site —
and it is the same query the ghost-cell work will need for halo sizing, so it is
worth adding regardless.

### Refinement studies

```cpp
export struct LevelResult {
  double h;      // refinement parameter: grid spacing, or dt for a temporal study
  double error;
};

export struct RefinementLevel {
  std::size_t resolution;
  double h;
  double error;
};

export class RefinementStudy {
 public:
  const std::vector<RefinementLevel>& Levels() const;

  double ObservedOrder() const;          // least-squares slope of log e vs log h
  double FitQuality() const;             // R² of that fit; NaN with < 3 levels
  std::vector<double> PairwiseOrders() const;
  bool IsMonotone() const;               // error strictly decreasing
  std::string Table() const;             // formatted; goes into failure messages
};

// Runs `run(resolution)` at each resolution. Refinement ratios need not be 2 —
// the fit is over log h, so 20/30/45 is as valid as 20/40/80.
export template <typename Run>
  requires std::invocable<Run, std::size_t>
RefinementStudy RunRefinementStudy(std::span<const std::size_t> resolutions,
                                   Run&& run);
```

The callable returning `{h, error}` rather than the study constructing grids is
the load-bearing choice: the study cannot know whether a level means "100 cells
in x" or "dt = 1e-3", and at the solver tier it will mean both at once. Taking
`h` back from the caller also means the study reads the *realized* spacing off the
grid instead of assuming `L/n`, which is what keeps it honest on a periodic axis
(where `n` points span `n` cells, not `n - 1`).

`Table()` is the highest-value piece of the whole module. Today a failure says
`0.4 tolerance exceeded` and you learn nothing; the intended output is:

```
level   n     h           error        ratio   p_pair
0       20    3.1416e-01  1.2733e-02     —        —
1       40    1.5708e-01  3.1854e-03   3.998    1.999
2       80    7.8540e-02  7.9646e-04   3.999    2.000
3      160    3.9270e-02  1.9912e-04   4.000    2.000
least-squares order 1.9997   (design 2)   R² = 0.999998
```

### The round-off floor

```cpp
export struct RoundOffFloor {
  double estimate;     // ~ eps * field_scale / h^deriv_order at the finest level
  bool limits_study;   // finest measured error is within `margin` of the estimate
};

export RoundOffFloor EstimateRoundOffFloor(const RefinementStudy& study,
                                           double field_scale,
                                           std::size_t deriv_order,
                                           double margin = 100.0);
```

A study is expected to check this as a **precondition** and fail with "study is
round-off limited at n = …, use coarser levels" rather than letting the order fit
degrade into a confusing near-miss. `IsMonotone()` is the model-free fallback.
This is what makes high-order coverage (`p = 6`) safe to add.

### Richardson

```cpp
export struct RichardsonResult {
  double extrapolated;    // estimate of the exact value
  double observed_order;
  bool in_asymptotic_range;  // false if the successive differences change sign
};

export RichardsonResult RichardsonEstimate(double coarse, double medium,
                                           double fine, double ratio);
```

With an analytic derivative in hand, Richardson is strictly weaker than the
exact-error study — it estimates a value that is already known. It is in slice 1
for two reasons: it cross-checks that the exact-error path measures what it claims
(both should agree on `p`), and it is the tool the solver tier will actually need,
where space and time error mix and no clean exact solution exists.

The trap it must not fall into: if `(coarse - medium)/(medium - fine) ≤ 0` the
sequence is oscillatory or converged into noise, and `ln` of it is `NaN` or
negative. That case is reported through `in_asymptotic_range`, not returned as a
number.

### The analytic function catalogue

```cpp
export template <std::size_t SpatialDimension>
struct AnalyticFunction {
  std::string name;
  std::function<double(const GridPoint<SpatialDimension>&)> value;
  std::array<std::function<double(const GridPoint<SpatialDimension>&)>,
             SpatialDimension> first_derivative;
  std::array<std::function<double(const GridPoint<SpatialDimension>&)>,
             SpatialDimension> second_derivative;
};
```

Entries carry both derivative orders because filling in `sin → cos → -sin` costs
nothing and having them ready is the point. Higher orders and mixed partials are
deferred (they would want a `Derivative(axis, order)` lookup rather than named
members).

Initial catalogue: `Sine` (periodic-safe on `[0, 2π]`), `Polynomial` of a given
degree (for exactness, not order), `Gaussian` (smooth, non-periodic, non-trivial
boundary behaviour), and product forms for 2D/3D such as `sin(x)cos(y)`.

**A periodic study requires a periodic function**, smooth across the seam. `x²`
on `[0, 2π)` with wrap-around stencils measures a jump discontinuity, not the
scheme — the result looks like a catastrophic order failure at the seam and is
entirely the test's fault. Catalogue entries are tagged with the topologies they
are valid for, and the study helper rejects a mismatch rather than producing a
confusing number.

## Target user experience

A convergence test after this lands:

```cpp
TEST_P(FirstDerivativeOrder, MatchesDesignOrder) {
  const auto [accuracy_order, topology] = GetParam();
  const AnalyticFunction<1>& f = catalogue::Sine<1>();

  const auto study = RunRefinementStudy(kResolutions, [&](std::size_t n) {
    const auto grid = MakeGrid(topology, n);
    const auto u = SampleField<1, double>("u", grid, f.value);
    const auto du = FiniteDifference(accuracy_order).Partial<0>(u, grid);
    const auto exact = SampleField<1, double>("exact", grid, f.first_derivative[0]);
    return LevelResult{grid.Spacing<0>(0), MaxNorm(ErrorField(du, exact))};
  });

  EXPECT_GE(study.ObservedOrder(), accuracy_order - 0.1) << study.Table();
  EXPECT_GT(study.FitQuality(), 0.999) << study.Table();
}
```

Adding `p = 3`, or a third dimension, or the second derivative, is a row in the
parameter list — not another copy of the sampling loop.

## What this is required to catch

Acceptance criteria, stated as the findings the harness must surface on the
existing code. Some of these are expected to be clean; the ones that are not are
findings, not scope creep.

1. Odd accuracy orders (`p = 3, 5`) produce their design order through the
   off-centre window, on both topologies.
2. Bounded-axis **boundary** order equals **interior** order at every tested `p` —
   the "order-preserving one-sided" claim, measured directly for the first time.
3. 2D and 3D show design order per axis, not merely a small absolute error.
4. Mixed-topology 2D (periodic x, bounded y) shows design order on both axes
   simultaneously.
5. The `p = 4` study is confirmed *not* round-off limited at its current finest
   level, and `p = 6` is either clean or correctly reported as floor-limited.
6. Once the second derivative exists: interior order `p` **and** boundary order
   `p`, which fails unless the one-sided width is `p + 2`.

Item 2 is the one most likely to produce a surprise, and item 6 is the reason for
the whole exercise.

## Slices

### Slice 1 — the module, and the existing tests moved onto it

`src/verification/verification.cppm` with sampling, error fields, norms, region
masks, `RunRefinementStudy`, `RichardsonEstimate`, and the catalogue; wired into
`src/CMakeLists.txt` with its own `add_gtest`. The operator tests are converted:
the two near-duplicate `MaxDerivError*` helpers disappear, and the `p ∈ {2, 4}`
bounded and periodic cases become parameterized studies.

**No library behaviour changes in this slice.** Its acceptance criterion is that
it reproduces the currently-known results — orders 2 and 4, bounded and periodic —
at a tolerance the least-squares fit makes tight (±0.1 rather than ±0.4).

Tests of the harness itself matter here: the study machinery must be verified
against synthetic data before it is trusted to judge the operators. Feed
`RunRefinementStudy` an analytic error sequence `e = C·hᵖ` and assert the recovered
order is `p` to round-off; feed it a non-monotone sequence and assert
`IsMonotone()` is false; feed `RichardsonEstimate` an oscillatory triple and
assert `in_asymptotic_range` is false; assert an empty region yields `NaN` and
not `0.0`.

### Slice 2 — coverage expansion

Parameterize over `p ∈ {1 … 6}`, both topologies, and N ∈ {1, 2, 3}; split
interior and boundary norms; separate the polynomial-exactness tests from the
order tests. This is where items 1–5 above get answered. Expect findings.

### Slice 3 — the second derivative (implementation belongs to `field_differentiation.md`)

Blocked on slice 1, gated by the harness: the width rule above, and acceptance is
interior order `p` *and* boundary order `p` across the parameter sweep.

## Build verification

Adding a subdirectory and a module target changes CMake wiring, so both paths per
the repo protocol:

```bash
NSB_ROOT=$(pwd) bash local_build_and_run.sh        # spack env on the host
NSB_ROOT=$(pwd) bash container_build_and_run.sh    # the path CI runs
ctest --test-dir ~/nsb_build -R verification --output-on-failure   # while iterating
```

Done when both builds are green, the harness's self-tests pass, and the converted
operator tests reproduce the known orders at the tighter tolerance.

## Open questions for sign-off

1. **Module vs test-only support code.** Recommending a real module target for the
   reasons in the decisions table; the alternative is a header under a
   `test_support/` directory, which keeps GTest-adjacent code out of the library
   at the cost of never being usable from an example.
2. **Grid-weighted `L2` now, or RMS until a stretched leaf exists.** Recommending
   now — it is ~20 lines and the alternative is a silently wrong order the day a
   stretched grid lands — while acknowledging the weighting is unexercised beyond
   its uniform degeneracy, the same dead-branch situation as Fornberg's
   non-uniform path.
3. **The `<< study.Table()` idiom vs an `EXPECT_ORDER_AT_LEAST` macro.**
   Recommending the idiom: it is one trailing expression per assertion and it
   keeps the module free of a GTest dependency.
4. **Whether slice 2's findings are fixed in-slice.** Recommending: width-rule and
   off-by-one bugs get fixed as found; anything requiring a design change gets
   filed and kept out of the slice.

## Deferred (seams left open, intentionally not built now)

- **The solver tier / method of manufactured solutions.** Choose `u(x, t)`, push
  it through the PDE, add the residual as a source, verify the solver hits design
  order. This is what validates operators *plus* boundary conditions *plus* time
  stepping together — which per-operator studies structurally cannot. It needs a
  solver that accepts a source term, so it follows the heat equation. The seam is
  `RunRefinementStudy` itself: an MMS run is a callable returning `{h, error}`
  like any other.
- **Temporal and joint space-time studies.** Same study machinery over `dt`; the
  joint case needs a refinement path that holds the other error contribution
  subdominant (refine `dt` with `h` fixed and fine, or refine both at
  `dt ∝ h^{p_space/p_time}`). Deferred until a second time integrator makes the
  temporal order a variable worth measuring.
- **Grid Convergence Index.** Roache's safety-factor-scaled error band on top of
  Richardson. Useful for reporting a numerical uncertainty; nothing consumes it
  yet.
- **Stretched-grid studies.** Blocked on a non-uniform structured leaf existing at
  all (`doc/design/domain_and_case.md`, deferred seams — per-axis discretization).
  When it lands, this harness is what establishes that Fornberg on real spacings
  actually delivers its nominal order, which nothing currently demonstrates.
- **Error-field HDF5 output.** The error field is a `Field`, so `field_io` already
  writes it; what is deferred is a convenience path and a postprocess script that
  plots error-vs-position per level. Worth it the first time an order failure is
  not obvious from the table alone.
- **Mixed partials and derivative order > 2** in the catalogue — wants a
  `Derivative(axis, order)` lookup rather than named members.
- **Norm of a vector-valued result** — arrives with `Gradient`/`Divergence`;
  a per-component study is the fallback until then.
