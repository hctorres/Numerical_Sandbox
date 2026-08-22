# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Numerical-Sandbox is a C++23 numerical computing library for structured grid-based simulations (finite difference / finite volume style). Core abstractions are templated on a spatial dimension `N` (1–3): grids, meshes, fields, and the geometric primitives they share. The codebase is mid-refactor toward being fully N-generic on top of a flat-virtual abstract base (`Grid<N>` / `Mesh<N>`) with structured-only / coordinate-family-specific surface layered above.

## Environment Setup

Local development requires Spack, plus `NSB_ROOT` pointing at the repo root:

```bash
export NSB_ROOT=/path/to/Numerical-Sandbox
spack env activate <env_name>
```

One-time environment creation goes through the helper script (use long-form flags):

```bash
bash $NSB_ROOT/spack/create_spack_environment.sh
```
This scirpt does suport flags to set the environemnt name change which yaml file is use to create the environement but default arguments are fine for local develpment. 

The repo ships three Spack env yamls under `spack/`:

| File                       | Used by                                                 |
|----------------------------|---------------------------------------------------------|
| `spack.yaml`               | local environment (canonical name `numerical_sandbox`)  |
| `spack_container.yaml`     | the spack CI container build (`Dockerfile.ubuntu-llvm`) |
| `spack_postprocess.yaml`   | local postprocessing / visualization env (`numerical_sandbox_postprocess`): Python + h5py + matplotlib, decoupled from the build/CI envs |

Compilers: both build env yamls (`spack.yaml`, `spack_container.yaml`) prefer `llvm` (Clang) via Spack's `packages.c/cxx/fortran: prefer: llvm`. Activating an LLVM-based env does **not** auto-export `CXX`/`CC` (unlike GCC), so `build_and_run.sh` checks `CXX` is set; the local wrapper relies on the env's view/PATH putting `clang++` first, while the container Dockerfile bakes `CC=/usr/bin/clang-21` and `CXX=/usr/bin/clang++-21` directly.

The Spack environment also supplies the hard build dependencies resolved at the top level: `GTest`, `HDF5` (C component), and `mdspan`. The `mdspan` package is the Kokkos reference impl (`mdspan@stable +stdheaders`); it ships the headers under `<experimental/mdspan>` but the public names live in `std::` (so the codebase writes `std::mdspan`, `std::dextents`, etc. and includes `<experimental/mdspan>`).

## Build, Test, and Format

**Local build + test:** `local_build_and_run.sh` activates a Spack env, then delegates to `build_and_run.sh`:

```bash
NSB_ROOT=/path/to/repo bash local_build_and_run.sh                                     # default env, default build dir
NSB_ROOT=/path/to/repo bash local_build_and_run.sh --build_dir ~/nsb_build_<env>       # isolated build tree
NSB_ROOT=/path/to/repo bash local_build_and_run.sh --debug                             # clean Debug rebuild
NSB_ROOT=/path/to/repo bash local_build_and_run.sh --env_name <other_env>              # if you have some other spack enviorment you want to use
```

Flags (not env vars): `--env_name <name>` (default `numerical_sandbox`) selects the Spack env to activate; `--build_dir <path>` (default `~/nsb_build`) and `--debug` are both forwarded to `build_and_run.sh`. `--debug` enables `set -x` tracing and passes `-DCMAKE_BUILD_TYPE=Debug --fresh` to CMake plus `--clean-first` to the build step.

Use `--build_dir` to isolate build trees per env: CMake caches the absolute path of the activated env's view (compiler, `CMAKE_PREFIX_PATH`), so reusing `~/nsb_build` across envs fails at configure time when the previous env's view no longer exists. Either pass a per-env `--build_dir`, or pass `--debug` (which `--fresh`-es the cache).

`build_and_run.sh` itself does not activate Spack — it requires `CXX` already on PATH. The local wrapper handles that; the container wrappers do too. Call `build_and_run.sh` directly only when the env is already configured (e.g., inside the CI container). It takes the same `--build_dir <path>` flag, runs `cmake` (Ninja generator), `cmake --build`, `ctest --output-on-failure`, then executes the wired examples (`0_grid_with_field`, `1_periodic_advection`). Build dir defaults to `~/nsb_build`.

