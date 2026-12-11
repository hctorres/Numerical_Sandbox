FROM ubuntu:26.04

RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates \
        git \
        gnupg \
        bzip2 xz-utils zstd \
        patch \
        python3 \
        gcc-15 g++-15 \
        clang-21 \
    && rm -rf /var/lib/apt/lists/*

ENV CC=/usr/bin/clang-21
ENV CXX=/usr/bin/clang++-21

# Install Spack from develop for the latest package recipes.
ENV SPACK_ROOT=/opt/spack
RUN git clone --depth=1 https://github.com/spack/spack.git ${SPACK_ROOT}

# Register the apt-installed compilers and constrain target=x86_64 so
# binaries run on any CI runner (no AVX-512).
RUN . ${SPACK_ROOT}/share/spack/setup-env.sh \
    && spack compiler find \
    && spack config --scope=site add "packages:all:target:[x86_64]"

ARG SPACK_ENVIRONMENT_CONFIG_FILE=spack.yaml
COPY ${SPACK_ENVIRONMENT_CONFIG_FILE} /${SPACK_ENVIRONMENT_CONFIG_FILE}

ARG SPACK_ENVIRONMENT_NAME=numerical_sandbox
ENV SPACK_ENVIRONMENT_NAME=${SPACK_ENVIRONMENT_NAME}

RUN . ${SPACK_ROOT}/share/spack/setup-env.sh \
    && spack env activate --create --envfile /${SPACK_ENVIRONMENT_CONFIG_FILE} ${SPACK_ENVIRONMENT_NAME} \
    && spack concretize \
    && spack install --fail-fast

# Activation script sources spack and activates the env (puts cmake, ninja,
# gtest, hdf5 on PATH via the env's view). It does not set CC/CXX, since no
# compiler is in the env's view; those come from the ENV lines above.
RUN . ${SPACK_ROOT}/share/spack/setup-env.sh \
    && echo ". ${SPACK_ROOT}/share/spack/setup-env.sh" > /activate.sh \
    && spack env activate --sh ${SPACK_ENVIRONMENT_NAME} >> /activate.sh

RUN { \
      echo '#!/bin/sh' \
      && echo '.' /activate.sh \
      && echo 'exec "$@"'; \
    } > /entrypoint.sh \
&& chmod a+x /entrypoint.sh

ENTRYPOINT [ "/entrypoint.sh" ]
CMD [ "/bin/bash" ]
