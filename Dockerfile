# Reproducible environment for the libxml2 configuration experiments.
#
# Build:  docker build -t ens491-libxml2 .
# Run:    docker run --rm -it -v "$PWD:/work" ens491-libxml2
#
# The image contains everything that is NOT stored in git:
#   /opt/libxml2-2.15.4   pinned libxml2 2.15.4 source (GitHub mirror of GNOME/libxml2,
#                         tag v2.15.4, commit 96498992), with ./configure generated
#   gcovr 8.3             coverage tool, same version as in the SQLite study
# The repository is mounted at /work. Builds and test runs happen inside the
# container's own filesystem (/home/tester/ens491-work), never on the bind mount.

FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential autoconf automake libtool pkg-config \
        ca-certificates curl git \
        zlib1g-dev \
        python3 python3-venv \
    && rm -rf /var/lib/apt/lists/*

RUN python3 -m venv /opt/coverage-env \
    && /opt/coverage-env/bin/pip install --no-cache-dir "gcovr==8.3"
ENV PATH="/opt/coverage-env/bin:${PATH}"

# Pinned libxml2 source. The git tag has no ./configure, so it is generated once here.
ARG LIBXML2_TAG=v2.15.4
ARG LIBXML2_COMMIT=96498992efa48d52b0e8b83058bd88dbdaf153c1
RUN git clone --depth 1 --branch ${LIBXML2_TAG} https://github.com/GNOME/libxml2.git /opt/libxml2-2.15.4 \
    && test "$(git -C /opt/libxml2-2.15.4 rev-parse HEAD)" = "${LIBXML2_COMMIT}" \
    && cd /opt/libxml2-2.15.4 && autoreconf -fi \
    && rm -rf .git

RUN useradd --create-home --shell /bin/bash tester \
    && chmod -R a+rX /opt/libxml2-2.15.4
USER tester
WORKDIR /work
CMD ["bash"]