Doxygen docs are gated by `DOXYGEN=1` read directly by `build_and_run.sh` — `DOXYGEN=1 bash local_build_and_run.sh` works because the var is inherited.

**Container build + test (matches CI):**

```bash
NSB_ROOT=/path/to/repo bash container_build_and_run.sh
# Override image: bash container_build_and_run.sh --image <other-tag>
```

This runs `build_and_run.sh` inside `ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm` with the repo mounted read-only at `/workspace/Numerical-Sandbox`. The build dir lives in container tmpfs and is discarded on exit.

**Manual CMake workflow** (env already configured):

```bash
cmake -G Ninja -DCMAKE_CXX_COMPILER=$CXX -S $NSB_ROOT -B ~/nsb_build
cmake --build ~/nsb_build
ctest --test-dir ~/nsb_build --output-on-failure
```

**Run a single test:**

```bash
ctest --test-dir ~/nsb_build -R <test_name> --output-on-failure
```

**Format code** (clang-format, in place, over all C++ sources under `src/` — `.h`, `.hpp`, `.cc`, `.cpp`, `.cppm`). Resolves `NSB_ROOT` from the env or falls back to the enclosing git worktree, and requires `clang-format` on `PATH` (provided by the active Spack env):

```bash
bash autoformat.sh
```

### Verification protocol

Any change touching the build scripts (`*build_and_run.sh`), the top-level `CMakeLists.txt`, the spack env yamls (`spack/*.yaml`), or the container Dockerfiles must be verified through **both** paths before it is considered done:

```bash
NSB_ROOT=$(pwd) bash local_build_and_run.sh                  # spack env on the host
NSB_ROOT=$(pwd) bash container_build_and_run.sh              # the path CI runs
```

`local_build_and_run.sh` validates that the host spack env is consistent; `container_build_and_run.sh` validates the path `ci-spack.yml` exercises. Skipping the container check is the historical failure mode — letting CI be the first to notice a problem wastes a round-trip. The two paths share `build_and_run.sh`, so a green local run is necessary but not sufficient.

## Container Images

Two images exist in `ghcr.io/hctorres/numerical-sandbox`; only the spack one is exercised by CI.

- **`:ubuntu_spack_llvm`** — built from `spack/Dockerfile.ubuntu-llvm` with `spack_container.yaml` (includes mdspan). Ubuntu 26.04 base, apt-installed `gcc-15`, `clang-21`, and Spack from `develop`; `spack compiler find` registers them and `packages:all:target:[x86_64]` is added at site scope so the cache is portable across CI runners. The activation script (`/activate.sh`) sources `spack` and the env so cmake/ninja/gtest/hdf5/mdspan land on PATH and `CC`/`CXX` are set. Rebuild + push locally:
  ```bash
  bash $NSB_ROOT/spack/build_spack_docker_container.sh           # build + push
  bash $NSB_ROOT/spack/build_spack_docker_container.sh --no_push  # build only (used to verify before publishing)
  ```
  A `Build Spack Container` GitHub workflow (`.github/workflows/build-spack-container.yml`) mirrors this script but is **manual-trigger only** — container rebuilds are normally run locally.

- **`spack/container_with_compiler_spec/`** holds a variant Dockerfile (`Dockerfile.ubuntu-spack-compiler-environment`) and `build_spack_container_with_compiler_spec.sh` that uses apt-installed `clang-21` as a Spack external (`spack external find llvm`) instead of letting Spack build LLVM from source. Lives outside the main container path.

CI: `.github/workflows/ci-spack.yml` is the only workflow on push / PR to `main`; it pulls the spack image and runs `build_and_run.sh`.

## C++ Style

C++23. Prefer modern idioms; existing code uses them throughout:

- `requires` constraints and concepts (`std::convertible_to`, custom) over SFINAE / `std::enable_if`
- `if constexpr` over template specialization for branching logic
- Ranges and views (`std::ranges::`, `std::views::iota`, `std::views::cartesian_product`) over raw loops where expressive
- `std::span`, `std::mdspan`, structured bindings, `auto`, `std::array`, fold expressions, immediately-invoked generic lambdas with `std::index_sequence` for compile-time per-axis iteration

