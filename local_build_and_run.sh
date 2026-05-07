#!/bin/bash

###############################################################################
# Local wrapper for build_and_run.sh
#
# This script activates the numerical_sandbox spack environment, then calls
# build_and_run.sh. Use this for local development. CI and Docker containers
# call build_and_run.sh directly since the environment is already active.
###############################################################################

# You can set the DEBUG environment variable to 1 to enable debugging features in this script.
if [[ "${DEBUG:-0}" == "1" ]]; then
    set -x  # Print each command before executing it
fi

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

###############################################################################
# Run the build
###############################################################################

bash "$NSB_ROOT/build_and_run.sh"
