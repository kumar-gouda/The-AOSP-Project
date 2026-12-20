#!/usr/bin/env bash
# ==============================================================================
# verify_env.sh - Core c01 Environment & Cuttlefish Verification Gate
# ==============================================================================

set -u

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

ERRORS=0

check_cmd() {
  local cmd="$1"
  local desc="$2"
  local optional="${3:-0}"
  if command -v "$cmd" >/dev/null 2>&1 && "$cmd" --version >/dev/null 2>&1; then
    local ver
    ver="$("$cmd" --version 2>&1 | head -n 1)"
    echo -e "  [${GREEN}OK${NC}] $desc ($cmd): $ver"
  elif [[ "$optional" -eq 1 ]]; then
    echo -e "  [${YELLOW}WARN${NC}] Optional tool not found: $desc ($cmd)"
  else
    echo -e "  [${RED}MISSING${NC}] $desc ($cmd) is NOT installed in PATH."
    ERRORS=$((ERRORS + 1))
  fi
}

echo "=============================================================================="
echo " Core c01: Environment & Cuttlefish Verification Gate"
echo "=============================================================================="

echo "Checking host C++ & AOSP CLI tools..."
check_cmd "git" "Git version control"
check_cmd "cmake" "CMake build system"
check_cmd "ninja" "Ninja build tool"
if command -v g++ >/dev/null 2>&1; then
  check_cmd "g++" "GNU C++ compiler"
elif command -v clang++ >/dev/null 2>&1; then
  check_cmd "clang++" "Clang C++ compiler"
else
  echo -e "  [${RED}MISSING${NC}] C++ compiler (g++ or clang++) is NOT installed in PATH."
  ERRORS=$((ERRORS + 1))
fi

if command -v python3 >/dev/null 2>&1 && python3 --version >/dev/null 2>&1; then
  check_cmd "python3" "Python 3 runtime"
else
  check_cmd "python" "Python 3 runtime"
fi

echo ""
echo "Checking full AOSP / Cuttlefish tools (required for Track A/B Tier A labs)..."
check_cmd "repo" "AOSP Repo tool" 1
check_cmd "adb" "Android Debug Bridge" 1
check_cmd "fastboot" "Android Fastboot utility" 1
check_cmd "java" "OpenJDK Java runtime (Java 17/21 for modern AOSP)" 1
check_cmd "cvd" "Cuttlefish unified CLI (cvd create)" 1

echo ""
echo "Checking system resources (full AOSP build: 64 GB RAM / 400+ GB free disk recommended)..."
if [[ -f /proc/meminfo ]]; then
  TOTAL_RAM_KB=$(grep MemTotal /proc/meminfo | awk '{print $2}')
  TOTAL_RAM_GB=$((TOTAL_RAM_KB / 1024 / 1024))
  if [[ $TOTAL_RAM_GB -ge 64 ]]; then
    echo -e "  [${GREEN}OK${NC}] RAM: ${TOTAL_RAM_GB} GB (Meets >= 64 GB recommended)"
  elif [[ $TOTAL_RAM_GB -ge 32 ]]; then
    echo -e "  [${YELLOW}WARN${NC}] RAM: ${TOTAL_RAM_GB} GB (Minimum viable for full AOSP build; 64 GB recommended)"
  else
    echo -e "  [${YELLOW}WARN${NC}] RAM: ${TOTAL_RAM_GB} GB (Fine for host C++ Core labs; full AOSP builds will OOM)"
  fi
fi

if command -v df >/dev/null 2>&1; then
  FREE_DISK_GB=$(df -BG "$PWD" 2>/dev/null | awk 'NR==2 {gsub(/G/,"",$4); print $4}')
  if [[ -n "$FREE_DISK_GB" && "$FREE_DISK_GB" =~ ^[0-9]+$ ]]; then
    if [[ $FREE_DISK_GB -ge 400 ]]; then
      echo -e "  [${GREEN}OK${NC}] Free disk: ${FREE_DISK_GB} GB (Meets >= 400 GB recommended for full AOSP)"
    else
      echo -e "  [${YELLOW}WARN${NC}] Free disk: ${FREE_DISK_GB} GB (Fine for host labs; full AOSP tree needs >= 400 GB)"
    fi
  fi
fi

echo "=============================================================================="
if [[ $ERRORS -eq 0 ]]; then
  echo -e "${GREEN}Core host toolchain gate PASSED.${NC}"
  exit 0
else
  echo -e "${RED}Missing required host tools: $ERRORS.${NC}"
  exit 1
fi
