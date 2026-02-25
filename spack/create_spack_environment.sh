#!/bin/bash

# Hack to compile all of this with C++23 features. This is needed to compile the code with C++23 features.
#spack load llvm@20.1.8+flang

###############################################################################
# User Input
###############################################################################

# You can set the DEBUG environment variable to 1 to enable debugging features in this script.
if [[ "${DEBUG:-0}" == "1" ]]; then
    set -x  # Print each command before executing it
fi

## You can set the DOXYGEN environment variable to 1 to add doxygen in your spack environment.
#if [[ "${DOXYGEN:-0}" == "1" ]]; then
#   echo "Doxygen will be included in the spack environment."
#fi

###############################################################################
# Error Checking Pre-requisites
###############################################################################

set -e  # Exit immediately if a command exits with a non-zero status
set -u  # Treat expanding empty variables as an error

if [[ -z "${NSB_ROOT:-}" ]]; then
    echo "Error: NSB_ROOT environment variable is not set. It should point to where you cloned the numerical_sandbox repository." >&2
    exit 1
fi
if [[ ! -d "$NSB_ROOT" ]]; then
    echo "Error: NSB_ROOT environment variable does not point to a valid directory. It should point to where you cloned the numerical_sandbox repository." >&2
    exit 1
fi

if ! command -v spack &> /dev/null; then
    echo "Error: spack command not found. You need to have spack installed and in your path before running this script." >&2
    exit 1
fi

###############################################################################
# Spack Environment Setup
###############################################################################

# Name the Spack environment based on the compiler and mpi specs... but remove the special characters (@ and .) that are not allowed in spack environment names.
spack_environment_name="numerical_sandbox"

spack_environment_config_file="$NSB_ROOT/spack/spack.yaml"
if [[ ! -f "$spack_environment_config_file" ]]; then
    echo "Error: spack_environment_config_file does not point to a valid file. It should point to the spack.yaml file to use for this build." >&2
    exit 1
fi

if [[ "${DEBUG:-0}" == "1" ]]; then
    # Remove the existing environment if it already exists so we can start fresh.
    if spack env list | grep --word-regexp --quiet "$spack_environment_name"; then
        spack env rm -f "$spack_environment_name" 
    fi
fi

# Create the spack environment if it does not already exist.
if ! spack env list | grep --word-regexp --quiet "$spack_environment_name"; then
    if [[ "${DEBUG:-0}" == "1" ]]; then
        echo "Going to use this spack environment config file as a starting point: $spack_environment_config_file"
        cat $spack_environment_config_file
    fi
    spack env create "$spack_environment_name" "$spack_environment_config_file"
fi

spack env activate $spack_environment_name 

#if [[ "${DOXYGEN:-0}" == "1" ]]; then
#    # Build doxygen with gcc when since generating our developer documentation is not performance critical and it may not build easily with other compilers.
#    spack add doxygen %gcc
#fi

if [[ "${DEBUG:-0}" == "1" ]]; then
    echo "Final spack configuration for this environment:"
    cat "$(spack config edit --print-file)"

    spack install --fresh --force

    echo "Number of spack packages in the environment is: $(spack find --format '{name}' | wc -l)"

    graph_file=~/spack_environment_${spack_environment_name}_build_graph.dot
    echo "Generating spack environment build graph in DOT format at: $graph_file"
    spack graph --dot --color > "$graph_file"
    if command -v dot &> /dev/null; then
        dot -O -Tpng "$graph_file"
    fi
else
    spack install
fi