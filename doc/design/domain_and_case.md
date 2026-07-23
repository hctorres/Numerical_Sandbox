# Domain & Case: geometry, topology, boundaries, and orchestration

> **Status (2026-07-22):** Slices 1 and 2 implemented, 163 tests green via
> `local_build_and_run.sh`; container/CI path not yet run.
>
> - *Slice 1* — periodic topology end-to-end: grid-side `AxisTopology` +
>   wrap-aware `FiniteDifference`, the `domain` and `simulation_case` modules,
>   the wired `1_periodic_advection` example; old header-based `src/domain/`,
>   `src/case/` trees deleted.
> - *Slice 2* — the `Case` class: field registry, per-field face bindings,
>   `Validate()`, `ApplyBoundaryConditions()`, HDF5 orchestration, and
>   `1_periodic_advection` rewritten onto it. **Condition kinds are restricted
>   to `Dirichlet`**; derivative conditions wait for ghost points (see
>   *Deferred*).
>
> This document records the design and settled decisions for the domain/case
> layer sketched in `domain_or_case_brainstorming.md`: a declarative pipeline of
> geometry → boundaries → boundary conditions → discretization → fields →
> operators.

## Context

The intended user experience: define a closed geometry, get its boundaries
automatically, apply boundary conditions to each, pick a discretization (grid
or mesh), define fields on it, and then run operators and the time loop in the
user program. Today every one of those steps is hand-rolled in
`src/examples/0_grid_with_field.cpp`: the geometry is implicit in the grid
constructor arguments, field extents must be matched to the grid by discipline
(checked only at runtime inside `FiniteDifference::Partial`), the location
function is wired by hand around a `shared_ptr` of the grid, and the advection
loop applies **no boundary treatment at all** — the one-sided derivative at the
inflow end pollutes the solution over time. Periodic topology is the fix, and
it is the motivating first slice.

This layer is also the seam the differentiation design deliberately left open —
from `doc/design/field_differentiation.md`, Deferred:

> **Boundary topology / physical BCs**: periodic wrap and Dirichlet/Neumann are
> a *grid/domain-level* concept (a periodic axis applies to every operator, not
> just FD), to be modeled on the grid later. Not a per-call scheme flag.

The old `src/domain/` and `src/case/` trees (disabled in the build,
header-based, pre-modules) are first attempts at this layer. They are replaced,
not revived. The lessons they encode, as constraints on the new design:

- **String-keyed boundaries** (`map<string, BoundaryCondition>` with `"x_lo"`)
  make typos compile and throw at runtime; boundary identity should be typed.
- **`enum BoundaryCondition { Periodic, Dirichlet, Neumann, Robin }`** conflates
  a condition's *kind* with its *data* (Dirichlet needs a value, Robin needs
  coefficients), and misfiles periodicity — which is not a per-face condition
  at all (see below).
- **Per-N full specializations** (`StructuredDomain<1>`, `DomainGeometry<1>`)
  duplicate the primary template; the house style is one N-generic template
  with `requires`-guarded members and `if constexpr`.
- **`shared_ptr` webs** everywhere; the modern code composes by value (the way
  `UniformCartesianMesh` holds its `vertex_grid_`).
- **Per-type field sets** (`unordered_set<shared_ptr<Field<T>>>` per T) — the
  new registry starts as `map<string, Field<N, double>>` and defers the
  heterogeneous-type problem indefinitely.

## The two structural observations that shape the design

### 1. Structured-family boundaries are structural — nothing needs "populating"

Every geometry on the extensibility list — line, rectangle, prism, and also
cylinder and sphere — is a **box in coordinate space** (Cartesian x/y/z,
cylindrical r/θ/z, spherical r/θ/φ). A box in N dimensions has exactly 2N
faces, enumerable as `(axis, Side)` pairs with `Side ∈ {Lower, Upper}`:

- The boundary inventory is automatic: 1D has 2 ends, 2D has 4 edges, 3D has 6
  faces. There is no registration step and no possibility of a forgotten or
  misspelled boundary.
- Cylinders and spheres are **not new geometry kinds**. A solid cylinder is the
  (r, θ, z) box with θ periodic and the r = 0 face a coordinate singularity
  rather than a physical boundary. The face model therefore wants three kinds
  eventually — *physical* (carries a BC), *periodic* (identified with its
  partner), *singular/pole* (no BC applies) — but only the first two are built
  now. This mirrors how `SphericalGrid`/`CylindricalGrid` are seamed-but-
  deferred in the grid hierarchy.
