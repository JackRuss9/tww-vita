# Building

The repository holds only this port's own code and patches. The scripts download the rest from its public
sources, at the commits it was made for:

| Source | Commit | Patch |
|---|---|---|
| [SwitchWaker](https://github.com/centollOS/SwitchWaker), the game | `1080514` | `patches/switchwaker.patch` |
| [mh3-wii](https://github.com/Grarak/mh3-wii), Aurora with a GXM renderer | `93f167c` | `patches/aurora-gxm.patch` |
| [Aurora](https://github.com/encounter/aurora), the disc service | `3227d76` | `patches/aurora-dvd.patch` |

No game data is needed to build, and none ends up in the VPK.

## What you need

Linux (or WSL) with a few GB free, and:

- **Git, CMake 3.25+, Ninja, Python 3 with PyYAML, xz**:

  ```sh
  sudo apt install git cmake ninja-build python3 python3-yaml xz-utils
  ```

- **[VitaSDK](https://vitasdk.org)**, October 2026 or later (its linker must support `__sce_headroom`). The
  profile in the repository is for its GCC 15; with another version, build with `PGO_USE=0`.
- **vitaShaRK, SceShaccCgExt and the taiHEN stubs**, with `vdpm`:

  ```sh
  vdpm vitaShaRK SceShaccCgExt taihen
  ```

  The released builds use copies compiled from their sources
  ([vitaShaRK](https://github.com/Rinnegatamante/vitaShaRK),
  [SceShaccCgExt](https://github.com/bythos14/SceShaccCgExt), [taiHEN](https://github.com/yifanlu/taiHEN)). In that
  case put them under one directory as `include/` and `lib/` and name it in `SHARK`.

## Build

```sh
git clone https://github.com/JackRuss9/tww-vita
cd tww-vita
export VITASDK=/usr/local/vitasdk
scripts/setup.sh     # once: downloads and patches the sources into work/
scripts/build.sh     # work/build-game/switchwaker-vita.vpk
```

`build.sh` takes these variables:

| Variable | Default | |
|---|---|---|
| `VITASDK` | `/usr/local/vitasdk` | |
| `SHARK` | `$VITASDK/arm-vita-eabi` | where the shader compiler libraries are |
| `JOBS` | all cores | parallel compilers |
| `PGO_USE` | `1` | `0` builds without the profile |
| `WORK` | `work/` | sources and build directories |
| `GXM_ARGS`, `GAME_ARGS` | | more CMake arguments for each half |

Later builds compile only what changed: run `scripts/build.sh` again. `scripts/setup.sh --force` throws away the
changes in `work/` and applies the patches again; do that after pulling a new version.

## Optional parts

- **LiveArea pictures.** They are not in the repository. Without them the build uses `vita/livearea-default`, drawn for this port. To make them
  from your own artwork:

  ```sh
  pip install pillow
  python3 vita/tools/make_livearea.py ICON.png BACKGROUND.png vita/livearea
  ```

- **Shader bank.** The console compiles each shader the first time it is needed and keeps it in
  `ux0:data/tww/shaders`. `GAME_ARGS=-DTWW_VITA_SHADER_BANK_DIR=<directory>` packs the `cache.pack` and `glsl.index` of
  your own console into your build. The released builds bring one: GPU programs written by the port, with no data of the game.

- **Profile.** `GAME_ARGS=-DTWW_VITA_PGO=generate` builds the training version: it writes
  `ux0:data/tww/pgo.stream`, to be read with `arm-vita-eabi-gcov-tool merge-stream`. `vita/tools/merge_pgo.py` joins an
  old profile with a new one.

## Changing the code

Edit the trees in `work/`, or `vita/probe`, and build. Then write the patches again from the public commits:

```sh
scripts/update-patches.sh
```

How to read the log, measure a change and find a crash: [DEVELOPMENT.md](DEVELOPMENT.md).
