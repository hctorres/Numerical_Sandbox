#!/bin/bash

###############################################################################
# Build (and optionally push) the spack-based CI container image
# (ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm).
#
# Usage:
#   build_spack_docker_container.sh [--no_push]
#
# Flags:
#   --no_push   Build the image locally but do NOT push it to ghcr. Useful
#               while iterating on a build before publishing.
###############################################################################

set -e

: "${NSB_ROOT:?NSB_ROOT must be set (e.g. export NSB_ROOT=/path/to/Numerical-Sandbox)}"

push=1

while [[ $# -gt 0 ]]; do
    case "$1" in
        --no_push)
            push=0
            shift
            ;;
        -h|--help)
            grep '^# ' "$0" | head -10
            exit 0
            ;;
        *)
            echo "Error: unknown argument: $1" >&2
            echo "Usage: $0 [--no_push]" >&2
            exit 1
            ;;
    esac
done

image_tag="ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm"
environment_config_file="spack_container.yaml"
spack_environment_name="numerical_sandbox"

docker buildx build \
	--progress=plain \
	--file "$NSB_ROOT/spack/Dockerfile.ubuntu-llvm" \
	--tag "$image_tag" \
	--build-arg SPACK_ENVIRONMENT_CONFIG_FILE="$environment_config_file" \
	--build-arg SPACK_ENVIRONMENT_NAME="$spack_environment_name" \
	"$NSB_ROOT/spack"

if [[ "$push" == "1" ]]; then
    docker push "$image_tag"
else
    echo "Skipping docker push (--no_push). Image built locally as: $image_tag"
fi
