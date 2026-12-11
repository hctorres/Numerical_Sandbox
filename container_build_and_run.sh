#!/bin/bash

###############################################################################
# Container wrapper for build_and_run.sh
#
# This script runs build_and_run.sh inside the spack-based development
# container (built by spack/build_spack_docker_container.sh). The container's
# Dockerfile sets CC/CXX to clang-21, so build_and_run.sh's CXX check is
# satisfied without extra setup.
#
# Usage:
#   container_build_and_run.sh [--debug] [--image <tag>] [--engine <cmd>]
#
# Flags:
#   --image <tag>   Container image to build and test in
#                   (default ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm).
#   --engine <cmd>  Container engine to run the image with: any OCI engine with
#                   a docker-compatible CLI, e.g. podman (default docker).
###############################################################################

set -e
set -u

debug=0
image_tag="ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm"
engine="docker"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --debug)
            debug=1
            shift
            ;;
        --image)
            if [[ $# -lt 2 ]]; then
                echo "Error: --image requires a value." >&2
                exit 1
            fi
            image_tag="$2"
            shift 2
            ;;
        --engine)
            if [[ $# -lt 2 ]]; then
                echo "Error: --engine requires a value." >&2
                exit 1
            fi
            engine="$2"
            shift 2
            ;;
        -h|--help)
            grep '^# ' "$0" | head -12
            exit 0
            ;;
        *)
            echo "Error: unknown argument: $1" >&2
            echo "Usage: $0 [--debug] [--image <tag>] [--engine <cmd>]" >&2
            exit 1
            ;;
    esac
done

if [[ "$debug" == "1" ]]; then
    set -x
fi

# Resolve NSB_ROOT: an explicit env var always wins; otherwise fall back to the
# top of the git worktree containing this script, so the script is runnable from
# a fresh checkout without exporting anything. This value is the host path that
# gets bind-mounted into the container.
if [[ -z "${NSB_ROOT:-}" ]]; then
    if NSB_ROOT="$(git -C "$(dirname "$0")" rev-parse --show-toplevel 2>/dev/null)"; then
        export NSB_ROOT
    else
        echo "Error: NSB_ROOT environment variable is not set and this script is not inside a git worktree. It should point to where you cloned the numerical sandbox repository." >&2
        exit 1
    fi
fi
if [[ ! -d "$NSB_ROOT" ]]; then
    echo "Error: NSB_ROOT environment variable does not point to a valid directory." >&2
    exit 1
fi

if ! command -v "$engine" &> /dev/null; then
    echo "Error: container engine '$engine' not found. Install it, or choose another with --engine (e.g. --engine podman)." >&2
    exit 1
fi

inner_args=()
if [[ "$debug" == "1" ]]; then
    inner_args+=(--debug)
fi

# Mount the repo read-only at /workspace/Numerical-Sandbox; the build directory
# (~/nsb_build inside the container) lives in the container's tmpfs and is
# discarded when the container exits.
"$engine" run --rm \
    -v "$NSB_ROOT":/workspace/Numerical-Sandbox:ro \
    -e NSB_ROOT=/workspace/Numerical-Sandbox \
    -e DOXYGEN="${DOXYGEN:-0}" \
    "$image_tag" \
    bash /workspace/Numerical-Sandbox/build_and_run.sh "${inner_args[@]}"