- Truly **unstructured** geometry (runtime-enumerated boundary patches) is the
  genuinely different case. It maps onto the flat-virtual `Grid`/`Mesh` side
  and stays a future `Discretize` target; the first design does not serve it.

The domain is **not** built on the `src/geometry/` primitives. The old
`CartesianGeometry<1>` wrapped a `Line<1>` and gained only indirection —
`Line`/`Rectangle` are general-purpose primitives (arbitrary orientation,
4-vertex perpendicularity validation), far more general than an axis-aligned
coordinate box needs. The domain's representation is per-axis intervals plus
per-axis topology. The geometry primitives are used the other direction, as
*derived views* (e.g. a future `domain.Face(axis, side)` returning a
`Rectangle<3>` for visualization or normals).

### 2. Periodic is axis topology, not a boundary condition

Dirichlet/Neumann/Robin are data attached *at a face*. Periodic **identifies
two faces and deletes the boundary** — it says the axis's two ends are the same
place, not two bounds. Modeling it per-axis (`Bounded` vs `Periodic`) instead of
per-face has cascading consequences, all good:

- **Slice 1 needs no BC machinery at all.** A fully periodic 1D domain has
  *zero* boundaries to condition — `domain.Boundaries()` is empty. BC data
  types arrive in slice 2.
- **It forces the endpoint convention immediately.** On a periodic axis the
  last point *is* the first; storing both gives a duplicated DOF and a
  double-counted seam in any wrap-around stencil. Convention: discretization is
  specified in **cells**, so `h = L/n` holds identically on both topologies; a
  bounded axis stores `n + 1` points, a periodic axis stores `n` unique points
  (the duplicate `max` endpoint dropped, last point at `max − h`).
- **`StructuredGrid` carries the topology** — the domain declares it, the grid
  built from the domain stores it, and operators read it off the grid they
  already take (consistent with the settled "geometry comes from the grid"
  decision; `FiniteDifference::Partial` gains no new parameters).
- **The FD scheme gets simpler under periodicity**: wrap the stencil window
  modulo n and every point is centered — the one-sided edge logic is bypassed
  and the uniform fast path covers *all* points. Order of accuracy holds at
  the seam.
- **Mesh entity counts change too**: along a periodic axis `NVerts == NCells`
  (not `n + 1`), and face counts drop correspondingly. Independent confirmation
  that topology is a structured-level property shared by grids and meshes; the
  mesh side lands with future FV work.

## Decisions (settled with the user)

| Question | Decision | Rationale |
|---|---|---|
| Boundary identity | Typed `(axis, Side)` faces; inventory enumerated by the domain (2N minus periodic pairs) | Structural, automatic, typo-proof; replaces string keys |
| Periodicity | Per-axis `AxisTopology { Bounded, Periodic }` — **not** a BC kind | Identifies faces away; changes stencils globally along the axis, not at a face |
| Domain representation | Per-axis `Interval` + `AxisTopology`; concrete value type, **no virtual hierarchy** | Payload is data, not behavior; coordinate families become factories/tags later, like the deferred grid siblings |
| BC binding | **Per-field**, held by the Case (field × face → condition); the domain owns only topology + boundary inventory | The same wall differs per field: adiabatic for temperature vs no-slip for velocity. `Field` stays dependency-free |
| Topology placement | Domain declares → grid carries (`StructuredGrid`) → operators read `IsPeriodic<Axis>()` | Consistent with the settled "geometry from the grid"; no operator API change |
| Endpoint convention | Spec in cells; `h = L/n` both topologies; periodic axis stores n unique points | No duplicated DOF, no double-counted seam; matches existing `n_steps` semantics |
| BC application | Explicit `ApplyBoundaryConditions()` step in the user's time loop | Operators stay pure functions of field × grid |
| Case scope | Wiring, field registry, validation, IO layout — the time loop and operator calls stay in the user program | Thin orchestrator, not a god object |

## Architecture

