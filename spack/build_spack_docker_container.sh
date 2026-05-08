#!/bin/bash
set -e

: "${NSB_ROOT:?NSB_ROOT must be set (e.g. export NSB_ROOT=/path/to/Numerical-Sandbox)}"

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

docker push "$image_tag"
