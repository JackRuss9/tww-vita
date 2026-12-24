#!/usr/bin/env bash
# Builds build-game/switchwaker-vita.vpk inside $WORK.
#   VITASDK      VitaSDK (default /usr/local/vitasdk)
#   SHARK        prefix with include/ and lib/ of vitaShaRK, SceShaccCgExt and the taiHEN stubs
#                (default $VITASDK/arm-vita-eabi, where vdpm installs them)
#   PGO_USE=0    without the profile (slower on the console)
#   JOBS         parallel compilers
#   GXM_ARGS, GAME_ARGS   more CMake arguments
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
export VITASDK="${VITASDK:-/usr/local/vitasdk}"
export PATH="$VITASDK/bin:$PATH"
SHARK="${SHARK:-$VITASDK/arm-vita-eabi}"
JOBS="${JOBS:-$(nproc)}"
for f in "$SHARK/include/vitashark.h" "$SHARK/lib/libvitashark.a" "$SHARK/lib/libSceShaccCgExt.a"; do
  [ -f "$f" ] || { echo "Missing $f: see docs/BUILDING.md" >&2; exit 1; }
done

flags="-fno-short-enums"
pgo=()
if [ "${PGO_USE:-1}" = 1 ]; then
  flags="$flags -fprofile-use=$PGO/gxm -fprofile-prefix-path=$BUILD_GXM -fprofile-partial-training -fno-profile-values -fno-vpt -Wno-missing-profile -Wno-coverage-mismatch -fprofile-correction"
  pgo=(-DTWW_VITA_PGO=use "-DTWW_VITA_PGO_DIR=$PGO/game")
fi

# 1. The renderer: Aurora with the GXM backend.
cmake -S "$MH3/aurora-main" -B "$BUILD_GXM" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS="$flags" -DCMAKE_CXX_FLAGS="$flags" -DBUILD_SHARED_LIBS=OFF -DFT_DISABLE_BZIP2=ON \
  -DAURORA_ENABLE_CARD=OFF -DAURORA_ENABLE_DVD=OFF -DAURORA_SDL3_PROVIDER=vendor -DAURORA_SDL3_LINKAGE=static \
  -DTWW_GXM_RUNTIME_SHADERS=ON -DTWW_GXM_TEV_SURVEY=OFF -DTWW_VITASHARK_PREFIX="$SHARK" ${GXM_ARGS:-}
# Some CMake versions write zlib's rule twice, which Ninja refuses: keep the first.
awk '/^build _deps\/zlib-build\/libz\.a:/ { if (seen++) { skip = 1; next } } skip && /^$/ { skip = 0 } !skip' \
  "$BUILD_GXM/build.ninja" > "$BUILD_GXM/build.ninja.new"
mv "$BUILD_GXM/build.ninja.new" "$BUILD_GXM/build.ninja"
cmake --build "$BUILD_GXM" -j "$JOBS" --target aurora_gx aurora_gd aurora_os aurora_mtx aurora_vi aurora_ms

# 2. The game.
source_of() { sed -n "s/^FETCHCONTENT_SOURCE_DIR_$1:PATH=\(..*\)$/\1/p" "$BUILD_GXM/CMakeCache.txt"; }
fmt="$(source_of FMT)"; fmt="${fmt:-$BUILD_GXM/_deps/fmt-src}"
sdl="$BUILD_GXM/_deps/sdl-src/include;$BUILD_GXM/_deps/sdl-build/include;$BUILD_GXM/_deps/sdl-build/include-config-release"
cmake -S "$ROOT/vita/probe" -B "$BUILD_GAME" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DTWW_SWITCHWAKER_DIR="$SW" -DTWW_AURORA_DIR="$AURORA" -DTWW_SWITCHWAKER_ASSETS="$STUBS" \
  -DTWW_BUILD_GAME_OBJECTS=ON -DTWW_BUILD_RUNTIME_DVD=ON -DTWW_GXM_AURORA_DIR="$MH3/aurora-main" \
  -DTWW_GXM_BUILD_DIR="$BUILD_GXM" -DTWW_VITASHARK_PREFIX="$SHARK" -DTWW_SDL_INCLUDE_DIR="$sdl" \
  -DTWW_FMT_INCLUDE_DIR="$fmt/include" -DTWW_ZLIB_INCLUDE_DIR="$BUILD_GXM/_deps/zlib-src;$BUILD_GXM/_deps/zlib-build" \
  "${pgo[@]}" ${GAME_ARGS:-}
cmake --build "$BUILD_GAME" -j "$JOBS" --target switchwaker-vita.vpk
echo "$BUILD_GAME/switchwaker-vita.vpk"