```
user program (time loop, operator calls)                     <- unchanged role
    │
  Case                (module `simulation_case`, slice 2)    <- field registry, per-field
    │  owns              slice 1 ships only MakeField           BC bindings, Validate,
    │                                                           ApplyBCs, HDF5 layout
  StructuredDomain<N> (module `structured_domain`, slice 1)  <- intervals + topology +
    │  DiscretizeUniform(cells)                                 boundary inventory
    ▼
  UniformCartesianGrid<N>  (existing; StructuredGrid gains   <- carries per-axis topology
    │                       per-axis topology + IsPeriodic)
    ▼  read by
  FiniteDifference::Partial (existing; wrap-aware windows)   <- public API unchanged
```

Module dependencies: `AxisTopology` is exported by `structured_grid` (it is a
grid-level concept; the grid must not import `domain`). `domain` imports
`uniform_cartesian_grid`; `simulation_case` imports `field` and `grid` (the
`Case` class adds `domain` and the IO modules in slice 2). `field` and
`differential_operators` are untouched. The case module is named
`simulation_case` because `case` is a C++ keyword; the directory keeps the
short name `src/case/`.

## Design

### `src/domain/structured_domain.cppm` — the structured domain (slice 1)

> **Named `StructuredDomain` (renamed from `Domain`, 2026-07-23).** This type
> *is* a coordinate box: per-axis intervals, `2N` faces enumerated as
> `(axis, Side)` pairs. That model covers everything on the extensibility list
> (line, rectangle, prism, and — as boxes in their coordinate family —
> cylinder, sphere), but it does **not** cover a domain whose boundary is not an
> axis-paired Hi/Lo pair per axis: a triangle has three edges, not `2×2`
> faces. The bare name `Domain` is therefore reserved for a future *generic*
> domain expressed as a set of boundary surfaces/patches rather than per-axis
> pairs. A box's `2N` faces are themselves such a set, so `StructuredDomain`
> can later present as a `Domain` (exactly how `StructuredGrid` presents as the
> flat-virtual `Grid`). That base is **not built now** — it has no consumer yet
> (no unstructured/triangle discretizer exists, and how BCs bind to arbitrary
> patches is undesigned), and designing it blind is the abstraction trap this
> project keeps avoiding. See *Deferred*.

```cpp
export enum class Side { Lower, Upper };
export struct Interval { double min; double max; };
export struct Boundary { std::size_t axis; Side side; };  // one physical face

export template <std::size_t SpatialDimension>
  requires (SpatialDimension >= 1 && SpatialDimension <= 3)
class StructuredDomain {
 public:
  // Canonical: one interval per axis; topology defaults to all-Bounded.
  // Validates max > min per axis (mirroring UniformAxis).
  explicit StructuredDomain(std::array<Interval, SpatialDimension> intervals,
                  std::array<AxisTopology, SpatialDimension> topology /*= all Bounded*/);
  // 1D / 2D convenience constructors mirroring UniformCartesianGrid's.

  template <std::size_t Axis> requires (Axis < SpatialDimension)
  Interval AxisInterval() const;
  template <std::size_t Axis> requires (Axis < SpatialDimension)
  AxisTopology Topology() const;
  template <std::size_t Axis> requires (Axis < SpatialDimension)
  double Length() const;

  // Physical faces only — periodic axes contribute none. A fully periodic
  // domain returns an empty inventory. (<= 2N entries; a future singular/pole
  // face kind will also subtract from this.)
  std::vector<Boundary> Boundaries() const;

  // n cells per axis; h = L/n on every axis regardless of topology. Bounded
  // axes get n + 1 points, periodic axes n unique points (duplicate endpoint
  // dropped, i.e. the axis spans [min, max - h]). Periodic axes require
  // n >= 2 cells (validated); operators impose their own stencil-width minima.
  UniformCartesianGrid<SpatialDimension> DiscretizeUniform(
      std::array<std::size_t, SpatialDimension> cells_per_axis) const;
};
```

The domain is discretization-independent by design — one domain reused across
refined grids is exactly what the FD convergence tests do by hand today, and
the ordering in the brainstorm (BCs bound before a grid is picked) requires it.

### `src/grid/` — topology carried by `StructuredGrid` (slice 1)

