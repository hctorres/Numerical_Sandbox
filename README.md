# Numerical Sandbox (NSB)

## Why is it named Numerical Sandbox?
First off, no it does not simulate sand (A.K.A granular flows). So it won't be of much help if you actually want to design your dream sandbox, simulate an avalanche, or keep "[the spice](https://en.wikipedia.org/wiki/Melange_(Dune))" flowing. Instead, the name is meant as an analogy to the [sandbox game](https://en.wikipedia.org/wiki/Sandbox_game) genre. A game genre where the player is supplied with a few key building blocks (abstractions) but the questions you ask and how you use the supplied building blocks to answer them are largely left to the player.

## What are the building blocks (abstractions) that NSB is meant to supply?
Mostly focused on those around what is needed to solve partial differential equations in parallel. This includes things like:
   - defining simple geometry
   - discretizing that geometry by representing it via grids of points, cells, or elements.
   - defining "data" on the discretization. 
   - iterating over and operating on that data (differentiation, integration, custom operations for evaluating the right hand side of the particular equation you are solving)
   - postprocessing such as visualizing and analyzing how that data was transformed by the operations you performed

## Given those building blocks, what are some of the questions we can answer?
   - Be able to easily answer (and implement) the typical "homework" type problems that are assigned in graduate level numerical methods / computational physics courses. Questions which usually boil down to: write a computer program that solves this time dependent PDE (advection, diffusion, advection diffusion, etc...).
       > Side note on this point. In my experience this typically leads to a "throw away" program that a student can spend a significant amount of time implementing and debugging the abstractions mentioned in the previous section. Usually the implementation is done in a one off way that only works for the problem at hand. This leads to a program that can solve the problem but IMHO leads to training people to accept these "heroic" programming efforts. 
   - Make questions that are easy to ask but a pain to implement easier to implement. For example what if I were to take any of the "homework" problems from the previous section and:
      - Apply the same numerical scheme but change the order of accuracy with which I represent the boundary conditions? There is a pencil and paper solution to the limiting effect of an order reduction
      - Apply one numerical method (classic central finite difference method) on one half of the domain and a high order method (DG) on the other half? How would that affect the solution and the performance?

## What does it do now?
A C++23 numerical computing library for structured grid-based simulations
(finite difference / finite volume style). Core abstractions — grids, meshes,
fields, and the geometric primitives they share — are templated on a spatial
dimension `N` (1–3).

## What is the plan?
TODO
   - More grid / mesh representations
   - More numerical methods
   - Add tooling to make it easier for users to ask performance questions and get answers
   - Make the parallelization strategies swappable under the hood (tie into performance questions above)
         - std parallel
         - openMP
         - MPI
         - kokkos


## Why not just use a production ready solver to answer my questions?
If you are asking this question then you should. There are lots of great open source ([OpenFOAM](https://www.openfoam.com/)) and commercial products that you can use to answer these same questions. 

This work is primarily meant to be an exploratory demo. I often come across one off solutions that spend more time solving the prerequisite problems of reimplementing these same abstractions than solving the more interesting underlying numerics or physics problems they set out to solve. This is meant to be an "if you don't like the way it's normally done then show a better way". This is meant to be one such way. The goal is to offer a simple high level interface, while still being uncompromising in using modern language features and software engineering best practices under the hood to create a library that is modular, extendable, and performant.


## Build & run locally (Spack)

> The build/run scripts need `NSB_ROOT` to point at this repository. When you
> run them from inside a clone they auto-derive it from `git rev-parse
> --show-toplevel`, so you normally don't have to set anything. To override,
> `export NSB_ROOT=/path/to/Numerical_Sandbox`.

**Prerequisite:** [Spack](https://spack.io) installed and on your `PATH`.

1. **Create the Spack environment** (one time). This resolves and installs the
   build dependencies (Clang, CMake, Ninja, GTest, HDF5, etc...) into an
   environment named `numerical_sandbox`. Default arguments are fine for local
   development:

   ```bash
   bash spack/create_spack_environment.sh
   ```

2. **Build, test, and run the examples.** This activates the Spack environment,
   configures with CMake (Ninja), builds, runs the test suite with `ctest`, and
   runs the wired examples:

   ```bash
   bash local_build_and_run.sh
   ```

   Useful flags:

   - `--build_dir <path>` — use an isolated build tree (default `~/nsb_build`).
   - `--debug` — clean `Debug` rebuild with verbose output (`set -x`).
   - `--env_name <name>` — activate a different Spack environment
     (default `numerical_sandbox`).

## Build & run in a container

**Prerequisite:** An OCI-compatible container engine, such as Docker or Podman, installed.

This mirrors what CI runs: it builds and tests inside the prebuilt Spack image
(`ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm`, public on GHCR) with
the repository mounted read-only. No local Spack or toolchain setup is needed —
just the container engine.

```bash
bash container_build_and_run.sh                  # runs the image with docker
bash container_build_and_run.sh --engine podman  # or with podman
```

The build directory lives in the container and is discarded on exit. Pass
`--debug` for a clean `Debug` rebuild with verbose output (`set -x`). Override the container image we run in with
`--image <tag>`. The engine defaults to `docker`; `--engine <cmd>` takes any
engine with a docker-compatible CLI.
