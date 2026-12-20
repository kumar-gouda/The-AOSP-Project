#!/usr/bin/env bash
# ==============================================================================
# verify_gki.sh - Generic Kernel Image (GKI) Kernel Config Check
# ==============================================================================

set -u

GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

if [[ ! -f /proc/config.gz ]]; then
  echo -e "  [${YELLOW}SKIP${NC}] No /proc/config.gz on this host. Run on an Android/GKI target or pass Module.symvers files to gki_abi_checker.py."
  exit 0
fi

echo "Inspecting /proc/config.gz for key GKI options..."
zgrep -E "^CONFIG_(MODULES|KALLSYMS_ALL|GKI_HACKS_TO_FIX)=" /proc/config.gz || \
  echo -e "  [${YELLOW}WARN${NC}] None of the expected GKI config keys matched."
echo -e "  [${GREEN}DONE${NC}] Config inspection finished (compare Module.symvers with gki_abi_checker.py for ABI verification)."
exit 0