```cpp
// structured_grid.cppm
export enum class AxisTopology { Bounded, Periodic };

// Ctor gains a defaulted parameter -> zero churn at existing call sites:
explicit StructuredGrid(std::array<std::size_t, SpatialDimension> num_points_per_axis,
                        std::array<AxisTopology, SpatialDimension> topology /*= all Bounded*/);

template <std::size_t Axis> requires (Axis < SpatialDimension)
bool IsPeriodic() const;   // plain stored data — no virtual dispatch needed
                           // (unlike IsUniform, this is not leaf-dependent)
```

Semantics changes:

- `Spacing<Axis>(i)` range check becomes topology-aware. Bounded: `i` in
  `[0, n − 2]`, unchanged. Periodic: `i` in `[0, n − 1]`, where `i == n − 1` is
  the **wrap cell** (last point back to the first). `UniformCartesianGrid`'s
  `SpacingAlong` already ignores `i` and returns the step size, which is the
  correct wrap distance — only the base-class check moves.
- `UniformCartesianGrid`'s canonical constructor gains the same defaulted
  topology parameter and forwards it. The `UniformAxis` *class* is unchanged;
  the duplicate-endpoint drop lives in one exported factory beside it:

  ```cpp
  // uniform_axis.cppm — n_points evenly spaced points covering the half-open
  // [min, max): h = (max - min) / n_points, last point at max - h. Contrast
  // the UniformAxis ctor, which spans the closed [min, max].
  export constexpr UniformAxis MakePeriodicAxis(double min, double max,
                                                std::size_t n_points);
  ```

  Note the factory is stated in **points**, not cells: `UniformAxis` is a
  points primitive and has no business knowing about a discretization spec.
  Cells and stored points coincide on a periodic axis anyway (the seam point is
  not stored), so `Domain::DiscretizeUniform` passes its `n_cells` straight in —
  and that call site, where a bounded axis's `n` cells become `n + 1` points, is
  the single place the two vocabularies meet.

  `Domain::DiscretizeUniform` routes every periodic axis through the factory,
  and tests build periodic axes with it rather than restating
  `UniformAxis(min, max − h, n − 1)` by hand. This matters because the
  convention is **unenforceable downstream**: given only `(min, max, n_steps)` a
  grid cannot recover the period, so a periodic axis mistakenly built over the
  full `[min, max]` carries a duplicate seam point that nothing detects —
  `SpacingAlong` would report `h` for a wrap cell whose real gap is `0` and
  every seam-crossing stencil would quietly produce garbage. One factory is the
  only place the convention can be enforced, so it is the only place it is
  written.
- Everything else (`Point`, `MultiIndex`, `NumPoints`) is untouched — a
  periodic grid is just a grid with n points and a topology flag.
- `FlatIndex(multi)` — the row-major encode inverse of `MultiIndex`, added for
  `MakeField`'s location wiring (slice 2's boundary iteration needs it too).
  It delegates to `std::layout_right::mapping` — the same layout policy
  `Field`'s views use — so grid flat indices and field buffer offsets agree by
  construction rather than by parallel hand-rolled arithmetic; the `grid`
  target links `mdspan::mdspan` for this. The `MultiIndex` decode stays
  hand-rolled div/mod only because the standard provides no inverse-mapping
  API; the pair is roundtrip-tested.

### `src/operators/finite_difference.cppm` — wrap-aware windows (slice 1)

`Partial<Axis>` branches on `grid.IsPeriodic<Axis>()`:

- **Periodic**: the window is always centered; sample indices are taken modulo
  n (`sample[Axis] = (i + n + k − radius) % n` — only the `Axis` component of
  the multi-index is remapped, the mdspan views are untouched). On the uniform
  fast path the precomputed interior weights now apply at **every** point — no
  shifted boundary weights exist at all. On the non-uniform path, relative
  positions accumulate through the wrap cell (`Spacing<Axis>(n − 1)`) and are
  recentered on point i exactly as the bounded path does.
- **Bounded**: the existing clamped one-sided logic, unchanged.

Existing validation (`n_points >= stencil_width`) stays and also guarantees a
wrap window never self-overlaps. The `FieldDifferentiator` concept and the free
`Partial` are untouched.

The wrap indexing is the **serial expression** of periodicity. Under the
future decomposed/parallel execution model (see the deferred seams),
periodicity is enforced by a halo-exchange fill instead and this loop becomes
always-centered over owned points; slice 1 consciously accepts the wrap branch
as replaceable — the numerics are identical, only the mechanism moves.

### `src/case/simulation_case.cppm` — orchestration (`MakeField` in slice 1, `Case` in slice 2)

