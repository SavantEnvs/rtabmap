#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Upstream's gtest suite (test_corelib, built by build.sh with normal flags), restricted to the
# suites covering the code the harnesses fuzz (compression, calibration, parameters, transforms,
# pose/graph I/O, the SQLite DB driver, sensor data, scans, statistics). Tests needing the
# downloaded data/tests/*.db fixtures GTEST_SKIP themselves.
BIN="$SRC/build-tests/bin/test_corelib"
[ -x "$BIN" ] || { echo "test_corelib missing: build.sh did not build it" >&2; emit_ctrf gtest 0 1 0; exit 1; }
FILTER='CompressionTest.*:TransformTest.*:Parameters.*:CameraModelTest.*:StereoCameraModelTest.*:Graph*.*:DBDriverSqlite3Test.*:DBSchemaVersionTest.*:DBDescriptorQuantizationTest.*:StatisticsTest.*:SensorDataTest.*:LaserScanTest.*'
WORK=$(mktemp -d); trap 'rm -rf "$WORK"' EXIT
( cd "$WORK" && "$BIN" --gtest_filter="$FILTER" --gtest_output="json:$WORK/out.json" ) > "$WORK/log" 2>&1
rc=$?
tail -n 30 "$WORK/log"
if [ ! -s "$WORK/out.json" ]; then
  echo "test_corelib produced no report (exit $rc)" >&2; emit_ctrf gtest 0 1 0; exit 1
fi
read -r total failed skipped < <(python3 -I - "$WORK/out.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
tot = fail = skip = 0
for s in d.get("testsuites", []):
    for t in s.get("testsuite", []):
        tot += 1
        if t.get("failures"): fail += 1
        elif t.get("result") == "SKIPPED" or t.get("status") == "NOTRUN": skip += 1
print(tot, fail, skip)
PY
)
passed=$(( total - failed - skipped ))
# A crashed/aborted run that still wrote a partial report is a failure too.
[ "$rc" -ne 0 ] && [ "$failed" -eq 0 ] && failed=1
[ "$total" -gt 0 ] || failed=1
emit_ctrf gtest "$passed" "$failed" "$skipped"
