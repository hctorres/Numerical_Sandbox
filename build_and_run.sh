#!/bin/bash

###############################################################################
# User Input
###############################################################################

# Set the where the build directory will be created. You can change this to any location you prefer.
build_dir=~/nsb_build

# You can set the DEBUG environment variable to 1 to enable debugging features in this script.
if [[ "${DEBUG:-0}" == "1" ]]; then
    set -x  # Print each command before executing it
fi

# You can set the DOXYGEN environment variable to 1 to build the doxygen documentation. You will need the doxygen executable installed and in your path to do this.
if [[ "${DOXYGEN:-0}" == "1" ]]; then
    echo "Will generate Doxygen documentation."
fi

###############################################################################
# Error Checking Pre-requisites... Should be true for all environments
###############################################################################

set -e  # Exit immediately if a command exits with a non-zero status
set -u  # Treat expanding empty variables as an error


if [[ -z "${NSB_ROOT:-}" ]]; then
    echo "Error: NSB_ROOT environment variable is not set. It should point to where you cloned the numerical sandbox repository." >&2
    exit 1
fi
if [[ ! -d "$NSB_ROOT" ]]; then
    echo "Error: NSB_ROOT environment variable does not point to a valid directory. It should point to where you cloned the numerical sandbox repository." >&2
    exit 1
fi

###############################################################################
# Activate the spack environment
###############################################################################
# This could be done in a cleaner way. 
# Maybe an environtment variable named NSB_SPACK_ENV could be set by in the shell environment via the .bashrc file, passed to the create_spack_environment.sh script to name the environment it creates, and used here to start the spack environment if we are not already in it.

# Hack to load a more recent version of gcc. This is needed to compile the code with C++23 features.
#spack load gcc@15.2.0%gcc@13.3.0
#spack load llvm@20.1.8+flang

# Check that spack is installed
if ! command -v spack &> /dev/null; then
    echo "Error: spack command not found. You need to have spack installed and in your path before running this script." >&2
    exit 1
fi

if spack env list | grep --word-regexp --quiet "numerical_sandbox"; then
    spack env activate numerical_sandbox
else
    echo "Error: spack environment 'numerical_sandbox' not found. You need to create it before running this script." >&2
    exit 1
fi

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
if [[ "${DEBUG:-0}" == "1" ]]; then
    cmake_options+=("-DCMAKE_BUILD_TYPE=Debug")
    cmake_options+=("--fresh")
fi
cmake "${cmake_options[@]}" -S "$NSB_ROOT" -B "$build_dir"

# Build the code. 
cmake_build_options=()
if [[ "${DEBUG:-0}" == "1" ]]; then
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