Slice 1 shipped a field factory — extents stamped from the grid, location wired
to `grid.Point(...)` — as an exported free `MakeField(name, grid)`, killing the
extents-matching and location-wiring boilerplate.

**Slice 2 demoted it to a private static member of `Case`** (2026-07-22).
`Case::CreateField` is the only caller once the Case owns the grid, and the free
function was a footgun in the public API: the field it returns borrows the grid
through its location closure, so a caller passing a temporary or shorter-lived
grid gets a dangling field — the exact `shared_ptr`-era hazard this layer exists
to remove. Buried inside `Case`, the borrow can only bind to `grid_`, a member
that outlives every field the Case holds, so it is safe by construction and
`CreateField` is the single blessed path to a field.

Slice 2 grows the `Case` class in the same module. **Scope decision
(2026-07-22, settled with the user): condition kinds are restricted to
`Dirichlet` for now.** Periodic already works as topology, and periodic plus a
prescribed value is everything the current examples need. The variant is kept
at size one so the extension is purely additive — `SetBoundaryCondition`'s
signature does not change when kinds are added — and so the effort goes into
the layer's structure (registry, per-field binding, validation, the apply slot,
IO) rather than into BC numerics that are about to be rewritten anyway. See
*Deferred* on why derivative conditions wait for ghost points.

```cpp
export struct Dirichlet { double value; };
// Periodic is intentionally absent — it is topology, not a condition.
// Neumann, Robin and callable/time-dependent payloads are deferred; the
// variant grows in place and ApplyBoundaryConditions picks new kinds up
// through std::visit.
export using BoundaryConditionSpec = std::variant<Dirichlet>;

export template <std::size_t SpatialDimension>
class Case {
 public:
  // Discretization is the caller's explicit choice, made *before* the Case
  // exists: build the grid (StructuredDomain::DiscretizeUniform(cells) today)
  // and hand it over. The Case owns the grid and derives its boundary inventory
  // from the grid's per-axis topology, so it never needs the domain again.
  explicit Case(UniformCartesianGrid<SpatialDimension> grid);

  Field<SpatialDimension, double>& CreateField(std::string name);  // registry-owned
  Field<SpatialDimension, double>& GetField(std::string_view name);
  const StructuredGrid<SpatialDimension>& Grid() const;  // base, not the leaf

  // Per-field binding: the same wall can be adiabatic for temperature and
  // no-slip for velocity. Throws if the axis is periodic (no boundary there)
  // or the field is unknown.
  template <std::size_t Axis> requires (Axis < SpatialDimension)
  void SetBoundaryCondition(std::string_view field_name, Side side,
                            BoundaryConditionSpec bc);

  // Completeness: every field with >= 1 binding must bind every physical face
  // (partial coverage is the bug this catches). Fields with zero bindings are
  // exempt — diagnostic/output fields need none.
  void Validate() const;

  // Explicit step in the user's time loop; writes the bound values onto the
  // boundary points of every bound field. A no-op on a fully periodic domain,
  // but called unconditionally so the loop body does not branch on topology.
  void ApplyBoundaryConditions();

  // Absorbs the example's WriteTimeStep2HDF5 lambda and the grid/ +
  // time_step/<n>/ layout (kept byte-compatible with animate_field.py).
  // WriteTimeStep writes every registered field into time_step/<n>/.
  void OpenOutput(const std::filesystem::path& path);
  void WriteTimeStep(std::size_t time_step, double time);
  void CloseOutput();   // idempotent; also run by the destructor
};
```

Because the Case owns both the grid and the fields, the `shared_ptr` currently
threaded through the example's location lambda disappears from user code, and
the borrow contract is structural. `Case` is deliberately **non-copyable and
non-movable**: each field's location function captures `&grid_`, so the Case
must keep its address once a field exists — deleting the operations turns a
dangling reference into a compile error.

