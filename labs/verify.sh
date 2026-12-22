#!/usr/bin/env bash
# ==============================================================================
# verify.sh - Automated Verification Suite for labs/ (Hub-and-Spoke)
# ==============================================================================
# Usage:
#   bash labs/verify.sh                              # Verify all scopes
#   bash labs/verify.sh --dry-run                    # File integrity + bash -n only
#   bash labs/verify.sh --scope core                 # Verify one scope
#   bash labs/verify.sh --scope track-a --dry-run    # Dry-run one scope
#   bash labs/verify.sh --module c02-cpp17-core      # Filter by path substring
#
# Scopes: core | track-a | track-b | track-c | track-d | track-e | electives | all
# ==============================================================================

set -u

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

SCOPE="all"
MODULE_FILTER=""
DRY_RUN=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    --dry-run)
      DRY_RUN=1
      shift
      ;;
    --scope)
      if [[ $# -lt 2 ]]; then
        echo "Missing value for --scope"
        exit 1
      fi
      SCOPE="$2"
      shift 2
      ;;
    --module|--phase)
      if [[ $# -lt 2 ]]; then
        echo "Missing value for $1"
        exit 1
      fi
      MODULE_FILTER="$2"
      shift 2
      ;;
    -h|--help)
      echo "Usage: $0 [--dry-run] [--scope core|track-a|track-b|track-c|track-d|track-e|electives|all] [--module <substr>]"
      exit 0
      ;;
    *)
      echo "Unknown option: $1"
      exit 1
      ;;
  esac
done

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOTAL=0
PASSED=0
FAILED=0
SKIPPED=0

log_pass() {
  echo -e "  [${GREEN}PASS${NC}] $1"
  PASSED=$((PASSED + 1))
  TOTAL=$((TOTAL + 1))
}

log_fail() {
  echo -e "  [${RED}FAIL${NC}] $1: $2"
  FAILED=$((FAILED + 1))
  TOTAL=$((TOTAL + 1))
}

log_skip() {
  echo -e "  [${YELLOW}SKIP${NC}] $1"
  SKIPPED=$((SKIPPED + 1))
}

log_info() {
  echo -e "${BLUE}==>${NC} $1"
}

check_file_exists() {
  local file="$1"
  if [[ -f "$SCRIPT_DIR/$file" ]]; then
    log_pass "File exists: $file"
  else
    log_fail "Missing file" "$file"
  fi
}

scope_matches() {
  local path="$1"
  if [[ "$SCOPE" == "all" ]]; then
    return 0
  fi
  case "$SCOPE" in
    core)      [[ "$path" == core/* ]] ;;
    track-a)   [[ "$path" == tracks/track-a-framework-middleware/* ]] ;;
    track-b)   [[ "$path" == tracks/track-b-hmi-systemui/* ]] ;;
    track-c)   [[ "$path" == tracks/track-c-bsp-kernel/* ]] ;;
    track-d)   [[ "$path" == tracks/track-d-multimedia-audio/* ]] ;;
    track-e)   [[ "$path" == tracks/track-e-build-hardening/* ]] ;;
    electives) [[ "$path" == electives/* ]] ;;
    *)
      echo "Unknown scope: $SCOPE"
      exit 1
      ;;
  esac
}

echo "=============================================================================="
echo " The-AOSP-Project - Hub-and-Spoke Workspace Verification (scope: $SCOPE)"
if [[ $DRY_RUN -eq 1 ]]; then
  echo -e " ${YELLOW}[DRY-RUN]${NC} File existence + bash -n only; compilers, Python & contract checks skipped."
fi
echo "=============================================================================="

# 1. Structural Verification
log_info "Step 1: Checking directory structure and critical files..."

MODULES=(
  "README.md"
  "core/README.md"
  "core/c00-cpp-onramp/CMakeLists.txt"
  "core/c00-cpp-onramp/CMakePresets.json"
  "core/c00-cpp-onramp/README.md"
  "core/c00-cpp-onramp/src/01_stack_heap_raii.cpp"
  "core/c00-cpp-onramp/src/02_pointers_refs_const.cpp"
  "core/c00-cpp-onramp/src/03_smart_pointers.cpp"
  "core/c00-cpp-onramp/src/04_mutex_and_cv.cpp"
  "core/c00-cpp-onramp/src/05_no_exceptions_result.cpp"
  "core/c01-env-and-cuttlefish/verify_env.sh"
  "core/c02-cpp17-core/CMakeLists.txt"
  "core/c02-cpp17-core/CMakePresets.json"
  "core/c02-cpp17-core/Android.bp"
  "core/c02-cpp17-core/include/ring_buffer.hpp"
  "core/c02-cpp17-core/include/listener_registry.hpp"
  "core/c02-cpp17-core/tests/test_ring_buffer.cpp"
  "core/c02-cpp17-core/tests/test_listener_registry.cpp"
  "core/c03-ipc-and-binder/README.md"
  "core/c03-ipc-and-binder/Android.bp"
  "core/c03-ipc-and-binder/Makefile"
  "core/c03-ipc-and-binder/shm_producer.c"
  "core/c03-ipc-and-binder/shm_consumer.c"
  "core/c03-ipc-and-binder/binder_parcel_demo.cpp"
  "core/c04-soong-and-build/README.md"
  "core/c04-soong-and-build/Android.bp"
  "core/c04-soong-and-build/include/telemetry_math.hpp"
  "core/c04-soong-and-build/src/telemetry_math.cpp"
  "core/c04-soong-and-build/src/main.cpp"
  "core/c05-init-native-daemon/README.md"
  "core/c05-init-native-daemon/Android.bp"
  "core/c05-init-native-daemon/my_daemon.rc"
  "core/c05-init-native-daemon/src/main.cpp"
  "core/c05-init-native-daemon/binder_daemon/main.cpp"
  "core/c06-selinux-essentials/README.md"
  "core/c06-selinux-essentials/coredomain_daemon/my_daemon.te"
  "core/c06-selinux-essentials/coredomain_daemon/file_contexts"
  "core/c06-selinux-essentials/public/hal_cabinsense.te"
  "core/c06-selinux-essentials/public/service.te"
  "core/c06-selinux-essentials/private/carservice_app.te"
  "core/c06-selinux-essentials/private/service_contexts"
  "core/c06-selinux-essentials/vendor_hal/hal_cabinsense_default.te"
  "core/c06-selinux-essentials/vendor_hal/service_contexts"
  "core/c06-selinux-essentials/vendor_hal/file_contexts"
  "core/c07-native-debugging/README.md"
  "core/c07-native-debugging/CMakeLists.txt"
  "core/c07-native-debugging/CMakePresets.json"
  "core/c07-native-debugging/Makefile"
  "core/c07-native-debugging/check_triggered_bugs.sh"
  "core/c07-native-debugging/src/uaf_target.cpp"
  "core/c07-native-debugging/src/uaf_fixed.cpp"
  "core/c07-native-debugging/src/deadlock_target.cpp"
  "core/c07-native-debugging/src/deadlock_fixed.cpp"
  "core/c07-native-debugging/src/dangling_callback_target.cpp"
  "core/c07-native-debugging/src/dangling_callback_fixed.cpp"
  "tracks/track-a-framework-middleware/README.md"
  "tracks/track-a-framework-middleware/ADR-001-cabinsense.md"
  "tracks/track-a-framework-middleware/host-core/README.md"
  "tracks/track-a-framework-middleware/host-core/CMakeLists.txt"
  "tracks/track-a-framework-middleware/host-core/CMakePresets.json"
  "tracks/track-a-framework-middleware/host-core/Android.bp"
  "tracks/track-a-framework-middleware/host-core/include/vhal_property_ids.hpp"
  "tracks/track-a-framework-middleware/host-core/include/cabinsense_engine.hpp"
  "tracks/track-a-framework-middleware/host-core/tests/test_cabinsense_engine.cpp"
  "tracks/track-a-framework-middleware/01-aidl-hal/README.md"
  "tracks/track-a-framework-middleware/01-aidl-hal/Android.bp"
  "tracks/track-a-framework-middleware/01-aidl-hal/android.hardware.cabinsense-service.rc"
  "tracks/track-a-framework-middleware/01-aidl-hal/android.hardware.cabinsense-service.xml"
  "tracks/track-a-framework-middleware/01-aidl-hal/aidl/android/hardware/cabinsense/ICabinSense.aidl"
  "tracks/track-a-framework-middleware/01-aidl-hal/aidl/android/hardware/cabinsense/ICabinSenseCallback.aidl"
  "tracks/track-a-framework-middleware/01-aidl-hal/src/CabinSense.hpp"
  "tracks/track-a-framework-middleware/01-aidl-hal/src/CabinSense.cpp"
  "tracks/track-a-framework-middleware/01-aidl-hal/src/main.cpp"
  "tracks/track-a-framework-middleware/01-aidl-hal/tests/cabinsense_hal_test.cpp"
  "tracks/track-a-framework-middleware/02-jni-bridge/README.md"
  "tracks/track-a-framework-middleware/02-jni-bridge/Android.bp"
  "tracks/track-a-framework-middleware/02-jni-bridge/src/cabinsense_jni.cpp"
  "tracks/track-a-framework-middleware/02-jni-bridge/java/com/android/server/cabinsense/CabinSenseNativeBridge.java"
  "tracks/track-a-framework-middleware/03-aaos-vhal/README.md"
  "tracks/track-a-framework-middleware/03-aaos-vhal/Android.bp"
  "tracks/track-a-framework-middleware/03-aaos-vhal/vhalconfig/CabinSenseProperties.json"
  "tracks/track-a-framework-middleware/04-car-service/README.md"
  "tracks/track-a-framework-middleware/04-car-service/Android.bp"
  "tracks/track-a-framework-middleware/04-car-service/aidl/android/os/ICabinSenseManager.aidl"
  "tracks/track-a-framework-middleware/04-car-service/java/com/android/server/cabinsense/CabinSenseService.java"
  "tracks/track-a-framework-middleware/04-car-service/host-tests/CabinSenseServiceHostTest.java"
  "tracks/track-b-hmi-systemui/README.md"
  "tracks/track-b-hmi-systemui/01-hmi-app/Android.bp"
  "tracks/track-b-hmi-systemui/01-hmi-app/AndroidManifest.xml"
  "tracks/track-b-hmi-systemui/01-hmi-app/src/com/example/cabinsense/hmi/CabinSenseActivity.java"
  "tracks/track-b-hmi-systemui/01-hmi-app/res/layout/activity_cabinsense.xml"
  "tracks/track-b-hmi-systemui/01-hmi-app/res/values/strings.xml"
  "tracks/track-b-hmi-systemui/01-hmi-app/res/values/colors.xml"
  "tracks/track-b-hmi-systemui/02-rro-theme/Android.bp"
  "tracks/track-b-hmi-systemui/02-rro-theme/AndroidManifest.xml"
  "tracks/track-b-hmi-systemui/02-rro-theme/res/values/colors.xml"
  "tracks/track-b-hmi-systemui/02-rro-theme/res/values/strings.xml"
  "tracks/track-b-hmi-systemui/03-scalable-ui/README.md"
  "tracks/track-c-bsp-kernel/01-abi-probe/Makefile"
  "tracks/track-c-bsp-kernel/01-abi-probe/abi_probe.c"
  "tracks/track-c-bsp-kernel/02-gki/verify_gki.sh"
  "tracks/track-c-bsp-kernel/02-gki/gki_abi_checker.py"
  "tracks/track-c-bsp-kernel/03-kmod/Kbuild"
  "tracks/track-c-bsp-kernel/03-kmod/Makefile"
  "tracks/track-c-bsp-kernel/03-kmod/hello_kmod.c"
  "tracks/track-c-bsp-kernel/04-driver/Makefile"
  "tracks/track-c-bsp-kernel/04-driver/gpio_sensor_driver.c"
  "tracks/track-c-bsp-kernel/05-image-analysis/unpack_images.sh"
  "tracks/track-c-bsp-kernel/06-board-bringup/device.mk"
  "tracks/track-c-bsp-kernel/06-board-bringup/BoardConfig.mk"
  "tracks/track-d-multimedia-audio/README.md"
  "tracks/track-e-build-hardening/01-hardening/Android.bp"
  "tracks/track-e-build-hardening/01-hardening/src/sandbox_test.cpp"
  "tracks/track-e-build-hardening/02-patch-series/commit-template.txt"
  "tracks/track-e-build-hardening/02-patch-series/setup-git-hooks.sh"
  "electives/rust-in-aosp/Android.bp"
  "electives/rust-in-aosp/Cargo.toml"
  "electives/rust-in-aosp/src/main.rs"
  "electives/sdv-core-multi-vm/README.md"
)

for m in "${MODULES[@]}"; do
  if [[ "$m" == "README.md" && "$SCOPE" != "all" ]]; then
    continue
  fi
  if [[ "$m" != "README.md" ]] && ! scope_matches "$m"; then
    continue
  fi
  if [[ -n "$MODULE_FILTER" && "$m" != *"$MODULE_FILTER"* ]]; then
    continue
  fi
  check_file_exists "$m"
done

# 2. Shell Syntax Check (bash -n) on all .sh scripts in scope
log_info "Step 2: Checking bash syntax (bash -n)..."
SH_SCRIPTS=(
  "verify.sh"
  "core/c01-env-and-cuttlefish/verify_env.sh"
  "core/c07-native-debugging/check_triggered_bugs.sh"
  "tracks/track-c-bsp-kernel/02-gki/verify_gki.sh"
  "tracks/track-c-bsp-kernel/05-image-analysis/unpack_images.sh"
  "tracks/track-e-build-hardening/02-patch-series/setup-git-hooks.sh"
)

for s in "${SH_SCRIPTS[@]}"; do
  if [[ "$s" != "verify.sh" ]] && ! scope_matches "$s"; then
    continue
  fi
  if [[ -n "$MODULE_FILTER" && "$s" != *"$MODULE_FILTER"* ]]; then
    continue
  fi
  if [[ -f "$SCRIPT_DIR/$s" ]]; then
    if SYNTAX_ERR="$(bash -n "$SCRIPT_DIR/$s" 2>&1)"; then
      log_pass "bash -n OK: $s"
    else
      log_fail "bash -n failed ($s)" "$SYNTAX_ERR"
    fi
  fi
done

# 3. Native Compilation & Python Syntax Checks (skipped in --dry-run)
if [[ $DRY_RUN -eq 0 ]]; then
  log_info "Step 3: Checking compilers and Python syntax..."

  # C compiler check for Track C 01-abi-probe
  if scope_matches "tracks/track-c-bsp-kernel/01-abi-probe/abi_probe.c" && \
     [[ -z "$MODULE_FILTER" || "01-abi-probe" == *"$MODULE_FILTER"* ]]; then
    if command -v gcc >/dev/null 2>&1 || command -v clang >/dev/null 2>&1; then
      CC="$(command -v clang || command -v gcc)"
      echo "  Found C compiler: $CC"
      COMPILE_OUT="$(mktemp)"
      if "$CC" -Wall -Wextra -Werror -std=gnu11 "$SCRIPT_DIR/tracks/track-c-bsp-kernel/01-abi-probe/abi_probe.c" -o "$COMPILE_OUT" 2>&1; then
        log_pass "01-abi-probe compiled cleanly (-Wall -Wextra -Werror -std=gnu11)"
      else
        log_fail "01-abi-probe" "Compilation failed"
      fi
      rm -f "$COMPILE_OUT"
    else
      log_skip "No C compiler (gcc/clang) found. Skipping 01-abi-probe compile."
    fi
  fi

  # Python syntax check for Track C 02-gki (skip broken WindowsApps python3 stub)
  if scope_matches "tracks/track-c-bsp-kernel/02-gki/gki_abi_checker.py" && \
     [[ -z "$MODULE_FILTER" || "02-gki" == *"$MODULE_FILTER"* ]]; then
    PY=""
    for candidate in python3 python; do
      if command -v "$candidate" >/dev/null 2>&1 && "$candidate" --version >/dev/null 2>&1; then
        PY="$candidate"
        break
      fi
    done
    if [[ -n "$PY" ]]; then
      if "$PY" -B -c "import ast, sys; ast.parse(open(sys.argv[1], encoding='utf-8').read())" "$SCRIPT_DIR/tracks/track-c-bsp-kernel/02-gki/gki_abi_checker.py" 2>/dev/null; then
        log_pass "02-gki Python syntax valid ($PY)"
      else
        log_fail "02-gki" "Python syntax error"
      fi
      if "$PY" -B "$SCRIPT_DIR/tracks/track-c-bsp-kernel/02-gki/gki_abi_checker.py" --self-test >/dev/null 2>&1; then
        log_pass "02-gki gki_abi_checker.py --self-test passed (real CRC diffs + empty baseline check)"
      else
        log_fail "02-gki" "gki_abi_checker.py --self-test failed"
      fi
      # Confirm empty baseline exits non-zero (code 2)
      EMPTY_BASE="$(mktemp)"
      CAND_SYMV="$(mktemp)"
      echo "0x12345678	kmalloc	vmlinux	EXPORT_SYMBOL" > "$CAND_SYMV"
      "$PY" -B "$SCRIPT_DIR/tracks/track-c-bsp-kernel/02-gki/gki_abi_checker.py" "$EMPTY_BASE" "$CAND_SYMV" >/dev/null 2>&1
      EMPTY_RC=$?
      rm -f "$EMPTY_BASE" "$CAND_SYMV"
      if [[ $EMPTY_RC -ne 0 ]]; then
        log_pass "02-gki gki_abi_checker.py rejects empty baseline (exit $EMPTY_RC)"
      else
        log_fail "02-gki" "gki_abi_checker.py passed an empty baseline"
      fi
    else
      log_skip "No working Python interpreter found. Skipping 02-gki syntax check."
    fi
  fi

  # Step 4: Real static / contract checks across Android.bp, XML, JSON, SELinux, and HAL
  if [[ "$SCOPE" == "all" ]]; then
    log_info "Step 4: Running Android.bp, XML, JSON, SELinux, and HAL contract checks..."

    # Reject '..' path segments in Android.bp local_include_dirs/export_include_dirs (full block parsing)
    PY_CHECK=""
    for candidate in python3 python; do
      if command -v "$candidate" >/dev/null 2>&1 && "$candidate" --version >/dev/null 2>&1; then
        PY_CHECK="$candidate"
        break
      fi
    done
    if [[ -n "$PY_CHECK" ]]; then
      if "$PY_CHECK" -B -c "
import pathlib, re, sys
root = pathlib.Path(sys.argv[1])
bad = []
for bp in sorted(root.rglob('Android.bp')):
    if 'build' in bp.parts:
        continue
    text = bp.read_text(encoding='utf-8')
    # Strip /* ... */ and // ... comments while keeping line numbers readable
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    for m in re.finditer(r'\b(local_include_dirs|export_include_dirs)\s*:\s*\[([^\]]*)\]', text, flags=re.S):
        prop, body = m.group(1), m.group(2)
        for entry in re.findall(r'\"([^\"]*)\"', body):
            if entry == '..' or '..' in pathlib.PurePosixPath(entry).parts:
                bad.append(f'{bp}: {prop} contains forbidden parent path \"{entry}\"')
if bad:
    print('\n'.join(bad), file=sys.stderr)
    sys.exit(1)
" "$SCRIPT_DIR"; then
        log_pass "Soong Android.bp: no forbidden '..' include paths (full block parse)"
      else
        log_fail "Soong Android.bp" "Found forbidden '..' path in include_dirs"
      fi
    else
      log_skip "No working Python interpreter found. Skipping Android.bp block parse check."
    fi

    # Parse all XML and JSON lab assets with Python (excluding build/ dirs)
    PY_CHECK=""
    for candidate in python3 python; do
      if command -v "$candidate" >/dev/null 2>&1 && "$candidate" --version >/dev/null 2>&1; then
        PY_CHECK="$candidate"
        break
      fi
    done
    if [[ -n "$PY_CHECK" ]]; then
      if "$PY_CHECK" -B -c "
import pathlib, json, sys, xml.etree.ElementTree as ET
root = pathlib.Path(sys.argv[1])
for p in root.rglob('*.xml'):
    if 'build' in p.parts:
        continue
    ET.parse(p)
for p in root.rglob('*.json'):
    if 'build' in p.parts:
        continue
    json.load(open(p, encoding='utf-8'))
" "$SCRIPT_DIR" 2>/dev/null; then
        log_pass "All lab XML and JSON files parse cleanly"
      else
        log_fail "XML/JSON parse" "One or more lab XML/JSON files failed to parse"
      fi
    else
      log_skip "No working Python interpreter found. Skipping XML/JSON parse checks."
    fi

    # Verify SELinux public/private/vendor declarations are uncommented and valid
    if grep -qE '^[[:space:]]*hal_attribute\(cabinsense\)' "$SCRIPT_DIR/core/c06-selinux-essentials/public/hal_cabinsense.te" && \
       grep -qE '^[[:space:]]*type[[:space:]]+hal_cabinsense_service' "$SCRIPT_DIR/core/c06-selinux-essentials/public/hal_cabinsense.te" && \
       grep -qE '^[[:space:]]*type[[:space:]]+cabinsense_service,[[:space:]]*service_manager_type;' "$SCRIPT_DIR/core/c06-selinux-essentials/public/service.te" && \
       ! grep -vE '^[[:space:]]*#' "$SCRIPT_DIR/core/c06-selinux-essentials/public/service.te" | grep -q 'system_server_service' && \
       grep -qE '^[[:space:]]*hal_client_domain\(' "$SCRIPT_DIR/core/c06-selinux-essentials/private/carservice_app.te" && \
       grep -qE '^[[:space:]]*add_service\(carservice_app,[[:space:]]*cabinsense_service\)' "$SCRIPT_DIR/core/c06-selinux-essentials/private/carservice_app.te" && \
       grep -qE '^[[:space:]]*cabinsense[[:space:]]+u:object_r:cabinsense_service:s0' "$SCRIPT_DIR/core/c06-selinux-essentials/private/service_contexts"; then
      log_pass "SELinux split: public types, CarService add_service (no system_server_service), and service_contexts active"
    else
      log_fail "SELinux split" "Missing/invalid HAL or CarService SELinux declaration"
    fi

    # Compile-check portable C/C++ lab binaries (c03, c04, track-e)
    if command -v clang++ >/dev/null 2>&1 || command -v g++ >/dev/null 2>&1; then
      CXX="$(command -v clang++ || command -v g++)"
      OBJ_OUT="$(mktemp --suffix=.o)"
      if "$CXX" -Wall -Wextra -Werror -std=c++17 -I"$SCRIPT_DIR/core/c04-soong-and-build/include" \
          -c "$SCRIPT_DIR/core/c04-soong-and-build/src/telemetry_math.cpp" -o "$OBJ_OUT" 2>&1; then
        log_pass "c04-soong-and-build telemetry_math.cpp compiled cleanly (-Wall -Wextra -Werror -std=c++17)"
      else
        log_fail "c04-soong-and-build" "telemetry_math.cpp compilation failed"
      fi
      rm -f "$OBJ_OUT"
    else
      log_skip "No C++ compiler (clang++/g++) found. Skipping c04 telemetry_math.cpp compile check."
    fi

    # Verify AAOS HMI marks distractionOptimized=true and ships privapp allowlist XML
    if grep -A 2 'android:name="distractionOptimized"' "$SCRIPT_DIR/tracks/track-b-hmi-systemui/01-hmi-app/AndroidManifest.xml" | grep -q 'android:value="true"' && \
       [[ -f "$SCRIPT_DIR/tracks/track-b-hmi-systemui/01-hmi-app/privapp-permissions-cabinsense.xml" ]]; then
      log_pass "Track B HMI: distractionOptimized=true and privapp-permissions allowlist XML present"
    else
      log_fail "Track B HMI" "Missing distractionOptimized=true or privapp-permissions-cabinsense.xml"
    fi

    # Verify CabinSense.cpp does not manually delete cookie after linkToDeath failure
    HAL_CPP="$SCRIPT_DIR/tracks/track-a-framework-middleware/01-aidl-hal/src/CabinSense.cpp"
    if [[ ! -f "$HAL_CPP" ]]; then
      log_fail "HAL double-free" "Missing CabinSense.cpp"
    elif awk '/AIBinder_linkToDeath/,/m_callbacks\.push_back/' "$HAL_CPP" | grep -qE '^[[:space:]]*delete[[:space:]]+cookie;'; then
      log_fail "HAL double-free" "CabinSense.cpp still deletes cookie after AIBinder_linkToDeath error"
    else
      log_pass "HAL death cookie: no manual delete on AIBinder_linkToDeath error"
    fi

    # Verify CabinSense.cpp retains callback shared_ptr through AIBinder_unlinkToDeath
    if [[ -f "$HAL_CPP" ]] && grep -q 'callback_to_unlink = std::move(it->callback);' "$HAL_CPP"; then
      log_pass "HAL unregisterCallback: retains callback shared_ptr through unlinkToDeath"
    else
      log_fail "HAL unregisterCallback" "callback shared_ptr may drop before AIBinder_unlinkToDeath"
    fi

    # Verify cabinsense_jni.cpp serializes worker thread lifecycle
    JNI_CPP="$SCRIPT_DIR/tracks/track-a-framework-middleware/02-jni-bridge/src/cabinsense_jni.cpp"
    if [[ -f "$JNI_CPP" ]] && grep -q 'g_worker_lifecycle_mutex' "$JNI_CPP"; then
      log_pass "JNI bridge: worker thread launch/join serialized with g_worker_lifecycle_mutex"
    else
      log_fail "JNI bridge" "Missing g_worker_lifecycle_mutex protecting g_worker"
    fi

    # Verify hardening target no longer uses broken __has_feature(cfi) in code
    HARDEN_CPP="$SCRIPT_DIR/tracks/track-e-build-hardening/01-hardening/src/sandbox_test.cpp"
    if [[ ! -f "$HARDEN_CPP" ]]; then
      log_fail "Track E CFI" "Missing sandbox_test.cpp"
    elif grep -vE '^[[:space:]]*//' "$HARDEN_CPP" | grep -q '__has_feature(cfi)'; then
      log_fail "Track E CFI" "sandbox_test.cpp still uses broken __has_feature(cfi)"
    else
      log_pass "Track E CFI: does not rely on broken __has_feature(cfi)"
    fi
  else
    log_info "Step 4 skipped for --scope '$SCOPE' (run with --scope all to execute static contract checks)."
  fi
fi

echo "=============================================================================="
echo -e " Summary: Passed: ${GREEN}$PASSED${NC}, Failed: ${RED}$FAILED${NC}, Skipped: ${YELLOW}$SKIPPED${NC}, Total checks: $TOTAL"
if [[ $DRY_RUN -eq 1 ]]; then
  echo -e " ${YELLOW}[DRY-RUN NOTICE]${NC} Compilers, Python self-tests, and contract checks were NOT executed."
fi
echo "=============================================================================="

if [[ $FAILED -gt 0 ]]; then
  exit 1
fi
exit 0
