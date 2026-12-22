#!/usr/bin/env bash
# ==============================================================================
# setup-git-hooks.sh - Installs Gerrit Change-Id commit hook
# ==============================================================================

set -euo pipefail

if ! HOOK_DIR="$(git rev-parse --git-path hooks 2>/dev/null)"; then
  echo "Error: Not inside a git repository." >&2
  exit 1
fi
mkdir -p "$HOOK_DIR"
HOOK_FILE="$HOOK_DIR/commit-msg"

echo "Installing local Gerrit Change-Id commit-msg hook into $HOOK_FILE..."
echo "(Note: for official upstream Gerrit hook, fetch manually over HTTPS and verify checksum before chmod +x.)"
cat << 'EOF' > "$HOOK_FILE"
#!/usr/bin/env bash
# Fallback local commit-msg hook generating a unique Change-Id per commit message
set -euo pipefail
MSG_FILE="$1"
# Ignore comment lines and scissors marker when checking for an existing Change-Id
if ! grep -v '^#' "$MSG_FILE" | sed '/^# ------------------------ >8 ------------------------$/q' | grep -q '^Change-Id:'; then
  INPUT="$(cat "$MSG_FILE")|$(date +%s%N 2>/dev/null || date +%s)|$$"
  if command -v sha256sum >/dev/null 2>&1; then
    HASH="$(printf '%s' "$INPUT" | sha256sum | awk '{print substr($1,1,40)}')"
  elif command -v shasum >/dev/null 2>&1; then
    HASH="$(printf '%s' "$INPUT" | shasum -a 256 | awk '{print substr($1,1,40)}')"
  else
    echo "Error: Neither sha256sum nor shasum found to generate Change-Id." >&2
    exit 1
  fi
  printf '\nChange-Id: I%s\n' "$HASH" >> "$MSG_FILE"
fi
EOF

chmod +x "$HOOK_FILE"
echo "Done! Future commits will automatically generate a unique Change-Id."