**Grid coupling (reviewed 2026-07-23).** `Case`'s *logic* is deliberately
structured-general, not uniform-specific: everything it computes goes through
the `StructuredGrid<N>` surface (`NumPoints<Axis>`, `MultiIndex` / `FlatIndex`,
`IsPeriodic`, flat `Point`), and BC application is purely topological (a
boundary point is index `0` or `n − 1`) so it never calls a `Spacing`, let
alone a uniform one. Only three things pin `Case` to the uniform leaf: the
stored `grid_` member type, `grid_io::WriteHDF5`, and — until this review — the
`Grid()` return type, now loosened to `const StructuredGrid<N>&` so callers
cannot bind to `UniformCartesianGrid` either. The concrete storage is kept on
purpose: `StructuredDomain` produces only `DiscretizeUniform`, so a polymorphic
`unique_ptr<StructuredGrid<N>>` would add heap + vtable (and force a virtual
coordinate interface into `grid_io`) to hold the one grid that exists, against
the codebase's value-composition style. The seam is kept clean instead — when a
`DiscretizeStretched` producing a different structured leaf lands, generalizing
is mechanical (template `Case` on the grid type, or store polymorphically
*then*). **Unstructured is explicitly not this axis:** its runtime-enumerated
boundary patches have no `(axis, Side)` faces and no `MultiIndex`, so it is a
different `Case`, not a generalization of this one (see *Deferred*).

**Corner/edge policy.** A point lying on two faces is written by each in axis
order, so the later axis wins. With prescribed values that only matters when
two faces disagree at a shared corner, which is over-determined data anyway.
When derivative conditions land this becomes two passes — values first, then
derivative relations skipping already-pinned points — so a prescribed value can
never be clobbered by a derivative relation.

### Target user experience

Slice 1 (periodic advection — no BC data exists or is needed):

```cpp
auto domain = nsb::StructuredDomain<1>({nsb::Interval{0.0, 2 * std::numbers::pi}},
                             {nsb::AxisTopology::Periodic});
auto grid   = domain.DiscretizeUniform({100});        // 100 cells -> 100 points
auto u      = nsb::MakeField<double>("u", grid);      // extents + location wired

nsb::FiniteDifference fd{2};
auto du_dx = nsb::Partial<0>(u, grid, fd);            // centered everywhere, wraps the seam
```

Slice 2 flavor (mixed topology, per-field conditions). Note the pipeline is
explicit at every step — geometry, then a *named* discretization, then the
orchestrator over that grid, then fields, then per-field conditions:

```cpp
auto domain = nsb::StructuredDomain<2>({nsb::Interval{0.0, l_x}, nsb::Interval{0.0, l_y}},
                             {nsb::AxisTopology::Periodic, nsb::AxisTopology::Bounded});
auto grid   = domain.DiscretizeUniform({n_x, n_y});     // explicit choice of grid
nsb::Case sim(grid);                                     // Case owns its own copy
auto& temperature = sim.CreateField("T");
sim.SetBoundaryCondition<1>("T", nsb::Side::Lower, nsb::Dirichlet{0.0});
sim.SetBoundaryCondition<1>("T", nsb::Side::Upper, nsb::Dirichlet{1.0});
// axis 0 is periodic: nothing to set, and attempting to is an error.
sim.Validate();
```

The Case takes the *finished* grid, not a domain + cell counts: discretization
is the caller's explicit, swappable step, not a default hidden inside the
constructor. The constructor takes the grid **by value**, so `std::move` is
optional — a `UniformCartesianGrid` is a small value type (a few `UniformAxis`),
so passing a named grid just copies it cheaply and leaves it usable; move only
matters once a discretization produces something large enough to care. Because the grid carries its own topology, the Case needs neither
the domain nor the cell counts afterward — its boundary inventory is read off
the grid. (BCs are still per-**field**, so they are set after `CreateField`, not
"on the domain" before discretizing.)

## Slices

### Slice 1 — periodic topology end-to-end (1D advection)

The smallest slice that exercises every settled decision:

1. `AxisTopology` + defaulted topology parameter + `IsPeriodic<Axis>()` +
   topology-aware `Spacing` range check on `StructuredGrid`;
   `UniformCartesianGrid` forwards topology.
2. Wrap-aware windows in `FiniteDifference::Partial` (periodic branch; bounded
   path byte-identical).
3. New `structured_domain` module: `Interval`, `Side`, `Boundary`, `StructuredDomain<N>`,
   `DiscretizeUniform` with the cells convention and periodic endpoint drop.
4. New `simulation_case` module (in `src/case/`) containing only `MakeField`.
5. Re-enable `add_subdirectory(domain)` / `add_subdirectory(case)` in
   `src/CMakeLists.txt` with the new module targets; **delete** the old
   header-based `src/domain/*` and `src/case/*` sources they replace.
