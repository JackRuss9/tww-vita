#!/usr/bin/env bash
# Writes patches/ again from the trees in $WORK (setup.sh), new files included.
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
write() { # directory commit patch
  local index; index="$(mktemp)"
  cp "$1/.git/index" "$index"
  (cd "$1" && GIT_INDEX_FILE="$index" git add -A -N . && GIT_INDEX_FILE="$index" git diff --binary "$2") > "$ROOT/patches/$3"
  rm -f "$index"
  echo "patches/$3: $(grep -c '^diff --git' "$ROOT/patches/$3") files"
}
write "$SW" "$SW_COMMIT" switchwaker.patch
write "$MH3" "$MH3_COMMIT" aurora-gxm.patch
write "$AURORA" "$AURORA_COMMIT" aurora-dvd.patch
