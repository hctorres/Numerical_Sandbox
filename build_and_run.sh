#!/bin/bash

###############################################################################
# Usage:
#   build_and_run.sh [--build_dir <path>] [--debug]
#
# Defaults:
#   --build_dir  ~/nsb_build
#
# Flags:
#   --debug      Trace commands; force a clean Debug rebuild (-DCMAKE_BUILD_TYPE=Debug --fresh, --clean-first).
#
# Env vars (also honoured):
#   DOXYGEN=1   Build Doxygen docs after the project build.
###############################################################################

set -e  # Exit immediately if a command exits with a non-zero status
set -u  # Treat expanding empty variables as an error

###############################################################################
# Argument Parsing
###############################################################################

build_dir=~/nsb_build
debug=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --build_dir)
            if [[ $# -lt 2 ]]; then
                echo "Error: --build_dir requires a value." >&2
                exit 1
            fi
            build_dir="$2"
            shift 2
            ;;
        --debug)
            debug=1
            shift
            ;;
        -h|--help)
            grep '^# ' "$0" | head -14
            exit 0
            ;;
        *)
            echo "Error: unknown argument: $1" >&2
            echo "Usage: $0 [--build_dir <path>] [--debug]" >&2
            exit 1
            ;;
    esac
done

if [[ "$debug" == "1" ]]; then
    set -x  # Print each command before executing it
fi

# You can set the DOXYGEN environment variable to 1 to build the doxygen documentation. You will need the doxygen executable installed and in your path to do this.
if [[ "${DOXYGEN:-0}" == "1" ]]; then
    echo "Will generate Doxygen documentation."
fi

###############################################################################
# Error Checking Pre-requisites... Should be true for all environments
###############################################################################

# Resolve NSB_ROOT: an explicit env var always wins; otherwise fall back to the
# top of the git worktree containing this script, so the script is runnable from
# a fresh checkout without exporting anything.
if [[ -z "${NSB_ROOT:-}" ]]; then
    if NSB_ROOT="$(git -C "$(dirname "$0")" rev-parse --show-toplevel 2>/dev/null)"; then
        export NSB_ROOT
    else
        echo "Error: NSB_ROOT environment variable is not set and this script is not inside a git worktree. It should point to where you cloned the numerical sandbox repository." >&2
        exit 1
    fi
fi
if [[ ! -d "$NSB_ROOT" ]]; then
    echo "Error: NSB_ROOT environment variable does not point to a valid directory. It should point to where you cloned the numerical sandbox repository." >&2
    exit 1
fi

###############################################################################
# Check that the build environment is set up
###############################################################################
# This script assumes the build environment is already active (CXX is set,
# cmake/ninja are on PATH). For local development, use local_build_and_run.sh
# which activates the spack environment first.

if [[ -z "${CXX:-}" ]]; then
    echo "Error: CXX environment variable is not set or is empty." >&2
    exit 1
fi
if [[ ! -x "$(command -v $CXX)" ]]; then
    echo "Error: CXX compiler at path '$CXX' is not executable." >&2
    exit 1
fi

###############################################################################
# Build, Test, and Run the Code
###############################################################################

# Generate the build directory.
cmake_options=()
cmake_options+=(-G Ninja)
cmake_options+=("-DCMAKE_CXX_COMPILER=$CXX")
if [[ "$debug" == "1" ]]; then
    cmake_options+=("-DCMAKE_BUILD_TYPE=Debug")
    cmake_options+=("--fresh")
fi
cmake "${cmake_options[@]}" -S "$NSB_ROOT" -B "$build_dir"

# Build the code.
cmake_build_options=()
if [[ "$debug" == "1" ]]; then
    cmake_build_options+=("--clean-first")
else
    cmake_build_options+=("--parallel $(nproc)")
fi
cmake --build "$build_dir" "${cmake_build_options[@]}"

# Run the unit tests. 
ctest --test-dir "$build_dir" --output-on-failure

# Run the examples. 
cd "$build_dir/src/examples"
#if [[ -x "./0_structued_mesh" ]]; then
#    ./0_structued_mesh
#else
#    echo "Error: 0_structued_mesh binary not found or not executable in $build_dir/src/examples." >&2
#    exit 1
#fi
if [[ -x "./0_grid_with_field" ]]; then
    ./0_grid_with_field
else
    echo "Error: 0_grid_with_field binary not found or not executable in $build_dir/src/examples." >&2
    exit 1
fi
if [[ -x "./1_periodic_advection" ]]; then
    ./1_periodic_advection
else
    echo "Error: 1_periodic_advection binary not found or not executable in $build_dir/src/examples." >&2
    exit 1
fi

###############################################################################
# Build the Doxygen Documentation
###############################################################################

if [[ "${DOXYGEN:-0}" == "1" ]]; then
    # Check if doxygen is installed
    if ! command -v doxygen &> /dev/null; then
        echo "Error: doxygen is not installed or not in the PATH." >&2
        exit 1
    fi
    cd "$NSB_ROOT/doc"
    doxygen Doxyfile
fi