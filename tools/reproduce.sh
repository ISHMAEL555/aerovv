#!/usr/bin/env bash
# Reproduce every number in the project from a clean clone, in one command:
#
#   ./tools/reproduce.sh
#
# Needs: CMake >= 3.25, a C++17 compiler (GCC), cppcheck, and Python 3 with
# requirements-dev.txt installed (python3 -m pip install -r requirements-dev.txt).
# Set PYTHON to choose the interpreter (default: python3) and CPPCHECK for cppcheck.
# Exits non-zero at the first failing step, including any trace-matrix gap.
set -euo pipefail
cd "$(dirname "$0")/.."
PY="${PYTHON:-python3}"
CPPCHECK="${CPPCHECK:-cppcheck}"

step() { printf '\n=== %s ===\n' "$1"; }

step "Build (default preset)"
cmake --preset default >/dev/null
cmake --build --preset default -j

step "Unit (TC_), model-validation (MV_) and analysis (AN_) tests"
ctest --preset default --output-junit junit.xml --test-output-size-passed 65536

step "Closed-loop tests (TP-001..TP-017)"
rm -f build/closed_loop/metrics.json
"$PY" -m pytest tests/closed_loop -q --junitxml=build/pytest.xml

step "Structural coverage (src/fsw, TC_ tests only)"
cmake --preset coverage >/dev/null
cmake --build --preset coverage -j
find build/coverage-build -name '*.gcda' -delete
ctest --preset coverage
mkdir -p build/coverage
"$PY" -m gcovr -r . build/coverage-build/src/fsw --filter src/fsw --decisions \
  --exclude-unreachable-branches --exclude-throw-branches \
  --html-details build/coverage/index.html --json-summary build/coverage/summary.json \
  --txt build/coverage/summary.txt
cat build/coverage/summary.txt

step "Static analysis (cppcheck)"
"$CPPCHECK" --enable=all --error-exitcode=1 --std=c++17 --language=c++ \
  --suppress=missingIncludeSystem --suppress=unusedFunction --suppress=checkersReport \
  --quiet src/fsw
echo "cppcheck: clean"

step "Trace matrix (fails on any gap)"
"$PY" tools/trace_matrix.py

step "Trace tool self-tests"
"$PY" -m pytest tests/tools -q

step "Attitude/rate consistency study (ER1-11, analysis only)"
"$PY" tools/consistency_study.py

step "Sweeps of actuator tau, slew rate and sensor latency (ER1-07, analysis only)"
"$PY" tools/sweep_study.py

step "Control design (reproduces the gains in src/fsw/config.hpp)"
"$PY" tools/control_design.py

step "Report (generated sections of docs/report.md, figures)"
"$PY" tools/make_report.py

printf '\nAll evidence regenerated. See build/trace/trace_matrix.md, build/coverage/index.html, docs/report.md.\n'
