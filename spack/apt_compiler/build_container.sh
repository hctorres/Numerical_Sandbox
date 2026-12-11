#!/bin/bash

###############################################################################
# Build (and optionally push) the spack-based CI container image
# (ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm) from the Dockerfile
# and spack.yaml in this directory.
#
# Usage:
#   build_container.sh [--no_push] [--engine <cmd>]
#
# Flags:
#   --no_push       Build the image locally but do NOT push it to ghcr. Useful
#                   while iterating on a build before publishing.
#   --engine <cmd>  Container engine to build with: any OCI engine with a
#                   docker-compatible CLI, e.g. podman (default docker).
###############################################################################

set -e

: "${NSB_ROOT:?NSB_ROOT must be set (e.g. export NSB_ROOT=/path/to/Numerical-Sandbox)}"

push=1
engine="docker"

while [[ $# -gt 0 ]]; do
    case "$1" in
        --no_push)
            push=0
            shift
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
            grep '^# ' "$0" | head -10
            exit 0
            ;;
        *)
            echo "Error: unknown argument: $1" >&2
            echo "Usage: $0 [--no_push] [--engine <cmd>]" >&2
            exit 1
            ;;
    esac
done

if ! command -v "$engine" &> /dev/null; then
    echo "Error: container engine '$engine' not found. Install it, or choose another with --engine (e.g. --engine podman)." >&2
    exit 1
fi

build_context="$NSB_ROOT/spack/apt_compiler"
image_tag="ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm"
environment_config_file="spack.yaml"
spack_environment_name="numerical_sandbox"

"$engine" buildx build \
	--progress=plain \
	--file "$build_context/Dockerfile" \
	--tag "$image_tag" \
	--build-arg SPACK_ENVIRONMENT_CONFIG_FILE="$environment_config_file" \
	--build-arg SPACK_ENVIRONMENT_NAME="$spack_environment_name" \
	"$build_context"

if [[ "$push" == "1" ]]; then
    "$engine" push "$image_tag"
else
    echo "Skipping push (--no_push). Image built locally as: $image_tag"
fi
