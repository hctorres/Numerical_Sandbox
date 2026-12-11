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

The Spack env yamls live under `spack/`, one directory per source of the compiler, plus the postprocessing env:

| File                               | Used by |
|------------------------------------|---------|
| `spack/spack_compiler/spack.yaml`  | local environment (canonical name `numerical_sandbox`); the compiler is built by Spack itself, via spec groups |
| `spack/apt_compiler/spack.yaml`    | the CI container image; the compiler comes from apt. The image's `Dockerfile` and `build_container.sh` sit next to it |
| `spack/postprocess/spack.yaml`     | local postprocessing / visualization env (`numerical_sandbox_postprocess`): Python + h5py + matplotlib, decoupled from the build/CI envs |

`spack/create_spack_environment.sh` creates a local env from any of them; its default `--yaml_file` is `spack/spack_compiler/spack.yaml`.

Compilers: `spack/spack_compiler/spack.yaml` uses spec groups (Spack ≥ 1.2). The `compiler` group holds the compiler on a line anchored `&compiler` (currently `llvm@22 ~lldb ~libomptarget`). The `apps` group `needs: [compiler]`, and its `override:` sets `packages: c/cxx: prefer: [*compiler]`, so every package Spack builds for `apps`, transitive dependencies included, is compiled with that compiler. Swapping the one anchored line (e.g. to `gcc@15`) moves the whole stack to the new compiler. Three constraints, each explained in the file's comments, are easy to undo by accident:
- The preference must live in the group override. At top level it also applies to the `compiler` group, and LLVM gets built twice.
- It must be `prefer`, not `require`. `require` fails to concretize on a machine with no LLVM installed yet.
- The compiler spec must match a single installed compiler. If two match, `apps` may reuse packages built by the other.

`spack/apt_compiler/spack.yaml` does not use groups and sets no compiler preference; its Dockerfile registers the apt `gcc-15`/`clang-21` with `spack compiler find`. Activating the local env exports `CC`/`CXX` from the group compiler's own run environment (LLVM's from the view, or an external gcc's), which is what `build_and_run.sh` checks for. The container env has no compiler group, so its Dockerfile bakes `CC=/usr/bin/clang-21` and `CXX=/usr/bin/clang++-21` directly.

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

Recreating an env under the same name hits a quieter form of this. CMake also caches tools it found next to the compiler's real install prefix (`clang-scan-deps`, `llvm-ar`, `llvm-ranlib`), and the view path never changes, so CMake never looks for them again. A build tree keeps using the old compiler's tools until that compiler is uninstalled; then the build fails with `clang-scan-deps: not found` (exit 127). One `--debug` run refreshes the cache.

`build_and_run.sh` itself does not activate Spack — it requires `CXX` already on PATH. The local wrapper handles that; the container wrappers do too. Call `build_and_run.sh` directly only when the env is already configured (e.g., inside the CI container). It takes the same `--build_dir <path>` flag, runs `cmake` (Ninja generator), `cmake --build`, `ctest --output-on-failure`, then executes the one wired example (`0_grid_with_field`). Build dir defaults to `~/nsb_build`.

Doxygen docs are gated by `DOXYGEN=1` read directly by `build_and_run.sh` — `DOXYGEN=1 bash local_build_and_run.sh` works because the var is inherited.

**Container build + test (matches CI):**

```bash
NSB_ROOT=/path/to/repo bash container_build_and_run.sh
# Override image: bash container_build_and_run.sh --image <other-tag>
# Override engine (default docker): bash container_build_and_run.sh --engine podman
```

This runs `build_and_run.sh` inside `ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm` with the repo mounted read-only at `/workspace/Numerical-Sandbox`. The build dir lives in container tmpfs and is discarded on exit. `--engine <cmd>` accepts any OCI engine with a docker-compatible CLI (checked with `podman`); the image-build script `spack/apt_compiler/build_container.sh` takes the same flag.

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

Any change touching the build scripts (`*build_and_run.sh`), the top-level `CMakeLists.txt`, the spack env yamls (`spack/*/spack.yaml`), or the container image (`spack/apt_compiler/`) must be verified through **both** paths before it is considered done:

