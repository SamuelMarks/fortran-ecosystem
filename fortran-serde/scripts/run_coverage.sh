#!/usr/bin/env bash
# @file run_coverage.sh
# @brief Builds coverage-instrumented (`build-cov`) and sanitizer-instrumented
# (`build-asan`) test suites, enforces 100.0% function/line/branch coverage
# across both ISO C89 and all 12 Fortran eras via `gcovr` +
# `generate_undercovered.py`, and verifies zero ASan/UBSan findings.

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

DEP_ARGS=()
if [ -d "$ROOT_DIR/../cdd-c" ]; then
  DEP_ARGS+=("-DFORTRAN_SERDE_CDD_C_DIR=$ROOT_DIR/../cdd-c")
elif [ -d "$ROOT_DIR/build/_deps/cdd_c-src" ]; then
  DEP_ARGS+=("-DFORTRAN_SERDE_CDD_C_DIR=$ROOT_DIR/build/_deps/cdd_c-src")
fi

if [ -d "$ROOT_DIR/../c-orm" ]; then
  DEP_ARGS+=("-DFORTRAN_SERDE_C_ORM_DIR=$ROOT_DIR/../c-orm")
elif [ -d "$ROOT_DIR/build/_deps/c_orm-src" ]; then
  DEP_ARGS+=("-DFORTRAN_SERDE_C_ORM_DIR=$ROOT_DIR/build/_deps/c_orm-src")
fi

GEN_ARGS=()
if command -v ninja >/dev/null 2>&1; then
  GEN_ARGS+=("-G" "Ninja")
fi

echo "==> [1/3] Configuring & running coverage build (build-cov)..."
find build-cov -name "*.gcda" -delete 2>/dev/null || true
cmake -S . -B build-cov \
  ${GEN_ARGS[@]+"${GEN_ARGS[@]}"} \
  -DFORTRAN_SERDE_ENABLE_COVERAGE=ON \
  -DFORTRAN_SERDE_BUILD_TESTS=ON \
  -DFORTRAN_SERDE_BUILD_EXAMPLES=ON \
  ${DEP_ARGS[@]+"${DEP_ARGS[@]}"}
cmake --build build-cov -j4
ctest --test-dir build-cov --output-on-failure -j4

echo "==> [2/3] Enforcing 100.0% C89 & 12-era Fortran function, line, and branch coverage..."
python3 scripts/generate_undercovered.py --check --cov-dir build-cov --detail

GCOV_BIN="$(python3 -c 'import scripts.generate_undercovered as g; print(g.get_gcov_executable("build-cov"))')"
GCOVR_EXTRA=()
if gcovr --help 2>&1 | grep -q -- "--gcov-ignore-errors"; then
  GCOVR_EXTRA+=("--gcov-ignore-errors=all")
fi

gcovr \
  --gcov-executable "$GCOV_BIN" \
  -r "$ROOT_DIR" \
  ${GCOVR_EXTRA[@]+"${GCOVR_EXTRA[@]}"} \
  --gcov-ignore-parse-errors=all \
  --exclude-unreachable-branches \
  --exclude-throw-branches \
  --filter 'src/.*\.c' \
  --fail-under-function 100 \
  --fail-under-line 100 \
  --fail-under-branch 100 \
  build-cov

if find build-cov/fortran -name "*.gcno" 2>/dev/null | grep -q .; then
  FGCOV_BIN="$(python3 -c 'import scripts.generate_undercovered as g; print(g.get_fortran_gcov_executable("build-cov"))')"
  F_NONBR="$(python3 -c 'import scripts.generate_undercovered as g; print(g.FORTRAN_NONBRANCH_PATTERN)')"
  FGCOVR_EXTRA=()
  if gcovr --help 2>&1 | grep -Eq -- '(^|[[:space:]])--exclude-function([[:space:]=]|$)'; then
    if gcovr --help 2>&1 | grep -q -- "--include-internal-functions"; then
      FGCOVR_EXTRA+=("--include-internal-functions")
    fi
    FGCOVR_EXTRA+=("--exclude-function" '/.*__(copy|vtab|final)_.*')
  fi
  if gcovr --help 2>&1 | grep -q -- "--exclude-function-lines"; then
    FGCOVR_EXTRA+=("--exclude-function-lines")
  fi
  gcovr \
    --gcov-executable "$FGCOV_BIN" \
    -r "$ROOT_DIR" \
    ${GCOVR_EXTRA[@]+"${GCOVR_EXTRA[@]}"} \
    ${FGCOVR_EXTRA[@]+"${FGCOVR_EXTRA[@]}"} \
    --gcov-ignore-parse-errors=all \
    --exclude-lines-by-pattern '^\s*END\s+MODULE\b' \
    --exclude-unreachable-branches \
    --exclude-throw-branches \
    --exclude-branches-by-pattern "$F_NONBR" \
    --filter '(fortran|generated)/.*' \
    --fail-under-function 100 \
    --fail-under-line 100 \
    --fail-under-branch 100 \
    build-cov/fortran
fi

echo "==> [3/3] Building & running AddressSanitizer + UndefinedBehaviorSanitizer C89 suites (build-asan)..."
cmake -S . -B build-asan \
  ${GEN_ARGS[@]+"${GEN_ARGS[@]}"} \
  -DFORTRAN_SERDE_ENABLE_ASAN=ON \
  -DFORTRAN_SERDE_BUILD_TESTS=ON \
  -DFORTRAN_SERDE_BUILD_EXAMPLES=OFF \
  ${DEP_ARGS[@]+"${DEP_ARGS[@]}"}

C_TESTS=(
  test_abi_errors_handles_strings
  test_pillar1_json
  test_pillar2_struct_json
  test_pillar3_enum_str
  test_pillar4_sql_serde
  test_legacy_f77_cfi_entries
  test_oom_fault_injection
)
cmake --build build-asan --target "${C_TESTS[@]}" -j4

if [ "$(uname -s)" = "Darwin" ]; then
  export ASAN_OPTIONS="detect_leaks=0:abort_on_error=1"
else
  export ASAN_OPTIONS="detect_leaks=1:abort_on_error=1"
fi
export UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=1"

for t in "${C_TESTS[@]}"; do
  "./build-asan/tests/$t"
done

echo "OK: 100.0% coverage (function/line/branch) + ASan/UBSan verification passed."
