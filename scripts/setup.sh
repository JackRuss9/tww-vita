#!/usr/bin/env bash
# Downloads the three source trees at their pinned commits and applies patches/.
# Run it once; run it again with --force to throw the trees' changes away and patch them again.
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
force=0; [ "${1:-}" = --force ] && force=1

fetch() { # url commit directory patch
  if [ ! -d "$3/.git" ]; then
    git clone --filter=blob:none --no-checkout "$1" "$3"
  elif [ $force = 0 ] && [ -f "$3/.git/tww-vita-patched" ]; then
    echo "$3 is ready (use --force to patch it again)"
    return
  fi
  git -C "$3" checkout -q -f "$2"
  git -C "$3" clean -fdq
  git -C "$3" apply --whitespace=nowarn "$ROOT/patches/$4"
  touch "$3/.git/tww-vita-patched"
  echo "$3: $2 + patches/$4"
}

mkdir -p "$WORK"
fetch "$SW_URL" "$SW_COMMIT" "$SW" switchwaker.patch
fetch "$MH3_URL" "$MH3_COMMIT" "$MH3" aurora-gxm.patch
fetch "$AURORA_URL" "$AURORA_COMMIT" "$AURORA" aurora-dvd.patch

bash "$SW/native/tools/fetch_recompcore.sh"
[ -f "$STUBS/include/assets/cos_assets.h" ] ||
  (cd "$SW" && bash native/tools/gen_assets.sh --stubs --version GZLE01 --out "$STUBS")

# The profile. GCC finds each object's counters by a name that holds the path of its source.
mkdir -p "$PGO"
tar -xJf "$ROOT/vita/pgo/pgo-data.tar.xz" -C "$PGO" --strip-components=1
here="$(printf '%s' "$SW" | tr / '#')"
for f in "$PGO"/game/*'#home#claude#sw#'*; do
  [ -e "$f" ] || continue
  mv -f "$f" "${f/'#home#claude#sw#'/"$here#"}"
done
echo "Sources ready. Next: scripts/build.sh"
