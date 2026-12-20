#!/usr/bin/env bash
# ==============================================================================
# setup-git-hooks.sh - Installs Gerrit Change-Id commit hook
# ==============================================================================

set -euo pipefail

HOOK_DIR="$(git rev-parse --git-dir)/hooks"
HOOK_FILE="$HOOK_DIR/commit-msg"

if [[ ! -d "$HOOK_DIR" ]]; then
  echo "Error: Not a git repository."
  exit 1
fi

echo "Installing Gerrit commit-msg hook into $HOOK_FILE..."
if curl -fsSL -o "$HOOK_FILE" "https://gerrit-review.googlesource.com/tools/hooks/commit-msg" 2>/dev/null; then
  chmod +x "$HOOK_FILE"
  echo "Done! Installed official Gerrit commit-msg hook."
  exit 0
fi

echo "Warning: Could not fetch official Gerrit hook online. Installing local fallback hook."
cat << 'EOF' > "$HOOK_FILE"
#!/usr/bin/env bash
# Fallback local commit-msg hook generating a unique Change-Id per commit message
set -euo pipefail
MSG_FILE="$1"
if ! grep -q '^Change-Id:' "$MSG_FILE"; then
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