```bash
NSB_ROOT=$(pwd) bash local_build_and_run.sh                  # spack env on the host
NSB_ROOT=$(pwd) bash container_build_and_run.sh              # the path CI runs
```

`local_build_and_run.sh` validates that the host spack env is consistent; `container_build_and_run.sh` validates the path `ci_spack.yml` exercises. Skipping the container check is the historical failure mode — letting CI be the first to notice a problem wastes a round-trip. The two paths share `build_and_run.sh`, so a green local run is necessary but not sufficient.

## Container Images

One image is built from this repo, in `ghcr.io/hctorres/numerical-sandbox`, and it is what CI runs. (The `:ubuntu-apt` tag there is left over from an apt-only stopgap image whose source was removed; nothing uses it.)

- **`:ubuntu_spack_llvm`** — built from `spack/apt_compiler/Dockerfile` with `spack/apt_compiler/spack.yaml` (includes mdspan). Ubuntu 26.04 base, apt-installed `gcc-15`, `clang-21`, and Spack from `develop`; `spack compiler find` registers them and `packages:all:target:[x86_64]` is added at site scope so the cache is portable across CI runners. The activation script (`/activate.sh`) sources `spack` and the env so cmake/ninja/gtest/hdf5/mdspan land on PATH and `CC`/`CXX` are set. Rebuild + push locally:
  ```bash
  bash $NSB_ROOT/spack/apt_compiler/build_container.sh           # build + push
  bash $NSB_ROOT/spack/apt_compiler/build_container.sh --no_push  # build only (used to verify before publishing)
  ```
  Both forms take `--engine <cmd>` (default `docker`; e.g. `--engine podman`). A `Build Spack Container` GitHub workflow (`.github/workflows/build_spack_container.yml`) mirrors this script but is **manual-trigger only** — container rebuilds are normally run locally.

CI: `.github/workflows/ci_spack.yml` is the only automatically-triggered workflow. Its `push:` trigger is **unfiltered, so it runs on every push to every branch**, plus pull requests targeting `main` and manual dispatch; it pulls the spack image and runs `build_and_run.sh`. A feature branch is therefore container-verified as soon as it is pushed — no PR needed.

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

**IO** (`src/io/hdf5_helpers.cppm`): Thin module wrapping the HDF5 C API. Exports `CreateHDF5File`, `CloseHDF5File`, `CreateHDF5Group`, `CloseHDF5Group`, the N-dim `WriteHDF5Dataset(parent, name, data, extents)` (plus a 1D convenience overload), `WriteHDF5Attribute`, and `NativeHDF5Type<T>` (specializations for `double`, `float`, `int`, `std::size_t`). Links `HDF5::HDF5`. `grid_io` and `field_io` build as separate library targets that link `hdf5_helpers` plus their respective subject module. `grid_io.cppm` hard-codes Cartesian axis names (`{"x","y","z"}`) — sibling coordinate families will source their own names when they land.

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

`src/examples/0_grid_with_field.cpp` is the only example wired into `src/examples/CMakeLists.txt`. It builds a `UniformCartesianGrid<1>`, attaches a `Field<1, double>` with a location function that pulls coordinates from the grid, initializes it to `sin(x)`, time-steps a simple advection equation with forward Euler + central-difference `d/dx`, and writes a multi-timestep HDF5 file (`output.h5`) with `grid/x` and `time_step/<n>/{field_name, time_step, time}`.

`0_structured_mesh.cc` and `1_heat_equation.cpp` exist in the directory but are commented out in `CMakeLists.txt` and still reference deleted `Mesh`/`Case` targets — stale references, not working examples.

`postprocess/animate_field.py` consumes the layout written by `0_grid_with_field` (reads `grid/x` and the `time_step/<n>` groups and animates the 1D field over time; `--save out.gif` writes a GIF headlessly with `MPLBACKEND=Agg`). It runs in the dedicated `numerical_sandbox_postprocess` Spack env — created once via `bash spack/create_spack_environment.sh --env_name numerical_sandbox_postprocess --yaml_file spack/postprocess/spack.yaml`, then `spack env activate numerical_sandbox_postprocess`. That env pins `freetype@2.13.3` (matplotlib's `ft2font` can't render text against freetype 2.14.x). The other `postprocess/*.py` scripts are older / for stale workflows.