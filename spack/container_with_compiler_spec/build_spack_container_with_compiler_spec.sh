#!/bin/bash
set -e

: "${NSB_ROOT:?NSB_ROOT must be set (e.g. export NSB_ROOT=/path/to/Numerical-Sandbox)}"

# Compiler choice lives in spack_container.yaml (a top-level spec + require:
# constraints), so the build script no longer parameterizes it. The yaml in this
# directory is the build context's root for the COPY in the Dockerfile.
image_tag="ghcr.io/hctorres/numerical-sandbox:ubuntu_spack_llvm"
environment_config_file="spack_container.yaml"
spack_environment_name="numerical_sandbox"

docker buildx build \
	--progress=plain \
	--file "$NSB_ROOT/spack/container_with_compiler_spec/Dockerfile.ubuntu-spack-compiler-environment" \
	--tag "$image_tag" \
	--build-arg SPACK_ENVIRONMENT_CONFIG_FILE="$environment_config_file" \
	--build-arg SPACK_ENVIRONMENT_NAME="$spack_environment_name" \
	"$NSB_ROOT/spack/container_with_compiler_spec"

#docker push "$image_tag"
