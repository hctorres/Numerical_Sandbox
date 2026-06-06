# Numerical-Sandbox

A C++23 numerical computing library for structured grid-based simulations
(finite difference / finite volume style). Core abstractions — grids, meshes,
fields, and the geometric primitives they share — are templated on a spatial
dimension `N` (1–3).

> The build/run scripts need `NSB_ROOT` to point at this repository. When you
> run them from inside a clone they auto-derive it from `git rev-parse
> --show-toplevel`, so you normally don't have to set anything. To override,
> `export NSB_ROOT=/path/to/Numerical_Sandbox`.

## Build & run locally (Spack)

**Prerequisite:** [Spack](https://spack.io) installed and on your `PATH`.

1. **Create the Spack environment** (one time). This resolves and installs the
   build dependencies (Clang, CMake, Ninja, GTest, HDF5, etc...) into an
   environment named `numerical_sandbox`. Default arguments are fine for local
   development:

   ```bash
   bash spack/create_spack_environment.sh
   ```

2. **Build, test, and run the example.** This activates the Spack environment,
   configures with CMake (Ninja), builds, runs the test suite with `ctest`, and
   runs the wired example:

   ```bash
   bash local_build_and_run.sh
   ```

   Useful flags:

   - `--build_dir <path>` — use an isolated build tree (default `~/nsb_build`).
   - `--debug` — clean `Debug` rebuild with verbose output (`set -x`).
   - `--env_name <name>` — activate a different Spack environment
     (default `numerical_sandbox`).

## Build & run in a container (Docker)

**Prerequisite:** [Docker](https://www.docker.com) installed and running.

This mirrors what CI runs: it builds and tests inside the prebuilt Spack image
(`ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm`, public on GHCR) with
the repository mounted read-only. No local Spack or toolchain setup is needed —
just Docker.

```bash
bash container_build_and_run.sh
```

The build directory lives in the container and is discarded on exit. Pass
`--debug` for a clean `Debug` rebuild with verbose output (`set -x`). Override the container image we run in with
`--image <tag>`.
