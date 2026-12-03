# syntax=docker/dockerfile:1.7
#
# Commit image for rtabmap: rtabmap_utilite + rtabmap_core (no Qt, no sensors), built
# ASan+UBSan by mayhem/build.sh, plus libFuzzer harnesses over its parsers and the
# upstream gtest suite (test_corelib) built with normal flags.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# rtabmap_core's required dependencies (OpenCV, PCL, SQLite3, zlib), plus system GTest so the
# test build never downloads googletest (air-gapped re-run).
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
        cmake make pkg-config libopencv-dev libpcl-dev libsqlite3-dev zlib1g-dev \
        libgtest-dev libeigen3-dev \
 && rm -rf /var/lib/apt/lists/*

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
