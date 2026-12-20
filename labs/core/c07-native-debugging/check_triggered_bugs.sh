#!/usr/bin/env bash
# ==============================================================================
# check_triggered_bugs.sh - Verify c07 seeded bugs actually fail when --trigger is passed
# ==============================================================================
# Usage: bash check_triggered_bugs.sh <build-dir>
# Expected build-dir: ASan/UBSan build containing uaf_target, dangling_callback_target, deadlock_target
# ==============================================================================

set -u

BUILD_DIR="${1:-build/asan-ubsan}"
FAILED=0

if [[ ! -x "$BUILD_DIR/uaf_target" || ! -x "$BUILD_DIR/dangling_callback_target" || ! -x "$BUILD_DIR/deadlock_target" ]]; then
  echo "Error: expected executables not found in '$BUILD_DIR'."
  exit 1
fi

# 1. uaf_target --trigger must fail non-zero and report heap-use-after-free
OUT_UAF="$("$BUILD_DIR/uaf_target" --trigger 2>&1)"
RC_UAF=$?
if [[ $RC_UAF -ne 0 ]] && grep -q "heap-use-after-free" <<< "$OUT_UAF"; then
  echo "[PASS] uaf_target --trigger reported heap-use-after-free (rc=$RC_UAF)"
else
  echo "[FAIL] uaf_target --trigger did not trigger expected ASan UAF (rc=$RC_UAF)"
  echo "$OUT_UAF"
  FAILED=1
fi

# 2. dangling_callback_target --trigger must fail non-zero with UAF or SEGV
OUT_CB="$("$BUILD_DIR/dangling_callback_target" --trigger 2>&1)"
RC_CB=$?
if [[ $RC_CB -ne 0 ]] && grep -qE "heap-use-after-free|SEGV|AddressSanitizer" <<< "$OUT_CB"; then
  echo "[PASS] dangling_callback_target --trigger crashed as expected (rc=$RC_CB)"
else
  echo "[FAIL] dangling_callback_target --trigger did not trigger expected crash (rc=$RC_CB)"
  echo "$OUT_CB"
  FAILED=1
fi

# 3. deadlock_target --trigger must hang until timeout (rc=124)
if command -v timeout >/dev/null 2>&1; then
  timeout 2s "$BUILD_DIR/deadlock_target" --trigger >/dev/null 2>&1
  RC_DL=$?
  if [[ $RC_DL -eq 124 ]]; then
    echo "[PASS] deadlock_target --trigger timed out as expected (rc=124)"
  else
    echo "[FAIL] deadlock_target --trigger exited instead of deadlocking (rc=$RC_DL)"
    FAILED=1
  fi
else
  echo "[SKIP] 'timeout' command not found; skipping deadlock_target hang check."
fi

exit $FAILED
