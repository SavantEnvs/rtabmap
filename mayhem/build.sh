#!/usr/bin/env bash
# mayhem/build.sh — build rtabmap_core (ASan+UBSan+SanCov) + libFuzzer harnesses, and the
# upstream gtest suite (test_corelib) with normal flags. Idempotent, offline (apt deps only).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS
cd "$SRC"

# Core library only: no Qt/GUI/app/tools, no optional SLAM backends or camera SDKs.
COMMON_OPTS=(
  -DBUILD_APP=OFF -DBUILD_TOOLS=OFF -DBUILD_EXAMPLES=OFF -DBUILD_PERF_TESTS=OFF
  -DBUILD_DOCUMENTATION=OFF -DUSE_SYSTEM_GTEST=ON -DWITH_QT=OFF -DWITH_PDAL=OFF
  -DWITH_OPENMP=OFF -DWITH_FREENECT=OFF -DWITH_FREENECT2=OFF -DWITH_K4W2=OFF -DWITH_K4A=OFF
  -DWITH_EINSTAR=OFF -DWITH_OPENNI=OFF -DWITH_OPENNI2=OFF -DWITH_DC1394=OFF -DWITH_G2O=OFF
  -DWITH_GTSAM=OFF -DWITH_MRPT=OFF -DWITH_POINTMATCHER=OFF -DWITH_FLYCAPTURE2=OFF -DWITH_ZED=OFF
  -DWITH_ZEDOC=OFF -DWITH_REALSENSE=OFF -DWITH_REALSENSE_SLAM=OFF -DWITH_REALSENSE2=OFF
  -DWITH_MYNTEYE=OFF -DWITH_OCTOMAP=OFF -DWITH_OPENGV=OFF -DWITH_FASTCV=OFF
)

# 1) Sanitized + coverage-instrumented rtabmap_utilite / rtabmap_core (shared libs).
# UBSan relaxations (ASan and the rest of UBSan stay halting): rtabmap reads ints straight out of
# byte blobs (Compression.cpp uncompressData trailer, CameraModel/StereoCameraModel::deserialize
# headers) and the RVL codec shifts a negative int (rvl_codec.cpp DecodeVLE); both fire on VALID
# blobs produced by rtabmap's own compressData()/compressImage(".rvl"), so they would flood every run.
UBSAN_RELAX="-fno-sanitize=alignment,shift-base"
FUZZ_FLAGS="$SANITIZER_FLAGS $UBSAN_RELAX -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
cmake -S . -B build-fuzz -DCMAKE_BUILD_TYPE=None -DBUILD_TESTING=OFF "${COMMON_OPTS[@]}" \
  -DCMAKE_C_FLAGS="$FUZZ_FLAGS -O1" -DCMAKE_CXX_FLAGS="$FUZZ_FLAGS -O1" \
  -DCMAKE_EXE_LINKER_FLAGS="$SANITIZER_FLAGS" -DCMAKE_SHARED_LINKER_FLAGS="$SANITIZER_FLAGS"
cmake --build build-fuzz -j"$MAYHEM_JOBS" --target rtabmap_core

# 2) Harnesses: libFuzzer binary + standalone reproducer each.
LIBDIR="$SRC/build-fuzz/bin"
INC=(-I"$SRC/corelib/include" -I"$SRC/utilite/include" -I"$SRC/build-fuzz/corelib/src/include"
     -I"$SRC/build-fuzz/utilite/src/include" $(pkg-config --cflags opencv4 eigen3)
     -I"$(ls -d /usr/include/pcl-1.* | head -1)")
LIBS=(-L"$LIBDIR" -Wl,-rpath,"$LIBDIR" -lrtabmap_core -lrtabmap_utilite $(pkg-config --libs opencv4) -lz)
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build-fuzz/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build-fuzz/standalone_main.o
for h in mayhem/harnesses/fuzz_*.cpp; do
  n=$(basename "$h" .cpp)
  $CXX -std=c++17 $SANITIZER_FLAGS $UBSAN_RELAX $DEBUG_FLAGS -O1 $LIB_FUZZING_ENGINE "${INC[@]}" "$h" \
    build-fuzz/lsan_off.o "${LIBS[@]}" -o "/mayhem/$n"
  $CXX -std=c++17 $SANITIZER_FLAGS $UBSAN_RELAX $DEBUG_FLAGS -O1 "${INC[@]}" "$h" build-fuzz/standalone_main.o \
    build-fuzz/lsan_off.o "${LIBS[@]}" -o "/mayhem/$n-standalone"
done

# 3) Upstream unit tests (test_corelib) with the project's normal flags, separate tree.
env -u CFLAGS -u CXXFLAGS -u LDFLAGS cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON "${COMMON_OPTS[@]}" \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build build-tests -j"$MAYHEM_JOBS" --target test_corelib