Conventions enforced by the existing code:
- Always use braces on `if`/`else` (no single-line bodies).
- Prefer a single return point: set a variable in branches, return once at the end.
- All targets use `set_strict_target_flags()` from `cmake/cmake_helpers.cmake`: `-Wall -Wextra -Wpedantic -Werror`. All warnings are errors.

## Architecture

### Module / target hierarchy

```
utils (header-only)        geometry (modules)         hdf5_helpers (module)
                                                            │
grid (modules) ────► field (module, links mdspan)           │
   │  └────► grid_io (module) ──────────────────────────────┤
   │                                                        │
mesh (modules, links grid)        field_io (module) ────────┘
```

Examples (`src/examples/`) link the modules they need; only `0_grid_with_field` is wired into the build.

### Key abstractions

**Geometry** (`src/geometry/`, all `.cppm`): Templated on dimension `N`. Classes: `Vertex<N>`, `Line<N>`, `Rectangle<N>`, `RectangularPrism`. Dimension-specific constructors use `requires` constraints. (Note: `Vertex<N>` is a separate primitive from `GridPoint<N>` and the two duplicate each other — eliminating one is in the review backlog.)

**Grid** (`src/grid/`, all `.cppm`):

The abstract base `Grid<N>` carries a **flat-index virtual interface only** — the structured ∩ unstructured common denominator:

```cpp
virtual std::size_t NumPoints() const = 0;
virtual GridPoint<N> Point(std::size_t flat_index) const = 0;
virtual bool ValidIndex(std::size_t flat_index) const = 0;
auto Indices() const;  // non-virtual std::views::iota over NumPoints()
```

The hierarchy layers structure and coordinate-family information above that:

- `Grid<N>` — flat-virtual base (above).
- `StructuredGrid<N>` — coordinate-agnostic structured topology. Stores per-axis point counts; implements `NumPoints()` / `ValidIndex(flat)`; leaves `Point(flat)` pure virtual. Adds the per-axis surface:
  - `template<std::size_t Axis> NumPoints<Axis>()`, plus `NumPointsI/J/K()` aliases (requires-guarded by `N`).
  - `template<std::size_t Axis> Spacing<Axis>(i)` — distance between point `i` and `i+1` along `Axis`, dispatched through a protected runtime-axis virtual `SpacingAlong(axis, i)`. Plus `SpacingI/J/K(i)` aliases. **There is intentionally no no-arg `Spacing<Axis>()` here** — that form presumes uniformity and lives only on uniform leaves.
  - `MultiIndex(flat)` — row-major decode to `std::array<std::size_t, N>` (last axis varies fastest).
  - Per-axis topology, stored (`std::array<AxisTopology, N>`, defaulting to all-`Bounded`): `template<std::size_t Axis> Topology<Axis>()` returns the `AxisTopology`, `IsPeriodic<Axis>()` is the predicate form. Plain data — unlike `IsUniform` this is not leaf-dependent, so there is no virtual dispatch. `AxisTopologyName(topology)` (also exported by `structured_grid`) is the canonical spelling (`"bounded"` / `"periodic"`) for anything that has to name one.
- `CartesianGrid<N>` — one coordinate family. Adds Cartesian-named aliases: `NumPointsX/Y/Z()` and `Dx/Dy/Dz(i)` (variable-spacing form), each forwarding to the coordinate-neutral per-axis methods. Sibling subclasses (`SphericalGrid`, `CylindricalGrid`) would contribute their own alias sets (`Dr/Dtheta/...`) — those are deferred; only the seam is designed.
- `UniformCartesianGrid<N>` — concrete leaf used by examples and tests. Composes `std::array<UniformAxis, N>`. Overrides `Point(flat)` and `SpacingAlong`. Adds:
  - Variadic multi-index `Point(Idx...)` (constrained `N >= 2` to avoid collision with flat `Point(std::size_t)` at `N==1`).
  - `template<std::size_t Axis> IndicesAlong<Axis>()` — per-axis index range.
  - `StructuredIndices()` — `cartesian_product` of per-axis ranges. Distinct from flat `Indices()`; 1D call sites typically use the flat form.
  - Uniformity-specific no-arg conveniences: `Spacing<Axis>()`, `SpacingI/J/K()`, `Dx/Dy/Dz()` (constant per axis). The base `(i)`-forms are pulled in with `using`-declarations so they're not hidden.
  - 1D and 2D convenience constructors; canonical `std::array<UniformAxis, N>` constructor for any `N`.

