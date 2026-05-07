#!/bin/bash
set -e

: "${NSB_ROOT:?NSB_ROOT must be set (e.g. export NSB_ROOT=/path/to/Numerical-Sandbox)}"

image_tag="ghcr.io/hctorres/numerical-sandbox:ubuntu-apt"

docker buildx build \
	--progress=plain \
	--file "$NSB_ROOT/Dockerfile.ubuntu-apt" \
	--tag "$image_tag" \
	"$NSB_ROOT"

docker push "$image_tag"
