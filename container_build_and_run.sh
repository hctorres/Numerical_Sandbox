#!/bin/bash

###############################################################################
# Container wrapper for build_and_run.sh
#
# This script runs build_and_run.sh inside the spack-based development
# container (built by spack/build_spack_docker_container.sh). The container's
# Dockerfile sets CC/CXX to clang-21, so build_and_run.sh's CXX check is
# satisfied without extra setup.
###############################################################################

if [[ "${DEBUG:-0}" == "1" ]]; then
    set -x
fi

set -e
set -u

if [[ -z "${NSB_ROOT:-}" ]]; then
    echo "Error: NSB_ROOT environment variable is not set. It should point to where you cloned the numerical sandbox repository." >&2
    exit 1
fi
if [[ ! -d "$NSB_ROOT" ]]; then
    echo "Error: NSB_ROOT environment variable does not point to a valid directory." >&2
    exit 1
fi

image_tag="${NSB_CONTAINER_IMAGE:-ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm}"

if ! command -v docker &> /dev/null; then
    echo "Error: docker command not found." >&2
    exit 1
fi

# Mount the repo read-only at /workspace/Numerical-Sandbox; the build directory
# (~/nsb_build inside the container) lives in the container's tmpfs and is
# discarded when the container exits.
docker run --rm \
    -v "$NSB_ROOT":/workspace/Numerical-Sandbox:ro \
    -e NSB_ROOT=/workspace/Numerical-Sandbox \
    -e DEBUG="${DEBUG:-0}" \
    -e DOXYGEN="${DOXYGEN:-0}" \
    "$image_tag" \
    bash /workspace/Numerical-Sandbox/build_and_run.sh