`GridPoint<N>` (`grid_point.cppm`) is the geometric primitive: variadic and `std::array` constructors, `requires`-guarded `x()/y()/z()`, plus coordinate-neutral `operator[](k)` and `get<Axis>()` (so future non-Cartesian grids stay open). All accessors are `constexpr`.

`UniformAxis` (`uniform_axis.cppm`) is the 1D primitive: `(min, max, n_steps)`, `constexpr` throughout, with `NumPoints()`, `Coordinate(i)`, `StepSize()`, `ValidIndex(i)`, `Indices()`, `Coordinates()`. Validates `max > min` and `n_steps > 0` in the constructor.

See `uniform_cartesian_grid_test.cpp`, `uniform_axis_test.cpp`, `grid_point_test.cpp` for authoritative usage.

**Field** (`src/field/field.cppm`): `Field<SpatialDimension, T>` (`requires 1 <= SpatialDimension <= 3`) stores a named scalar buffer plus per-axis extents and an optional location function.

- Construction: `Field(name, std::array<std::size_t, N> extents)`. Buffer is `std::vector<T>` of length `prod(extents)`.
- Access:
  - `View()` — non-owning row-major (`layout_right`) `std::mdspan` over the flat buffer.
  - `operator()(idx...)` — unchecked element access, forwards to `View()[idx...]`.
  - `At(idx...)` — bounds-checked, throws `std::out_of_range`.
  - `Data()` returns `std::span<[const] T>` over the flat buffer.
- Iteration mirrors Grid:
  - `Indices()` — flat `iota(0, Size())`.
  - `IndicesAlong<Axis>()` — per-axis range.
  - `StructuredIndices()` — `cartesian_product`, distinct from flat `Indices()`.
- Location: `SetLocationFunction(callable)` takes anything callable; `Location(std::array<std::size_t, N>)` invokes it (calling before any setter throws `std::bad_function_call`).
- `Name()`, `Size()`, `Extent(axis)` accessors.
- `operator==` is hand-written (compares `name_`, `extents_`, `data_`; intentionally excludes the `std::function`).

`field_io.cppm` provides a single N-generic `WriteHDF5(field, hid_t parent_or_path)` that forwards to the multi-dim `WriteHDF5Dataset` — data is flat row-major (`layout_right`), matching HDF5's on-disk layout, so no transpose.

**Mesh** (`src/mesh/`, all `.cppm`): Parallel structure to Grid. The abstract base `Mesh<N>` carries a flat-virtual interface:

```cpp
virtual std::size_t NCells() const = 0;
virtual std::size_t NFaces() const = 0;
virtual std::size_t NVerts() const = 0;
auto CellIndices() const;  // non-virtual iota
auto FaceIndices() const;
auto VertIndices() const;
bool ValidCellIndex(std::size_t) const;  // ValidFaceIndex / ValidVertexIndex too
```