6. New wired example `1_periodic_advection.cpp` on the new UX: sin advected on
   periodic [0, 2π), error measured against the exact translated solution.
   Same HDF5 layout (`grid/x`, `time_step/<n>/…`) so `animate_field.py` keeps
   working — note the plotted grid now ends at `max − h` (no duplicate seam
   point). `0_grid_with_field.cpp` stays as the low-level API demo.

Tests:

- **Domain**: `Boundaries()` empty for fully periodic; 2N entries fully
  bounded; mixed 2D yields exactly the bounded axis's two faces; interval
  validation throws; periodic axis with < 2 cells throws.
- **Grid topology**: periodic `DiscretizeUniform` yields n points with last
  point at `max − h`; `IsPeriodic<0>()`; `Spacing<0>(n − 1)` returns h on a
  periodic axis and still throws on a bounded one. Existing grids default to
  Bounded — current tests are the regression net.
- **FD periodic**: convergence of d/dx sin(x) on periodic [0, 2π) with **max
  error over all points including the seam**, orders p ∈ {2, 4}; seam error
  comparable to interior error (no boundary order drop exists to hide).

### Slice 2 — the `Case` class, with prescribed values only

The orchestration layer: `Case<N>` owning the domain, the grid discretized from
it, the field registry, and per-field face bindings — plus `Validate()`
completeness, the `ApplyBoundaryConditions()` slot, and the HDF5 layout lifted
out of the examples. `BoundaryConditionSpec` ships with `Dirichlet` only.

1. `Dirichlet` + a one-alternative `BoundaryConditionSpec` variant, dispatched
   through `std::visit` so new kinds are additive.
2. `Case<N>`: `CreateField` / `GetField` registry, `Grid()`, `Boundaries()`,
   `SetBoundaryCondition<Axis>` (throws on a periodic axis or unknown field),
   `Validate()`, `ApplyBoundaryConditions()`.
3. `OpenOutput` / `WriteTimeStep` / `CloseOutput`, byte-compatible with
   `animate_field.py`.
4. `1_periodic_advection` rewritten onto the `Case` — the hand-rolled
   `WriteTimeStep2HDF5` lambda and the manual grid/field wiring disappear.

Tests: registry behaviour (duplicate names, unknown lookups), the boundary
inventory, binding rules (periodic axis rejected), `Validate()` coverage
(none / full / partial / mixed topology), and application (interior untouched,
whole-face coverage on mixed topology, corner ordering, per-field independence,
no-op on a fully periodic domain).

**Not in this slice, by decision:** the heat equation rebuild. It needs a second
derivative, and `FiniteDifference` exposes only first derivatives — composing
them gives the wide `(u[i+2] − 2u[i] + u[i−2])/(4h²)` stencil, which does not
damp the odd–even mode. That is an operators-layer gap, not a BC one.
`1_heat_equation.cpp` stays stale until either a native second-derivative
operator or ghost points land.

## Verification

CMake wiring changes in both slices → both paths per the repo protocol:

```bash
NSB_ROOT=$(pwd) bash local_build_and_run.sh          # spack env on the host
NSB_ROOT=$(pwd) bash container_build_and_run.sh      # the path CI runs
```

Done when: both builds green, new tests pass (periodic convergence confirms
order at the seam), and the periodic advection example runs and writes
`output.h5` consumable by `postprocess/animate_field.py`.

## Deferred (seams left open, intentionally not built now)

- **Derivative boundary conditions (Neumann/Robin) and ghost points**
  (direction settled with the user 2026-07-22). Without ghosts, Neumann has to
  be enforced by solving a *one-sided* derivative relation for the boundary
  point's own value — workable, but a one-sided stencil carries a much larger
  error constant than a centered one of the same order, and it is a subtly
  different discretization from "the interior operator, fed a correct ghost".
  With a ghost layer the condition becomes a centered relation
  (`u[-1] = u[1] + 2h·flux`) and the interior stencil applies unchanged at the
  boundary point.

  The blocker is not the BC code, it is `Field`: ghosts require an
  interior-vs-allocated extents distinction (interior as a `submdspan`), IO that
  writes interior only, and a ghost width derived from the stencil radius of the
  operators in use. **Preferred order: do that `Field` work first, then add
  derivative conditions on top of it already in final form**, rather than
  writing the enforcement twice. Supporting both mechanisms at once is
  explicitly rejected — two code paths for one piece of physics, and the `Field`
  complexity gets paid anyway.

  This is also the moment the bounded one-sided branch can leave
  `FiniteDifference::Partial` entirely (every point becomes centered), and it
  shares all of its machinery with the parallel halo work below — a periodic
  ghost is a wrapped copy, a physical ghost is a BC-derived value. What survives
  that change unmodified: `Dirichlet`, `SetBoundaryCondition`, `Validate`, and
  the `ApplyBoundaryConditions()` slot. Only the private per-kind apply methods
  are rewritten, which is what makes shipping values-only now a cheap bet.
