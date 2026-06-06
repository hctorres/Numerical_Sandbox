#!/bin/bash

###############################################################################
# Local wrapper for build_and_run.sh
#
# This script activates a numerical_sandbox spack environment, then calls
# build_and_run.sh. Use this for local development. CI and Docker containers
# call build_and_run.sh directly since the environment is already active.
#
# Usage:
#   local_build_and_run.sh [--env_name <name>] [--build_dir <path>] [--debug]
#
# Defaults:
#   --env_name   numerical_sandbox
#   --build_dir  ~/nsb_build  (forwarded to build_and_run.sh)
#
# Examples:
#   bash local_build_and_run.sh
#   bash local_build_and_run.sh --env_name other_env --build_dir ~/nsb_build_other_env
###############################################################################

set -e  # Exit immediately if a command exits with a non-zero status
set -u  # Treat expanding empty variables as an error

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
# Argument Parsing
###############################################################################

spack_environment_name="numerical_sandbox"
build_dir=""
debug=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --env_name)
            if [[ $# -lt 2 ]]; then
                echo "Error: --env_name requires a value." >&2
                exit 1
            fi
            spack_environment_name="$2"
            shift 2
            ;;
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
            grep '^# ' "$0" | head -16
            exit 0
            ;;
        *)
            echo "Error: unknown argument: $1" >&2
            echo "Usage: $0 [--env_name <name>] [--build_dir <path>] [--debug]" >&2
            exit 1
            ;;
    esac
done

if [[ "$debug" == "1" ]]; then
    set -x  # Print each command before executing it
fi

echo "Using spack environment: $spack_environment_name"

###############################################################################
# Activate the spack environment
###############################################################################

if ! command -v spack &> /dev/null; then
    echo "Error: spack command not found. You need to have spack installed and in your path before running this script." >&2
    exit 1
fi

if spack env list | grep --word-regexp --quiet "$spack_environment_name"; then
    spack env activate "$spack_environment_name"
else
    echo "Error: spack environment '$spack_environment_name' not found. You need to create it before running this script." >&2
    exit 1
fi

###############################################################################
# Run the build
###############################################################################

inner_args=()
if [[ -n "$build_dir" ]]; then
    inner_args+=(--build_dir "$build_dir")
fi
if [[ "$debug" == "1" ]]; then
    inner_args+=(--debug)
fi

bash "$NSB_ROOT/build_and_run.sh" "${inner_args[@]}"