(Plain `Indices()` would be ambiguous on a mesh, so it's split by entity kind.)

Layering:
- `StructuredMesh<N>` — coordinate-agnostic. Stores per-axis cell counts; validates each `> 0` in the constructor. Implements the three flat virtuals. Adds per-axis templated `NCells<Axis>()`, `NVerts<Axis>()`, `NFaces<Axis>()` plus coordinate-neutral `NCellsI/J/K()`, `NVertsI/J/K()`, `NFacesI/J/K()` aliases.
- `CartesianMesh<N>` — adds Cartesian X/Y/Z aliases: `NCellX/Y/Z`, `NVertX/Y/Z`, `NFaceX/Y/Z`.
- `UniformCartesianMesh<N>` — composes a `UniformCartesianGrid<N>` as `vertex_grid_`. Constructors mirror `UniformCartesianGrid`'s (canonical `std::array<UniformAxis, N>`, plus 1D and 2D convenience). Exposes flat `Vertex(flat_index)` and variadic `Vertex(Idx...)` (constrained `N >= 2`).

**Semantics gotcha for `NFaces<Axis>()`.** Cells and vertices have no orientation, so per-axis `NCells<Axis>()` / `NVerts<Axis>()` are the 1D-along-axis counts (`n_Axis` and `n_Axis + 1`). Faces in N-D **do** have orientation: `NFaces<Axis>()` is the **total number of faces with `Axis`-normal**, i.e. `(n_Axis + 1) * prod(n_j for j != Axis)` — not a 1D count. `NFaces()` sums it over axes. In 1D the three forms all collapse: `NCells<0>() = n`, `NVerts<0>() = NFaces<0>() = n + 1`.

See `uniform_cartesian_mesh_test.cpp` for authoritative usage.

**IO** (`src/io/hdf5_helpers.cppm`): Thin module wrapping the HDF5 C API. Exports `CreateHDF5File`, `CloseHDF5File`, `CreateHDF5Group`, `CloseHDF5Group`, the N-dim `WriteHDF5Dataset(parent, name, data, extents)` (plus a 1D convenience overload), `OpenHDF5Dataset`/`CloseHDF5Dataset`, `WriteHDF5Attribute`, and `NativeHDF5Type<T>` (specializations for `double`, `float`, `int`, `std::size_t`). `WriteHDF5Attribute` has a scalar template plus `std::string` / `const char*` overloads — the literal overload exists because a bare literal would otherwise deduce `const char*` on the scalar template and trip its `static_assert`. String attributes are fixed-length null-terminated, so h5py reads them back as bytes. `OpenHDF5Dataset` exists because `WriteHDF5Dataset` closes what it creates, and metadata belonging to a dataset rather than to its parent group needs it reopened. Links `HDF5::HDF5`. `grid_io` and `field_io` build as separate library targets that link `hdf5_helpers` plus their respective subject module. `grid_io.cppm` hard-codes Cartesian axis names (`{"x","y","z"}`) — sibling coordinate families will source their own names when they land. It also stamps a `topology` attribute (`"bounded"` / `"periodic"`) onto each axis dataset: a reader cannot recover topology from the coordinates, because a periodic axis drops its duplicate seam point and so looks exactly like a bounded axis one point short. It rides on the axis dataset rather than the parent group because mixed topologies (periodic x, bounded y) are the normal case.

**Utils** (`src/utils/utils.h`, header-only): `linspace(start, stop, num)`. Still uses `assert(...)` and old-style include guards (review backlog).

### C++ modules

Grid, mesh, field, geometry, hdf5_helpers, grid_io, and field_io are all C++23 modules (`.cppm`). When adding to these subsystems, follow the existing `export module foo;` / `import bar;` pattern. CMake registers them via `FILE_SET CXX_MODULES`. The `add_gtest(<source> [<libs>...])` helper in `cmake/gtest_helpers.cmake` enforces a `_test` suffix on the executable name and uses `gtest_discover_tests`. Test files follow the `*_test.cpp` convention.

### Build configuration

- CMake minimum 3.31, C++23 required.
- Default `CMAKE_BUILD_TYPE` is `Debug` (set in the top-level `CMakeLists.txt` if unset). The modules build is already slow; pass `-DCMAKE_BUILD_TYPE=Release` or `RelWithDebInfo` for non-debug work.
- `find_package(GTest REQUIRED)`, `find_package(HDF5 REQUIRED COMPONENTS C)`, `find_package(mdspan REQUIRED)` are unconditional at the top level. There is no `NSB_BUILD_TESTS` option (yet).
- Strict flags via `set_strict_target_flags()` on every target.

### Disabled / WIP subsystems

`src/CMakeLists.txt` comments out `add_subdirectory(domain)`, `add_subdirectory(graph)`, and `add_subdirectory(case)`. The corresponding source trees still live in `src/domain/`, `src/graph/`, `src/case/` and have populated `CMakeLists.txt` files, but nothing under them is in the active build.

`src/domain/` is the most active WIP — `domain_boundary/` (with `domain_boundary.h` and its own `CMakeLists.txt`) and a `structured_domain_geometry.h` are present but uncommitted on the working tree, and the disabled subtree still contains known issues (three competing `BoundaryCondition` enums, a `StructuredDomain<1>` ctor that won't compile, etc.). Treat anything under these directories as out-of-scope unless explicitly re-enabling the subsystem.

Per project preference, do not surface code-review findings about disabled subdirs in regular review output — only the active build matters.

## Examples

Two examples are wired into `src/examples/CMakeLists.txt`, and both write the same HDF5 layout (`grid/<axis>`, each carrying a `topology` attribute, plus `time_step/<n>/{field_name, time_step, time}`) that `postprocess/plot_simulation.py` reads.

`src/examples/0_grid_with_field.cpp` predates the Case layer and assembles the pieces by hand. It builds a `UniformCartesianGrid<1>`, attaches a `Field<1, double>` with a location function that pulls coordinates from the grid, initializes it to `sin(x)`, time-steps a simple advection equation with forward Euler + central-difference `d/dx`, and writes a multi-timestep HDF5 file (`output.h5`).

`src/examples/1_periodic_advection.cpp` is the current reference for the domain/case pipeline: `StructuredDomain<1>` (periodic) → explicit `DiscretizeUniform` → `Case<1>` → `CreateField` → `Validate()`, then forward Euler on `du/dt = -c du/dx` with wrap-around central differences. The `Case` owns the HDF5 layout (`OpenOutput`/`WriteTimeStep`/`CloseOutput`, writing `periodic_advection.h5`); the time loop stays in the example.

`0_structured_mesh.cc` and `1_heat_equation.cpp` exist in the directory but are commented out in `CMakeLists.txt` and still reference deleted `Mesh`/`Case` targets — stale references, not working examples.

`postprocess/plot_simulation.py` is the general viewer: it plots or animates **any** output file, discovering the spatial dimension, the field names and the written steps from the file itself rather than assuming a particular case. It is built on `postprocess/simulation_output.py`, an importable reader (`SimulationOutput`) that is the place to start for ad-hoc analysis. The plot kind follows from the dimension left after any `--slice`/`--slice-at`: 0D → value vs time (a probe), 1D → an animated line, 2D → an animated heatmap per field; a 3D run with no slice defaults to the mid-plane of the last axis. A periodic axis closes its own seam, since the file records each axis's topology; `--periodic AXES` / `--no-periodic` override that (for files written before the attribute existed, or to see only the stored points). `--info` prints the file's contents; `--save out.gif` writes headlessly. When a window is wanted the script probes for a usable interactive backend rather than trusting matplotlib's auto-resolution, which settles on Agg in this env even though the display is valid and TkAgg works; an explicit `MPLBACKEND` still wins, and with only a file-only backend available it says so and exits rather than drawing nothing. `.mp4` needs ffmpeg, which the postprocess env does not carry — use `.gif` or `.html`.

`postprocess/plot_periodic_advection.sh` is the one-command wrapper for the `1_periodic_advection` loop: it activates the postprocess env, finds the example's output (`<build_dir>/src/examples/periodic_advection.h5`, where `build_and_run.sh` leaves it, falling back to `./periodic_advection.h5`), prints which file it picked and when it was written so a stale plot is obvious, and forwards every unrecognized flag to `plot_simulation.py`. Flags: `--env_name`, `--build_dir` (default `~/nsb_build`), `--file`.

The postprocess scripts run in the dedicated `numerical_sandbox_postprocess` Spack env — created once via `bash spack/create_spack_environment.sh --env_name numerical_sandbox_postprocess --yaml_file spack/spack_postprocess.yaml`, then `spack env activate numerical_sandbox_postprocess`. That env pins `freetype@2.13.3` (matplotlib's `ft2font` can't render text against freetype 2.14.x). `postprocess/animate_field.py` is the older 1D-only animator that `plot_simulation.py` supersedes; the other `postprocess/*.py` scripts are older / for stale workflows.
