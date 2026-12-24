# Shared by setup.sh and build.sh. Every path can be overridden from the environment.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK="${WORK:-$ROOT/work}"                    # sources and build directories (not in git)
SW="$WORK/switchwaker"                        # the game
MH3="$WORK/mh3-wii"                           # its aurora-main directory is the GXM renderer
AURORA="$WORK/aurora"                         # upstream Aurora, for the DVD service
STUBS="$WORK/stubs"                           # generated headers, no game data
PGO="$WORK/pgo-data"
BUILD_GXM="$WORK/build-gxm"
BUILD_GAME="$WORK/build-game"

# Public commits that patches/ applies to.
SW_URL=https://github.com/centollOS/SwitchWaker
SW_COMMIT=108051434f2f67437947e78015b3dd409be6e1c6
MH3_URL=https://github.com/Grarak/mh3-wii
MH3_COMMIT=93f167caadb46a7bd83351d65068b43ca0949f6e
AURORA_URL=https://github.com/encounter/aurora
AURORA_COMMIT=3227d76c60e1e782ca576610bce61c9e7744d8be