- **Singular/pole face kind** and the cylindrical/spherical coordinate
  families — factories/tags over the same box + topology representation,
  paired with the deferred `CylindricalGrid`/`SphericalGrid`.
- **Unstructured discretization** — a different `Discretize` target producing
  the flat-virtual side, with runtime-enumerated boundary patches.
- **Mesh-side topology** — periodic entity counts (`NVerts == NCells` along a
  periodic axis) land when FV work needs meshes.
- **Parallel decomposition & halos** (direction settled 2026-07-18): the
  Domain stays global; a future `Decomposition` maps it onto per-rank local
  grids (sub-boxes of the global index space — already representable by
  `UniformCartesianGrid` over sub-intervals) plus per-local-face metadata
  (physical / neighbor / periodic-image), which is decomposition state, not
  grid geometry. Per-axis topology is exactly what the decomposition consumes
  (MPI Cartesian `periods[]`); a periodic axis wraps the neighbor links, so
  periodic ghost fill is ordinary halo exchange, not a boundary condition —
  only physical faces need a genuine BC fill. The explicit
  `ApplyBoundaryConditions()` slot becomes the halo-exchange +
  physical-ghost-fill step. `Field` then grows an interior-vs-allocated
  extents distinction (interior as an mdspan `submdspan`; IO writes interior
  only; ghost width = max stencil radius over the operators in use — a
  Case-level decision), and `FiniteDifference::Partial` simplifies to
  always-centered over owned points. The n-unique-points periodic convention
  becomes mandatory here: a duplicated seam DOF breaks ownership and
  reductions. Deliberately not built until a parallel slice is scheduled —
  halo abstractions designed before the exchange machinery that consumes them
  tend to be designed wrong, and if shared-memory parallelism (threads over
  loops) comes first, no ghosts are needed at all.
- **Robin conditions and callable/time-dependent BC payloads**
  (`f(GridPoint, t)`) — the `variant` grows in place.
- **Heterogeneous field types** in the Case registry — double-only until a
  real need forces type erasure.
- **Per-axis discretization (mixed uniform / stretched)** — `DiscretizeUniform`
  is uniform on *every* axis: it builds a homogeneous `UniformCartesianGrid`
  (an `array<UniformAxis, N>`). This is the axis to break out per-axis for 2D/3D
  — e.g. uniform in x, stretched (boundary-clustered) in y — since a single
  whole-grid "uniform vs stretched" switch is too coarse. The stack is already
  mostly ready for it: `FiniteDifference` reads uniformity **per axis**
  (`IsUniform<Axis>()`) and takes real per-cell `Spacing<Axis>(i)`, so a
  non-uniform axis falls back to Fornberg while its neighbours keep the uniform
  fast path — **no operator change needed**. The work is exactly two localized
  pieces: (1) a structured-Cartesian grid leaf that composes *heterogeneous*
  axes (a mix of uniform and stretched 1D axis types) and overrides
  `IsUniformAlong(axis)` / `SpacingAlong(axis, i)` per axis; (2) a per-axis
  discretization spec so the domain can build one — e.g.
  `Discretize({UniformCells{n_x}, StretchedCells{n_y, ratio}})`, with
  `DiscretizeUniform(cells)` kept as the all-uniform shortcut. The wrap cell of
  a stretched *periodic* axis is the closing gap. Not built until a 2D/3D case
  actually needs a graded mesh.
- **Derived geometric views** — `domain.Face(axis, side)` returning
  `src/geometry/` primitives (`Rectangle<3>`, `Line<2>`, vertices) for
  visualization and normals.
