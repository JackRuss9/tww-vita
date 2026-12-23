# SwitchWaker on Vita

> **En pausa tras la 03.77.** Para retomar el proyecto, empezar por [`HANDOFF.md`](HANDOFF.md).

See [Vita hardware test results](TEST_RESULTS.md) for the test index,
measured comparisons and corresponding log names.

The 01.15 startup probe runs SwitchWaker's `pc::loadAssets()` against the Vita
CISO reader. It checks the DOL and RELs against the USA revision 0 hashes,
loads the 163 arrays into memory and fills an array registered by the probe.
After Aurora's OSInit it enters SwitchWaker's `main01()`. The early Vita
build uses that function's `mDoMch_Create()` path to configure JFW and
initialize the command, archive, game and Zelda heaps. It records
`vita-awaiting-gx-backend` and returns before graphics initialization.
It uses SwitchWaker's OS SDK to run a worker thread
that allocates from the shared JKR heap, post messages from the worker
and a timer callback, and join the worker. It exercises the game's JKRDvdFile
with both path and FST entry opens for the title and ocean archives.
The Vita DVD adapter completes those reads inline and delivers the result
through JKRDvdFile's existing message queue. For compressed archives it
compares the full output of JKRDecomp with the reference asset loader.
The ARAM check allocates a 16 MiB native memory block as auxiliary RAM and
verifies an upload and readback through Aurora's ARQ path.
It also runs the game's JUTGamePad input reader on the Vita's first pad.
Cross, Circle, Square and Triangle map to A, B, X and Y respectively.
Select maps to Z, and the shoulder buttons map to L and R.
The suite also expands the title and ocean RARC archives through the upstream
loader, checks a GXM texture render and framebuffer copy, and displays the
logo texture from the title actor's archive through GXM. If that texture
cannot be rendered, the probe uses the disc banner when available.

## Build and run the hardware probe

Use Ubuntu with VitaSDK, CMake, Ninja and Python with PyYAML. Check out
[SwitchWaker `1080514`](https://github.com/centollOS/SwitchWaker/tree/108051434f2f67437947e78015b3dd409be6e1c6)
and [Aurora `3227d76`](https://github.com/encounter/aurora/tree/3227d76c60e1e782ca576610bce61c9e7744d8be).
Set `SW` and `AURORA` to their absolute paths and `STUBS` to an absolute
directory for the generated headers. From the tww-vita repository root:

```sh
git -C "$SW" apply "$PWD/vita/patches/switchwaker-vita-libc.patch" "$PWD/vita/patches/switchwaker-arm32.patch" "$PWD/vita/patches/switchwaker-vita-suite.patch"
git -C "$AURORA" apply "$PWD/vita/patches/aurora-vita-boot.patch"
(cd "$SW" && bash native/tools/gen_assets.sh --stubs --version GZLE01 --out "$STUBS")
cmake -S vita/probe -B build-vita-probe -G Ninja -DCMAKE_BUILD_TYPE=Release -DTWW_SWITCHWAKER_DIR="$SW" -DTWW_AURORA_DIR="$AURORA" -DTWW_SWITCHWAKER_ASSETS="$STUBS" && cmake --build build-vita-probe
```

Set `VITASDK` to the SDK installation directory. Install
`build-vita-probe/tww-vita-probe.vpk` in VitaShell and open **TWW Vita Probe**.
Expect the title logo on black with a green status strip, or a red strip
if a check reports an error. Move both sticks and try the buttons before
pressing START. The app logs the observed stick ranges and button mask,
joins the OS alarm thread, then exits.
Collect `ux0:/data/tww/probe.log` before running the probe again.

The graphics test embeds the MIT-licensed texture shaders from
[libvita2d](https://github.com/xerpi/libvita2d/tree/a8f15ab09d5233f0a4e4ad0e8f6ade0da888cbed/libvita2d/shader).

Keep your USA revision 0 GameCube CISO at `ux0:/data/tww/WindWaker.ciso`.
The log identifies each check with BEGIN, PASS, FAIL or SKIP. The summary
is `check: suite PASS` when all checks succeed. A crash may leave a BEGIN
without a result. The probe covers the machine initialization for heaps, file access and input.

## Cross-compile the game startup modules

Configure the same build with `-DTWW_BUILD_GAME_OBJECTS=ON`. Then run:

```sh
cmake --build build-vita-probe --target switchwaker_boot_link_check
```

This compiles the upstream `m_Do`, `framework` and `JSystem-core`
modules and partially links them as `switchwaker-boot-arm.o`. The
undefined symbol list includes calls to other game modules and platform
interfaces such as GX and VI. The full game sources are available as
the `cos_modules` target. The diagnostic VPK remains a separate target.

For the complete ARM object set, apply `switchwaker-vita-gcc.patch`
to SwitchWaker and use the `switchwaker_all_link_check` target. Set
`TWW_GXM_AURORA_DIR` to the GXM fork when checking that backend. This
selects its GX texture and palette layouts for the game objects.

## Runtime DVD service

Apply `vita/patches/aurora-vita-dvd.patch` to the pinned Aurora checkout
and configure with `-DTWW_BUILD_RUNTIME_DVD=ON`. Build the
`tww_vita_dvd` target. This archive uses Aurora's worker, directory
traversal, and DVD callbacks over the Vita CISO stream. The diagnostic
executable uses its own inline adapter. The game executable should link
the runtime service in its place.

The game links `tww_vita_card` to expose a persistent virtual Slot A through
the normal CARD API. Slot B is empty.
The `tww_vita_sdk` target compiles the SwitchWaker SDK with a muted audio adapter.

## GXM renderer integration

Apply `mh3-aurora-vita-gxm.patch` at the root of the Monster Hunter Tri port
checkout. Use its `aurora-main/` directory for the renderer build and
`TWW_GXM_AURORA_DIR`. For a GCC Vita build, configure the renderer with
`-DCMAKE_C_FLAGS=-fno-short-enums -DCMAKE_CXX_FLAGS=-fno-short-enums`.
Aurora, SDL and the game callers must agree on enum width.

`TWW_GXM_RUNTIME_SHADERS=ON` selects runtime compilation with vitaShaRK.
`TWW_VITASHARK_PREFIX` points to the dependency prefix with the shader
compiler libraries and headers. This configuration supplies the Aurora
utility shaders and caches generated programs in `ux0:/data/tww/shaders`.
It uses the Vita's shader compiler module at runtime. The diagnostic VPK
build does not use this renderer.

## Build the game VPK

With the probe's three SwitchWaker patches already applied, apply the remaining
Vita patches. Set `GXM` to the absolute path of the patched Monster Hunter Tri
checkout's `aurora-main` directory and `SHARK` to a prefix with VitaShaRK,
SceShaccCgExt and taiHEN stubs. Use a VitaSDK with GNU ld support for
`__sce_headroom`, such as the October 2026 VitaSDK.

```sh
git -C "$SW" apply "$PWD/vita/patches/switchwaker-vita-gcc.patch" "$PWD/vita/patches/switchwaker-vita-gx-ownership.patch" "$PWD/vita/patches/switchwaker-vita-title-log.patch" "$PWD/vita/patches/switchwaker-vita-first-painter.patch" "$PWD/vita/patches/switchwaker-vita-frame-tail.patch" "$PWD/vita/patches/switchwaker-vita-muted-opening.patch" "$PWD/vita/patches/switchwaker-vita-muted-waves.patch" "$PWD/vita/patches/switchwaker-vita-muted-listener.patch" "$PWD/vita/patches/switchwaker-vita-muted-ambience.patch" "$PWD/vita/patches/switchwaker-vita-muted-playback.patch" "$PWD/vita/patches/switchwaker-vita-muted-animation.patch" "$PWD/vita/patches/switchwaker-vita-title-sparkle.patch" "$PWD/vita/patches/switchwaker-vita-name-heap-trace.patch" "$PWD/vita/patches/switchwaker-vita-card-commit.patch" "$PWD/vita/patches/switchwaker-vita-card-poll.patch" "$PWD/vita/patches/switchwaker-vita-minimap-alpha.patch" "$PWD/vita/patches/switchwaker-vita-fast-grass.patch" "$PWD/vita/patches/switchwaker-vita-gx-sync.patch" "$PWD/vita/patches/switchwaker-vita-audio-option.patch" "$PWD/vita/patches/switchwaker-vita-title-sparkle-option.patch" "$PWD/vita/patches/switchwaker-vita-icon-draw-trace.patch" "$PWD/vita/patches/switchwaker-vita-draw-distance.patch" "$PWD/vita/patches/switchwaker-vita-cpu-profile.patch" "$PWD/vita/patches/switchwaker-vita-frame-heap.patch" "$PWD/vita/patches/switchwaker-vita-real-shadows.patch" "$PWD/vita/patches/switchwaker-vita-resident-room-arrays.patch" "$PWD/vita/patches/switchwaker-vita-prepared-room-shapes.patch" "$PWD/vita/patches/switchwaker-vita-prepared-shapes-windfall.patch" "$PWD/vita/patches/switchwaker-vita-limit-real-shadows.patch" "$PWD/vita/patches/switchwaker-vita-prepared-model-materials.patch" "$PWD/vita/patches/switchwaker-vita-material-coverage.patch" "$PWD/vita/patches/switchwaker-vita-windfall-direct.patch" "$PWD/vita/patches/switchwaker-vita-windfall-combined.patch" "$PWD/vita/patches/switchwaker-vita-world-geometry.patch" "$PWD/vita/patches/switchwaker-vita-native-skinned.patch" "$PWD/vita/patches/switchwaker-vita-shadow-offscreen.patch" "$PWD/vita/patches/switchwaker-vita-shadow-half-rate.patch" "$PWD/vita/patches/switchwaker-vita-demo-realtime.patch" "$PWD/vita/patches/switchwaker-vita-thread-cpu.patch" "$PWD/vita/patches/switchwaker-vita-dynamic-model-shapes.patch" "$PWD/vita/patches/switchwaker-vita-lowres-fire.patch" "$PWD/vita/patches/switchwaker-vita-null-hit-sound.patch"  "$PWD/vita/patches/switchwaker-vita-stale-hit-partner.patch"  "$PWD/vita/patches/switchwaker-vita-blur-fresh-copy.patch"  "$PWD/vita/patches/switchwaker-vita-heap-writes.patch"  "$PWD/vita/patches/switchwaker-vita-lowres-sky.patch" "$PWD/vita/patches/switchwaker-vita-cheats.patch" "$PWD/vita/patches/switchwaker-vita-cheats2.patch" "$PWD/vita/patches/switchwaker-vita-teleport-rooms.patch" "$PWD/vita/patches/switchwaker-vita-shadow-scissor.patch" "$PWD/vita/patches/switchwaker-vita-shadow-footprint.patch" "$PWD/vita/patches/switchwaker-vita-lowres-clouds.patch" "$PWD/vita/patches/switchwaker-vita-magma-batch.patch" "$PWD/vita/patches/switchwaker-vita-study-tour.patch" "$PWD/vita/patches/switchwaker-vita-star-batch.patch" "$PWD/vita/patches/switchwaker-vita-demo-texanm-guard.patch" "$PWD/vita/patches/switchwaker-vita-j2d-flat.patch" "$PWD/vita/patches/switchwaker-vita-j2d-native.patch" "$PWD/vita/patches/switchwaker-vita-native-text-link.patch" "$PWD/vita/patches/switchwaker-vita-native-all-models.patch" "$PWD/vita/patches/switchwaker-vita-j3d-profile.patch" "$PWD/vita/patches/switchwaker-vita-native-particles.patch" "$PWD/vita/patches/switchwaker-vita-cheat-inventory.patch" "$PWD/vita/patches/switchwaker-vita-player-item-heap.patch" "$PWD/vita/patches/switchwaker-vita-demo-bck-check.patch" "$PWD/vita/patches/switchwaker-vita-particle-cross.patch" "$PWD/vita/patches/switchwaker-vita-sea-bulk.patch" "$PWD/vita/patches/switchwaker-vita-weather-native.patch" "$PWD/vita/patches/switchwaker-vita-weather-batch.patch" "$PWD/vita/patches/switchwaker-vita-teleport-outset.patch" patches/switchwaker-0346-shape-census.patch patches/switchwaker-0352-favourable-wind.patch patches/switchwaker-0356-shadow-fallback-clear-rect.patch patches/switchwaker-0357-shadow-near-clip.patch patches/switchwaker-0358-shadow-merge-front.patch patches/switchwaker-0367-cloud-composite-fit.patch patches/switchwaker-0368-sky-cpu-timers.patch patches/switchwaker-0372-grass-cpu-profile.patch patches/switchwaker-0374-native-matrices-collision-cpu.patch patches/switchwaker-0380-palette-batch.patch patches/switchwaker-0381-tree-register-list.patch patches/switchwaker-0382-tree-mixed-list.patch patches/switchwaker-0384-matrix-arrays.patch patches/switchwaker-0385-model-recorder.patch patches/switchwaker-0386-gd-lock.patch patches/switchwaker-0387-static-plants.patch patches/switchwaker-0393-draw-overlap.patch patches/switchwaker-0394-overlap-poses.patch patches/switchwaker-0395-particle-census.patch patches/switchwaker-0396-grass-test.patch patches/switchwaker-0397-leaves-audio.patch patches/switchwaker-0398-sound-leaves.patch patches/switchwaker-0400-game-samples.patch patches/switchwaker-0406-photo-numbers.patch patches/switchwaker-0407-hidden-photo-cheats.patch patches/switchwaker-0408-defer-skinned.patch patches/switchwaker-0409-mist-blur.patch patches/switchwaker-0410-state-npc-smoke.patch patches/switchwaker-0411-ganon-scenes.patch patches/switchwaker-0412-native-lines.patch patches/switchwaker-0413-trail-copy.patch patches/switchwaker-0414-reflections-once.patch patches/switchwaker-0415-events.patch
git -C "$AURORA" apply "$PWD/vita/patches/aurora-vita-dvd.patch"  "$PWD/vita/patches/aurora-vita-guest-writes.patch"
git -C "$GXM/.." apply "$PWD/vita/patches/mh3-aurora-vita-gxm.patch" "$PWD/vita/patches/mh3-aurora-public-gx.patch" "$PWD/vita/patches/mh3-aurora-public-gx-headers.patch" "$PWD/vita/patches/mh3-aurora-vita-fatal-log.patch" "$PWD/vita/patches/mh3-aurora-vita-recorded-gx.patch" "$PWD/vita/patches/mh3-aurora-vita-packed-shader-fetch.patch" "$PWD/vita/patches/mh3-aurora-vita-host-alloc.patch" "$PWD/vita/patches/mh3-aurora-vita-present-probe.patch" "$PWD/vita/patches/mh3-aurora-vita-present-efb.patch" "$PWD/vita/patches/mh3-aurora-vita-title-compiler.patch" "$PWD/vita/patches/mh3-aurora-vita-copy-host-alloc.patch" "$PWD/vita/patches/mh3-aurora-vita-outset-compiler.patch" "$PWD/vita/patches/mh3-aurora-vita-fractional-dst-alpha.patch" "$PWD/vita/patches/mh3-aurora-vita-fps-and-swim-compiler.patch" "$PWD/vita/patches/mh3-aurora-vita-palette-and-efb.patch" "$PWD/vita/patches/mh3-aurora-vita-toon-float-tev-and-scale.patch" "$PWD/vita/patches/mh3-aurora-vita-settings-menu.patch" "$PWD/vita/patches/mh3-aurora-vita-safe-vertex-compiler.patch" "$PWD/vita/patches/mh3-aurora-vita-param-cache-and-icon-trace.patch" "$PWD/vita/patches/mh3-aurora-vita-icon-palette-trace.patch" "$PWD/vita/patches/mh3-aurora-vita-gx-thread.patch" "$PWD/vita/patches/mh3-aurora-vita-resident-room-arrays.patch" "$PWD/vita/patches/mh3-aurora-vita-material-bindings.patch" "$PWD/vita/patches/mh3-aurora-vita-static-texture-reuse.patch" "$PWD/vita/patches/mh3-aurora-vita-async-depth-peek.patch" "$PWD/vita/patches/mh3-aurora-vita-prepared-room-shapes.patch" "$PWD/vita/patches/mh3-aurora-vita-room-shape-cdram.patch" "$PWD/vita/patches/mh3-aurora-vita-extra-draw-buffer.patch" "$PWD/vita/patches/mh3-aurora-vita-early-draw-buffer-return.patch" "$PWD/vita/patches/mh3-aurora-vita-prepared-model-materials.patch" "$PWD/vita/patches/mh3-aurora-vita-material-coverage.patch" "$PWD/vita/patches/mh3-aurora-vita-windfall-direct.patch" "$PWD/vita/patches/mh3-aurora-vita-windfall-combined.patch" "$PWD/vita/patches/mh3-aurora-vita-efb-copy-pairs.patch" "$PWD/vita/patches/mh3-aurora-vita-world-geometry.patch" "$PWD/vita/patches/mh3-aurora-vita-tev-survey.patch" "$PWD/vita/patches/mh3-aurora-vita-fixed-world-tev.patch" "$PWD/vita/patches/mh3-aurora-vita-shader-bank-trial.patch" "$PWD/vita/patches/mh3-aurora-vita-worker-aurora-prof.patch" "$PWD/vita/patches/mh3-aurora-vita-compiler-memory.patch" "$PWD/vita/patches/mh3-aurora-vita-compiler-retry.patch" "$PWD/vita/patches/mh3-aurora-vita-compiler-rewrite.patch" "$PWD/vita/patches/mh3-aurora-vita-compiler-safe.patch" "$PWD/vita/patches/mh3-aurora-vita-prepared-materials.patch" "$PWD/vita/patches/mh3-aurora-vita-float-lighting.patch" "$PWD/vita/patches/mh3-aurora-vita-compiler-no-freeze.patch" "$PWD/vita/patches/mh3-aurora-vita-shader-lab.patch" "$PWD/vita/patches/mh3-aurora-vita-compiler-overflow.patch" "$PWD/vita/patches/mh3-aurora-vita-compiler-load-order.patch" "$PWD/vita/patches/mh3-aurora-vita-shader-io-and-scene-shapes.patch" "$PWD/vita/patches/mh3-aurora-vita-skip-unused-copies.patch mh3-aurora-vita-render-target-eviction.patch mh3-aurora-vita-half-colour.patch mh3-aurora-vita-half-colour-fog.patch mh3-aurora-vita-fog-fold.patch mh3-aurora-vita-fog-varying.patch mh3-aurora-vita-fragment-lab.patch mh3-aurora-vita-fragment-lab-off.patch mh3-aurora-vita-gpu-profile.patch mh3-aurora-vita-blend-test.patch mh3-aurora-vita-copy-filter.patch mh3-aurora-vita-worker-wall.patch mh3-aurora-vita-worker-census.patch mh3-aurora-vita-world-budgets.patch mh3-aurora-vita-dl-coverage.patch mh3-aurora-vita-command-census.patch mh3-aurora-vita-bp-shadow.patch mh3-aurora-vita-async-offscreen.patch mh3-aurora-vita-render-thread.patch" "$PWD/vita/patches/mh3-aurora-vita-dirty-census.patch" "$PWD/vita/patches/mh3-aurora-vita-shader-fallbacks.patch" "$PWD/vita/patches/mh3-aurora-vita-compiler-heap.patch" "$PWD/vita/patches/mh3-aurora-vita-shader-lab-off.patch" "$PWD/vita/patches/mh3-aurora-vita-compiler-block.patch" "$PWD/vita/patches/mh3-aurora-vita-colour-merge.patch" "$PWD/vita/patches/mh3-aurora-vita-colour-cooling.patch" "$PWD/vita/patches/mh3-aurora-vita-particle-census.patch" "$PWD/vita/patches/mh3-aurora-vita-plain-prepared-shapes.patch" "$PWD/vita/patches/mh3-aurora-vita-float-indirect.patch" "$PWD/vita/patches/mh3-aurora-vita-float-indirect-half.patch" "$PWD/vita/patches/mh3-aurora-vita-tex-id-merge.patch" "$PWD/vita/patches/mh3-aurora-vita-float-indirect-dump.patch" "$PWD/vita/patches/mh3-aurora-vita-list-repeat.patch" "$PWD/vita/patches/mh3-aurora-vita-native-tex-memo.patch"  "$PWD/vita/patches/mh3-aurora-vita-mem1-check.patch"  "$PWD/vita/patches/mh3-aurora-vita-fifo-no-16mb.patch"  "$PWD/vita/patches/mh3-aurora-vita-keep-blur-copies.patch"  "$PWD/vita/patches/mh3-aurora-vita-native-tex-census.patch"  "$PWD/vita/patches/mh3-aurora-vita-guest-writes.patch"  "$PWD/vita/patches/mh3-aurora-vita-particle-segments.patch"  "$PWD/vita/patches/mh3-aurora-vita-tex-full-census.patch"  "$PWD/vita/patches/mh3-aurora-vita-tables-identity.patch"  "$PWD/vita/patches/mh3-aurora-vita-packed-colour-table.patch"  "$PWD/vita/patches/mh3-aurora-vita-sky-census.patch" "$PWD/vita/patches/mh3-aurora-vita-sky-file.patch" "$PWD/vita/patches/mh3-aurora-vita-tex-slots.patch" "$PWD/vita/patches/mh3-aurora-vita-sky-gpu.patch" "$PWD/vita/patches/mh3-aurora-vita-auto-mips.patch" "$PWD/vita/patches/mh3-aurora-vita-render-targets.patch" "$PWD/vita/patches/mh3-aurora-vita-cloud-tests.patch" "$PWD/vita/patches/mh3-aurora-vita-razor.patch" "$PWD/vita/patches/mh3-aurora-vita-gpucap.patch" "$PWD/vita/patches/mh3-aurora-vita-gpucap-log.patch" "$PWD/vita/patches/mh3-aurora-vita-gpucap-writer.patch" "$PWD/vita/patches/mh3-aurora-vita-coverage-alpha.patch" "$PWD/vita/patches/mh3-aurora-vita-no-sky-dump.patch" "$PWD/vita/patches/mh3-aurora-vita-native-2d.patch" "$PWD/vita/patches/mh3-aurora-vita-phase-kinds.patch" "$PWD/vita/patches/mh3-aurora-vita-material-bp-filter.patch" "$PWD/vita/patches/mh3-aurora-vita-native-text-link.patch" "$PWD/vita/patches/mh3-aurora-vita-native-all-models.patch" "$PWD/vita/patches/mh3-aurora-vita-native-patches.patch" "$PWD/vita/patches/mh3-aurora-vita-native-particles.patch" "$PWD/vita/patches/mh3-aurora-vita-patcher-memory-particle-tev.patch" "$PWD/vita/patches/mh3-aurora-vita-compiler-cap.patch" "$PWD/vita/patches/mh3-aurora-vita-particle-alpha-test.patch" "$PWD/vita/patches/mh3-aurora-vita-native-cg-keyword.patch" "$PWD/vita/patches/mh3-aurora-vita-utility-failed-list.patch" "$PWD/vita/patches/mh3-aurora-vita-texture-memory.patch" "$PWD/vita/patches/mh3-aurora-vita-particle-alpha-full.patch" "$PWD/vita/patches/mh3-aurora-vita-bulk-vertices.patch" "$PWD/vita/patches/mh3-aurora-vita-noop-alpha-test.patch" "$PWD/vita/patches/mh3-aurora-vita-native-quad-cache.patch" "$PWD/vita/patches/mh3-aurora-vita-native-quad-staging.patch" "$PWD/vita/patches/mh3-aurora-vita-native-quad-align.patch" "$PWD/vita/patches/mh3-aurora-vita-native-batch-autolists.patch" "$PWD/vita/patches/mh3-aurora-vita-auto-lists-table.patch" "$PWD/vita/patches/mh3-aurora-vita-auto-immediate.patch" "$PWD/vita/patches/mh3-aurora-vita-native-blocks.patch" "$PWD/vita/patches/mh3-aurora-vita-native-fog-notex.patch" "$PWD/vita/patches/mh3-aurora-vita-range-fog-callers.patch" "$PWD/vita/patches/mh3-aurora-vita-konst-reasons.patch" "$PWD/vita/patches/mh3-aurora-vita-stages-indexed.patch" "$PWD/vita/patches/mh3-aurora-vita-vertex-lighting.patch" patches/mh3-aurora-0346-shape-census.patch patches/mh3-aurora-0347-late-texture-clear-depth.patch patches/mh3-aurora-0348-sparse-depth-peek-frame-sequence.patch patches/mh3-aurora-0349-depth-peek-viewport.patch patches/mh3-aurora-0350-carry-cleared-depth.patch patches/mh3-aurora-0351-bank-install-carried-depth.patch patches/mh3-aurora-0353-gpu-program-profile.patch patches/mh3-aurora-0354-costly-shader-dump.patch patches/mh3-aurora-0355-masked-no-fog.patch patches/mh3-aurora-0358-no-shader-dump.patch patches/mh3-aurora-0360-shader-dictionary.patch patches/mh3-aurora-0361-dictionary-128-indices.patch patches/mh3-aurora-0362-dictionary-no-visibility.patch patches/mh3-aurora-0363-float-indirect-native-no-seed.patch patches/mh3-aurora-0364-fog-per-vertex.patch patches/mh3-aurora-0365-fog-per-vertex-native-only.patch patches/mh3-aurora-0366-compiler-margin-fifo-fallback.patch patches/mh3-aurora-0368-worker-token-profile.patch patches/mh3-aurora-0369-fast-vertex-lighting.patch patches/mh3-aurora-0370-light-alpha-fit-cache.patch patches/mh3-aurora-0371-lit-vertex-reuse-weather-fit.patch patches/mh3-aurora-0372-game-list-profile.patch patches/mh3-aurora-0373-prepared-lookup-cache.patch patches/mh3-aurora-0374-native-matrices.patch patches/mh3-aurora-0375-native-xf-token-id.patch patches/mh3-aurora-0376-native-xf-not-in-lists.patch patches/mh3-aurora-0377-native-xf-offset.patch patches/mh3-aurora-0378-native-array-lists.patch patches/mh3-aurora-0381-fast-pipeline-lookup.patch patches/mh3-aurora-0382-fast-list-calls.patch patches/mh3-aurora-0383-worker-helper.patch patches/mh3-aurora-0384-fast-registers.patch patches/mh3-aurora-0385-model-recorder.patch patches/mh3-aurora-0386-list-tables.patch patches/mh3-aurora-0387-replay-prefetch.patch patches/mh3-aurora-0388-resolution-change-race.patch patches/mh3-aurora-0389-draw-order.patch patches/mh3-aurora-0390-display-copy.patch patches/mh3-aurora-0391-far-plane.patch patches/mh3-aurora-0393-draw-overlap.patch patches/mh3-aurora-0398-light-quads.patch patches/mh3-aurora-0399-offscreen-shapes.patch patches/mh3-aurora-0400-worker-samples.patch patches/mh3-aurora-0401-fast-state.patch patches/mh3-aurora-0402-memos.patch patches/mh3-aurora-0403-compiler-memory.patch patches/mh3-aurora-0404-native-before-gx.patch patches/mh3-aurora-0405-native-smoke.patch patches/mh3-aurora-0406-read-copy.patch patches/mh3-aurora-0407-depth-copy.patch patches/mh3-aurora-0409-compiler-reserve.patch patches/mh3-aurora-0410-smoke-depth.patch patches/mh3-aurora-0411-native-fire.patch patches/mh3-aurora-0412-native-lines.patch patches/mh3-aurora-0413-lost-tasks-line-groups.patch
cmake -S "$GXM" -B build-vita-gxm -G Ninja -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-fno-short-enums -DCMAKE_CXX_FLAGS=-fno-short-enums -DBUILD_SHARED_LIBS=OFF -DFT_DISABLE_BZIP2=ON -DAURORA_ENABLE_CARD=OFF -DAURORA_ENABLE_DVD=OFF -DAURORA_SDL3_PROVIDER=vendor -DAURORA_SDL3_LINKAGE=static -DTWW_GXM_RUNTIME_SHADERS=ON -DTWW_GXM_TEV_SURVEY=OFF -DTWW_VITASHARK_PREFIX="$SHARK"
cmake --build build-vita-gxm --target aurora_gx aurora_gd aurora_os aurora_mtx aurora_vi aurora_ms
bash "$SW/native/tools/fetch_recompcore.sh"
cmake -S vita/probe -B build-vita-game -G Ninja -DCMAKE_BUILD_TYPE=Release -DTWW_SWITCHWAKER_DIR="$SW" -DTWW_AURORA_DIR="$AURORA" -DTWW_SWITCHWAKER_ASSETS="$STUBS" -DTWW_BUILD_GAME_OBJECTS=ON -DTWW_BUILD_RUNTIME_DVD=ON -DTWW_GXM_AURORA_DIR="$GXM" -DTWW_GXM_BUILD_DIR="$PWD/build-vita-gxm" -DTWW_VITASHARK_PREFIX="$SHARK" -DTWW_SDL_INCLUDE_DIR="<SDL3 include directory>" -DTWW_FMT_INCLUDE_DIR="<fmt include directory>" -DTWW_ZLIB_INCLUDE_DIR="<zlib source directory>;<zlib build directory>"
cmake --build build-vita-game --target switchwaker-vita.vpk
```

Install `build-vita-game/switchwaker-vita.vpk` with VitaShell. It uses the
probe's title ID, so it updates that LiveArea bubble. Keep the original
USA revision 0 CISO at `ux0:/data/tww/WindWaker.ciso` and have
`libshacccg.suprx` available for shader compilation. The VPK reads the game's
resources from the CISO.

The Vita executable starts SwitchWaker's `aurora_main` with runtime DVD and
GXM. It writes `ux0:/data/tww/tww.log` (boot.log hasta 02.41) and flushes the boot checkpoints.
The log records GXM initialization, admission and presentation of the first game frame, the logo and
opening scenes, the title draw and the file-select screen if reached.
The 01.41 build runs muted, skips the opening legend and provides a persistent
virtual card in Slot A. The GXM readback path for the Picto Box still needs
implementation.
On real hardware, 01.16 initialized GXM, compiled the initial utility
shaders, loaded the 163 disc asset arrays and entered `main01`. The crash
dump records `Aurora GX PANIC: GXSetDrawDoneCallback` during JFW startup,
before the first game frame. The `shaders` directory is the runtime
compiler cache.

The Monster Hunter Tri revision used for 01.16 intentionally aborts on
the public GX/FIFO interface. Build 01.17 retains that GXM renderer and
restores the public GX entry points and FIFO decoding from
[Grarak/mh3-wii `31301ed`](https://github.com/Grarak/mh3-wii/tree/31301edbebc4b629fce35b2303fda279554320b6/aurora-main).
It also restores texture copies from
[Grarak/mh3-wii `37c57f5`](https://github.com/Grarak/mh3-wii/tree/37c57f5a32556e089d513aee8f3766a86bf6c8a6/aurora-main)
and drains pending GX commands before sealing each frame. The complete
01.17 hardware run reached `GXSetTexCoordGen`, where an inline
compatibility wrapper still aborted. Build 01.18 restores that wrapper,
uses the public vertex entry points whenever compiling for Vita, and
writes the VPK version to the boot log.

Hardware build 01.20 completed graphics and scene initialization, followed by
J3D setup in the first painter pass. Its log ended as the 2D pass began.
Build 01.21 traces the 2D pass through draw lists, fader, FIFO flush, and
first-frame submission. Direct GXM failures now reach the boot log.

Hardware build 01.21 completed the 2D draw lists, then stopped when the Vita
compiler rejected vertex shader `1343e017f28d2c63_v` during the first fade.
Build 01.22 supplies the recorded GX vertex and array buffers to GXM.
It also logs the Cg compiler diagnostics and retries failed shader compilations
at lower optimization levels. Failed shader sources and origin files remain
under `ux0:/data/tww/shaders/`.

Hardware build 01.22 reproduced the same internal Cg compiler error at O3,
O2, and O1. Build 01.23 lowers the declared element counts in the two GX
word buffers by using four-word vectors. Buffer sizes and word order are
preserved. The normal shader cache checks the resulting source before reuse.

Hardware build 01.23 compiled the recorded GX shaders and presented the
first frame. The Vita core dump places the next fault in JAudio's
`talkOut`, called by the logo-to-opening scene transition while the
stream state was uninitialized. Build 01.24 keeps those scene and
playback requests out of the muted audio engine.

Hardware build 01.24 passed the opening-transition audio call. The next
fault was in the sound-bank loading check during play-scene creation.
Build 01.25 treats an absent audio bank as having no pending loads and
keeps the muted scene music and dynamic wave operations idle.

Hardware build 01.25 reached stage `sea_T`, room 44, then faulted while
registering its camera in JAudio. Build 01.26 skips listener updates if its
storage is absent and suppresses voice, enemy audio and reset paths in the
muted Vita build.

Hardware build 01.26 reached room 44 and loaded the title assets. The dump
locates the next crash in sea ambience playback. Build 01.27 disables
ambient playback in muted mode while preserving the environment actor's
wave updates. Sound object deletion also handles an absent registry.

Build 01.28 disables playback at the game-facing audio interface and guards
direct JAudio playback and movie mixer entry points. Muted status queries
return their idle values. Wind Waker rhythm and visual wave updates remain
active independently of sound.

Hardware build 01.28 advanced past the audio failures and hit a shader
translator allocation failure while decoding GX commands. Build 01.29 uses
the existing thread-local host heap scope for FIFO decoding and Aurora
frame work so renderer storage is independent of the active game heap.

Hardware build 01.29 reached title draw submission. The next core dump
identified animation audio for a seagull using an uninitialized JAudio
listener. Build 01.30 disables audio dispatch in the shared animation
sound path and its Zelda-specific playback entry point.

Hardware build 01.30 reached title draw submission but the tester saw a
black display. Build 01.31 compares nonblack pixel counts in the present
source, the EFB when distinct, and the display buffer. It logs queue and
presentation counts at startup and during the title so the next trace can
locate the failure.

Hardware build 01.31 measured 326205 nonblack pixels in the EFB at the
title while the GX display copy and Vita display buffer remained black.
Build 01.32 presents the EFB directly as a temporary workaround for
the black GX display copy.

Hardware build 01.32 showed the title and its 3D backdrop. The trace ended
at the start of vertex shader 2a4f5a80355c9dd3 compilation at O3. Build 01.33
starts that shader at O1 with fast math disabled and logs compiler return
and elapsed time. It also logs the START edge at the Vita pad backend.

Hardware build 01.33 spent around 87 seconds completing five new shader
compiles near the title effect before its trace ended at the next compile.
Build 01.34 skips the title sparkle emitter and overlay model on Vita for
the file-select test. The subtitle and the rest of the title are still drawn.

Hardware build 01.34 reached the file selector and name entry. The exit
after confirming the name came from the JKRExpHeap overlapping-block
check. Build 01.35 records the block bounds, the name scene transition
and candidate code addresses on the panic thread's stack.

## 01.36: frame lifetime during the first quest

The 01.35 trace reaches the end of the name scene destructor, then reports
overlapping free blocks in JKRExpHeap. The stack includes the final sealed GX
frame destructor. GXCopyDisp and GXCopyTex now run inside Aurora's host
allocation scope because their render passes and resources can outlive the
current scene heap. The Vita build also propagates that scope's build flag to
the GX FIFO and command decoder.

## 01.37: fast start and persistent saves

New quests use SwitchWaker's opening legend skip and enter the normal first
play scene. The file-select menu can create the initial save data, and the
pause menu can save the active quest. Keep both `ux0:/data/tww/gczelda.card`
and `ux0:/data/tww/gczelda.bak` when backing up saves. The backend alternates
between these snapshots and validates the previous snapshot if a write is
interrupted. The first play draw and periodic counts of submitted and
presented frames are written to the boot log.

## 01.38: card detection and Outset shader compilation

The Vita game loop polls the virtual card even when audio is muted. The
01.37 core dump occurred while the runtime compiler handled the Outset
vertex program `423e4a681fc7ae43`. This program starts at O1 without fast
math and falls back to O0. Compiler errors are reported after the compiler
returns. The existing shader cache remains usable.

## 01.39: fractional destination alpha at the start of play

The 01.38 hardware run created the virtual card and reached the end of the
Outset opening cutscene. The GXM backend reported an unsupported fractional
constant alpha and exited. For the GX destination-alpha override, the Vita
renderer now keeps the RGB draw and preserves the target's previous alpha
when the requested constant is fractional. This is a compatibility fallback
for GXM's fixed-function blender. The color and outline defects reported
during the opening cutscene still need investigation.

## 01.40: displayed FPS and minimap mask

The Vita display callback shows the actual presentation rate at the top of
the screen. The boot log also records mean time spent admitting a frame,
running the game frame and submitting it to Aurora. The minimap's alpha-only
mask writes its requested alpha directly through TEV with replace blending.
The vertex shader `aa6a00a9790047fa` uses the conservative runtime compiler
settings after a compile failure during the 01.39 play test.

## 01.41: palette lifetime and half-size EFB

The 01.40 Outset play test loaded its save and rendered the minimap. Inside
Link's house, the core dump points to the palette identity hash table in
GXInitTlutObj while building a dialogue icon. Its allocations now use the host
heap and palette identity lookups are serialized. The Vita test halves both
EFB dimensions while preserving logical GX coordinates and native scanout.
The boot log splits event polling, staging waits and GPU finish times so
future tests can identify the remaining bottleneck.

## 01.42: clocks, toon shading, float TEV and a resolution setting

- The executable now raises the clocks to 444 MHz CPU, 222 MHz bus, 222 MHz GPU and
  166 MHz GPU crossbar, as sms-vita does. Homebrew starts at 333 MHz CPU and
  111 MHz GPU, so earlier builds ran with half the GPU. The boot log records the
  clocks in `vita-clocks`.
- Toon shading: a `GX_TG_SRTG` texgen with a colour-channel source reads the
  lit channel output (Dolphin's `vertex_lighting_N`), not the raw vertex colour.
  The GXM fork read the absent vertex colour as white, so Aryll, Grandma and other
  NPCs sampled the brightest texel of their toon ramp. This is SwitchWaker's Aurora
  patch 0002 applied to the GXM fork. Its patch 0004 (`GXInitLightDistAttn` with a
  reference brightness of 0) is included too; 0001 and 0003 were already there.
- GX draws use float TEV combiners on the Vita, the combiners the native MH3
  materials use. The exact path emulated the 8-bit integer combiner per channel,
  which is very expensive on the SGX543. Shaders are recompiled once after
  updating (new sources, new cache entries).
- `ux0:data/tww/settings.txt` is created on first start:
  `resolution=` (25-100, percent of the GX frame in each dimension, default 50,
  the size 01.41 used) and `float_tev=` (1 default, 0 for the exact combiners).
- The boot log adds `vita-phase-0.1ms` every 10 s: game logic with the draw-list
  encode (`game`), the encode alone (`painter`), `mDoGph_AfterOfDraw`
  (`after_draw`), audio, pad, the GX to GXM translation (`fifo`) and the draw count
  of the last batch.
- `mh3-aurora-vita-recorded-gx.patch` no longer repeats the `aurora_core.cmake`
  change already in `mh3-aurora-vita-gxm.patch`, so the GXM patch list applies
  to a clean checkout.

## 01.43: settings menu

D-pad right + Square opens a settings menu, as in sms-vita. Up and down choose
a row, Cross or right steps its value forward, left steps it back, Circle closes.
The game sees no input while the menu is open. Values that differ from the
default are green.

- SHOW FPS: the counter at the top of the screen.
- RESOLUTION: 100, 87, 75, 62, 50 (default) or 37 percent of the GX frame in
  each dimension. It applies at once: the EFB render targets are rebuilt between
  two frames (the old ones are retired behind the GPU's fences) and the boot log
  records `vita-resolution`.
- FAST COLOUR MIXING (NEXT START): the float TEV combiners of 01.42.

The menu writes `ux0:data/tww/settings.txt` on every change and reads it at
start-up. It is drawn by the GXM display callback directly into each finished
display buffer, so it adds no draws to the game.

## 01.44: every vertex program at the safe compiler settings

The 01.43 hardware run reached the title (after several minutes of first-run
shader compilation) and crashed when the save was loaded. The core dump holds
`Cg compiler error: fatal internal error` on the game thread, during the O3
compile of vertex program `23c61c0e983692c9` for Outset. The toon texgen fix
changed the source of the Outset vertex program that 01.38 had listed as
`423e4a681fc7ae43`, so the list of programs compiled at the safe settings no
longer matched. The compiler's fatal error ends the process before a fallback
can run, so all GX vertex programs now start at O1 without fast math (O0 as the
fallback). Fragment programs keep O3.

## 01.45: resolution measurements, icon trace and a profiling build

The 01.44 resolution test (menu, Outset) showed the game is CPU bound: outside,
37% and 100% both run at about 4.5 fps. In the first house the GPU starts to
limit above 75% (100%: ~9 fps with 32 ms of staging waits; 62% and below:
~12 fps, no waits). Changing the resolution while playing worked at every step.

- Button icons in message text (A, L, the stick...) are drawn as gaps. 01.45
  logs, once per icon number, the textures its J2DPicture holds (`vita-icon`).
- `-DTWW_VITA_PROFILE=ON` builds the game with `-finstrument-functions` and the
  sampling profiler from sms-vita (`vita_prof.cpp`): every 20 s the boot log
  lists the busiest functions of each thread as addresses, with the sampler's
  own address for the load offset. Build the GXM renderer for it with
  `-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY` and
  `-finstrument-functions -finstrument-functions-exclude-file-list=include/c++,/bits/,_deps,/extern/`
  added to `CMAKE_CXX_FLAGS`. The hooks slow the game down; read the shares,
  not the frame rate.

## 01.46: first profile results

The 01.45 profiling build (20 s windows of the game thread, instrumented, so
small functions are overstated):

| Outset outside | share | Grandma's house | share |
| --- | --- | --- | --- |
| `mDoGph_Painter` (draw) | 62% | `mDoGph_Painter` | 77% |
| GX translation (`fifo::process`) | 42% | GX translation | 48% |
| `GXCallDisplayList` | 40% | `GXCallDisplayList` | 34% |
| `dGrass_packet_c::draw` | 18% | HUD (`dDlst_2DMETER1_c`) | 13% |
| game logic (`fpcEx_Execute`) | 20% | `dKankyo_wave_Packet::draw` | 10% |
| `aurora_end_frame` | 10% | `GXEnd` (immediate 2D quads) | 19% |

Display lists and immediate primitives are translated on the game thread as
they are called. 01.46 removes two per-draw costs found there: the FIFO drain
timer (a clock read per drain; the log now counts `drains=` per frame) and the
uniform parameter lookups by name (`sceGxmProgramFindParameterByName` and a
`std::string` per sampler per draw), now cached per program. It also logs
24x24 palette textures bound to texmaps other than 0, for the message icons:
their pictures hold two C4 textures with RGB5A3 palettes, and only the ones
whose second texture is palettized are missing.

## 01.47: RESOLUTION AUTO

01.46 at 100% resolution (shaders cached): the game thread's frame went from
170-235 ms to 126-176 ms outside and from 72 to 54-57 ms in the houses, but
indoors the GPU now holds frames back (46-107 ms of admission wait a frame).

RESOLUTION AUTO, the new default, measures that wait over 1.5 s windows: above
12% of the frame time it steps the render size down (100, 87, 75, 62, 50%);
after three windows under 2% it steps back up. The window after a change is
not judged. The menu shows `AUTO` with the current size; a fixed percentage
still works as before.

The 01.46 icon trace shows the second palette texture of each message icon
resolves to a texture, so 01.47 logs which cache answers and how many opaque
texels a fresh conversion holds (`icon-palette`).

## 01.48: AUTO hysteresis

AUTO steps down after two busy windows (over 12% wait) or one over 30%, keeps
the size it left out of reach for 20 s, and steps up after four calm windows.

## 01.49: GX THREAD (experimental) and FAST GRASS

The 01.46 profile put 40-48% of the game thread in GX translation
(`fifo::process`), run inline at every `GXEnd` and display-list call.

- `GX THREAD (NEXT START)`, off by default: a worker on core 1 runs the
  command processor and owns the renderer while it does; the game thread
  (pinned to core 0) only appends commands and display-list copies, as
  upstream Aurora's threaded FIFO does. Every renderer access from the game
  thread (copies, frame end, texture objects, `GXDrawDone`) first waits for
  the worker, so the work runs in the same order as before. The log adds
  `vita-gx-thread-0.1ms worker=... game_wait=... publishes=...`.
- `FAST GRASS`, on by default and live: the outdoor grass (18% of the game
  thread outside) is one draw per room instead of one per tuft; the tufts'
  positions are transformed on the CPU. Tuft lists it cannot read fall back to
  the original path.

## 01.50: GX THREAD fixes

01.49 with GX THREAD stayed black at the logo: JFW's GP-hang alarm (one second
of `GXDrawDone`) called `GXSetDrawDone` from the OS timer thread while it held
the OS lock, and that thread then waited for the worker. Draw-done calls from
threads other than the game thread and the worker no longer touch the FIFO.
Thread roles are thread-local flags instead of stack ranges, the game thread
keeps its own core, and a wait for the worker longer than 3 s logs
`GX worker stall` with the worker's state.

FAST GRASS (01.49 log, Outset): about 700 fewer draws a frame and 25-30 ms
less game thread time (160-227 ms to 133-145 ms).

## 01.51: name and LiveArea

The bubble is titled "The Wind Waker" and released VPKs are named
`tww-vita-<version>.vpk`. LiveArea artwork stays out of git: run
`vita/tools/make_livearea.py ICON_ART BACKGROUND_ART vita/livearea` with your
own images and the build packs `vita/livearea/` when it exists.

01.50 log, GX THREAD on (per frame): Outset 75-128 ms game thread (sync 01.49:
133-160 ms), houses 42-62 ms (sync 54-57 ms). The worker is busy 50-97 ms and
the game thread waits for it 30-68 ms, at 4-6 sync points a frame.

## 01.52: fewer waits for the GX worker

- EFB copies (`GXCopyTex`, `GXCopyDisp`) are worker tasks in FIFO order
  instead of waits: the copy setters write a shadow of the copy state and each
  copy carries a snapshot of it. `GXPeekZ` reads the latest depth snapshot
  without waiting. RAM readbacks of copies (`aurora_flush_efb_copies_to_ram`)
  wait for everything first.
- `GX THREAD` has a third value, `FULL`: the worker also begins, seals,
  renders and presents frames, and `GXDrawDone` waits only for the previous
  frame, so the game thread runs one frame ahead of the worker.
- `JKRHeap::destroy`/`freeAll` wait for all queued GX work
  (`switchwaker-vita-gx-sync.patch`), as the worker may still read the heap.
- `GX THREAD` is on by default. AUTO resolution follows GPU staging waits
  instead of the frame admission wait, which with the worker also holds waits
  for the CPU.

## 01.53: GX tasks in host memory

01.52 corrupted a game heap when loading a save: a queued copy's task was
built on the game thread from the current JKR heap and freed by the worker
(`run_next_task` -> `JKRExpHeap::do_free` on the worker). Tasks and their
queue nodes are now allocated in host memory.

## 01.54-01.55

- 01.54: settings.txt keeps GX THREAD FULL (the loader read every non-percent
  option as on/off).
- 01.55: with SHOW FPS, the render size (and AUTO's current step, in yellow)
  is shown under the FPS counter.

GX THREAD FULL (01.54 log) is slower than ON for now: the worker then also
seals, renders and presents, and it was already the longer of the two threads
(Outset at 62%: FULL 97-120 ms a frame, ON 67-85 ms; houses 49-52 ms vs 42 ms).
ON stays the default until the worker is cheaper.

## 01.56-01.57: worker profile

01.56 profile (Outset, GX THREAD on, worker thread): command processing 88% of
the worker, of which draws 63% (unmerged draw setup 26%: sampled texture
resolution 11%, uniforms 5%, bind groups 4%; index pushes 15%; pipeline state
8%), BP 7%, XF 6%, CP 3%. The profile build now leaves tiny accessors
(`read_u32`, `bswap`, staging size helpers...) uninstrumented, as their probes
dwarfed their bodies. With GX THREAD the game thread is pinned to core 0.

01.57: the worker/game thread role checks use the threads' stack ranges
instead of `thread_local` (each access was a call to `__emutls_get_address`),
falling back to the thread id if the kernel gives no range.

## 01.58: worker round 1

- Matrix loads (position, normal, texture, post-transform) that rewrite the
  same bits no longer mark the draw state dirty, so J3D's repeated matrix loads
  between shapes stop ending merged draws.
- Palette textures (C4/C8/C14X2) use the per-frame texture identity cache; the
  identity now includes the TLUT loaded in the texture's slot.

## 01.58 results and 01.59: 16:9

01.58 log: houses 38 ms a frame (26 fps, was 42 ms), Outset 59-96 ms at 50-62%
(was 67-85 ms), the worker 37 ms and 52-87 ms.

01.59 adds `SCREEN (NEXT START)`, 16:9 by default: `COS_ASPECT` is set from
settings.txt in `pc_harness_init` (SwitchWaker's widescreen code, see its
docs/WIDESCREEN.md: wider camera, HUD at the edges, anamorphic 640x480 EFB), and
the first frame sets Aurora's `AURORA_VIEWPORT_16_9` policy, which renders into
a 16:9 target (960x540 at 100%) and presents it across the screen.

## 01.60: audio, title sparkle

- 01.59 log (16:9, 62%): Outset ~49 ms a frame, GPU-bound (42-45 ms waiting
  for a staging set), worker 47 ms; houses 39 ms with ~24 ms staging waits.
- `AUDIO (NEXT START)`, on by default: the muted Vita patches' early returns
  are run-time checks (`tww_vita_audio_muted`, switchwaker-vita-audio-option.patch),
  and the build links cos_sdk's AI/DSP/DTK with Dolphin's DSP HLE from
  RecompCore (`native/tools/fetch_recompcore.sh`; `vita_dsp_common_shim.cpp`
  replaces the shim's mmap). The DSP interrupt and AI DMA threads, and every
  game OS thread, run on core 2.
- `TITLE SPARKLE`: the logo's sparkle (particle and `mModel_kirari`), cut by an
  earlier build because it crashed, is back as a live option.

## 01.61 / 01.62: audio boot fixes

- 01.61: the SDK audio code read MEM1 size from aurora-up's `AuroraConfig`, whose
  layout differs from the mh3 Aurora the game links; `tww_vita_mem1_size()` now
  supplies 128 MiB.
- 01.62: the DSP interrupt and AI DMA threads, and every game thread started
  through the thread_start hook, may run on any user core
  (`SCE_KERNEL_CPU_MASK_USER_ALL`). Pinned together on one core, the DSPHLE boot
  hung with a black screen.
- 01.62: a watchdog thread logs `vita-watchdog no frame ended for N s` with the
  last milestone when no frame ends for 15 s, so a log tells a hang from a slow
  load.

## 01.63: background shader compiles

- A GX program that no cache holds is translated and compiled on a thread of
  its own (core 2, below the game, GX worker and audio). Until it is ready,
  draws that use it are skipped instead of freezing the game (a vertex program
  took 18.6 s at the first roll). The FPS line shows `SHADERS` meanwhile.
  Settings: BACKGROUND SHADERS (live); OFF compiles in place as before.
- `ux0:data/tww/shaders/glsl.index` maps each program's GLSL to its
  translated Cg's hash, so a program in `cache.pack` loads without the
  regex-based GLSL-to-Cg translation, which took seconds per program and
  caused the multi-second frames of the title screen. The first start of this
  version builds the index, so graphics may appear gradually that once.

### Reusing a warmed Vita shader cache

A hardware session can seed another installation running a compatible
build. Exit the game before copying the cache. Take both `cache.pack`
and `glsl.index` from the same snapshot of `ux0:/data/tww/shaders/`.
If either is missing, preserve the entire shader directory for inspection,
including any per-shader files. The performance log records compilation
events and identifies cases to replay on the destination.

For a fresh installation, place the pair together under
`ux0:/data/tww/shaders/` before launching the game. Keep an existing
shader directory as a backup if testing a different cache. The renderer
uses the index to look up cached GXP binaries as needed. Keep BACKGROUND
SHADERS enabled so variants missing from the snapshot can still compile
in the background. Test with the same build and shader settings used to
create the snapshot. Replay the same scenes and check the boot log for
new compilation of variants already in the snapshot.

## 01.64: no black band at the bottom

- Aurora keeps GX's 640x528 EFB (games use the rows under the picture as
  scratch), but TWW shows 480 of them. The Vita presented the whole EFB, so
  the bottom ~9% of the screen was black. The EFB target is now 528/480 taller
  and presentation pushes the scratch rows below the screen.

## 01.65: intro restored, button icon test

- The legend and the Outset prologue play again. SKIP INTRO (NEXT START), off
  by default, skips them as before (`COS_QOL_SKIP_INTRO`).
- Message button icons are J2DPictures with two C4 textures, blended so the
  second one gets all the weight; on the Vita they draw as gaps. BUTTON ICON
  FIX (live, on by default) draws such a picture with that texture alone on
  texmap 0, which looks the same (`switchwaker-vita-icon-single-texture.patch`).
  Whether it shows the icons tells if the fault is in sampling a palette
  texture on texmap 1 or in the texture itself.

## 01.66: icon trace

01.65's BUTTON ICON FIX did not bring the icons back. 01.66 applies it whenever
the colour blend gives the second texture all the weight, logs the first
pictures it applies to (`vita-icon-fix`), and logs the whole GX draw state
(TEV stages, konstant and register colours, blending, alpha test, textures)
of the first draws that sample a 24x24 C4 texture with two or more TEV
stages (`icon-draw`).

## 01.67: icon trace armed by the game

The 01.66 trace spent its reports on the title screen, where the fix did apply;
the message icons still sampled two textures. 01.67 logs each message icon
picture as it is drawn (`vita-icon-draw`: texture count, blend constants,
alpha, position) and only then arms the renderer's `icon-draw` trace.

## 01.68: button icons

The 01.67 trace showed the icon draws had the right textures and TEV state,
so the fault was in the vertices. `J2DPicture::draw` writes its texture
coordinates with `GXTexCoord2s16(0x8000, ...)` into a U16 attribute with 15
fraction bits: the FIFO takes the raw bits, 1.0. Aurora's immediate-mode
writer converted the value instead, clamping -32768 to 0, so every icon
sampled one transparent corner texel. Integer writes now keep their low bits
as the hardware does. The 01.65 single-texture workaround and its menu entry
are gone.

## 01.69: GPU pass counters and a profiling build

GX THREAD FULL (01.68 test) gained nothing: the worker's translation is the
limit outside (~100-140 ms a frame for ~800 draws) and close to it inside.
01.69 adds `vita-gpu-per-frame-x10` (GPU scenes, their pixels, depth
loads/stores, EFB-to-texture copies, all per frame times ten) to the 10 s
lines, and ships with a profiling build of the same version.

## 01.70: the worker's core, and where the game waits for it

01.69 measurements (house, Omasao): ~54 ms of CPU a frame whatever the
resolution (18.5 fps at 37-50%); above that the GPU sets the pace and scales
with pixels (14 fps at 62%, 10 at 75%, 6.3 at 100%), with 8 GPU scenes and 2
EFB copies a frame. Outside the worker alone takes ~107 ms. The profile shows
the game thread waiting in GXDrawDone for the worker for nearly half its time
in the house, and the audio thread busy enough to matter.

- Game threads (audio included) and the DSP/AI threads run on cores 0 and 2;
  core 1 is the GX worker's alone.
- `wait-stack` lines: the call stacks (6 return addresses, with the runtime
  address of `producer_acquire` to relocate them) where the game thread waits
  over 0.3 ms for the worker, summed per 10 s.

## 01.71: GX THREAD FULL without the frame-end drain

01.70 results (62%): with core 1 to itself the worker got faster (house
43 -> 33 ms, outside 107 -> 77 ms a frame). The house is now GPU-bound
(~26 ms staging waits, 13.8 fps) and outside the game thread is the limit
(~110 ms, 7.4 fps). In FULL the wait stacks put 48 ms a frame (house) in
`GXSetDrawDone` -> `drain()`: JUTVideo's frame-end draw-done still waited for
the whole FIFO. It now waits for the previous frame, like `GXDrawDone`.

## 01.72: CMPR AS DXT1

01.71 in FULL: the frame-end drain is gone, but FULL is still slower than ON
(house 11.5 vs 13.8 fps, outside ~7.9 vs ~7.4-8): in FULL the worker also
waits for the GPU (45 ms in the house), in series with its translation. ON
stays the default.

CMPR AS DXT1 (next start, on by default): GX CMPR textures (DXT1 in 8x8 tiles,
big-endian colours, reversed index bits) are reordered into GXM's swizzled
UBC1 instead of being expanded to RGBA8: an eighth of the memory and of the
GPU's texture traffic, and no expansion on the CPU. Power-of-two sizes (or one
level); levels under 4x4 are dropped. A transparent texel of a 3-colour block
is black in DXT1, the midpoint in CMPR, so filtered cut-out edges may darken a
little. Levels go in whole through `gl::write_texture_packed` /
`TextureStorage::upload_packed`.

## 01.73: GPU TIMING

01.72's CMPR AS DXT1 changed nothing measurable (house 13.5 fps, staging wait
27 ms as before; outside 7.4 fps): the GPU is not limited by texture reads.
With three staging slots the CPU runs ahead of the GPU, so the ~74 ms a frame
in the house (62%) is GPU time; it grows with pixels (~0.23 ms per thousand
EFB pixels, ~23 ms fixed). GPU TIMING (live, off by default, slow) finishes
every scene at its end and logs, per place in the frame,
`vita-gpu-scene N: ms avg, kpixels, draws`.

## 01.74: SHADER TEST

01.73's GPU TIMING (62%, each scene finished on its own): one scene takes
nearly all the GPU time, the main 3D pass, 91 ms with ~270 draws in the house
and 120 ms with ~700 draws outside; the other scenes (copies, palette
conversions, the 2D pass, the display blit) add ~15 ms together. SHADER TEST
(next start, diagnostic) tells how much of that is fragment shading: GREY
makes every GX fragment program output flat grey (the TEV, textures and alpha
test compile away), NO ALPHA skips only the alpha test (no discard, so the
GPU can reject hidden fragments before shading them).

## Integration points

- Use [SwitchWaker at `1080514`](https://github.com/centollOS/SwitchWaker/tree/108051434f2f67437947e78015b3dd409be6e1c6)
  as the first game-source baseline. Its native build requires Aurora's GX,
  OS, DVD, CARD and THP interfaces, among others. Start with the USA revision
  0 build so the existing PC test disc can serve as a reference.
- Apply [the ARM32 source patch](patches/switchwaker-arm32.patch) from the
  SwitchWaker checkout. It addresses the first compile errors in the logo,
  message and heap units. These units can be compiled against Aurora's
  headers and SwitchWaker's generated runtime-asset stubs before linking the
  rest of the engine.
- Evaluate [Grarak's Aurora GXM backend at `93f167c`](https://github.com/Grarak/mh3-wii/tree/93f167caadb46a7bd83351d65068b43ca0949f6e/aurora-main).
  Its Vita build uses GXM, with a shader bank generated for Monster Hunter Tri.
  SwitchWaker uses Aurora at `3227d76` with its own patch series.
  The first boot uses the GXM fork for graphics and the pinned SwitchWaker
  Aurora for DVD.
- Use `sms-vita` as the reference for file paths, Vita input, logging and
  runtime shader compilation. Use the native game build to identify the next
  graphics compatibility work as it reaches the actual boot path.

### 01.75

- SHADER TEST results (exterior, 62%): GREY cut the main 3D scene from ~120 ms
  to ~7.5 ms; NO ALPHA only to ~114 ms (house 91 -> 70 ms). Per-pixel shading is
  the GPU cost, not discard.
- FAST TEXCOORDS (NEXT START, default ON): direct GX texture samples no longer
  emulate the s24 fixed-point texture coordinate per pixel (integer work on the
  SGX). The vertex shader writes the normalised UV, so the fragment sample is a
  non-dependent read; the LOD bias moves to the GXM sampler (1/8 steps) and fog
  depth is computed in floats. Indirect stages keep the exact path.

### 01.76

- 01.75 results: house main scene 91 -> 44 ms, exterior ~120 -> ~94 ms (673
  draws). But every GX vertex program changed, and vertex programs compile at
  O1 without fast math (the O3 compiler faults on them): 10-37 s each, so
  SHADERS stayed on for a long time.
- FAST TEXCOORDS now has three values: OFF, PIXEL (default: the fragment shader
  scales the float UV, so vertex programs stay as before and keep their cache)
  and VERTEX (01.75's behaviour: non-dependent reads, long vertex recompiles).

### 01.77

- 01.76 PIXEL results: house main scene 55 ms (VERTEX 44, before 91), exterior
  91 ms (VERTEX 94, before 120). House ~16 fps; exterior ~8 fps with the game
  thread at ~110 ms. PIXEL stays the default.
- SHADER TEST gains NO TEXTURES (every sample is a constant, the TEV maths
  stays) and NO FOG, to split the remaining exterior cost.

### 01.78

- 01.77 results (main scene): NO TEXTURES exterior 92 ms (no change), house
  ~45-52 ms; NO FOG exterior 44 ms (from 91), house 13-16 ms (from 55). Fog is
  the GPU cost.
- SHADER TEST gains FOG NO RANGE (fog without the range adjustment) and FOG
  FIXED Z (fog maths kept, no fragment-position reads), to find which part.

### 01.79

- 01.78 results (exterior main scene): FOG FIXED Z ~46 ms, FOG NO RANGE ~51 ms,
  NO FOG ~44 ms, full fog ~91 ms. The range adjustment (per-pixel screen-x table
  lookup) is ~40 ms; the depth read itself ~5 ms.
- FOG (NEXT START): FULL (as GX), FAST (default, no range adjustment: fog is a
  little lighter at the screen edges), OFF.

### 01.80

- 01.79 FOG FAST: exterior main scene ~51 ms, house ~20 ms. Now the CPU side
  limits: exterior game thread ~110 ms (painter ~50 ms of it); house game thread
  ~36 ms plus ~36 ms in aurora_end_frame (drain of the GX worker + frame seal).
- DRAW DISTANCE (live, switchwaker-vita-draw-distance.patch): 100/75/50/35 % of
  the stage cull distance given to mDoLib_clipper.
- Test plan: GX THREAD FULL again now that the GPU is no longer the limit (it
  overlaps the worker's drain with the next game frame).

### 01.81

- 01.80 GX THREAD FULL test: house ~24 fps (game thread ~40 ms, painter ~29 ms,
  worker ~40 ms, no submit wait); exterior ~7.7 fps (game ~129 ms, painter ~66 ms,
  worker ~91 ms). FULL is now the default.
- CPU PROFILE (LOG) option (switchwaker-vita-cpu-profile.patch): every 10 s the
  log gets the execute and draw passes' time, the painter split by its
  PC_GPU_GROUP buckets, and the 14 costliest process names (d_procname.h, hex)
  in execute and draw, each process's own time with nested processes taken out.

### 01.82

- 01.81 CPU PROFILE, exterior (game ~122 ms): painter ~61 ms (opa list ~27,
  "pre" ~11 = the wait for the GX worker, 2D ~6, xlu_bg ~4), execute ~39 ms
  (PLAY_SCENE ~7.4, PLAYER ~4.3, 8 KAMOME ~3.5, BRIDGE ~3, KB, KYEFF, DK, CAMERA,
  ~10 NPCs ~1 ms each), draw pass ~22 ms (PLAY_SCENE ~8: collision, grass, trees,
  particles; PLAYER ~2, BRIDGE ~2). House: game ~40 ms with ~11 ms of it waiting
  for the worker (~40 ms, ~100 us per draw): the worker limits the house.
- CPU PROFILE also splits the GX worker (vita-worker line): draw decode and its
  parts, the GXM render and the present.

### 01.83

- 01.82 worker split (house, worker ~40 ms unprofiled): the draw commands ~22 ms
  real, but an unmerged draw's own parts (pipeline, textures, uniforms...) only
  ~8 ms of ~400 draws; the GXM render ~5.5 ms, present ~0.3 ms. The rest is the
  merged primitives and the BP/CP/XF registers; 01.82's per-call timers cost
  ~11 ms themselves.
- The worker profile now times one GX command in eight, by kind (merged and
  unmerged draws, BP, CP, XF, indexed XF), and counts every command.

### 01.84

- 01.83 sampled worker profile (the timer costs ~0.85 us per timed command, taken
  out here): house ~4,000 merged primitives (~2 us each, ~8 ms), ~400 unmerged
  draws (~44 us each, ~17 ms), ~18,800 BP writes (~2 ms), ~3,400 XF loads (~2 ms),
  render ~5.4 ms. Exterior: ~11,000 merged (~22 ms), ~840 unmerged (~37 ms),
  ~30,000 BP, ~6,500 XF, render ~10.7 ms.
- FAST STRIPS (live, default on): a run of the same draw command merging into the
  last draw is taken in one pass (one staging check, the vertex blocks appended,
  one index push) instead of per primitive.

### 01.85

- 01.84 FAST STRIPS: house worker ~49 -> ~44 ms (profiled), ~20 -> ~22 fps;
  exterior worker ~106 -> ~93 ms, but the exterior stays at ~8 fps: its game
  thread (~122 ms) limits it. No visible errors.
- CPU PROFILE now also splits the play scene's own work by named marks
  (vita-cpu-scene: d_* in its draw, e_* in its execute), J3D material packets
  into material load, shape matrix loads and shape display lists
  (vita-cpu-j3d), and the costliest top-level packet kinds by vtable
  (vita-cpu-packets; the ELF names them). switchwaker-vita-cpu-profile.patch
  now also covers J3DPacket.cpp, J3DDrawBuffer.cpp and d_s_play.cpp.

### 01.86

- 01.85 exterior painter by packet kind (vtables named from the ELF; runtime
  text is the ELF's + 0x1b000): dGrass_packet_c ~17-20 ms, J3DMatPacket ~14 ms
  (~90 per frame; ~10 ms of it the shape display lists), dKankyo_wave ~2 ms,
  vrkumo ~1 ms, dTree ~1.5 ms. Play scene: dAttention_c::Run ~7 ms, grass
  execute ~2 ms and draw-list ~2 ms. House without profiling: ~27 fps.
- FAST GRASS keeps the tufts' own primitives (strips, fans) instead of expanding
  them into triangle lists: about half the vertices to transform and send.
- GRASS DENSITY (live): 100, 50 or 25 % of the tufts.
- CPU PROFILE marks inside dAttention_c::Run (a_*).

### 01.87

- 01.86 grass: the packet ~17-20 -> ~12.5-14 ms at 100 %, ~6.5-9.5 ms at 50 %,
  ~3.5 ms at 25 %; exterior ~8.5 -> ~9 fps (the game thread stays ~108 ms).
  dAttention_c's judgementStatusHd (a_status) is ~7 ms of the exterior frame.
  The painter's "pre" (~11 ms in the house and outside) matches the game
  thread's wait for the worker (game_wait).
- Wait report: the callers of producer_acquire and of gl::on_render_thread
  (__builtin_return_address; the unwinder stopped at producer_acquire), for
  waits of 20 us and more.
- CPU PROFILE marks inside dAttention_c::stockAttention (s_*).

### 01.88

- 01.87: the attention list (s_make_list) is the ~7 ms: dAttention_c::calcWeight
  ran fopAcM_SearchByID (a walk over every process) for the grabbed actor twice
  per actor. makeList now looks it up once, and SelectAttention skips an actor
  that shares no attention type bit with the player (its weights are 0 in both
  lists). Same results; d_attention.cpp joins switchwaker-vita-cpu-profile.patch.
- The game thread's waits are GXSetDrawDone/GXDrawDone (wait_previous_frame)
  and fifo::drain. GX QUEUE (live, 1 or 2 frames): with 2 the worker may still be
  rendering the frame before the previous one.
- Orca's sword tutorial (01.86 log, profile off): ~24-27 fps.

### 01.89

- 01.88 (profile off): exterior game thread ~122 -> ~111 ms (~9 fps) with the
  attention fix; house ~36 ms (~27 fps, the worker limits it). GX QUEUE 2 changes
  nothing: the ~10 ms wait moves from wait_previous_frame into a fifo::drain on
  the game thread each frame (drains=1), a full catch-up with the worker.
- The wait report now names drain's caller (second address).

### 01.90

- 01.89 wait report: the game thread's per-frame catch-up with the worker is
  JKRHeap::freeAll's tww_vita_gx_sync, from mDoGph_gInf_c::free (the painter's
  frame heap). That heap was filled two frames ago and beginRender's
  GXDrawDone/GXSetDrawDone has already waited for that frame (GX QUEUE 1 or 2), so
  its freeAll no longer syncs (switchwaker-vita-frame-heap.patch).
- Present: with a scaled EFB the shown height ended inside a texel row and the
  bottom screen row filtered in the scratch row below (a coloured line under the
  letterbox bars); sampling now stops half a texel inside the last whole row.

### 01.91

- 01.90 crashed outside (psp2dmp: data abort in write_data_grow's memcpy, a
  32 MB -> 64 MB realloc that failed): only fifo::drain emptied the FIFO, and the
  per-frame drain was the one 01.90 removed (drains=0), so the buffer grew without
  end. The FIFO is now compacted (processed bytes dropped, unpublished tail moved
  to the front) whenever the worker is idle: at GXDrawDone/GXSetDrawDone, at
  publish past 1 MB (try-lock, no wait), and in write_data_grow before it would
  grow. The gx-thread line logs the FIFO capacity (fifo_kb).

### 01.92

- 01.91 was slower outside (~6-7 fps, game thread 140-178 ms): its compaction in
  write_data_grow kept the FIFO at 64 KB and waited for the worker every time it
  filled (30-50 ms a frame), and moving the buffer inside GXBegin/GXEnd broke
  immediate-mode draws (GXEnd "not evenly divisible" warnings: GXBegin keeps a
  FIFO offset). Compaction now happens only at the frame start
  (GXDrawDone/GXSetDrawDone), with a try-lock; past 8 MB of capacity it waits
  for the worker there once.


### 01.93

- GX BATCH (OFF / 16 KB / 64 KB, live, default 16 KB): display lists and
  immediate-mode draws no longer wake the GX worker one by one (~1400 publishes
  a frame outside). The game thread gathers that many bytes first; frame ends,
  tasks and renderer hand-overs (producer_acquire publishes the held-back bytes
  before it waits) still hand everything over, so the order is unchanged.
- FAST ARRAYS (live, default ON): vertex arrays are deduplicated within a frame
  by a hash of 3 x 64 bytes (start, middle, end) instead of all their bytes.
- REAL SHADOWS (live, default ON; switchwaker-vita-real-shadows.patch): OFF
  refuses real (projected) shadows, so dComIfGd_setShadow draws the round one.
- The settings menu rows are 17 px so the 23 rows fit the screen; the settings
  log line adds gx_batch, fast_arrays, real_shadows and grass.

### 01.94

- The settings menu scrolls as sms-vita's does: 18 rows on the screen (20 px
  again), "X-Y OF N" at the top right, L/R a page up or down. 01.93's 17 px rows
  are gone.

### 01.95: CORE LAYOUT

01.94 results (outside on Outset, 62%): ~8.5 fps, game thread 113-117 ms.
GX BATCH cut publishes from ~1380 to ~57 a frame with no change in fps (the
wakes were cheap); REAL SHADOWS OFF ~+0.3 fps (GPU scenes 100 -> 59, copies
30 -> 10); GRASS 50% no change there; DRAW DISTANCE 35 ~10.3 fps (draws 860 ->
620). Profile at DRAW DISTANCE 35: actor logic (execute) ~31 ms, draw pass ~19
ms, painter ~49 ms (~11.5 of it waiting for the worker); worker ~78 ms (634
unmerged draws ~40 ms, merged 13, render 8).

- CORE LAYOUT (next start, default MH3; vita_cores.cpp): MH3 lays the threads
  out as Monster Hunter Tri's port does: the game thread alone on core 0, the
  GX worker alone on core 1, the helper threads (the game's own threads through
  the thread_start hook, the DSP and AI threads) on cores 2 and 3 when
  CapUnlocker opens core 3, else on cores 1 and 2. Helpers always get two
  cores (01.62: on one core the DSP boot hung). CLASSIC is the 01.94 layout
  (helpers on cores 0 and 2).
- A start in MH3 writes ux0:data/tww/cores_pending and removes it after 600
  frames; a start that finds it uses CLASSIC once (`vita-cores ... fallback`).
- `vita-cores layout=... core3=... helper_mask=...` in the log; the menu shows
  MH3 3 CORES or MH3 4 CORES.

### 01.96: the frame-start wait for the worker

01.95 results (outside on Outset, 62%, CORE LAYOUT MH3 with CapUnlocker: 4
cores): ~14 fps where 01.94 had ~10, ~11 fps where 01.94 had ~8.5 (draws
~900). FAST ARRAYS ON and OFF measured the same. But a new wait appeared:
10-26 ms a frame in try_compact. The game thread now keeps the worker busy, so
the FIFO reached 8 MB, and try_compact tested the capacity (which never
shrinks): from then on every frame waited for the worker to finish.

- try_compact waits for the worker only once 3/4 of the buffer (at least 6 MB)
  is in use; the gx-thread line counts these waits (`forced_waits`, per 10 s).

### 01.97-pgo: the PGO training build

01.96 results (100% resolution, everything else default): no forced waits
(`forced_waits=0`); outside on Outset ~10.8 fps (game thread and worker both
~91 ms: the worker sets the pace), the house ~19.8 fps (~13 ms of GPU staging
waits at 100%).

The training build counts how often every branch of the game and of Aurora runs;
the release builds that follow are compiled with those counts (GCC PGO).

- `-DTWW_VITA_PGO=generate -DTWW_VITA_PGO_DIR=<dir>` on the game build, and on
  the Aurora build `-fprofile-arcs -fprofile-dir=<dir> -fprofile-info-section=gcov_info
  -fprofile-update=single -fprofile-prefix-path=<build dir>` in CMAKE_C/CXX_FLAGS,
  `-lgcov` in CMAKE_C/CXX_STANDARD_LIBRARIES, BUILD_SHARED_LIBS=OFF and
  ZSTD_LEGACY_SUPPORT=OFF (its HUFv05/v06 decoders leave R_ARM_BASE_PREL
  relocations that vita-elf-create rejects). Edge counters only: VitaSDK's libgcov
  is built without a libc and lacks the value and time profilers.
- vita_pgo.cpp writes every object's counters (the gcov_info section) as one
  stream, ux0:data/tww/pgo.stream, every 3600 frames and whenever the settings
  menu closes (`vita-pgo dump ...` in the log).
- On the build machine: `arm-vita-eabi-gcov-tool merge-stream pgo.stream`
  writes the .gcda files under <dir>; then `-DTWW_VITA_PGO=use` (game) and
  `-fprofile-use=<dir> -fprofile-prefix-path=<build dir> -fprofile-partial-training
  -Wno-missing-profile -Wno-coverage-mismatch` (Aurora) build the release.

### 01.98: the first PGO release

The profile comes from the 01.97-pgo training build (vita/pgo/pgo-01.97.stream,
2.6 MB): from the sword to the shield (Outset, the forest, Tetra's rescue,
the houses and the shop), ~45 minutes. `gcov-tool merge-stream` restored 959
game and 258 Aurora .gcda files; every object found its profile.

- The game and Aurora are built with `-fprofile-use=<dir> -fprofile-prefix-path=<build dir>
  -fprofile-partial-training -fno-profile-values -fno-vpt` (no value profile in an
  edge-only training run). Code not run in training keeps its normal -O3
  optimization. .text grows from 11.8 to 13.5 MB (hot code inlined and laid out).
- CORE LAYOUT counts a start as good after 120 frames instead of 600: 01.97's log
  fell back to CLASSIC because the start before it was closed early.
- To rebuild with a newer profile: repeat the training build and replace the stream.

### 01.99: the boat crash

01.98, 100%, from a new game to the pirate ship: outside on Outset 12-18 fps
(10.5-12 where ~900 draws), Link's house 13-18, the forest 6.5-8 (worker
~140 ms; at 100% the GPU also waits there). It crashed when the ship reached
MajyuE: the runtime shader compiler failed ("Cg compiler error: fatal internal
error"), and the next malloc, building a pipeline on the compile thread, took a
data abort in _sbrk_r. The FIFO had grown to 8 MB early on and stayed there.

- try_compact waits for the worker from 4 MB (3/4 of it in use), not 8, so the
  FIFO stays at 4 MB: 4 MB less heap, and no 4 -> 8 MB realloc (12 MB at once).
- `vita-heap used_kb=... arena_kb=... free_kb=... limit_kb=...` every 10 s
  (mallinfo), to see how close a session gets to the 96 MB heap.

The 01.99 hardware log reaches MajyuE room 0 from a save, records save events
and shows a 4 MiB FIFO during gameplay. The boat transition from 01.98 was
not part of that run.

### 02.00: resident room vertex arrays

The base background model of each room registers its original J3D vertex
arrays as the room finishes loading. Aurora puts the arrays in a read-only
mapped main-memory block. The experimental RESIDENT ROOM GEOMETRY menu option
(default OFF, live) selects that block for opaque, depth-writing draws whose
indexed attributes all match the registered data and sizes. Animated replacement
arrays and other GX draws use the existing staging path. The room drops its
registration on destruction. Recorded batches keep the allocation alive until
their existing GXM completion fence signals. Allocations are limited to 8 MiB
including retired blocks and fall back to staging if a block cannot be prepared.

Every performance window writes a vita-room-arrays line with the mode, the
number of unmerged draws that used resident arrays, the bytes actually copied
to the ordinary GX array staging buffers, and the current resident bytes.
Compare equal camera views and fixed resolution, discarding windows that
straddle a setting change. GX display-list decoding and index staging are the
same on both paths.

Hardware A/B at 100% in the Forsaken Fortress exterior (MajyuE, room 0).
Two full, adjacent windows per setting, excluding the menu transition.
Resident geometry covered 20 draws per frame and reduced staged attribute
copies from 366 to 105 KiB per frame (71%). FPS was 6.17 OFF and 6.25 ON.
The resident allocation was 264 KiB outside, 48 KiB inside (majroom), and
264 KiB on return. No visual anomalies were reported.

### 02.01: reuse material bindings between frames

REUSE MATERIAL BINDINGS (default OFF, live) reuses the texture and sampler
group of a previous frame when the current texture identities and sampler
registers match and the group is still cached. EFB render targets and
viewport-dependent arbitrary mip chains use the usual resolution path.
Each vita-material-bindings window counts cross-frame reuses and group
rebuilds. CPU PROFILE (LOG) also reports time in bind group preparation.

Hardware A/B at the same viewpoint and 100%, with resident geometry and CPU
profiling enabled throughout. The two complete windows on either side of the
toggle measured 5.95 FPS OFF and 6.04 FPS ON. With reuse on, 13,237 of 14,936
cross-frame group preparations reused the cached group (89%). Sampled group
preparation fell from 2.9 to 2.5 ms per frame. The GX worker still took about
164 ms per frame. The texture resolution part alone took about 8.7 ms per frame
with reuse on. No visual anomalies were reported. Both packages used regular
Release optimization without the earlier PGO profile.

### 02.02: preserve static texture bindings across unrelated framebuffer copies

STATIC TEXTURE REUSE (default OFF, live) keeps a previously validated static
texture binding when the current EFB copy maps contain no copy with that
texture address. Possible matches take the original lookup path. The texture
and palette identity and static-content validation stay in effect. Native,
generated, and no-cache textures keep their original copy revision checks.
Each vita-static-textures window counts the reuses that passed the additional
address check. Compare CPU PROFILE (LOG) texture time with the other options
unchanged.

Hardware A/B at 100% in the Forsaken Fortress exterior. The two full
windows on each side of the toggle measured 5.88 FPS OFF and 5.91 FPS ON,
with no reuse recorded in either ON window. Across the whole log, only
three of 110 ON windows reported any reuse (122 reuses total). No visual
anomalies were reported. Later outdoors, six full windows averaged
3.35 FPS and 142–171 ms per frame in synchronous GXM finish waits. This
counter combines multiple call sites, so the source of the waits was
not isolated by this log.

### 02.03: asynchronous depth snapshots

ASYNC DEPTH READBACK (default OFF, live) reads the GPU-rendered GXPeekZ
snapshot once its GXM texture fence signals. A pending snapshot keeps its
render target until it has been copied, and the game uses the last completed
snapshot while it catches up. The synchronous mode is available for A/B.
The vita-depth-peek line counts synchronous reads, asynchronous submissions
and completions, and total synchronous depth-read microseconds in its window.
The usual GXM finish counter still covers other GPU synchronization. Use a
viewpoint where the log records depth reads, and keep the camera and all other
options fixed when comparing.

Hardware log at 100%: the complete windows immediately around the menu
toggle in MajyuE ran at roughly 6.5–7.4 FPS and recorded no depth reads
in either mode. During the rest of the session, 124 asynchronous
snapshots were submitted and all 124 completed. The synchronous mode
recorded 183 reads (8.60 s cumulative readback time) in earlier startup
and gameplay windows. These readings establish that the asynchronous
path ran, but do not measure its FPS benefit at a matching viewpoint.

### Native 3D rendering roadmap

1. **Geometry preparation — partial.** The 02.00–02.08 experiments
   retain arrays, vertex packets and triangle indices for selected room
   backgrounds. The 02.12 registers Windfall background models at load
   and builds interleaved native vertex streams on first eligible use.
   Other models can still use the ordinary GX path.
2. **Material preparation — partial on GX.** The 02.01 and 02.02 reuse
   parts of resolved GX state. The optional 02.10–02.11 path prepares
   J3D material register lists for GX replay. The 02.10 hardware run did
   not exercise it. Native material records that combine shader,
   textures, samplers and raster state remain pending.
3. **Direct GXM submission — partial.** The 02.12 submits compatible
   Windfall background geometry with native GXM vertex attributes and
   resident indices. The game still supplies its material and texture
   state through GX, and the existing shader generator supplies the
   material equations.
4. **Fixed material shaders — pending.** The 02.12 uses a generated
   native vertex variant alongside the existing material equations.
   Fixed fragment variants for common opaque materials and cel-shading
   remain pending.

The 02.12 submitted 27–28 direct draws per frame at two Windfall
viewpoints and measured roughly 4–5% higher FPS than the final OFF
tranches after shader compilation. Another 12–13 candidate lists per
frame remained on GX for state-related reasons. These counters cover
the prepared background candidates. See [hardware results](TEST_RESULTS.md#0212-en-detalle).

The 02.13 experiment adds the Windfall wheel and its repeated gondola
model, and the island LOD models. These have immutable vertex arrays.
Draws still have to pass the opaque, depth-writing and layout checks.
The native path also requests reuse of resolved texture and sampler
bindings with their existing validation. GX still supplies dynamic
material state, and fixed shaders remain pending.

### 02.04: prepared room shapes

PREPARED ROOM SHAPES (default OFF, live) prepares the base J3D room model
of MajyuE at load. Geometry-only VAT0 lists are packed into a mapped
vertex stream and a 16-bit triangle index stream. A FIFO token replaces
the original draw list. On eligible opaque draws, the renderer binds the
prepared streams and resident attribute arrays directly on GXM. J3D
matrix updates, material commands and GX shader selection are unchanged.
Unsupported lists use the ordinary GX path. Queued tokens drain before
room destruction and recorded draws retain their buffers until GXM finishes.

Use GX THREAD and RESIDENT ROOM GEOMETRY to enable the prepared path.
Compare OFF and ON without changing the camera, resolution or other
options. The vita-prepared-shapes line counts prepared draws, FIFO
tokens that fall back to GX, and resident geometry bytes. Inspect visible
geometry and also exit and re-enter the room with the option enabled.

Hardware A/B at 100% in the Forsaken Fortress exterior. The last two full
OFF windows and first two full ON windows measured 7.17 and 6.74 FPS,
respectively. The direct path handled 20 draws per frame without fallback
for those lists. Staging wait rose from 56–59 to 74 ms per frame even
as sampled time in merged GX draws fell from about 18 to 10 ms per frame.
The 336 KiB main-memory allocation dropped to zero indoors and returned
to the same size on both trips outside. This is a single run with a fixed
view around the switch, so it motivates a memory-placement test.

### 02.05: compare prepared geometry in main RAM and CDRAM

ROOM SHAPES CDRAM (live, default OFF) switches prepared vertices and
indices to an identical copy packed in a shared 512 KiB CDRAM block.
A room owns its block through the recorded geometry, so it remains valid
until the GPU completes. Active and retiring blocks are capped at 1 MiB.
If CDRAM is unavailable, the existing prepared main-RAM copy is used.
Original attribute arrays and the GX material path remain the same in all modes.
Keep PREPARED ROOM SHAPES and RESIDENT ROOM GEOMETRY on to compare
OFF (RAM) with ON (CDRAM) at one viewpoint. The vita-prepared-shapes
line reports how many draws used CDRAM and the number of bytes reserved.

Hardware A/B/A at 100% in the Forsaken Fortress exterior. The three
complete RAM windows leading up to the first switch, the last three
complete CDRAM windows before switching back, and the first three complete
RAM windows after switching back measured 6.04, 6.42 and 6.08 FPS.
Every full CDRAM window used CDRAM for all 20 prepared draws per frame
before the viewpoint changed. A later CDRAM interval briefly reached
7–8 FPS and then fell back to around 6, so the size of the gain varied.
The 512 KiB reservation returned to zero on entering the interior.
Inside majroom room 3, synchronous depth readbacks took around 5 seconds
cumulative in several 10-second windows, while the wait for draw slots
was near zero.

### 02.06: optional fourth recorded GX staging slot

EXTRA DRAW BUFFER (live, default OFF) permits a fourth staging slot
when all three ordinary slots are busy. It has matching capacities and
uses the same GPU fence ownership as the other slots. The display queue
and GPU frame ring remain unchanged. The reserve attempted at startup is
3.5 MiB of CDRAM and 2 MiB of mapped main memory. A failed reservation
leaves the ordinary triple staging pool in use. The reserve is kept in
both test modes so toggling does not change memory residency.
The vita-extra-staging line reports the setting, whether the allocation
succeeded, and acquisitions per log window. Compare FPS and staging waits
at one exterior viewpoint.

Hardware results at 100% in MajyuE, excluding windows that crossed an
option switch: the last two full OFF windows, first three full ON
windows, and one full return-to-OFF window measured 6.42, 6.49 and
6.41 FPS. The fourth slot was acquired 16–17 times per full ON window.
Staging waits remained at about 77–86 ms per frame with ON. Later ON
windows with different GX command counts are excluded from that A/B/A.

### 02.07: retire draw buffers after final presentation

EARLY DRAW BUFFER RETURN (live, default OFF) queues the frame's active
GX staging allocation for retirement after its final readbacks and
presentation are submitted. The same last-use GXM fence controls when
the slot and dependent allocations are reusable. Mid-frame readback
flushes and skipped frames retain the normal path. This test does not
change the number of buffers. Compare with EXTRA DRAW BUFFER off.
The vita-early-staging counter records retirements initiated at frame
end. Compare staging wait and FPS with the previous path at an
unchanged exterior viewpoint.

Hardware A/B/A at 100% with EXTRA DRAW BUFFER on throughout. The complete
windows bracketing the first MajyuE toggle sequence measured 6.56, 6.23 and
6.32 FPS. In Windfall (sea room 11), matching-window groups of 5/8/7
windows measured 10.19, 10.12 and 10.00 FPS, with approximately 17 ms
of staging wait in all three groups. Early retirement ran for nearly
every ON frame. These logs show no repeatable gain from early retirement.
Windfall had roughly 14 scenes and five texture copies per frame at the
steady viewpoint, versus eight scenes and two texture copies in MajyuE.
The accompanying 02.06 log predates Windfall and disables CPU PROFILE
(LOG), so it is session context only.

### 02.08: prepared geometry in Windfall

The prepared room shape path now also builds the base background model
of Windfall (sea room 11). Registration uses the room number of the
background actor, so other ocean rooms keep their existing paths even
while Windfall is loaded. The existing memory limits, CDRAM option and
indexed opaque geometry checks still apply. If the base model is passed
to the preparer, the log records vita-prepare-room-shapes-windfall.
Compare PREPARED ROOM SHAPES OFF and ON at one Windfall viewpoint.

Hardware A/B/A at 100% in Windfall: three complete windows per group,
excluding toggle windows, measured 9.00, 8.87 and 9.22 FPS. ON submitted
27 prepared draws from CDRAM per frame and took the GX fallback for five
other prepared lists per frame. Geometry allocated 388 KiB in main RAM
and reserved 512 KiB in CDRAM. The sample reached 20 GXM scenes and eight
texture copies per frame. No repeatable FPS benefit is evident.

### 02.09: optional limit for projected shadows

REAL SHADOWS now offers FULL (the previous ON setting), LIMIT 2 and OFF.
LIMIT 2 admits projected shadows in the first two slots of the existing
shadow pool. Actors that use the ordinary shadow helper can then fall back
to round shadows when both slots are taken. The order is the game's
existing order for allocating shadow slots. Save settings 0 and 1 retain
their previous meanings. Compare FULL and LIMIT 2 in Windfall while
keeping the camera, resolution and other settings fixed. Look at scenes,
copies and frame time in the log, and note the visual shadow differences.
Vita hardware results pending.


### 02.10: prepared J3D model materials

PREPARED MODEL MATERIALS sends one seven-byte FIFO packet per supported
J3D material list. Aurora prepares lists when J3D builds them or at first
use if they already exist. An owned record stores BP and CP words in host
endianness and the validated offsets for XF. The GX worker replays them in
order through the existing register handlers. Live texture binding and
GX shaders continue to run. Unsupported lists and new lists beyond the
cache limits use the existing GX path. Byte comparison protects against
patched or reused double-buffered lists.

The setting is live, defaults to OFF, and requires a threaded GX mode.
It works alongside the existing prepared Windfall room geometry. Use
the same Windfall viewpoint at 100% and compare OFF, ON and OFF for at
least 35 seconds per mode. Keep CPU PROFILE off for this comparison:
the prepared lists bypass the original per-command timers. The regular
frame log has coverage and FIFO savings by window under
vita-prepared-materials, with prepared room draws reported separately.
Look for visual differences, then compare the FPS and GX worker time.
Direct GXM model draws and fixed native shaders remain pending.

The Windfall hardware log confirms the OFF/ON/OFF setting changes. The
prepared material counters stayed at zero, including the fallback
counter. That run did not exercise the optimization. The last two full
ON windows measured 14.00 FPS and the first two full return-to-OFF windows
measured 14.30 FPS with the same recorded scene and texture-copy counts.
The earlier OFF windows had higher render load. J3DPatchedMaterial::load
and J3DLockedMaterial::load still bypass the new hook in their regular
draw path. See the [full 02.10 comparison](TEST_RESULTS.md#0210-en-detalle).


### 02.11: cover patched and locked J3D material packets

Route the regular patched and locked material loads through the prepared
material list hook, alongside normal and shared loads. Texture binding
still runs before the list. Nested, non-threaded and unsupported lists
use the existing path. With PREPARED MODEL MATERIALS enabled, the new
vita-material-coverage line counts calls by J3D load path, calls bypassed
before queuing, and rejected sizes. A nonzero first_opcode records the
first unsupported command (low byte, with bit 8 set). Check
vita-prepared-materials for successful packets and FIFO bytes saved.
Vita hardware results pending.


### 02.12: direct GXM room geometry in Windfall

WINDFALL GXM DIRECT (default OFF, live) tries native GXM attributes and
resident U16 indices for compatible opaque, depth-writing draws in the
background models of sea room 11. The room registers its models at load.
On first use, the GX worker converts each eligible matrix group's vertex
data using the actual VAT and bound immutable arrays. Interleaved streams
have a 3 MiB budget and live through the existing batch completion fence.
Geometry with unsupported attributes, indices or texture-coordinate
generators follows GX. The renderer also uses the GX draw while an
optional vertex shader is pending or if shader compilation reports an
error. The order of submission is the original draw order.

The compact vertex variant uses hardware vertex fetch instead of the GX
word buffers. It preserves the existing projection, texture coordinate
scaling, material shader equations and dynamic uniforms. It still consumes
the material and texture state supplied by J3D/GX. A separate hand-written
fragment shader set and the removal of GX material state commands remain
pending.

For A/B/A in Windfall, enable GX THREAD FULL, RESIDENT ROOM GEOMETRY,
PREPARED ROOM SHAPES and ROOM SHAPES CDRAM. Use 100% resolution and hold
PREPARED MODEL MATERIALS, CPU PROFILE and GPU TIMING off. Start with GXM
DIRECT off and use the same view in all three modes. After switching on,
wait for the SHADERS label to clear before timing the ON window. Let each
stable mode run for at least 35 seconds. The vita-native-room log reports
submitted native draws, GX fallback while a shader is unavailable, current
resident vertex bytes, and the state, material and geometry fallback counts
for attempted prepared lists. The ordinary frame log reports frame rates
and the GX worker time. See the [Vita hardware results](TEST_RESULTS.md#0212-en-detalle).


### 02.13: Windfall geometry and material bindings together

WINDFALL GXM DIRECT now has three live modes. OFF disables native draws,
BACKGROUNDS selects the 02.12 route, and COMBINED also tries the Windfall
wheel, gondolas and LOD models. COMBINED requests cross-frame reuse of
validated texture/sampler groups for compatible native draws, including
backgrounds. The ordinary generated GXM pipeline supplies the shader
and raster state. GX continues to supply the material registers and
dynamic values, including lighting, transforms and texture animation.
Incompatible draws and draws waiting for a shader use GX.

For A/B/A, use BACKGROUNDS → COMBINED → BACKGROUNDS. Keep the same
camera and the 02.12 settings, with REUSE MATERIAL BINDINGS off so the
COMBINED-specific binding optimization can be measured. Wait for the
SHADERS label to clear and time at least 35 seconds per mode. Compare
presented FPS, GX worker time and native draws. The log's
`vita-native-room-coverage` line reports actual extra GXM submissions as
`objects`, cross-frame binding hits as `material_reuses` and the first
applicable reason for GX fallback per prepared list.

### 02.14: extended memory for the game VPK

The 02.13 VPK had `ATTRIBUTE2=0` and failed to allocate its 128 MiB MEM1
block. Game packaging now sets `ATTRIBUTE2=12` explicitly, matching the
verified 02.12 package. The 02.14 hardware run allocated MEM1 and reached
Windfall. See the [comparison](TEST_RESULTS.md#0214-en-detalle).

### 02.15: performance defaults

Settings now defaults to DRAW DISTANCE 35%, GRASS DENSITY 25%, and REAL
SHADOWS OFF (round shadows where the game provides them). These are
quality tradeoffs. The 01.94 Outset trial measured about 8.5 to 10.3 FPS
with draw distance reduced and about 0.3 FPS gained with projected shadows
off. The 01.87 grass trial measured about 8.5 to 9 FPS at 25% density.

RESIDENT ROOM GEOMETRY, REUSE MATERIAL BINDINGS, PREPARED ROOM SHAPES and
ROOM SHAPES CDRAM default to ON. WINDFALL GXM DIRECT defaults to
BACKGROUNDS. These choices carry forward the 02.00/02.01 work reductions,
the 02.05 CDRAM result and the 02.12 Windfall result. COMBINED remains
selectable for comparisons. RESOLUTION remains AUTO and GX THREAD
remains FULL. The combined effect of the new defaults is pending a
hardware run.

On the first launch, values matching the old defaults for these rows
move to the new defaults. Other saved values carry over. The settings
file is marked so subsequent selections are restored as saved. Settings
shows default values in grey.

For the next renderer test, compare projected-shadow FULL, LIMIT 2 and
OFF at the same Windfall viewpoint and fixed resolution. Record the
scene and texture-copy counts, GX worker time and presented FPS. The
02.14 comparison held at 18 scenes and seven copies per frame. The
shadow comparison can establish how much of that work belongs to
projected shadows before changing the EFB copy path.

### 02.16: GameCube graphics settings as the default

Default RESOLUTION, DRAW DISTANCE and GRASS DENSITY are 100%. REAL SHADOWS
and FOG are FULL. The profile uses GX integer TEV, fixed-point texture
coordinates and CMPR decoding with the GameCube edge interpolation.
The options for simplified rendering remain available in Settings.
Shader sources can change with these settings, so measure after the
shader compiler finishes. This is a fidelity target for the Vita port.

The recent renderer defaults carried over from 02.15 are RESIDENT ROOM
GEOMETRY, REUSE MATERIAL BINDINGS, PREPARED ROOM SHAPES and ROOM SHAPES
CDRAM ON, with WINDFALL GXM DIRECT set to BACKGROUNDS. These changes
reuse geometry and material bindings without lowering scene settings.

On upgrade, settings that match the previously saved factory profile
are migrated once. The 02.15 profile's 35% distance, 25% grass and
projected shadows OFF are restored to full. Other user selections
carry over. The new profile has yet to be benchmarked on a Vita.

Performance work now targets full graphics settings. Profile the main
3D pass with FULL fog at 100% and focus on reproducing GX's fog range
adjustment with cheaper shader instructions. The 01.78 trial scoped
that cost by disabling the adjustment. A replacement should keep the
adjustment and be compared against the full path for both its output
and its frame time.

### 02.17: restore the fast shader defaults

FAST COLOUR MIXING defaults to ON, FOG to FAST and FAST TEXCOORDS to
PIXEL. The player reported much better fluidity and no visible advantage
from the 02.16 values for these three options. The profile still defaults
to 100% resolution, draw distance and grass density, and FULL real
shadows. The 02.16 defaults for those three shader options migrate once
on upgrade. Other saved choices carry over.

### 02.18: keep CMPR textures compressed by default

CMPR AS DXT1 defaults to ON at the player's request, alongside FAST
COLOUR MIXING ON, FOG FAST and FAST TEXCOORDS PIXEL. The 02.16 and 02.17
CMPR default migrates on the first launch.

### 02.19: pair the depth-of-field framebuffer copies

PAIR FRAMEBUFFER COPIES is a live experiment with OFF as the default.
Aurora can attach a half-size Z16 depth copy and the following half-size
colour copy to one recorded EFB pass. The copies must read the same
rectangle and have no intervening draw, clear or palette conversion.
Both destination textures still get their original sampling, format and
filter in depth-then-colour order. Copies across staging boundaries and
offscreen or capture passes keep the ordinary path.

Use the same Windfall camera, 100% resolution and FULL real shadows.
Let shaders warm, then compare OFF → ON → OFF for at least 35 seconds
each, with GPU TIMING off. The log reports `vita-efb-copy-pairs`
alongside presented FPS, GX time and GXM scene counts. A recorded pair
removes an intermediate recorded pass. The two texture conversions still
run, and a reduction in hardware scenes or frame time requires a Vita test.
Check depth of field and the pause-menu background in each mode.

### 02.20: resident J3D geometry across stages

GXM DIRECT adds WORLD. While WORLD is selected, the normal archive
loader and the room and island LOD actors register compatible rigid J3D
models as they load. The geometry path packs indices and expands the
VTX1 arrays into GXM vertex streams at load time. Weighted envelopes
and cluster-deformed archives are excluded. The worker checks that the
actual arrays, GX layout, material and opaque depth-writing state match
before drawing. Unsupported lists and unavailable shaders use GX.
GX supplies the material state and animated matrices.

The WORLD pools cap mapped main RAM at 6 MiB for source arrays, 4 MiB
for prepared display-list geometry and 8 MiB for native vertices. Missing
allocations fall back to GX. The archive or actor owns its records, and
recorded frames retain their allocations through the GPU fence.

For the cross-stage run, leave RESIDENT ROOM GEOMETRY and PREPARED ROOM
SHAPES enabled. Select WORLD, then restart so startup and already-loaded
archives are covered. Compare with COMBINED using a separate launch and
the same save and graphical settings. Keep PAIR FRAMEBUFFER COPIES off.
Warm shaders before measuring. Play the same routes through Outset,
Windfall, Dragon Roost and an interior. The log reports room transitions,
models registered, groups packed at load, groups rejected at load, actual
WORLD GXM submissions and pool usage in the `vita-world-geometry` line.
Compare coverage, FPS and loading or visual regressions. Hardware
validation is pending.


### 02.21: shader usage survey

This build retains the 02.20 rendering paths and graphics defaults. The
renderer option `TWW_GXM_TEV_SURVEY` enables the survey for this VPK.
It leaves the existing shader cache, compiler and GXM DIRECT setting in
use. Regular builds can configure the renderer with the option off.

In `ux0:data/tww/boot.log`, `tww-tev: window` covers approximately
10 seconds on the rendering clock. `frames` includes skipped base
frames. `skipped` counts frames whose recorded draws were skipped.
The `use` rows count replayed GX draw packets that passed the frame
gate and bound a pipeline, after GX batching. They exclude interpolated
replays, copies, clears and presentation blits. `binds` counts pipeline
binds, including the first in each pass. `indices` is the
submitted index count multiplied by the instance count. `unbound`
counts eligible packets with no available pipeline. `overflow` counts
samples the bounded table could not store.

Each row includes these fields.

| Field | Meaning |
| --- | --- |
| `family` | Hash of the active GX TEV stages, their selected swap tables and the active indirect stages. This is a structural grouping for the Vita survey. The Cg sources can reveal additional equivalences. |
| `vs`, `fs` | Actual vertex and fragment program hashes. Match them to the cache names ending in `_v.cg` and `_f.cg`. |
| `route` | 0 ordinary GX, 1 GX fallback after attempting to bind a direct pipeline, 2 direct Windfall background, 3 direct Windfall object, 4 direct WORLD. |
| `tev`, `ind`, `tex`, `uv` | Stage counts and the bit masks of sampled texture and texture-coordinate slots. |
| `alpha`, `fog`, `ztex` | Packed GX alpha test (references in bits 0–15, compares in 16–21, operation in 22–23), fog enum and GX shader depth texture state. |
| `blend`, `depth`, `writes` | GX blend mode, source, destination and logic operation, packed depth test (function shifted left by one plus enable), and depth, alpha and color write bits (2, 1 and 0). |

`tev-location` marks stage and current room changes using the same
monotonic clock. A window can straddle a transition. Existing compiler
messages include shader ID, result and elapsed milliseconds. The time
stamp on compiler results lets the analysis identify windows with cold
compilation alongside steady-state use. Draw and index totals measure
use frequency. The survey adds logging overhead and cannot establish
an FPS gain or which program consumes the most GPU time.

Keep the shader cache and normal graphics settings. Play through a few
different scenes in a single run. Useful coverage includes a town and
interior, open sea, and combat with particles, with at least 30 seconds
in each. Open and close the map or pause menu during the run. Keep the
game running for a final 10 seconds so the last full window is written.
Copy `boot.log` before the next launch. Existing Cg captures can be
reused. Newly encountered program hashes can be matched to the files
the runtime stores in `ux0:data/tww/shaders`.


### 02.22: fixed WORLD fragment shader A/B test

Switch **FIXED WORLD SHADER** on in Settings to try the two-stage fragment
shader selected by the [02.21 survey](tev-survey-02.21.md). The switch is
live and defaults to OFF. Use GXM DIRECT = WORLD. The A/B build disables
the full per-shader survey to avoid its log overhead.

The test matches three captured alpha-always GLSL source hashes. It
substitutes a fixed two-stage combiner, retains both clamps and shares
the texture sample between the two stages after verifying the generated
sampler and coordinate expression are identical. Keep the original
vertex shader, uniform layout, fog and raster state for each variant.
The default shader path handles every unrecognized program, alpha-tested
materials and draws while the test shader is unavailable.

The test shaders compile on first use. Wait for an ON sample in which
`vita-fixed-world-tev` reports a nonzero `fixed` count and
`pending_or_failed=0` before timing. `eligible` counts matched draw
attempts, `fixed` counts submissions with the test shader, and
`pending_or_failed` counts attempted binds that fell back. Settings
changes have `vita-fixed-world-tev-toggle` markers.

Run OFF, ON, then OFF from the same camera position for 30–40 seconds per
setting after warmup. Compare only full telemetry windows within each
setting. An exterior view of Dragon Roost Island with island geometry
and the sea in shot is a suitable starting point from the current save.
Check the picture when switching, including fog, textures and shadows.
If the scene has no eligible packets, try a second camera position.
`boot.log` contains rendered frame and fixed shader counts for the run.


### 02.23: bundled shader bank and long-session profiling

The diagnostic VPK includes the captured `cache.pack` and `glsl.index`
from the earlier Wind Waker shader ZIP. To package a captured bank,
extract these two files and set the probe's CMake option
`TWW_VITA_SHADER_BANK_DIR` to that directory. The files install under
`app0:/shader-bank/`. The tested package contains 333 vertex and 877
fragment records. The input pack SHA-256 is
`9c83c13a8ca1fc13647140fda21fa6ae7e6ce053c16cc28e13768f20cc923df7`.
The index SHA-256 is
`c453252737c4b3e18b8a7ea1c79732971cea336de1eb6b7a0ccca8d98a723ecd`.

**BUNDLED SHADER BANK** defaults to ON and applies on startup. The Vita
checks its existing indexed cache first. On a miss, the bank can
supply a binary after the source identity, cached Cg digest, shader
stage and GXP format are checked. A bank miss uses the existing runtime
path. New programs still populate the writable `ux0:data/tww/shaders`
cache. The bank lives in the installed application.

`vita-shader-window` reports local and bank hits, compilations, jobs in
flight and gaps between frame endings of at least 250 ms.
`vita-shader-ready` reports queue time, Cg translation, compilation
with its file writes, and total job time. Slow GXM program loads of
25 ms or more appear under `tww-shader-program`. All three records
include a time reference to match zone and room changes. Frame gaps
can also come from loading, pausing or leaving the app.

For the long run, keep 100% graphics, WORLD and the bundled bank ON.
Keep the fixed shader OFF as per the [02.22 A/B result](tev-ab-02.22.md).
Play through the dungeon and at sea if available. Note visible freezes
or glitches and their locations. In one steady dungeon view with depth
of field, compare **PAIR FRAMEBUFFER COPIES** OFF, ON, and OFF for
30 seconds per setting with a fixed camera. Keep other experimental
options off for that comparison. Check blur and the pause background.
If a hotspot has depth reads, a separate **ASYNC DEPTH READBACK** OFF
and ON comparison can test the time spent in synchronous reads and
check depth-dependent effects. Use one change at a time.

Copy `boot.log` before the next launch. A ZIP of the shader directory
after the session supplies later programs and the updated local pack
for future builds. Hardware validation of the bank is pending.


### 02.24: review of 02.00–02.23, PGO restored, worker profile split

Review of the 02.00–02.23 experiments (Claude, 2026-11-30):

- Each prepared or direct path covers 20–34 of the 600–900 draws per frame
  (MajyuE and Windfall backgrounds and objects). Their measured gains
  (0–5%) match that coverage: the GX worker stayed at 71–91 ms per frame in
  Windfall, and the per-draw GX material work (texture resolution, uniforms,
  bind groups) still runs for every draw, direct or not.
- Several A/B runs were at 100% in views limited by the GPU, not the CPU:
  MajyuE showed 77–86 ms per frame of staging waits and up to 142–171 ms of
  GXM finish waits outdoors. CPU-side savings cannot show up in FPS there.
  Compare CPU work at a resolution where `staging` and `finish` stay near 0,
  or compare the GX worker and game thread times rather than FPS.
- 02.00–02.23 were built without the 01.97 PGO profile. 02.24 is built with
  it again (`-DTWW_VITA_PGO=use`, Aurora with -fprofile-use); functions
  changed since 01.97 get no profile and keep normal -O3.
- PREPARED MODEL MATERIALS (02.10/02.11) never prepared a list on hardware;
  its coverage counters (02.11) are still untested.
- The fixed WORLD shader (02.22) ran in a view where the worker (52 ms)
  set the pace, so a cheaper fragment shader could not change FPS there.
- Shader compiles: `vita-heap` (01.99) shows each runtime vertex compile
  taking the newlib heap from ~21 MB to ~80–87 MB of its 96 MB. That is
  the most likely cause of the 01.98 "fatal internal error" crash; a
  bundled bank or warm cache avoids the compile entirely.

02.24 changes:

- PGO build again.
- CPU PROFILE splits the worker's "other" time: `vita-worker-aurora-0.1ms`
  gives the time and count of Aurora commands (texture objects, TLUTs,
  array bases, tasks, prepared tokens); "other" keeps the rest.

### 02.25: the shader compiler in its own memory

02.24 log (100%, Dragon Roost, about 45 minutes): sea 13–15 fps; the
village (Atorizk) 8–24; Komali's house 16–23; outside the dungeon
(Adanmae) 6–9 with the worker at 130–150 ms and 60–90 ms of staging waits;
the dungeon (M_NewD2) 8–21 with no GPU waits. The new split showed Aurora
commands taking 27–150 ms of worker time in the village and outside the
dungeon. It crashed in the DSP's mail queue (CMailHandler::PushMail writing
through a null deque block) right after "Cg compiler error: fatal internal
error": heap used 80 MB, arena 97.9 of 98.3 MB. A vertex compile takes the
newlib heap from ~28 MB to ~85 MB; any other thread allocating then fails.

- The compiler (vitaShaRK allocators) gets a memory block of its own: the
  largest of 80/72/64/56/48 MB the system still has, as a sceClibMspace, for
  the whole run. `vita-shader-compiler-memory block_mb=...` in the log;
  `block_mb=0` means it fell back to the newlib heap.
- CPU PROFILE splits Aurora commands further: texture objects, TLUTs, tasks
  and the rest, with counts (`vita-worker-aurora-0.1ms`).

### 02.26: a vertex program the compiler cannot build

02.25 got a 56 MB compiler block (`free_user_kb=62464` left) and still
crashed on the same program, 0dc31afa345c5527_v ("GX Shader 5c74146e",
Dragon Roost): "fatal internal error" at O1 after 3.8 s, then at O0 in 9 ms,
then the uncaught "Runtime GXM compile failed" ended the game. So this one
is a compiler fault with that program, not memory, and a failed compiler
fails every later call at once.

- The compiler is restarted (shark_end + shark_init, same memory block)
  before each retry; vertex programs now try O1, O0 and O2 without fast math.
- A background program that still fails is marked failed and its draws are
  skipped, as while it was pending (`vita-shader-failed ...`), for every
  program, not only the optional ones.
- The compile thread runs on core 3 when CapUnlocker opens it
  (`vita-shader-compile-thread core=3`), away from the audio threads.

02.25 profile (100%, Dragon Roost dungeon, GXM DIRECT WORLD): game thread
57–68 ms, of which 26–32 ms waiting for the worker; worker 56–66 ms:
unmerged draws ~24 ms (430 draws), BP ~19 ms (18,000 writes), XF ~7 ms,
end-of-frame task ~9 ms (render 6.4 ms of it), the other Aurora commands
~3 ms. Tasks are the frame begin/end and framebuffer copies; their time
includes the frame's GXM recording and its waits.

### 02.27: a rewritten copy for programs the compiler rejects

The rejected program, 0dc31afa345c5527_v.cg from the player's card: a lit
vertex program (one channel, eight possible lights with distance and angle
attenuation, three texture coordinates from one UV). Two things in it are
unusual for the compiler: the light loop (`for (uint i ...)` with `continue`
and `ubuf.lights[i]` indexed by the loop variable) and `ubuf.nrm_mtx[in_pnmtxidx]`,
a variable index into a one-element matrix array.

- When a vertex program has failed at O1, O0 and O2, the last two retries
  (O1, O0) compile a rewritten copy: each light loop unrolled into blocks with
  a constant index (`{ const uint i = Ku; if (C) { } else { BODY } }`), and
  variable indices into one-element arrays made `[0]`. Same results; the
  original Cg stays the cache key. Logged as "rewritten O1 ...".

### 02.28: a safe shader compiler path, and prepared materials (phase 1, worker side)

**The Dragon Roost lava room crash (M_NewD2 Room13).** The 02.27 dump: a
prefetch abort with LR inside SceShaccCg, right after
`0dc31afa345c5527_v O1 without fast math ok=false` ("fatal internal error"
after 4 s). After that error the compiler is broken, and the 02.26/02.27
restart (shark_end/shark_init) faults inside it, so no fallback ever ran.

- Vertex programs compile the rewritten copy (light loop unrolled with
  constant indices, variable index into a one-element array made `[0]`) first,
  whenever the rewrite changes them; the failing original never reaches the
  compiler. If the compiler rejects a rewrite with an ordinary error, the
  original is tried with the same settings. The original Cg stays the cache key;
  programs already in the cache are not recompiled.
- The compiler is never restarted. After a "fatal internal error" it is not
  used again in that run (`vita-shader-compiler-broken`): new programs wait for
  the next start, their draws are skipped meanwhile.
- `<id>.attempt` in ux0:data/tww/shaders is written before a compile and
  removed after it succeeds. A program left with one (the game died while
  compiling it) is retried once at O0; with two, or after a failed compile, it
  is skipped from then on (`vita-shader-failed ... skipped`). Deleting the file
  retries it.

**Prepared materials, worker side (PREPARED MATERIALS, on by default; the menu
key changed, so a saved OFF from the old 02.10 option does not carry over).**
A texture-state generation is bumped by everything that can change what a
draw's sampled textures resolve to: texture objects and TLUTs that differ,
texture BP registers that change, TLUT loads, EFB copies and copy evictions,
texture invalidations. A draw whose pipeline, texture generation and frame are
the previous draw's (the shapes of one J3D material, the quads of one particle
emitter, the panes of one 2D picture) reuses its texture bindings and bind
groups instead of resolving every texture and rebuilding/hashing the
bind-group key (textures + bind groups were ~6 ms/frame of worker time in the
dungeon). `vita-prepared-materials reused=/resolved=` counts both per log
window. The 02.10 material tokens (the same registers replayed from a copy:
fewer FIFO bytes, no worker time saved) stay off.

**Honest worker numbers.** The CPU profile times one command in eight with
`sceKernelGetProcessTimeWide`, and the timer's own cost was inside every
sample: ~18 000 BP registers a frame showed as 17–19 ms, while the whole worker
was busy 43 ms (`vita-gx-thread worker=`) against a profile sum of ~60 ms. The
new `vita-worker-real-0.1ms` line measures the timer and takes its cost out
(one read per sampled command, ~13 per sampled unmerged draw). It decides
where the next material work goes.

### 02.29: XF lighting in float for the compiler

02.28 held: the lava room no longer crashes. But the rewritten
0dc31afa345c5527_v still ended in "fatal internal error" (4 s, same as the
original), and after it the compiler took no new program for the rest of the
run (30 programs deferred, among them the effect of the water pot thrown on
the lava).

- The lit-channel code accumulates rounded 8-bit values in emulated integer
  vectors and ends with `(material * (lacc + (lacc >> 7))) >> 8`. Every value
  stays an integer below 2^17, so the rewrite now does the same arithmetic in
  float (round, clamp, floor of a division by a power of two): exact, and the
  Vita GPU has no integer ALU. Applied to every newly compiled lit vertex
  program; the original Cg stays the cache key.
- First try: float lighting, light loop kept, O1. If that ends in a fatal
  error (or the game dies), `<id>.try` keeps "1" and the next start tries once
  at O0 with the loop unrolled; a second failure skips the program for good.
  The 02.28 `.attempt` files are ignored, so 0dc31afa345c5527_v gets its chance.
- Programs deferred after a fatal error are logged as "deferred", not "skipped".

02.28 numbers (dungeon, `vita-worker-real-0.1ms`): BP is ~5–7 ms a frame, not
17–19; unmerged draws 20–33 ms; the frame tasks (begin/end frame, copies)
8–80 ms. PREPARED MATERIALS reuses 60–75% of the dungeon's draws.

### 02.30: no freezes after a compiler failure; the bad program goes last

02.29: the float lighting did not help; 0dc31afa345c5527_v still ended in
"fatal internal error" (4.3 s at O1, 16375 bytes). After that, 25 programs
were deferred, and the game froze 13 times for ~15 s (6-13 s in 02.28): each
waiting program was still translated on the compile thread, and draws whose
pipeline is not compiled in the background waited for it.

- After a fatal error, waiting programs are not translated (`vita-shader-deferred`),
  no new program is queued, and every pipeline skips its draws instead of waiting.
- A program with a `.try` file (it broke the compiler, or the game died while
  compiling it) is moved behind every other waiting program, so they reach the
  cache first and nothing else is lost if it breaks the compiler again.
- 0dc31afa345c5527_v kept "1" from 02.29: the next start tries it once at O0
  with the light loop unrolled; if that fails too it is skipped for good.

### 02.31: SHADER LAB

02.30: no more freezes, and 0dc31afa345c5527_v waited at the end of the queue,
but a second program broke the compiler first: d1049a836ed81efd_v ("GX Shader
8b531d82", 14848 bytes, fatal after 4.2 s at O1). Two lit vertex programs now.

SHADER LAB (menu, on by default) runs when the compile thread starts. Every
vertex program with a `.try` file is compiled in reduced copies, simplest
first, results in ux0:data/tww/shaders/lab.txt and `vita-shader-lab-result`:

1. `nolight-O1`: the lit channel replaced by a constant (is it the lighting?)
2. `light1-O1`: one light instead of eight (the number of lights?)
3. `noattn-O1`: no spot/distance attenuation
4. `nolight-O0`, 5. `full-O0`: the optimizer?

A fatal result stops the lab for that run (the compiler is broken until the
next start); the next start goes on with the next copy. A compile the game
did not survive counts as fatal. Every log repeats the whole table.

### 02.32: the real cause: the compiler ran out of memory

The lab's first answer (`0dc31afa345c5527_v nolight-O1 fatal`, 4 s) ruled out
the lighting: the program fails even without it. Going back over every log:

| build | compiler memory | vertex programs ok / failed |
|---|---|---|
| 01.98-02.24 | newlib heap | 14-23 ok / 0-1 failed |
| 02.25-02.31 | 56 MB block | 0-1 ok / every one failed |

Vertex programs that compiled on the heap took 13-46 s; since 02.25 they all
stop at ~4 s with "fatal internal error": the 56 MB block (02.25) was too
small. 02.24's crash was the other side of it: on the heap alone, the
compiler took everything the game had left.

- The compiler still allocates from its block first (now up to 60 MB), and
  only what does not fit comes from the newlib heap, capped at 40 MB so the
  game keeps its share. `Compiler returned ... heap_overflow_peak_kb=` shows
  how much each compile needed beyond the block.
- Fresh failure markers (`.t32`) and lab file (`lab32.txt`): the 02.28-02.31
  verdicts were all caused by the memory limit. The lab now only runs if a
  program still fails with the extra memory.
- The 02.27-02.29 rewrites (float lighting, one-element array index) stay:
  same results, and they never hurt.

### 02.33: load the compiler before taking its memory

02.32 worked: 16 vertex programs compiled (up to 36 s and 5.5 MB beyond the
block), none failed. But the first 12 programs of the session (among them
0dc31afa345c5527_v, the fire column in the lava room) failed with "Missing
runtime shader compiler": the 60 MB block left 2 MB of user memory and the
compiler module (libshacccg) could not load. It loaded later, once the game
freed some memory, but those 12 stayed marked failed for the session.

- The module is loaded first, then the block is taken, leaving at least 4 MB
  of user memory (with 02.32's numbers: a 56 MB block). What does not fit still
  comes from the newlib heap, capped at 40 MB.

### 02.34: shader cache I/O off the critical path, scene shapes, zone summaries

02.33: both fire columns drawn, 12 programs compiled, none failed.

**Compiles spent most of their time on files.** `vita-shader-ready` showed
compile_io 23-48 s per program while the compiler itself took 0.5-36 s
(a fragment program: 0.8 s compile, 32 s total). Each compile created and
renamed 5-7 files (`.version` twice, `.cg`, `.origin.json`, `.gxp`, failure
markers) in a directory of thousands of files, and part of that ran under the
store lock that every draw takes to ask whether its program is ready: the
~15 s freezes while new programs compiled.

- No per-program files on success: cache.pack and glsl.index already hold
  the result. `.cg` and `.origin.json` are written only when a compile fails.
- Failure bookkeeping in two small files: `compiling.txt` (the program being
  compiled; a leftover name means the game died in it) and `failed.txt`
  (`<id> <n>`). Same rules as before; the lab reads its programs from there.
- The store lock covers only in-memory work; old per-program file reads,
  pack and index appends run outside it (their own I/O lock).
- `vita-shader-ready ... compile_ms= io_ms=` splits the two.

**GPU measurements for the next step.** `vita-gpu-scene-shapes` (every 10 s,
no GPU waits): for each scene of a frame by its place, the target size, scene
count, draws per scene and depth loads/stores. With GPU TIMING on for a few
seconds, `vita-gpu-scene` adds each scene's GPU time.

**Zone summaries.** On every room change (after at least 5 s in it):
`vita-zone stage= room= seconds= fps= gpu_wait_ms_per_frame=`.

### 02.35: SKIP UNUSED COPIES

02.34 results: shader file work went from 22-32 s to 0.7-0.9 s per program
(`io_ms`), and no freeze was logged while 19 programs compiled. GPU TIMING
stayed on almost the whole session, so its fps numbers are not representative,
but the per-scene GPU times are. A dungeon frame (lava area):

| scene | target | draws | GPU ms |
|---|---|---|---|
| 0 | EFB 960x594 | 0 | 2.0 |
| 1 | 960x540 copy | - | 6.9 (every frame, also at the title screen) |
| 2 | EFB | 37 | 2.8 |
| 3, 5, 7 | 192x144 copies | - | 0.9 each |
| 4, 6 | EFB | 15 | 2.8 each |
| 8 | EFB (main) | 230-330 | 15-49 |
| 9 | 480x270 copy | - | 2.2 |
| 10 | EFB | 107 | 4.5 |
| 11 | display | - | 1.4 |

Around 28 ms a frame go to scenes that exist only because of EFB copies: every
split reloads and stores the 960x594 colour and depth (~2-3 ms), plus the copy.

- SKIP UNUSED COPIES (menu, on by default): a copy the game repeats every
  frame but that nothing has sampled in the last 32 frames is not performed (no
  resolve, no scene split). It is still performed every 8th frame, so a texture
  that suddenly gets used is at most 8 frames old, and once sampled it is
  copied every frame again. Copies that clear the EFB, new destinations, size
  changes and destinations with a pending CPU read are never skipped.
- `vita-efb-copies` (every 10 s): each copy destination with its size, format,
  copies done/skipped, how many cleared the EFB and how many had been sampled
  recently. It tells which copies cost scenes for nothing.

## 02.36 — render targets freed (warp jar crash)

- 02.35 closed with `GXM create render target failed: 805b0002` (out of memory)
  when entering a warp jar. Aurora created one SceGxmRenderTarget per scene size
  and never freed them; screen-region copies of many sizes filled the driver memory.
- `Device::begin` now records the last scene that used each target. Past 24
  targets it waits for the GPU and destroys those unused for 64 scenes; if a creation
  still runs out of memory it frees every target not used by the last scene and
  retries before failing. Logged as `vita-render-targets evicted= kept=`.
- Patch: `mh3-aurora-vita-render-target-eviction.patch`.
- 02.35 copy stats: the 104x78 copy is skipped about half the time; the 128x128
  clearing copy is sampled every frame, so it stays.

## 02.37 — HALF PRECISION COLOUR, async depth readback by default

- 02.36 results: the warp jar works (render targets evicted 5 times, no crash).
  With GPU TIMING off the volcano dungeon runs 7–9 fps in its big rooms, 15–18 in
  small ones; the game thread waits 80–90 ms of each ~130 ms frame for the GPU.
- ASYNC DEPTH READBACK (02.36 test, on): no synchronous depth reads after the
  title (02.36 off: 40 per 10 s at ~170 ms each, 4 fps for ~30 s in room 3).
  Now on by default (new settings key `async_depth_peek2`).
- HALF PRECISION COLOUR (NEXT START, default ON): float-combiner GX fragment
  programs keep the TEV registers, rasterised colours, texture samples and konst
  colours in half4 (USSE F16 vector maths, half the registers). Texture
  coordinates, fog depth and alpha-compare thresholds stay float. Programs with
  indirect texturing, Z textures, comparison stages or a SHADER TEST keep floats.
  The GLSL changes, so fragment programs recompile once (vertex programs and
  their caches are unchanged). A half program the compiler rejects is compiled
  again with floats (`vita-shader-half-fallback`).
- Logged as `vita-settings-0237 half_colour= async_depth_peek=`.
- Patch: `mh3-aurora-vita-half-colour.patch`.

## 02.38 — HALF COLOUR with fog

- 02.37 results: 123 fragment programs compiled; 53 as half, 70 rejected with
  "ambiguous call to 'lerp'" and recompiled with floats by the fallback. The
  fog blend mixed a half colour with the float fog colour and factor. The big
  volcano room still ran ~7.7 fps, but most of its programs (fogged) were floats.
- The fog blend now converts the fog colour and factor to half (`hfloat` maps to
  Cg `half`). The fogged programs' GLSL changes, so they recompile once as half.
- Patch: `mh3-aurora-vita-half-colour-fog.patch`.

## 02.39 — fog con constantes precalculadas y registro de shaders grandes

Resultados de SHADER TEST en la sala grande del volcán (fps, sala 2). Las pruebas
usan floats (cualquier SHADER TEST desactiva HALF COLOUR):

| Prueba | fps |
|---|---|
| Normal (half) | ~8.5 |
| GREY | ~18 (aquí ya manda la CPU) |
| NO TEXTURES | ~9.8 |
| NO FOG | ~10.6 |
| NO ALPHA | ~8.9 |

Conclusión: el coste es el sombreado por píxel, repartido (texturas ~15 %, niebla ~25 %,
alfa ~5 %). Cambios:

- La niebla precalcula en CPU `a` y `2^(24-bShift)` (`range_base.z/w`), eliminando un
  `exp2` y varias multiplicaciones por píxel; el factor de niebla va en half.
- `vita-shader-ready` incluye `bytes=` y los programas de fragmento compilados de más de
  3 KB (hasta 12 por arranque) vuelcan su `aur_main` como `vita-shader-src`, para ver por
  qué algunos ocupan 3-4 veces más.
- Parche nuevo: `mh3-aurora-vita-fog-fold.patch`.

## 02.40 — profundidad de la niebla por varying (sin WPOS)

El registro de 02.39 mostró que los programas de fragmento "grandes" (~4,7 KB frente a
~1-1,5 KB) son precisamente los que llevan niebla, aunque su TEV sea trivial: la niebla era
lo único que leía la posición del fragmento (`WPOS`), y en Vita eso añade unos 3 KB de código
al programa. La sala 2 del volcán seguía en ~8,2 fps.

- El vertex shader pasa `(z, w)` de clip como varying (`v_fogzw`) y el fragmento calcula la
  niebla con constantes precalculadas en CPU (`Fog.vita_depth`, incluyendo el rango de
  profundidad del viewport). La interpolación con perspectiva de z y w da exactamente z/w
  lineal en pantalla, así que el resultado coincide con el de `WPOS`.
- Si un shader ya usa los 10 TEXCOORD, se mantiene `WPOS`.
- Cambian los vertex shaders con niebla: el primer arranque recompila (lento, una sola vez).
- Parche nuevo: `mh3-aurora-vita-fog-varying.patch`.

## 02.41 — laboratorio de programas de fragmento

02.40 (niebla sin `WPOS`): sala 2 del volcán 8,9 fps (antes 8,2), sala 0 16,0 (antes 15,5),
espera de GPU por frame 25 ms (antes 37). Pero los programas grandes siguen en ~4,7-5 KB,
así que `WPOS` no era la causa del tamaño.

- Los cuatro primeros programas de fragmento de más de 3 KB se compilan otra vez en copias
  reducidas (`vita-shader-lab-frag`): completo, sin fast math, O1, en floats, sin niebla,
  niebla con profundidad constante, sin división en la niebla, sin color de niebla y sin
  muestreo de texturas. El tamaño de cada copia dice qué parte lo hace crecer.
- El primero se vuelca entero en el log (`vita-shader-src`).
- Un comentario nuevo en el GLSL de fragmento fuerza a recompilar los programas de
  fragmento una vez (rápido, ~1 s cada uno); los de vértice no cambian.
- Parche nuevo: `mh3-aurora-vita-fragment-lab.patch`.

## 02.42 — el log pasa a llamarse tww.log

Resultado del laboratorio de 02.41: ninguna copia reducida de los programas "grandes"
adelgaza de verdad (sin niebla: 4180 -> 3996 bytes; floats, sin color de niebla, sin
división, sin texturas, O1 o sin fast math: casi igual). El volcado completo explica el
tamaño: son programas de modelos iluminados, y el `Ubuf` compartido con el vertex shader
lleva `Light lights[8]` (640 bytes) antes de los uniforms del fragmento. Los bytes extra son
la descripción de ese buffer en el GXP, no instrucciones: no es coste por píxel. La niebla
cuesta ~25 instrucciones.

- El log se escribe en `ux0:data/tww/tww.log` (antes `boot.log`).
- Laboratorio de fragmentos desactivado (parche `mh3-aurora-vita-fragment-lab-off.patch`).

## 02.43 — GPU PROFILE AUTO: qué se come el tiempo de GPU

GPU TIMING en la sala 2 del volcán (02.42): la pasada principal del frame tarda 80-120 ms;
todas las demás juntas ~15 ms (la más cara, 6,9 ms, una pasada de 960x540 sin dibujados).
El tiempo no sigue al número de dibujados (786 dibujados: 121 ms; 1097: 78 ms): depende de
lo que hay en pantalla.

Nueva opción de menú **GPU PROFILE AUTO (SLOW, LOG)** (activa también GPU TIMING):

- El juego marca en el flujo GX cada fase del painter (`vp:<id>`: sky, opa_bg, opa,
  xlu_bg, xlu, partículas, filtros, 2d...) y el renderer cuenta los dibujados de cada grupo
  por frame (`vita-gpu-groups`: dibujados/con mezcla/con recorte alfa).
- Cada ventana de 10 s omite una cosa y la siguiente pasa a la siguiente (`vita-gpu-profile
  window=`): nada, escenario opaco, personajes/objetos, escenario translúcido, translúcidos,
  partículas, efectos de pantalla, 2D, cielo, todo lo que mezcla, todo lo que recorta alfa y
  "small" (solo se sombrea un recuadro de 240x136 en el centro de la escena: lo que queda es
  coste de vértices/dibujados).
- `vita-gpu-frame-ms total=` da el tiempo de GPU por frame de la ventana, y cada pasada de
  `vita-gpu-scene-shapes` lleva el nombre del primer programa que usó (`p=`).
- Parche nuevo: `mh3-aurora-vita-gpu-profile.patch`.

## 02.44 — el recorte alfa de lo que se mezcla deja de usar discard

Resultado de GPU PROFILE AUTO en la sala 2 del volcán (tiempo de GPU por frame, quieto en
el mismo sitio, dos vueltas):

| Ventana | ms/frame |
|---|---|
| nada omitido | ~143 |
| escenario opaco / escenario translúcido / translúcidos / partículas / 2D / cielo | 133-152 (sin cambio) |
| personajes y objetos | ~107-122 |
| efectos de pantalla (lista "filter": ~100 dibujados, todos con mezcla y recorte alfa) | ~67 |
| todo lo que mezcla | ~51 |
| todo lo que recorta alfa | ~61 |
| "small" (solo se sombrea un recuadro de 240x136) | ~45 |

- El coste es de píxeles (con "small" quedan ~45 ms, de los que ~15 son las pasadas fijas).
- Mezclar es barato (500 partículas con mezcla apenas cuestan), pero **recortar alfa
  (discard) es carísimo**: ~150 dibujados con recorte se llevan ~80 ms. En PowerVR un
  `discard` rompe la eliminación de superficies ocultas del tile.
- La lista "filter" de la sala (cenizas/efectos de ambiente con mezcla y recorte) es la
  mayor parte.

Cambio: cuando un dibujado mezcla (`src*0 + dst*1` deja el destino intacto con salida cero),
no escribe profundidad ni usa z-texture, y el alfa se mezcla igual, el test alfa fallido
da salida cero en vez de `discard` (`ShaderConfig::vitaBlendTest`). Mismo resultado
visual. Opción de menú **ALPHA TEST AS BLEND** (activada) para comparar.
Además, las pasadas de `vita-gpu-scene-shapes` ya llevan el nombre del programa (`p=`).
Parche nuevo: `mh3-aurora-vita-blend-test.patch`.

## 02.45 — filtro de copia del EFB desactivable

02.44 en el juego: sala 0 del volcán 17,8 fps (16,0 en 02.40); el número de dibujados con
`discard` bajó de ~150 a ~45 por frame, pero en la sala 2 la mejora no se nota. Conclusión
corregida: los ~100 dibujados de la lista "filter" mezclan *y* recortan a la vez, así que
el perfil no separaba las dos cosas; lo que cuestan es su área (relleno), no el `discard`.

Los nombres de pasada ya salen: la pasada fija de 6,9 ms por frame es `TexCopyConv_Blit` a
960x540, la copia de pantalla completa del EFB a textura que el juego hace cada frame. El
mismo blit hacia la pantalla cuesta 1,5 ms; la diferencia es el filtro vertical de copia
(3 lecturas de textura por píxel).

- Opción **EFB COPY FILTER** (desactivada por defecto): sin ella las copias EFB→textura se
  hacen sin el filtro vertical (antiparpadeo), una lectura por píxel.
- Parche nuevo: `mh3-aurora-vita-copy-filter.patch`.

## 02.46 — niebla a 1/4 de resolución

A/B de 02.45 con GPU TIMING en la sala 2 del volcán: sin el filtro de copia, la pasada
`TexCopyConv_Blit` baja de 6,92 a 2,68 ms por frame (en todo el juego). ALPHA TEST AS BLEND
apenas cambia el total (~125-140 ms en ambos casos).

Lo que se come la GPU en esa sala es la niebla ("moya", `drawCloudShadow` en
d_kankyo_rain.cpp): hasta 100 sprites encarados a la cámara, con mezcla, recorte alfa y sin
test de profundidad, cada uno casi a pantalla completa (~75 ms por frame). SwitchWaker ya
trae la solución (`pc_kyr_draw_mist`, native/src/pc/game_hooks/pc_gpu_hooks.cpp,
COS_MIST_LOWRES): dibuja los sprites en un objetivo de 1/4 de ancho y alto y lo compone con
la misma mezcla (S' = M + S(1-D)); la diferencia medida en PC es de 7/255 como máximo.

- pc_gpu_hooks.cpp entra en la build de Vita (antes `pc_kyr_draw_mist` era un stub que
  dibujaba a resolución completa); `pc_mist_lowres`/`pc_mist_lowres_target` son de Vita
  (objetivo de 240x135 para el EFB de 960x594).
- Opción **LOW-RES MIST** (activada).

### 02.47 — dónde se va el frame del worker GX (diagnóstico)

Con la niebla a baja resolución (02.46) la GPU de la sala 2 de Dragon Roost bajó a ~53–77 ms
por frame, pero el juego sigue a ~11 fps: el hilo del juego espera ~50 ms por frame al worker
GX (`game_wait`, pila `producer_acquire`), y el worker tarda ~76 ms por frame. El perfil
antiguo del worker muestreaba 1 de cada 8 comandos y las ~5 tareas por frame (copias EFB,
inicio y fin de frame) salían con 26–94 ms, demasiado ruidoso para decidir.

Nuevas líneas cada 10 s (siempre activas, coste despreciable):

- `vita-worker-wall-0.1ms`: tiempo real, sin muestreo, de las tareas del worker (`tasks`,
  `task_n`), copias de textura y de pantalla, inicio/fin de frame, `render`, `present`,
  `sceGxmBeginScene`/`EndScene`, `flip` y número de escenas por frame.
- `vita-thread-cpu-0.1ms`: CPU real (runClocks) del hilo del juego y del worker por frame,
  frente a su tiempo de pared, y el % de inactividad de cada núcleo. Si el worker tiene mucha
  pared pero poca CPU, está esperando a la GPU; si no, el coste es la traducción GX→GXM.

Parche: `mh3-aurora-vita-worker-wall.patch`.

### 02.48 — censo del worker por fase y piezas translúcidas nativas

El log de la 02.47 lo confirmó: en la sala 2 de Dragon Roost el worker GX gasta ~68 ms de
**CPU real** por frame (`worker_run` = su tiempo de pared), así que no espera a la GPU: el
límite es traducir GX→GXM. De ese tiempo, ~13 ms son el envío a la GPU (`render`) y el resto el
procesado de los comandos.

Los modelos rígidos (escenario y objetos sin esqueleto) ya usaban la geometría nativa desde
versiones anteriores, pero sus partes **translúcidas** o sin escritura de profundidad volvían
al camino traducido (`blend_gx` ≈ 160 dibujados por frame en esa sala).

- **NATIVE TRANSLUCENT SHAPES** (menú, activado por defecto): esas partes también usan los
  vértices residentes. Solo cambia de dónde salen los vértices; la mezcla, la profundidad y
  el material son los mismos. Si algo translúcido se ve mal, desactivarlo lo devuelve al
  camino anterior.
- Nueva línea `vita-worker-phase-0.1ms(us/draws/native/fallback)`: CPU del worker por fase
  del painter (cielo, escenario, actores, translúcidos, partículas, 2D…), sin contar el
  tiempo que duerme, con dibujados GX, nativos y rechazados por frame. Los marcadores de fase
  se emiten ahora siempre. Con esto se decide qué pasar a nativo primero.

Parche: `mh3-aurora-vita-worker-census.patch`.

### 02.49 — personajes con esqueleto por el camino nativo

Los modelos con envolventes ponderadas (personajes y enemigos con esqueleto) quedaban fuera
de la geometría nativa por prudencia, sin un fallo conocido. Sus arrays VTX1 son estáticos:
las matrices de las envolventes se siguen cargando por GX cada frame, igual que las de las
articulaciones rígidas, así que solo cambia de dónde salen los vértices.

- **NATIVE SKINNED MODELS (NEXT AREA)** (menú, activado por defecto): los modelos con
  esqueleto se registran al cargar su archivo. Cambiarlo afecta a lo que se cargue después
  (entrar en otra zona). Los modelos deformados en CPU cambian de array cada frame; el worker
  ve que no coinciden con los registrados y los dibuja por GX como antes. Los archivos con
  clusters de deformación (BLS) siguen excluidos.
- Presupuestos de memoria de la geometría nativa ampliados: arrays 6→10 MiB, listas
  preparadas 4→6 MiB, vértices nativos 8→14 MiB.

Parches: `switchwaker-vita-native-skinned.patch` (juego) y `mh3-aurora-vita-world-budgets.patch`.

### 02.50 — cobertura del camino nativo por fase

Misma imagen que la 02.49 (translúcidos y personajes nativos), con una línea más para validar
en una sola prueba cuánto cubre el camino nativo y qué queda fuera:

- `vita-dl-coverage(shape_native/shape_gx/mat_prepared/mat_gx)`: listas de dibujado J3D por
  frame y fase del painter, contadas en el hilo del juego. `shape_native` son geometrías que
  van por el camino nativo; `shape_gx`, las que aún se traducen (modelos no registrados o que
  no encajan); `mat_*`, listas de material reproducidas desde caché o traducidas. Lo que no
  aparece aquí (partículas, 2D, niebla) no son listas J3D y se ve en `vita-worker-phase`.

Parche: `mh3-aurora-vita-dl-coverage.patch`.

### 02.51 — censo de comandos GX por fase

El perfil de CPU de la 02.50 en la sala 2 de Dragon Roost reparte los ~73 ms por frame del
worker sin una pieza dominante: envío a la GPU ~11–14 ms, dibujados ~15–24 ms (texturas,
uniforms, registro, bind groups), registros BP ~7 ms, XF ~4 ms, y unos ~20 ms que no aparecen
en ninguna partida y que corresponden a despachar los ~44.000 comandos por frame (≈28.000
BP, 7.000 XF, 4.300 CP, 3.500 de Aurora). Un dibujado nativo cuesta casi lo mismo que uno
traducido porque el coste está en el estado que acompaña a cada dibujado.

Nueva línea `vita-worker-cmds(bp/bp_same/cp/cp_same/xf/aurora)` por fase del painter: cuántos
comandos BP/CP/XF/Aurora llegan por frame y cuántos BP/CP no cambian nada. Decide si la
caché de materiales compilados (estilo Monster Hunter Tri) puede quitar la mayor parte de
esos comandos y en qué fases.

Parche: `mh3-aurora-vita-command-census.patch`.

### 02.52 — el juego deja de enviar estado BP repetido

El censo de la 02.51 en la sala 2 de Dragon Roost: ~29.000 escrituras BP por frame y ~21.000
(72 %) no cambian nada. Cada dibujado del escenario nativo llega con ~54 BP y el de los
objetos con ~75; los actores, la niebla y el 2D, con un 80 % repetido. El worker ya las
descartaba, pero después de leerlas y despacharlas una a una.

- **SKIP REPEATED GX STATE** (menú, activado por defecto): el hilo del juego guarda el
  último valor enviado de cada registro BP y no vuelve a mandar uno igual. Es exactamente lo
  que el worker haría con él, así que la imagen no cambia. La copia se olvida en cada lista
  de dibujado que no sea una geometría preparada (materiales, listas sin preparar, listas
  little-endian) porque esas pueden cargar BP sin pasar por el juego; no se filtra durante
  la grabación de listas, ni la escritura que sigue a una máscara (0xFE), ni 0x52 (copias).
- `vita-bp-filter skipped_per_frame=` en el log.

Primer paso de la reducción de materiales; XF/CP y la caché de materiales compilados irán
después según lo que quede en el censo.

Parche: `mh3-aurora-vita-bp-shadow.patch`.

### 02.53 — la niebla a baja resolución ya no vacía la cola GX

En la sala 2 de Dragon Roost el frame dura ~90 ms aunque el worker gasta ~70 ms de CPU y el
juego ~40: el núcleo del worker está ~20 % inactivo. La causa son los dos `fifo::drain()` por
frame de `GXCreateFrameBuffer`/`GXRestoreFrameBuffer`, que usa la niebla a baja resolución
(02.46): cada uno hace esperar al juego hasta que el worker termina todo lo encolado, y luego
el worker se queda parado hasta la siguiente publicación. Son dos burbujas por frame en las
que los dos hilos no trabajan a la vez.

- **ASYNC OFFSCREEN (NO DRAINS)** (menú, activado por defecto): con el worker GX, el cambio a
  y desde el destino fuera de pantalla se encola como tarea del worker, en el orden de la
  cola, igual que las copias. Sin vaciado. `vita-phase-0.1ms drains=` debería pasar de 2 a 0.

Parche: `mh3-aurora-vita-async-offscreen.patch`.

### 02.54 — hilo de envío a la GPU (experimental)

Tras la 02.53 la sala 2 de Dragon Roost va a ~14,7 fps con el worker GX al ~95 % (58–67 ms
de CPU por frame) y los núcleos 2 y 3 ~45 % libres. De ese tiempo, ~13–15 ms son enviar a la
GPU el frame ya traducido (`gfx::render` + presentación), que se ejecutaba dentro del worker
porque `gl::post` corría en línea en Vita.

- **RENDER THREAD (EXPERIMENTAL)** (menú, **desactivado** por defecto): `gl::post` entrega el
  frame sellado a un hilo propio en el núcleo 2 y el worker sigue traduciendo el siguiente.
  La capa gfx ya estaba pensada para esto (pool de listas de comandos, staging y depth peek
  con mutex). El renderer GXM sigue siendo de un solo hilo: cualquier otro hilo que lo use
  espera antes a que el hilo de envío vacíe su cola (`renderer()`), y solo el worker encola,
  así que el orden y la exclusión se mantienen.
- `vita-render-thread-0.1ms busy= worker_wait= waits=`: tiempo de envío por frame y cuánto
  espera el worker al hilo de envío. Si `worker_wait` es alto, la traducción todavía toca el
  renderer a mitad de frame y hay que ver dónde.

Parche: `mh3-aurora-vita-render-thread.patch`.

### 02.55 — valores por defecto

Probado en muchas salas sin cuelgues ni fallos visuales: RENDER THREAD (02.54) subió la sala 2
de Dragon Roost de ~14,7 a ~17,6–18,2 fps.

- **RENDER THREAD** pasa a estar activado por defecto (deja de ser experimental).
- **GXM DIRECT** pasa a **WORLD** por defecto (antes BACKGROUNDS): es el modo que registra
  modelos de objetos y personajes para la geometría nativa, del que dependen NATIVE
  TRANSLUCENT SHAPES y NATIVE SKINNED MODELS.

### 02.56 — sombras en su propio destino

Con GPU TIMING en peleas (Dragon Roost, salas 0, 2, 6 y 8), antes de la escena principal hay
una escena de 960x594 por cada sombra real: el juego dibuja la silueta del personaje en una
esquina del EFB y la copia a una textura 128x128. Cada copia parte el frame: se guarda y se
vuelve a cargar todo el color y la profundidad de 960x594, ~3 ms de GPU por sombra (medido con
la cronometría activa) más ~1 ms de la conversión. Cada enemigo en pantalla añade una sombra,
así que en una pelea con dos Bokoblins son 3–4 cortes por frame (`copies=40` por cada 10 frames).

- **SHADOWS IN OWN TARGET** (menú, activado por defecto): `dDlst_shadowControl_c::imageDraw`
  dibuja las siluetas en un destino aparte de 256x256 (`GXCreateFrameBuffer`, igual que la
  niebla a baja resolución). La escena principal ya no se corta por las sombras; las sombras
  pasan a la resolución original de GameCube (256x256 → 128x128), que es la que tenían allí.
- Si no hay ninguna sombra real activa, no se abre el destino.
- En `vita-gpu-scene` deberían desaparecer las escenas 960x594 de 15–40 dibujos y las
  conversiones 192x144 `TexCopyConv_I4` antes de la escena principal.

Parche: `switchwaker-vita-shadow-offscreen.patch`.

### 02.57 — siluetas de sombra a mitad de ritmo y censo de estado

El log de la 02.56 mostró que en una pelea sin GPU TIMING (sala 0 de Dragon Roost, dos
Bokoblins, ~20–24 fps) el límite es el worker GX, ~45 ms por frame, no la GPU. Con GPU TIMING
cada escena espera a la GPU y aparecen esperas de 25–58 ms en `dof` que no existen sin ella.

- **SHADOW SHAPES EVERY 2ND FRAME** (menú, activado por defecto): cada silueta de sombra real
  vuelve a dibujar el modelo entero de su personaje (~37 dibujos Link, ~15 cada Bokoblin),
  ~4–5 ms de worker por frame en una pelea. Las matrices de la sombra se recalculan cada frame
  alrededor del personaje, así que una silueta del frame anterior cae en su sitio; solo su
  postura lleva un frame de retraso. Cada sombra redibuja su silueta un frame sí y otro no
  (alternando huecos); un personaje nuevo en un hueco se dibuja enseguida.
- **Censo de estado (`vita-dirty`)**: por fase del painter, cuántos dibujos no pueden unirse
  al anterior porque algo marcó el estado GX como cambiado, y qué líneas de
  `command_processor.cpp` lo marcaron (`L<línea>:<dibujos>/<único motivo>` por cada 10
  frames). Sirve para decidir si el 2D se puede agrupar.

Parches: `switchwaker-vita-shadow-half-rate.patch`, `mh3-aurora-vita-dirty-census.patch`.

### 02.58 — versiones simplificadas para los shaders que rompen el compilador

En la zona exterior de Dragon Roost (M_Dra09, sala 9) el programa de vértices
`198b18a44ca88107_v` acaba en "fatal internal error" con ~40 MB de memoria del compilador.
Tras ese error el compilador no se puede volver a usar en esa partida: el programa y unos diez
más quedaron sin dibujar (las escaleras hacia la cima). El reintento del siguiente arranque era
O0, que en el laboratorio de shaders (`vita-shader-lab-result`) falla con todos estos programas;
después el programa se saltaba para siempre.

- Un programa de vértices que rompe el compilador se intenta, un arranque cada vez, con versiones
  más simples que el laboratorio confirmó que compilan a O1: sin atenuación de foco/distancia
  (`noattn-O1`), solo con la primera luz (`light1-O1`) y sin iluminación (`nolight-O1`).
- Un error normal del compilador (que sigue usable) pasa a la versión siguiente en la misma
  partida. Solo se salta el programa si fallan las cuatro.
- Los programas que ya estaban marcados como saltados en `failed.txt` vuelven a tener una
  oportunidad con estas versiones.
- En el log: `vita-shader-fallback <id> <versión>`.

Parche: `mh3-aurora-vita-shader-fallbacks.patch`.

### 02.59 — memoria del compilador de shaders según la que queda libre

Con la 02.58 las escaleras de Dragon Roost se vieron, pero otro programa de vértices
(`fb7365d605a79ad0_v`) rompió el compilador en cuanto apareció: el Moblin (desaparecía al
golpearlo) y el gancho quedaron sin shader hasta el siguiente arranque. Todos los programas que
rompen el compilador se paran exactamente en 40959 KB: el límite de 40 MB que el port pone a la
memoria del compilador fuera de su bloque, no un fallo del compilador. En ese momento el heap de
96 MB del juego tiene ~60 MB libres.

- El límite se calcula antes de cada compilación: lo libre del heap menos 12 MB para el juego,
  entre 40 y 64 MB. El log de cada compilación lo muestra (`cap_kb=`).
- Las versiones simplificadas de la 02.58 siguen detrás, por si un programa no cabe ni así.

Parche: `mh3-aurora-vita-compiler-heap.patch`.

### 02.60 — laboratorio de shaders apagado por defecto

El log de la 02.59 mostró que el laboratorio de shaders (02.31), que se ejecuta al arrancar sobre
los programas de `failed.txt`, probaba primero cada programa fallido a O0: con
`fb7365d605a79ad0_v` eso ya rompió el compilador antes de que el juego compilara nada. Todos los
programas nuevos de la partida (gancho, Moblin, cara del dragón) quedaron aplazados y las
versiones simplificadas de la 02.58 no llegaron a probarse.

- **SHADER LAB (NEXT START)** pasa a estar apagado por defecto (clave nueva `shader_lab2`, así
  que el valor guardado anterior no cuenta). Su trabajo ya está hecho: sus resultados son los
  que usan las versiones de la 02.58.

Parche: `mh3-aurora-vita-shader-lab-off.patch`.

### 02.61 — bloque de memoria propio para el compilador de shaders

El log de la 02.60 muestra que la memoria seguía siendo el problema: `a7c5abb40565c643_v` se paró
exactamente en el nuevo límite de 47 MB. Además el compilador nunca había tenido bloque propio:
quedan ~51 MB de memoria de usuario y el bloque más pequeño que se probaba era 48 MB + 4 de
margen. `198b18a44ca88107_v` quedó marcado como "saltado" porque ninguna versión simplificada
cambiaba su texto: la iluminación en coma flotante (02.29) renombra lo que busca la versión sin
iluminación.

- El compilador prueba también bloques de 44, 40, 36 y 32 MB (8 MB de margen). Con 40 MB de
  bloque más su parte del heap del juego tiene ~85 MB.
- Las versiones simplificadas se aplican al Cg original y después se reescribe.
- El historial de programas fallidos empieza de cero (`failed61.txt`): todos vuelven a tener las
  cuatro oportunidades.
- En el log: `vita-shader-compiler-memory block_mb=` debería dejar de ser 0.

Parche: `mh3-aurora-vita-compiler-block.patch`.

## 02.62 — cinemáticas en tiempo real

Una cinemática avanzaba un fotograma de demo por fotograma de juego (1/30 s cada uno), mientras
la música y los sonidos van en tiempo real. Por debajo de 30 fps la imagen se quedaba atrás
(secuestro de Abril, el barril hacia la Fortaleza Prohibida).

- La demo avanza ahora un fotograma por cada 1/30 s de tiempo real desde la actualización
  anterior: como mínimo 1 y como máximo 4 por fotograma de juego. La imagen se salta fotogramas
  pero va con el sonido. Los eventos de la demo (JStudio) se siguen procesando uno a uno.
- Las comprobaciones de "fotograma == N" (nombre de la isla, bandas de cine del catalejo, color
  del cielo de la torre de los dioses) pasan a "este paso ha cruzado N", para no perderse.
- Menú: CUTSCENES IN REAL TIME (por defecto activado). En el log: `vita-settings-0262`.

Parche: `switchwaker-vita-demo-realtime.patch`.

## 02.63 — fusión de dibujos que solo cambian de color

El censo de la 02.57/02.62 mostró cientos de dibujos por fotograma que solo se separan porque
cambian los registros de color TEV o el konst color: el filtro de calor (~160), las partículas
(100–400), el cielo (30–110) y la capa `xlu_bg` de la Fortaleza Prohibida (~150).

- Una pipeline que se parte así a menudo (8 veces) pasa a una variante con una tabla de colores
  al final de su bloque de uniforms: hasta 16 juegos de colores y el índice de vértice donde
  empieza cada uno. El vertex shader elige el juego por `gl_VertexID` y pasa los colores al
  fragment shader.
- Un dibujo que solo ha cambiado colores se une al anterior escribiendo el siguiente juego de la
  tabla, en vez de crear otro dibujo con su pipeline, texturas y uniforms.
- La variante solo se usa cuando su programa ya está compilado; mientras tanto se dibuja como
  antes, sin huecos. Necesita hueco en los varyings (máx. 10) y en el bloque (3840 bytes).
- Menú: MERGE COLOUR-ONLY DRAWS (por defecto activado). En el log, cada 10 s:
  `vita-colour-merge colour_only_breaks= joined= table_draws= full= waiting=` (por fotograma).

Parche: `mh3-aurora-vita-colour-merge.patch`.

## 02.64 — la Cámara Luminográfica ya no cuelga el juego

Tras hacer una foto, la captura (`mDoGph_screenCapture`) esperaba en el paso 3 a que
`pc_gph_capture_ready` confirmara que la copia del EFB se había leído a memoria. En Vita esa
función era un stub que siempre devolvía `false`: el juego seguía dibujando pero la captura no
avanzaba nunca.

- Ahora rellena el búfer de la foto con gris medio (dentro del rango 16..235 que exige
  `encode_s3tc` en I8; también RGB565 para la cámara de lujo) y deja seguir la captura.
- La foto sale gris: falta leer la copia de la GPU (GXM). Además la identificación de lo
  fotografiado (`pc_efb_peek`) sigue sin ver nada. Apuntado en `PENDING.md`.
- En el log: `vita-picto-capture n= WxH format=`.

Medición de la 02.63 (fusión por colores): se fusiona el ~95 % de los cortes por color (en la
Fortaleza ~340 por fotograma; `xlu_bg` pasa de ~150 a ~11 dibujos en GPU y el cielo de ~115 a
~14), sin errores de shaders. Los fps apenas cambian porque el coste del worker está en
decodificar la FIFO, no en crear los dibujos.

## 02.65 — CPU de los demás hilos (audio, DSP)

Primera medición de la hoja de ruta (`PENDING.md`): cuánto CPU gastan el audio emulado y los
demás hilos del juego.

- Cada hilo del juego (los de JAudio, DVD, tarjeta…) se registra al arrancar con el nombre
  `os<prioridad>`, y el hilo de interrupciones del DSP emulado como `dsp`.
- Cada 10 s: `vita-threads-cpu-0.1ms dsp=… os<n>=…` (décimas de ms de CPU por fotograma).
- Para el hilo principal: CPU PROFILE (menú) da `vita-cpu-exec/draw` por actor y
  `vita-cpu-painter` por fase. Para la GPU: GPU PROFILE AUTO.

Parche: `switchwaker-vita-thread-cpu.patch`.

## 02.66 — la fusión por colores ya no satura el staging

El log de la 02.65 (Isla del Diablo + mar) mostró 3 minutos a ~2 fps navegando: ~400 dibujos
por fotograma con la tabla de colores de la 02.63 (partículas cuya pipeline se había
"calentado" pero que casi nunca se unían, porque cambian de textura) llenaban el búfer de
staging con bloques de uniforms grandes, y el worker esperaba a la GPU 350–400 ms por fotograma
(`vita-gxm-wait-ms staging=`).

- Cada pipeline cuenta sus dibujos con tabla y cuántas uniones consigue. Cada 64 dibujos, si hay
  menos de una unión por cada dos dibujos, la pipeline se "enfría" 300 fotogramas (vuelve al
  dibujo normal) y luego se reevalúa.
- En el log: `vita-colour-merge … cooled=` (enfriamientos en la ventana de 10 s).

Medición con CPU PROFILE (02.65): en el mar el cuello de botella es el worker GX (~48 ms de CPU
por fotograma); el hilo del juego gasta ~34 ms y espera al worker ~15 ms. El audio emulado gasta
en los núcleos auxiliares ~6 ms (DSP) + 12–30 ms (hilo de JAudio, prioridad 2) por fotograma.
GPU del bosque de Isla Initia (GPU PROFILE AUTO): lo caro son los dibujos con transparencia y
alpha test (follaje, hierba) y los actores; el cielo, partículas y 2D cuestan poco.

Parche: `mh3-aurora-vita-colour-cooling.patch`.

## 02.67 — diagnóstico automático de escenas lentas

La caída a ~2,5 fps de los logs 02.65/02.66 no era navegando ni venía de la fusión por colores:
es la historia de Ganondorf con el fuego de fondo que cuenta el Mascarón Rojo en Isla Taura
(~3 minutos). Allí la GPU tarda ~300 ms por fotograma (`vita-worker-wall begin_frame` y
`vita-gxm-wait-ms staging` ≈ 300): ~420 dibujos de partículas y ~320 de 2D por fotograma, todos
con transparencia.

- Si una ventana de 10 s va por debajo de 8 fps, el juego activa solo GPU PROFILE AUTO (cada
  10 s deja de dibujar un grupo y mide la GPU) y lo apaga al volver a más de 12 fps. Así una sola
  pasada por la escena deja en el log qué grupo cuesta.
- En el log: `vita-slow-scene-diag start/end`, `vita-gpu-profile window=…` y
  `vita-gpu-frame-ms total=… skip=…`.

## 02.68 — diagnóstico de la historia de Ganondorf, segunda pasada

El log de la 02.67 confirmó que en la historia con fuego la escena 3D principal tarda ~450–500 ms
de GPU por fotograma (`vita-gpu-scene 2`), con ~420 dibujos de partículas transparentes; el 2D
cuesta ~8 ms y quitar fondo, actores o transparencias de sala no cambia nada. Pero el
diagnóstico automático se paraba al llegar un plano rápido de la misma escena, antes de medir
las partículas.

- El diagnóstico prueba primero a quitar partículas, 2D y transparencias, recorre su lista entera
  y solo se para antes si hay tres ventanas rápidas seguidas. Cada ventana anota sus fps
  (`vita-gpu-profile window=… fps_x10=…`).
- Censo de partículas cada 10 s: `vita-particle-census draws=… [dibujos/vértices tevN tgN indN
  blSRC>DST dN btN]` de las seis pipelines con más dibujos (etapas TEV, generadores de
  coordenadas, etapas indirectas, factores de mezcla, profundidad).

Parche: `mh3-aurora-vita-particle-census.patch`.

## 02.69 — dibujo nativo, fase 3a (primer paso): modelos con caras deformables

Los modelos de los archivos con blend shapes (`BLS`: Link y los NPC con caras que se mueven) se
saltaban por completo el camino preparado, porque la CPU cambia sus vértices cada fotograma.
Pero sus display lists de formas son fijas.

- Sus formas se registran ahora como formas preparadas "simples" (modo 0): el worker usa el
  flujo de índices ya preparado en vez de decodificar la lista cada vez, y sube los arrays
  actuales como en un dibujo GX normal (sirven la transparencia y cualquier estado de
  profundidad).
- Al cargar cada archivo: `vita-prepare-archive NOMBRE models= deformable= shapes= nbt=
  unsupported=` (formas preparadas, formas con normales NBT y formas con atributos directos,
  que siguen por GX). Con esto la siguiente fase sabe qué modelos faltan y por qué.
- Cada 10 s: `vita-plain-prepared-shapes draws=` (dibujos por fotograma por este camino) y
  `vita-dl-coverage` debería mostrar más `shape_native` en `opa`/`opa_p`.

Parches: `switchwaker-vita-dynamic-model-shapes.patch`, `mh3-aurora-vita-plain-prepared-shapes.patch`.

## 02.70 — fuego de la historia de Ganondorf (indirecto en float) y censo de listas GX

**Fuego.** El log de la 02.69 lo dejó claro: sin las partículas la GPU baja de ~370–400 ms a
~37 ms por fotograma. Son ~410 partículas aditivas (SRCALPHA→ONE) por fotograma, cada una con
una etapa de textura indirecta (distorsión) y una etapa TEV. La emulación de la etapa indirecta
hacía en el fragment shader las operaciones en enteros de punto fijo del hardware de GameCube,
muy caras en esta GPU.

- Para el caso simple (una etapa indirecta, una etapa TEV, offsets de 8 bits, matriz estática,
  sin wrap, sin acumulación ni alpha bump) el desplazamiento se calcula ahora en float. No se
  reproduce el redondeo del punto fijo: diferencias de menos de un texel.
- Menú: FLOAT INDIRECT (NEXT START), activado por defecto. En el log: `vita-settings-0270`.

**Fase 3a.** La 02.69 no cambió nada: todos los archivos ya se registraban como modelos del
mundo (ninguno tiene `BLS`, ni formas NBT ni atributos directos), y aun así ~la mitad de las
listas de formas van por GX. Esas listas no son de los modelos registrados.

- Censo cada 10 s: `vita-gx-lists(caller:bytes:per_frame)` con las 16 listas más frecuentes que
  pasan por GX (`s` forma, `m` material): dirección de quien llama (se busca en el ELF), tamaño
  y veces por fotograma.

Parche: `mh3-aurora-vita-float-indirect.patch`.

## 02.71 — fuego en media precisión; cierre de la fase 3a

**Fuego.** Con la 02.70 la historia de Ganondorf pasó de 2–3 a 8–9 fps: la GPU baja de
~370–400 a ~115–120 ms por fotograma, de los que ~80 siguen siendo las partículas (sin ellas,
~37 ms). La etapa TEV de esos programas se combinaba en float32 porque la media precisión
(02.37) excluía los programas con textura indirecta; con el indirecto ya resuelto en float
(02.70) la etapa es una normal, así que ahora también va a media precisión.

**Fase 3a, conclusión.** El censo de la 02.70 (`vita-gx-lists`, direcciones buscadas en el ELF
con el desplazamiento de carga 0x55000) muestra que las listas que siguen por GX no son geometría:
- ~85/fotograma: listas de cada shape packet (`J3DMatPacket::draw` → `callDL`), registros BP/XF
  por instancia (colores, matrices de textura).
- ~75/fotograma: VCD/VAT de cada forma (`J3DShape::loadPreDrawSetting`, 384 bytes de CP).
- ~60/fotograma: listas de material.
- Unas pocas de sombras (`dDlst_shadowControl_c`, `dDlst_alphaModelData_c`) y flores
  (`dFlower_packet_c`).
Toda la geometría de modelos ya va por el camino preparado. Las listas de registros ya se
probaron como "material tokens" en la 02.10: ahorraban bytes de FIFO pero no tiempo del worker,
así que no se repite. Lo que cuesta es procesar el estado de cada dibujo (BP/XF, texturas,
pipeline, uniforms): eso es la fase siguiente (materiales nativos).

Parche: `mh3-aurora-vita-float-indirect-half.patch`.

## 02.72 — 3b (primer paso): partículas que repiten imagen; medición para 3a'

**3b.** El censo de dirty de las partículas mostraba que casi todas se separaban por "textura
cambiada" (L4562), y el fuego de la historia de Ganondorf son ~410 dibujos por fotograma. Las
partículas (JPA) inicializan un objeto de textura nuevo para cada partícula: misma imagen, id
distinto, y eso rompía cualquier fusión.

- Si la imagen es la misma (datos, tamaño, formato, TLUT, flags, versión) y no es destino de una
  copia del EFB, cambiar solo el id ya no ensucia el estado: el dibujo puede unirse al anterior
  (y, con la tabla de colores de la 02.63, también si cambia el color).
- Menú: MERGE SAME-TEXTURE DRAWS (activado). En el log: `vita-settings-0272`.

**3a' (medición).** Antes de rehacer los materiales hace falta saber dónde se va el tiempo de
resolver texturas (~6–9 ms del worker en el mar). Cada 10 s:
`vita-tex-resolve memo= identity= static_key= full= tex_id_only= merge=` (por fotograma: texturas
resueltas por la memoria de la ranura, la caché de identidad, la clave estática, resolución
completa; y cargas que solo cambiaban el id).

Parche: `mh3-aurora-vita-tex-id-merge.patch`.

## 02.73 — diagnóstico de la bajada al navegar y del coste del fuego

Log de la 02.72: el fuego sigue en 8–10 fps (GPU ~113 ms, ~80 del fuego). La fusión por imagen
igual no reduce sus ~410 dibujos: cada llama cambia de verdad de imagen (fotogramas de la
animación), así que el coste es por píxel, no por dibujo. Navegando, la bajada brusca de ~23 a
~12 fps es de GPU (el worker espera ~30–37 ms a la GPU), con el mismo número de dibujos,
escenas y píxeles que antes de la bajada; no es el audio (su CPU es la misma en ambos casos).

- El diagnóstico automático salta también con una caída brusca (por debajo de 15 fps y a menos de
  dos tercios de la ventana anterior), como mucho tres veces por sesión. Así se mide la GPU por
  escena y por grupo justo cuando baja navegando.
- El primer programa del fuego con indirecto en float se vuelca entero al log
  (`vita-float-indirect-source`), para ver qué cuesta cada píxel.

Parche: `mh3-aurora-vita-float-indirect-dump.patch`.

## 02.74 — fuego a media resolución

Las partículas aditivas con textura indirecta (el fuego detrás de Ganondorf en la historia del
Mascarón Rojo: ~410 cuadros grandes y superpuestos, ~80 ms de GPU por fotograma) se dibujan, como
la niebla de la 02.46, en un destino a la mitad de ancho y alto del EFB y se suman a la escena.

- La mezcla aditiva no depende del orden: dibujadas sobre negro y compuestas con ONE/ONE dan la
  misma suma, solo suavizada por el escalado.
- Oclusión: la composición es un cuadro a la profundidad de la partícula más cercana, con test de
  profundidad contra la escena: lo que está delante de todo el fuego (Ganondorf) lo sigue tapando.
- Solo cuando un grupo tiene 64 o más partículas de ese tipo; las demás partículas del grupo se
  dibujan antes, en su orden.
- Menú: LOW-RES FIRE (activado). En el log: `vita-settings-0274` y las primeras pasadas
  `vita-fire-lowres particles= nearest= target=`.

Parche: `switchwaker-vita-lowres-fire.patch`.

## 02.75 — de vuelta a lo general: reutilizar texturas estáticas

Log de la 02.74: el fuego a media resolución lleva la escena a 17–18 fps, pero se ve bastante
distinto y queda por delante de Ganondorf. Por decisión del usuario se vuelve a las soluciones
generales; LOW-RES FIRE queda como opción, desactivada por defecto.

**Texturas.** `vita-tex-resolve` (02.72) muestra en el mar ~140 resoluciones completas de textura
por fotograma frente a ~30 de memoria. Cada copia del EFB (~15 por fotograma) cambia la revisión
de copias e invalida la caché de identidad, así que casi cada textura se vuelve a resolver por
el camino caro. STATIC TEXTURE REUSE (02.02) evita justo eso para texturas que no son destino de
ninguna copia; en 02.02 apenas actuaba, pero desde entonces las fusiones y la caché han cambiado.

- STATIC TEXTURE REUSE pasa a estar activado por defecto (clave nueva `static_texture_reuse2`, para
  que no se lea el valor guardado antiguo). Medir con `vita-tex-resolve full=` y
  `vita-static-textures reused=`.
- LOW-RES FIRE pasa a desactivado por defecto (clave nueva `lowres_fire2`).
- El diagnóstico automático de caídas compara con la mejor de las últimas seis ventanas: la
  bajada navegando de la 02.74 fue en dos pasos (23 → 17 → 12 fps) y no saltó.

## 02.76 — censo de repetición de listas (para los materiales nativos)

Para decidir cuánto ahorra guardar el resultado de cada material (fase 3a'), cada 10 s:
`vita-list-repeat(calls/same_frame/earlier_frame/new per frame) material=… other=…`: llamadas a
listas de material y a las demás (shape packets, VCD/VAT), cuántas repiten un contenido ya visto
en el mismo fotograma, cuántas uno de fotogramas anteriores, y cuántas son nuevas.

Prueba de referencia para la 3a' (sin la Fortaleza): Cueva del Dragón con CPU PROFILE activado y
GPU PROFILE desactivado, unos minutos por salas distintas.

Parche: `mh3-aurora-vita-list-repeat.patch`.

## 02.77 — el juego se cerraba al entrar en la sala de Gohma

El log de la 02.76 terminó en `game panic d_cc_d.cpp:531`: el assert `pobj != NULL` de
`dCcD_GetGObjInf`. Pila (ELF con el desplazamiento de carga): `damage_check(btd_class*)`
(Gohma, `d_a_btd.cpp`) → `def_se_set_p` → `at_se_get` → `dCcD_GetGObjInf(NULL)`. Gohma pide el
sonido de un golpe cuyo objeto atacante ya no existe; en GameCube esa lectura de NULL pasaba
desapercibida (asserts desactivados), aquí terminaba el juego.

- `def_se_set` y `def_se_set_p` no hacen nada si no hay objeto (no suena ese golpe).

Datos para la 3a' del mismo log (Cueva del Dragón, CPU PROFILE):
- `vita-list-repeat`: ~516 listas no-material por fotograma, de las que ~442 repiten un contenido
  ya visto en el mismo fotograma y ~60 uno de fotogramas anteriores; solo 7–17 son nuevas. De
  ~78 listas de material, ~70 son repetidas. Guardar el resultado por contenido acertaría >95 %.
- Worker real: dibujos no fusionados 15–20 ms (texturas ~6–7, uniforms ~5, bind groups ~3),
  BP ~9 ms, XF ~6 ms. STATIC TEXTURE REUSE ya actúa (~100–150 reutilizaciones por ventana), pero
  siguen ~170 resoluciones completas de textura por fotograma.

Parche: `switchwaker-vita-null-hit-sound.patch`.

## 02.78 — 3a', primer paso: texturas nativas recordadas

Revisando el código con los datos de la 02.76: decodificar las listas de registros no es lo
caro (02.10 ya guardó y reaplicó esas listas sin ganar tiempo del worker). Lo caro es el trabajo
derivado de cada dibujo: resolver texturas (~6–7 ms), uniforms (~5 ms), bind groups (~3 ms).

Las texturas nativas (convertidas al cargar, identificadas por id de recurso) no entraban en la
caché de identidad y, cada vez que una copia del EFB cambiaba la revisión de copias (~15 veces
por fotograma), volvían a resolverse por el camino completo: ~170 por fotograma.

- Caché directa de 256 entradas para texturas nativas, por identidad (recurso, tamaño, formato,
  modos de muestreo) sin el id del objeto de textura (las partículas crean uno por partícula) ni
  la revisión de copias: nunca pueden ser destino de una copia del EFB.
- Menú: REMEMBER NATIVE TEXTURES (activado). En el log: `vita-settings-0278` y
  `vita-tex-resolve … full= native_memo=` (debería bajar `full` y subir `native_memo`).

Parche: `mh3-aurora-vita-native-tex-memo.patch`.

## 02.79 — Gohma: compañero de golpe caducado

La 02.78 crasheaba (data abort) al entrar en la sala de Gohma. El volcado muestra
`damage_check(btd_class*)` → `def_se_set_p` → `dCcD_GetGObjInf` leyendo un objeto en
`0xfffd0007`: el mismo fallo que la 02.77, pero con un puntero caducado en vez de nulo. No tenía
que ver con la caché de texturas de la 02.78.

- `dCcD_GetGObjInf` comprueba que el objeto está dentro de MEM1 y que su vtable apunta al
  ejecutable; si no, devuelve un objeto vacío (sonido de golpe por defecto). En el log:
  `vita-cc-stale-partner` (máximo 8 líneas).
- Aurora exporta `aurora_vita_in_mem1`.

Parches: `switchwaker-vita-stale-hit-partner.patch`, `mh3-aurora-vita-mem1-check.patch`.

## 02.80 — Bucles fuera de rango del juego original (Gohma)

La 02.79 volvió a crashear en la sala de Gohma, ahora en `daBtd_Execute`. Causa real de los dos
cierres: el código original recorre arrays más allá de su tamaño (`m6028[2]` con índices 0–6 en
`d_a_btd.cpp`). En GameCube eso leía los campos vecinos sin más; GCC (-O3) lo trata como
comportamiento indefinido y quitó la condición de salida del bucle, que acababa recorriendo
memoria ajena y usando punteros basura (emisor `0xa0000` en la 02.79; compañero de golpe
`0xfffd0007` en la 02.78).

- Todo el juego se compila con `-fno-aggressive-loop-optimizations`: GCC ya no recorta bucles
  así y el comportamiento vuelve a ser el de GameCube. Es una solución general para cualquier
  actor con el mismo patrón, no solo Gohma.
- Se mantiene la validación de la 02.79 como red de seguridad.
- Con PGO se añade `-fprofile-correction`: el cambio de opciones deja el perfil algo desalineado y GCC lo corrige en vez de fallar.

## 02.81 — Crash en el mar (FIFO) y parpadeo del desenfoque

- **Crash en el mar** (volcado de la 02.80): el búfer de comandos GX del juego había llegado a
  8 MB y el siguiente paso era pedir 16 MB de golpe (`realloc`); con el heap ocupado por la
  compilación de un shader falló y se escribió sobre un puntero nulo (`write_data_grow`, durante
  el dibujado del mar en modo inmediato). Ahora, al llegar a 8 MB, se espera al worker y se
  descartan los bytes ya procesados en vez de crecer; dentro de `GXBegin/GXEnd` se avisa a
  GXVert del desplazamiento. Si aun así no hubiera memoria, sale un error claro en el log.
  Estas compactaciones cuentan en `forced_waits`.
- **"Epilepsia" en Gohma, al explotar y en los jarrones de teletransporte**: el juego mezcla la
  copia del fotograma anterior sobre el actual (desenfoque de movimiento). La 02.35 se salta esa
  copia 7 de cada 8 fotogramas mientras nadie la usa, así que al activarse el desenfoque se
  mezclaba una imagen de hasta 8 fotogramas antes (más de 1 s a 5 fps): una segunda imagen
  distinta encima. Ahora, mientras el desenfoque o el efecto monocromo están activos, esas
  copias no se saltan, y el primer fotograma del desenfoque no mezcla nada.
- Diagnóstico 3a': `vita-tex-resolve` añade `full_native=`, `full_generated=` y
  `native_stores=`. En el log de la 02.80 `native_memo` fue 0 todo el rato: la caché de la 02.78
  no acierta nunca, y estos contadores dirán por qué.

Parches: `mh3-aurora-vita-fifo-no-16mb.patch`, `mh3-aurora-vita-keep-blur-copies.patch`,
`switchwaker-vita-blur-fresh-copy.patch`, `mh3-aurora-vita-native-tex-census.patch`.

## 02.82 — Registro de escrituras para las texturas (3a')

Los contadores de la 02.81 mostraron que ninguna de las ~175 resoluciones completas de textura
por fotograma era de texturas "nativas": la caché de la 02.78 apuntaba al grupo equivocado. La
causa real: JFWDisplay llama a `GXInvalidateTexAll` cada fotograma y, como la Vita no tenía
registro de escrituras en la memoria del juego, después de cada llamada se volvía a calcular el
hash de todos los bytes de cada textura usada.

- Contador de escrituras por página de 4 KB de MEM1. Lo incrementan las señales que el propio
  juego usa en GameCube para avisar de que la CPU ha escrito memoria (`DCFlushRange`,
  `DCStoreRange`, `DCInvalidateRange`, `DCZeroRange`, caché bloqueada), toda reserva de
  `JKRHeap` (archivos nuevos cargados donde había otros) y las escrituras de aurora (copias del
  EFB a RAM). Una textura cuyas páginas no se han tocado conserva su hash.
- Red de seguridad: cada 128 fotogramas (~4 s) se vuelve a comprobar todo, por si alguna
  escritura no pasa por esas vías.
- Menú: TRACK TEXTURE WRITES (activado). En el log: `vita-settings-0282` y `digests=` al final
  de `vita-tex-resolve` (debería bajar mucho).
- El diagnóstico automático de escenas lentas queda desactivado por defecto (AUTO SLOW-SCENE
  DIAG): sus ventanas ocultan grupos enteros (la sala, la lava, lo mezclado) para medirlos, y en
  la pelea con Gohma parecían fallos.

Parches: `aurora-vita-guest-writes.patch`, `mh3-aurora-vita-guest-writes.patch`,
`switchwaker-vita-heap-writes.patch`.

## 02.83 — Partículas: más por dibujado combinado (3b/3d)

Resultado de la 02.82: los hashes de textura bajaron de ~175 a ~1 por fotograma y el coste de
texturas en el worker de ~4,8 a ~3,2 ms. En mar abierto el límite es la GPU (~20 ms de espera
por fotograma) y la causa principal son ~840 dibujados de partículas por fotograma: casi todos
quads de 4 vértices del mismo material que solo cambian el color TEV.

- La tabla de color (02.63) admite 32 tramos por dibujado combinado en vez de 16 (en el mar se
  llenaba ~22 veces por fotograma). Los shaders de esa variante se recompilan una vez.
- `vita-colour-merge` añade por qué no se unió una ruptura solo de color: `no_table=` (el
  dibujado anterior no era de tabla: sin variante todavía, enfriada o esperando programa),
  `not_last=`, `kind=` y `segments=`.
- `vita-tex-resolve` añade por qué una textura va por el camino completo: `full_copy=` (copias
  del EFB), `full_palette=`, `full_nocache=` y `full_static=`.

Uniforms (cada bloque empieza con el desplazamiento de vértices de su dibujado, así que nunca
coinciden) y bind groups quedan para un paso propio.

Parches: `mh3-aurora-vita-particle-segments.patch`, `mh3-aurora-vita-tex-full-census.patch`.

## 02.84 — Tablas de color por material y caché de identidad que sobrevive

Log de la 02.83 (mar): las uniones de partículas bajaron (228 por fotograma frente a 395) porque
casi todas las rupturas solo de color no encontraban un dibujado de tabla (`no_table=539`): con
32 tramos, la tabla ya no cabía en el bloque de uniforms de los materiales de partículas con
varios registros de color, que se quedaron sin tabla.

- Cada pipeline usa 32 tramos si caben y 16 si no (`ShaderInfo::vitaTrtSegs`).
  `vita-colour-merge` añade `small_tables=` (dibujados con tabla de 16) e `ineligible=`
  (pipelines sin sitio para tabla, desde el arranque).
- ~165 texturas por fotograma seguían por el camino completo: estáticas y cacheables, pero la
  caché de identidad tiraba todas sus entradas en cada `GXInvalidateTexAll` (cada fotograma).
  Ahora cada entrada guarda la generación de escritura de sus bytes (y de su paleta), y si no
  se han escrito sigue valiendo. `vita-tex-resolve` añade `revalidated=` (debería subir y
  `full` bajar). Depende de TRACK TEXTURE WRITES.
- La línea `vita-tex-resolve` ya no se corta (búfer de 400).

Parche: `mh3-aurora-vita-tables-identity.patch`.

## 02.85 — Colores de partícula empaquetados (primer paso al estilo MH3)

Siguiendo la documentación del port de Monster Hunter Tri (`docs/optimizations/rendering/
particle-batching.md` del repositorio mh3-wii), los colores de cada partícula se guardan de
forma compacta para que muchas partículas se dibujen como un solo dibujado.

- La tabla de color guarda cada registro como dos floats exactos (R·256+G, B·256+A) en vez de
  un vec4: la mitad de bytes. Con eso caben 64 tramos (partículas) por dibujado combinado con
  el mismo tamaño de bloque que antes tenían 32; si no caben, 32 o 16.
- Los colores que no se pueden empaquetar exactamente (registros S10 fuera de 0..255) no se
  unen y usan el camino normal. `vita-colour-merge` añade `unpackable=`.
- Los shaders con tabla cambian y se recompilan una vez.

Parche: `mh3-aurora-vita-packed-colour-table.patch`.

## 02.86 — Cielo a media resolución

Medición de la 02.85 en mar abierto con GPU PROFILE (tiempo de GPU por fotograma): sin ocultar
nada ~79 ms; sin el cielo ~37 ms; sin actores (barco, Link) ~63 ms; partículas, 2D, post y
translúcidos apenas cambian. El cielo (cúpula, nubes, sol) se lleva ~40 ms de GPU por fotograma.

- LOW-RES SKY (activado): las listas del cielo se dibujan en un objetivo de la mitad de ancho y
  alto del EFB y la copia sustituye el color del EFB antes del resto de la escena (la técnica de
  la niebla, `pc_gpu_hooks.cpp`). El cielo es lo primero que se dibuja y no tapa nada, así que no
  puede quedar por delante de nada (el problema que tuvo el fuego). Solo cuando la lista opaca del
  cielo dibuja algo (los interiores no tienen cielo) y con el viewport completo.
- En el log: `vita-settings-0286` y `vita-sky-lowres target=...`.

Parche: `switchwaker-vita-lowres-sky.patch`.

## 02.87 — Cielo a media resolución: profundidad y alfa como el original

Log de la 02.86: en mar abierto la espera a la GPU bajó de 20–30 ms a 2–3 ms por fotograma
(11–13 fps -> 15–17 fps). Pero con LOW-RES SKY aparecían bandas diagonales amarillas (el
destello del sol, que el juego decide mirando la profundidad del EFB) y las sombras reales se
veían más oscuras y parpadeaban (leen el alfa del EFB): el EFB ya no recibía la profundidad ni el
alfa del cielo, solo el color.

- La composición escribe solo color.
- Después se vuelve a dibujar la lista opaca del cielo (la cúpula) a resolución completa con la
  escritura de color desactivada: la profundidad y el alfa quedan como en el original.

El parche `switchwaker-vita-lowres-sky.patch` incluye ya este cambio.

## 02.88 — Cielo a media resolución: la proyección correcta

Con la 02.87 se veían cuñas amarillas a los lados de la pantalla en el mar (la mitad inferior de
la cúpula del cielo, porque el mar no se dibujaba ahí). Tras la composición se restauraba
`view->mProjMtx`, la proyección 4:3 del juego, en vez de la que estaba en uso con el ajuste
16:9: el pase de profundidad de la cúpula y el resto de la escena salían con la proyección
equivocada. Ahora se guarda la proyección con `GXGetProjectionv` antes del cielo y se restaura
con `GXSetProjectionv`. Probablemente explica también las bandas de la 02.86.

El parche `switchwaker-vita-lowres-sky.patch` incluye ya este cambio.

## 02.89 — LOW-RES SKY desactivado por defecto

Con la 02.88 la proyección ya era correcta, pero con LOW-RES SKY seguían fallando: estrellas que
parpadean (puntos pequeños a media resolución), la estela trasera del barco, el agua bajo el
barco de Terri y alrededor de las islas (falta una capa de agua) y las burbujas de los tornados
por encima del agua. Las capas de agua parecen depender del alfa (o la profundidad) que dejan en
el EFB las nubes y estrellas (lista translúcida del cielo), que el pase de la 02.87 no repone.

- La opción pasa a llamarse LOW-RES SKY (TEST) (clave `lowres_sky2`) y viene desactivada: el juego
  se ve como el original y el cielo vuelve a costar ~40 ms de GPU en mar abierto.

## 02.90 — Censo del cielo (para shaders fijos)

Primer paso de los shaders fijos del cielo, a resolución completa (principio acordado: aligerar
lo que se dibuja sin bajar resoluciones).

- `vita-sky-census`: pipelines de la fase del cielo con dibujados/vértices por fotograma, etapas
  TEV/texgen/indirectas, mezcla, profundidad y hash.
- `vita-sky-source N hash=...`: el fragment shader completo de los 10 primeros programas creados
  durante la fase del cielo.

Parche: `mh3-aurora-vita-sky-census.patch`.

## 02.91 — Partículas con texturas distintas en un mismo dibujado

En tormenta y lluvia el mayor freno restante de las uniones era el cambio de textura entre
partículas (cada cambio cortaba el dibujado combinado de la 02.85).

- Los pipelines con tabla de colores que solo usan la textura 0 (partículas) tienen ahora cuatro
  ranuras de textura (unidades 0, 5, 6 y 7). Un registro más de la tabla dice a cada segmento qué
  ranura usar, y el shader elige la textura con él.
- Cambiar a otra imagen estática del mismo tamaño y formato en la textura 0 ya no ensucia todo el
  estado: solo marca los colores, y la unión añade la textura a una ranura libre (o reutiliza la
  que ya la tiene). Con las cuatro ocupadas se corta el dibujado como antes.
- Opción MERGE PARTICLE TEXTURES (clave `tex_swap_join`, activada por defecto).
- `vita-colour-merge` añade `tex_join`, `tex_swaps`, `tex_joined`, `slots_full` y
  `slot_variants`.
- Las fuentes del cielo (vértice y fragmento, hasta 16 programas) se escriben enteras en
  `ux0:data/tww/vita-sky-shaders.txt`; en el log se cortaban antes de `main()`.

Parches: `mh3-aurora-vita-sky-file.patch`, `mh3-aurora-vita-tex-slots.patch`.

## 02.92 — Menú de trucos (D-pad izquierda + Círculo)

Como en sms-vita: un segundo menú, guardado en `ux0:data/tww/cheats.txt`.

- ALL WIND WAKER SONGS: las seis melodías de la batuta (y la batuta en el inventario).
  Desactivarlo no las quita de la partida.
- WEATHER: GAME (el del juego), SUN, CLOUDS, LIGHT RAIN, RAIN, STORM, THUNDER. Sustituye al
  tiempo del juego en cualquier escenario (también interiores).
- TIME OF DAY: salta a la hora elegida (acción; no se guarda).
- STOP THE CLOCK: detiene el reloj del juego.

El juego aplica los trucos en `dKy_event_proc` (parche `switchwaker-vita-cheats.patch`).

## 02.93 — Cielo y mar más baratos en GPU + más trucos

Con la 02.91 las partículas ya van en ~21 dibujados, pero los fps no subieron: el límite es la
GPU (el hilo de la GPU espera 15–50 ms por fotograma a que acabe). Las fuentes del cielo
(`vita-sky-shaders.txt`) muestran dos costes claros a resolución completa:

- **FLOAT INDIRECT ALL.** El programa indirecto del cielo/mar (3 etapas TEV, 2 lecturas
  indirectas) se emulaba entero en aritmética de enteros de punto fijo. La vía en coma flotante
  de la 02.70 (que quitó ~330 ms al fuego de Ganondorf) solo admitía una etapa; ahora admite varias
  etapas indirectas simples sobre la misma etapa indirecta, más etapas sin indirecto. Opción
  FLOAT INDIRECT (NEXT START): ALL (por defecto), ONE STAGE (la de antes) u OFF.
- **SHARE TEXTURE READS.** Cuando dos mapas de textura tienen la misma imagen y el mismo
  muestreador (y las mismas coordenadas), el shader lee la textura una vez. Además, cualquier
  lectura idéntica a una anterior del mismo programa se reutiliza. La nube del cielo lee 4
  texturas por píxel en 3 capas. Opción SHARE TEXTURE READS (en vivo).
- GPU PROFILE AUTO añade tres modos: `sky_indirect`, `sky_clouds` y `sky_other`, para saber
  cuánto cuesta cada parte del cielo.
- `vita-sky-census` añade `float_ind_multi`, `alias_stages` y `shared_samples`.

Trucos nuevos (D-pad izquierda + Círculo): CLOCK SPEED (x1, x10, x60), INFINITE HEALTH, INFINITE
MAGIC AND AMMO y TELEPORT (izquierda/derecha eligen el destino, Cruz viaja: Windfall, mazmorras y
salas de jefes). Un punto de entrada que el escenario no tenga usa el primero del escenario.

Parches: `mh3-aurora-vita-sky-gpu.patch`, `switchwaker-vita-cheats2.patch`.

## 02.94 — Modos de GPU PROFILE del cielo (corrección)

Medido con la 02.93 en tormenta (mar abierto):

- FLOAT INDIRECT ALL: GPU ~68 ms por fotograma y ~14 fps; con ONE STAGE (lo de antes),
  ~111 ms y ~9 fps. Se crean 8 programas con la vía nueva (`float_ind_multi=8`).
- SHARE TEXTURE READS: ningún par de mapas con la misma imagen (`alias_stages=0`), pero 33
  programas reutilizan lecturas repetidas (`shared_samples=33`).
- GPU PROFILE AUTO: sin el cielo, 47 ms (el cielo cuesta ~22 ms); sin los dibujados con mezcla,
  31 ms (~39 ms); con solo la ventana pequeña, 22 ms (vértices y coste fijo).

Los modos `sky_indirect`, `sky_clouds` y `sky_other` de la 02.93 no estaban en el ejecutable (la
biblioteca gráfica no se había vuelto a enlazar); la 02.94 los incluye. Sin cambios de código.

## 02.95 — AUTO MIPMAPS (nubes del cielo)

GPU PROFILE AUTO con la 02.94 (tormenta, mar abierto, ~75 ms por fotograma):
`sky_clouds` 49–51 ms (las nubes del fondo, `vr_back_cloud`: 3 dibujados de 4 texturas cuestan
~25 ms), `sky_other` 66–68 ms (~9 ms), `sky_indirect` sin cambio (~0 ms).

- AUTO MIPMAPS (NEXT START, activado): una textura grande (potencia de dos, 64 o más) que el
  juego da sin mipmaps recibe una cadena hecha aquí (media de 2x2), y su muestreador usa el nivel
  más cercano. Hipótesis: las nubes leen texturas grandes muy reducidas en toda la pantalla y
  fallan la caché de texturas en cada píxel.
- `vita-sky-cloud-tex`: tamaño, formato, mips, repetición y filtro de las texturas de las nubes
  (una vez cada una), para confirmar la hipótesis. `vita-sky-census` añade `auto_mips`.

Parche: `mh3-aurora-vita-auto-mips.patch`.

## 02.96 — Cierre por render target (805b0017)

Con la 02.95 el juego se cerró solo en el mar: `GXM create render target failed: 805b0017`
(`SCE_GXM_ERROR_DRIVER`). Antes hubo ~100 avisos `vita-render-targets evicted=5 kept=1`: el
controlador se quedaba sin memoria al crear un render target, se destruían los demás y al
fotograma siguiente había que recrearlos (640x528, 480x270, 128x128). Solo se reintentaba ante
`OUT_OF_MEMORY`; el error del controlador era fatal.

- Ante cualquier error al crear un render target: se destruyen los que no usa la escena actual y
  se reintenta; si vuelve a fallar, se reserva la memoria del controlador desde aquí
  (`USER_RW_UNCACHE`) y se reintenta con ella. Solo entonces se para.
- `vita-render-targets` añade la memoria libre del kernel; `vita-render-target-create-failed` y
  `vita-render-target-own-block` registran los fallos.
- `vita-memory` cada 10 s: memoria libre (usuario, CDRAM, phycont), targets vivos, desalojos,
  fallos y bloques propios. Sirve para ver si algo va comiéndose la memoria durante la sesión.
- AUTO MIPMAPS apagado por defecto (sin ganancia en la 02.95).

FAST TEXCOORDS = VERTEX no bajó el GPU (70–80 ms en tormenta, nubes ~35 ms): las lecturas de
textura dependientes no son el problema de las nubes.

Parche: `mh3-aurora-vita-render-targets.patch`.

## 02.97 — Memoria del compilador de shaders y pruebas de las nubes

Log de la 02.96 (mar, tormenta, ~15 min): sin cierres ni desalojos de render targets, pero
`vita-memory` muestra la causa del cierre de la 02.95. Al empezar a compilar shaders, el
compilador reserva un bloque de 48–56 MB y deja solo ~5 MB de memoria de usuario. El
controlador GXM crea los render targets en esa memoria; en el mar, con más tamaños, no cabían.

- El bloque del compilador deja ahora al menos 12 MB libres (antes 4). Con ~62 MB libres al
  arrancar será de 48 MB en vez de 56; con ~54 MB, de 40 MB (ya probado en la 02.61).
- GPU PROFILE AUTO tiene ahora tres valores: OFF, ALL (como antes) y CLOUDS. CLOUDS solo
  recorre, 10 s cada una: `none`, `sky_clouds` (sin nubes), `cloud_noblend` (nubes sin mezcla),
  `cloud_nodepth` (sin test de profundidad), `cloud_small` (solo una ventana de 240x136),
  `cloud_first` (solo el primero de los 3 dibujados) y `sky`.

Con la 02.96, en tormenta: GPU 75–117 ms por fotograma; sin nubes 45–54 ms; sin cielo ~42 ms;
sin dibujados con mezcla ~29 ms. Las nubes son 3 dibujados de 96 vértices con 2 texturas de
256x64 leídas dos veces cada una y un shader sencillo. Que cuesten 25–60 ms no cuadra con el
trabajo que hacen; las pruebas CLOUDS dirán si es la mezcla, la profundidad, los píxeles o cada
dibujado.

Parche: `mh3-aurora-vita-cloud-tests.patch`.

## 02.98 — RAZOR METRICS y PARAM BUFFER

Hasta ahora el coste de la GPU se medía quitando grupos de dibujados (GPU PROFILE AUTO): dice
dónde se va el tiempo, no por qué. La 02.98 lee los contadores de hardware de la GPU con las
métricas en vivo de Razor HUD (`SceRazorHud`), sin quitar nada de la escena.

- RAZOR METRICS (NEXT START): carga el módulo, arranca las métricas y, cada 10 s, escribe
  `vita-razor` (tiempo de GPU activo, vértices y fragmentos por fotograma, trabajos, escenas) y
  `vita-razor-scenes` (vértices/fragmentos por escena). Cada ventana usa un grupo de contadores,
  en rotación:
  - `pbuffer`: pico del parameter buffer, renders parciales, trabajos de vértices en pausa;
  - `overview1`: carga del USSE en vértices y fragmentos, lecturas de textura dependientes;
  - `overview2`: primitivas y vértices, píxeles antes y después de quitar superficies ocultas
    (sobredibujado);
  - `overview3`: escrituras de tiling y lecturas de parámetros del ISP (memoria).
  En una Vita retail el módulo puede no estar disponible (vitaGL solo usa estas métricas en
  devkit): entonces sale `vita-razor unavailable` con los códigos de carga y arranque.
- PARAM BUFFER (NEXT START): 16 (por defecto del SDK), 24 o 32 MB. Si el parameter buffer se
  llena a mitad de escena, la GPU hace un render parcial (guarda y recarga todas las teselas).
  Lo que se añade sale de la reserva de CDRAM para modelos (TWW deja ~21 MB de CDRAM sin usar),
  así que el arena de texturas no cambia.
- `vita-settings-0298 razor=... param_buffer_mb=...`.

Parche: `mh3-aurora-vita-razor.patch`.

## 02.98-pgo — nueva versión de entrenamiento PGO

La 01.97-pgo se entrenó solo desde la espada hasta el escudo (Isla Initia, el bosque, las
casas): el código que solo corre navegando (mar, cielo, nubes, barco) no tiene perfil. Esta
versión (código de la 02.98) cuenta las ramas otra vez para cubrir el mar y el resto del juego.

- Un fichero por sesión: `ux0:data/tww/pgo-1.stream`, `pgo-2.stream`... (antes cada arranque
  sustituía al anterior). Se escribe cada 1200 fotogramas y al cerrar el menú de ajustes
  (`vita-pgo dump ... pgo-N.stream` en el log).
- En la máquina de compilación: `gcov-tool merge-stream` de cada fichero sobre el mismo
  directorio (los contadores se suman) y compilación normal con `-DTWW_VITA_PGO=use`.
- Configuración de la Aurora instrumentada: además de lo de la 01.97, `-DBUILD_SHARED_LIBS=OFF`
  hace falta para que zlib no genere dos `libz.a`, y las opciones de FreeType (`FT_DISABLE_*`) y
  libpng de la compilación normal.

## 02.99 — Perfil PGO nuevo y GPU HW PROFILE

**PGO.** Perfil nuevo de la 02.98-pgo (4 sesiones, `vita/pgo/pgo-02.98-*.stream`): mar con sol,
lluvia y tormenta, Isla del Dragón y su cueva, Isla del Diablo, llegada a Taura con la
cinemática de Ganon, Initia (casas, bosque, despedida) y el barco pirata. `gcov-tool merge-stream`
de los cuatro (los contadores se suman) dio 960 `.gcda` del juego y 259 de Aurora. El perfil de la
01.97 queda en `pgo-data-0197` en la máquina de compilación.

**GPU HW PROFILE (NEXT START).** Capturas de GPU por hardware con
[psp2-cex-gpues4-prof](https://github.com/shoui520/psp2-cex-gpues4-prof) (MIT): necesita
`psp2_gpuprof.skprx` en `*KERNEL` y firmware 3.65.
- Las llamadas GXM pasan por el observador del perfilador (`-Wl,--wrap=sceGxm*`; sin observador
  cuesta un salto). Con la opción activa, `vita_gpucap.cpp` cuenta presentaciones y escenas desde
  `sceGxmInitialize` como el firmware, así que una captura puede empezar en cualquier
  presentación con su semilla de identidad.
- A los 45 s y luego cada 30 s, una captura de 12 fotogramas: llamadas GXM, nombre de pasada por
  grupo del painter (`sky`, `bg`, `actor`, `xlu_bg`, `xlu`, `particle`, `post`, `2d`), nombre de
  dibujado por fase (`opa_bg`, `xlu`, ...), nombre de cada fragment shader (la etiqueta del
  programa nativo) y muestras de diagnóstico de la GPU desde un hilo propio. Se escribe en
  `ux0:data/tww/gpucap-N.csv` (`vita-gpucap start/saved` en el log). ~10 MB de memoria mientras dura.
- Las vidas de contextos y programas GXM se siguen desde el arranque (mapas propios; el
  `psp2GpuProfGxmStateObserve` del perfilador recorre su tabla en cada llamada). Cada captura
  empieza con su instantánea (contextos y shaders vivos) y después la semilla de identidad.
- Durante la captura no hay dibujados precalculados (el analizador los rechaza).
- Análisis: `python3 vita/tools/analyze_gpucap.py gpucap-N.csv`, copia del `tools/analyze.py`
  del perfilador que acepta la semilla tras la instantánea (el original exige la semilla antes
  de todo, es decir, capturar desde `sceGxmInitialize`).
- Compilación del perfilador con este VitaSDK: `psp2-cex-gpues4-prof-vitasdk.patch` (la
  declaración de `ksceKernelIsAccessibleRange` ya está en `psp2kern/kernel/sysmem.h`); los stubs
  de taiHEN vienen del paquete `taihen` de vitasdk/packages.

**Otros.**
- `vita-textures` cada 10 s: CDRAM usada, bytes de texturas en las arenas lentas (main/phycont),
  texturas y bytes retirados.
- Teletransporte: también Cuadrado y START; `vita-cheat-teleport-buttons` registra las
  pulsaciones en esa fila (en la 02.98 la Cruz nunca llegó).
- RAZOR METRICS fuera del menú (no existe en una Vita retail: `load=805a1000`).

Parche: `mh3-aurora-vita-gpucap.patch`.

## 03.00 — Teletransporte y mensajes del perfilador de GPU

Logs de la 02.99 (prueba A en el mar con varios tiempos, prueba B con GPU HW PROFILE):

- Teletransporte: la Cruz ya llegaba (`pressed=00004000`), pero el destino se pedía con sala
  -1 y el mar quedaba en negro sin sala que cargar. Ahora cada destino lleva su sala: Isla
  Taura en el punto 5 de la sala 11 del mar (como hace el propio juego), las mazmorras en su
  sala 0.
- GPU HW PROFILE: los mensajes `vita-gpucap` iban a `stderr`, que no llega a `tww.log`, así
  que no se sabía si el plugin respondía ni por qué no aparecían `gpucap-N.csv`. Ahora van por
  el registro de Aurora (`aurora::gxm::gpucap`).
- `vita-textures`: sin spill a memoria lenta en toda la prueba A (0 KB), con unos 22–25 MB de
  texturas en CDRAM. La espera a la GPU que sube y baja en el mar no viene de las texturas:
  sigue al tiempo que hace (las tormentas van ganando densidad).

Parches: `switchwaker-vita-teleport-rooms.patch`, `mh3-aurora-vita-gpucap-log.patch`.

## 03.01 — Las capturas de GPU se guardan

Log de la 03.00: el plugin responde (`vita-gpucap ready driver=c0f361a3`) y hubo 20 capturas
(`vita-gpucap start 1..20`), pero ningún `gpucap-N.csv`. El hilo que escribe el CSV se creaba
con prioridad `0x10000100 + 60`, por debajo de la mínima de usuario: no se creaba y la captura
se descartaba sin aviso. Ahora usa `+ 20`, y un fallo al crear el hilo o al abrir el fichero
queda en el log.

El teletransporte ya funciona: Isla Taura (`sea` sala 11) y Cueva del Dragón (`M_NewD2`).

Parche: `mh3-aurora-vita-gpucap-writer.patch`.

## 03.02 — Sombras recortadas y censo de las nubes del cielo

Primeras capturas de GPU (03.01): en el mar el cielo se lleva el 67–71 % del tiempo de
fragmentos, casi todo en un shader de un paso (`f5457d4c`): los sprites de nubes `vrkumo`
(`drawVrkumo`, hasta 100 por capa × 3 capas, mezclados). Las sombras reales pesan en todas
partes y dominan en interiores (55 %).

- SHADOW SCISSOR (ON): una sombra real solo aparece dentro de su volumen (los pasos del volumen
  marcan el alfa de destino contra el que se mezcla el receptor), pero los receptores son
  triángulos de colisión enteros, a menudo todo el suelo de la sala. Su pasada se limita al
  rectángulo de pantalla del volumen (`GXSetScissor`): misma imagen, menos píxeles. Si una
  esquina queda detrás de la cámara se dibuja como siempre; si el rectángulo queda fuera de
  pantalla, el receptor no se dibuja. Log `vita-shadow-scissor` (recortados, enteros, fuera,
  tamaño medio del rectángulo).
- SKY CLOUDS ALPHA SKIP (ON): los sprites de nubes de la pasada de color con alfa de 8 bits 0
  (no aportan nada al mezclarse) no se dibujan.
- Log `vita-sky-clouds`: sprites por fotograma y su área sumada en pantallas (superposición),
  para la pasada de color y la de profundidad (la que el juego hace cuando el sol está en
  pantalla).
- `vita-settings-0302` añade `tex_swap_join`: comparar MERGE PARTICLE TEXTURES ON/OFF en la
  tormenta (el shader unido elige la textura con ramas por píxel).

Parche: `switchwaker-vita-shadow-scissor.patch`.

## 03.03 — Sombras: recorte a la huella

Capturas de la 03.02 en un interior de Isla Taura (12 fotogramas cada una):

| Ajuste | ms por fotograma (captura) | fps (log) |
|---|---|---|
| SHADOW SCISSOR ON (receptores) | 67–72 | 17,2–18,3 |
| SHADOW SCISSOR OFF | 65 | 18,0–18,3 |
| REAL SHADOWS OFF | 52 | 19,5–20,0 |

Recortar los receptores al rectángulo del volumen (25 % de la pantalla de media) no cambia
nada: el coste de las sombras reales (~15–20 ms por fotograma en ese interior) está en las
pasadas del volumen, que se dibuja cuatro veces por sombra y, al ser alto, cubre mucha
pantalla.

- SHADOW SCISSOR tiene tres valores: FOOTPRINT (por defecto), RECEIVERS (la 03.02) y OFF (clave
  nueva `shadow_scissor2`, para que el valor guardado no se quede en RECEIVERS).
- FOOTPRINT: cada triángulo receptor se recorta contra la caja del volumen (en el espacio del
  volumen) y se proyecta lo que queda: la huella de la sombra en el suelo. Las tres pasadas que
  marcan el volumen y la de los receptores se limitan a ese rectángulo; fuera de él nada recibe
  la sombra. La pasada que limpia el volumen sigue igual, así que el alfa de destino queda como
  antes en toda la pantalla. Si nada queda dentro, solo se hace la limpieza.
- `vita-sky-clouds`: los sprites con una esquina cerca o detrás de la cámara cuentan, pero no
  suman área (la 03.02 sumaba áreas absurdas).

Nubes del cielo (03.02, mar con tormenta): hasta 165 sprites de nubes por fotograma, con un
coste de cielo de hasta 25 ms por fotograma. MERGE PARTICLE TEXTURES ON/OFF no se pudo separar
de la tormenta, que se iba disipando a la vez.

Parche: `switchwaker-vita-shadow-footprint.patch`.

## 03.04 — Nubes a media resolución

Las nubes del cielo (sprites `vrkumo`) eran la mayor parte del tiempo de GPU en el mar: hasta
165 sprites por fotograma y hasta 25 ms con tormenta.

- LOW-RES CLOUDS (ON por defecto): la pasada de color de las nubes se dibuja en un objetivo de
  media anchura y media altura, limpio a 0, con el mismo blending del original para el color y
  el alfa acumulado como cobertura. El objetivo queda con las nubes premultiplicadas, y se
  mezcla sobre el cielo con ONE / INV_SRC_ALPHA: el mismo resultado que el original con la
  cuarta parte de los píxeles (solo cambia la resolución de las nubes, que ya son difusas).
- Diferencias con LOW-RES SKY (02.86): solo se rebajan las nubes; la cúpula, el mar, el sol y
  las estrellas siguen a resolución completa; se usa la proyección en curso (16:9); la pasada
  de profundidad de las nubes (con el sol visible) sigue a resolución completa, y el alfa y la
  profundidad del EFB no se tocan (en el original las nubes tampoco escriben alfa).
- Se activa solo con el viewport completo y al menos 4 nubes vivas; con pocas, el pase extra no
  compensa.
- Aurora: `GXVitaSetCoverageAlpha` (bit 9 de cmode1, sin uso en el hardware): mientras está
  activo, los dibujos GX_BM_BLEND que escriben alfa lo mezclan con ONE / INV_SRC_ALPHA.
- Log: `vita-cloud-lowres enabled lowres_frames fullres_frames` cada 10 s, junto a
  `vita-sky-clouds`; `vita-settings-0304` añade `cloud_lowres`.

Parches: `switchwaker-vita-lowres-clouds.patch`, `mh3-aurora-vita-coverage-alpha.patch`.

## 03.05 — Burbujas de lava en un solo dibujo (primer paso de dibujo nativo)

Log de la 03.04: LOW-RES CLOUDS sube la tormenta de 14 a 19 fps sin cambio visible (se queda
ON); FOOTPRINT ahorra ~1 ms en la Cueva del Dragón. Ahora manda la CPU: en la sala 2 de la
cueva el worker GX gasta 56–64 ms por fotograma. El censo `vita-gx-lists` (direcciones con el
desplazamiento de carga 0x67000 en esta compilación) señala `dMagma_floor_c::draw`: unas 224
listas de 96 bytes por fotograma, una por burbuja de lava, cada una un dibujo GX aparte con sus
matrices.

- MAGMA BATCH (ON por defecto, LAVA BUBBLES IN ONE DRAW en el menú): la matriz de posición de
  cada burbuja es la vista por su matriz de mundo, así que sus vértices se pasan a espacio de
  mundo en la CPU; la matriz de posición queda en la vista y la de textura en la identidad,
  iguales para todas, y todas las burbujas de un suelo van en un solo dibujo con índices de 16
  bits (la lista de la burbuja repetida, construida una vez por número de burbujas). Mismas
  posiciones y coordenadas de textura. Si las matrices de un suelo no cuadran (se comprueba en
  cada fotograma), se dibuja como antes.
- Log: `vita-magma enabled frames batched_per_frame single_per_frame` cada 10 s;
  `vita-settings-0305` añade `magma_batch`.

Parche: `switchwaker-vita-magma-batch.patch`.

## 03.06 — Estudio de rendimiento de todo el juego

Log de la 03.05: MAGMA BATCH une las 224 burbujas sin cambio visible, pero los fps de la sala 2
de la cueva no cambian (13,4 -> 13,6): el worker gasta menos CPU (62 -> 54 ms) y el hilo de
render menos (55 -> 42 ms), pero espera más al empezar cada fotograma. Antes de seguir quitando
trabajo hay que saber, zona por zona, qué limita el fotograma.

- STUDY TOUR (AUTO, ~20 MIN) en el menú: recorre 15 sitios (islas: Isla Taura, Ciudad Taura,
  Isla del Dragón, Bosque Prohibido por fuera, Torre de los Dioses y Fortaleza Maldita desde el
  mar; dentro: Bosque Kolog, Cueva del Dragón, Bosque Prohibido, Torre de los Dioses, Fortaleza
  Maldita, Castillo de Hyrule, Templo de la Tierra, Templo del Viento, Torre de Ganon). En cada
  uno, en ventanas de 10 s alineadas con el log: carga, asentamiento, 2 x BASE, REAL SHADOWS
  OFF, RESOLUCIÓN 75 %, GX QUEUE 2 y EXTRA DRAW BUFFER (un cambio cada vez). Al acabar (o al
  apagarlo) restaura los ajustes. No se guarda entre arranques.
- Cada ventana queda etiquetada (`vita-study stop name window`); `vita-study-teleport` dice a
  dónde se fue. `vita-code-addr` da la dirección real de una función para encontrar el
  desplazamiento de carga de las direcciones de `vita-gx-lists` y `wait-stack`.
- `vita/tools/study_report.py tww.log`: tablas por sitio (fps, ms por fotograma, CPU del
  juego y sus esperas, worker GX ocupado y su CPU, hilo de render, esperas a la GPU, escenas,
  qué limita y las fases más caras del worker) y fps de cada cambio frente a BASE. También
  resume las zonas jugadas fuera del recorrido.

Parche: `switchwaker-vita-study-tour.patch`.

## 03.07 — Estrellas en un solo dibujo (cielo, primer paso)

Estudio de la 03.06 (15 sitios): casi todo el juego lo limita la CPU, y el coste es preparar el
dibujo (24-47 ms por fotograma en el hilo del juego) y el worker GX (27-70 ms), no la lógica
(10-25 ms). Con `study_report.py --elf` (nuevo: nombra los paquetes de dibujo del hilo del
juego), el cielo nocturno sale como el paquete más caro de casi todos los exteriores:
`dKankyo_star_Packet` 5,5 ms por fotograma (hasta 1000 estrellas). Siguen `daSea_packet_c`
(6,9 ms en el mar abierto), `dGrass_packet_c` (2,7-8,4 ms), `dKankyo_housi_Packet` (3,1 ms),
`dKankyo_wave_Packet` (1-1,5 ms) y `dKankyo_vrkumo_Packet` (0,6-1,9 ms).

- STARS IN ONE DRAW (ON por defecto): cada estrella eran dos dibujos de 3 vértices (un "quad"
  de 3 vértices en GX es un triángulo) con el color TEV fijado antes de cada una: 2000 dibujos
  por fotograma. Ahora se recogen y se dibujan como una lista de triángulos por color (4 como
  mucho). Mismos triángulos y colores; solo cambia el orden entre estrellas de distinto color,
  que son opacas (alfa 255) y no escriben profundidad.
- Log: `vita-stars enabled frames batched_stars_per_frame draws_per_frame`;
  `vita-settings-0307` añade `star_batch`.

Parche: `switchwaker-vita-star-batch.patch`.
- Ya no se escribe `vita-sky-shaders.txt`. En su lugar, solo los programas caros de la captura
  de Gohma (el jefe `dde45cc9`, dos pasadas 2D de pantalla completa `a03dd6c4`/`b792bfd5`, las
  partículas de lava `3cc7ce30` y `8a6f3a79`) se escriben una vez en
  `ux0:data/tww/vita-shader-dump.txt` (parche `mh3-aurora-vita-no-sky-dump.patch`).

Log de los tres primeros jefes (03.06, por teletransporte): Gohma 13,0 fps, limitado por la GPU
(espera ~32 ms por fotograma; 42-77 ms de fragmentos por fotograma en las capturas: el jefe
`dde45cc9` ~10 ms, dos pasadas 2D a pantalla completa ~15 ms, partículas de lava ~20 %; además
`dMagma_packet_c` 3,1 ms en el hilo del juego). Kalle Demos 21,5 fps (worker GX; polvo
`dKankyo_housi_Packet` 2,7 ms). Gohdan 22,5 fps (GPU y worker).

## 03.08 — Arreglo del cierre al ir a Puppet Ganon

Cierre al teletransportarse a Puppet Ganon (`GanonK`), recorriendo los jefes con la 03.07: data
abort en `JUTNameTab::getName` desde `J3DAnmTexPattern::searchUpdateMaterialID`, llamado por
`daPy_lk_c::dProcTool` (Link en una escena con herramienta). La escena pide una animación de
textura (btp/btk) que el archivo de animaciones de escenas de Link no tiene en ese estado; el
búfer quedaba sin leer y se interpretaba basura.

- `loadTextureAnimeResource` / `loadTextureScrollResource` (modo escena): si el archivo no está,
  el recurso no existe o no es un btp1/btk1, devuelven NULL y `setDemoTextureAnime` deja la
  animación actual. Log: `vita-player-demo-btp-missing id` / `vita-player-demo-btk-missing id`.

Volcado de shaders de Gohma (`vita-shader-dump.txt`): las dos pasadas "2D" caras
(`a03dd6c4`, `b792bfd5`) y `3cc7ce30` son partículas JPA (sprites con color lerp por textura),
no efectos de pantalla: el coste de GPU de Gohma es el relleno de sus partículas de fuego/humo
grandes (~35 %) más el propio jefe (~17-24 %).

Parche: `switchwaker-vita-demo-texanm-guard.patch`.

## 03.09 — Segundo arreglo para Puppet Ganon

Con la 03.08 el cierre cambió de sitio: data abort escribiendo en 0x14 dentro de
`J3DAnmKeyLoader_v15::load` (bloque `TTK1`), llamado desde `daPy_lk_c::dProcTool`: el btk de la
escena sí existe, pero `new J3DAnmTextureSRTKey` devolvió NULL en el montón de animación
recortado. Ahora, antes de cargar en modo escena, se vacía el montón, se comprueba el espacio
libre y se prueba la reserva; si no cabe, se mantiene la animación actual y se escribe
`vita-player-demo-btp-heap` / `vita-player-demo-btk-heap id free need` (parche
`switchwaker-vita-demo-texanm-guard.patch`, actualizado).

Estrellas (03.07) probadas: 993 estrellas en 4 dibujos; la fase `sky` del hilo del juego baja
de ~6,6 a ~5,6 ms y no cambia el aspecto, pero los fps no cambian (~22,5): en ese sitio el límite
es el worker GX, no el hilo del juego. Se queda ON.

## 03.10 — Medir sin el coste del perfilado, y plan de dibujo nativo

- Log de la 03.09 (Ganondorf, `GTower`): mismo cierre que Puppet Ganon (`new` de
  J3DAnmTextureSRTKey nulo en `dProcTool`), y la comprobación previa de la 03.09 no lo evita
  (la reserva de prueba sí cabe). Aparcado: se mira más adelante junto con un truco de
  inventario completo.
- Hallazgo: con CPU PROFILE, el worker GX mide cada comando con un temporizador de ~0,75 µs
  (`vita-worker-real timer_ns`). En el estudio de la 03.06 el worker sumaba ~51 ms por
  fotograma medidos con temporizador frente a ~30 ms por muestreo (`vita-worker-real`): el propio
  perfilado le cuesta 15-20 ms por fotograma, así que los fps del estudio están por debajo de los
  reales.
- STUDY TOUR: GX QUEUE 2 y EXTRA DRAW BUFFER (sin ganancia en ningún sitio) se sustituyen por un
  tramo con CPU PROFILE OFF (`no_profile`): fps reales por sitio. `study_report.py` muestra solo
  las columnas que haya en el log.
- Plan de dibujo nativo (tras medir): (a) estado de material J3D precompilado: hoy cada dibujo
  decodifica ~70 escrituras BP/XF/CP (13.600 BP por fotograma, ~7 ms reales del worker más el
  registro de cada dibujo); (b) personajes deformables y dibujos que hoy no se fusionan;
  (c) 2D/HUD (~7 ms del worker); (d) partículas JPA.

## 03.11 — HUD: una matriz para todos los dibujos 2D

Estudio de la 03.10: sin CPU PROFILE los fps suben solo 0-1,6 (el perfilado cuesta poco; la
estimación de 15-20 ms de la 03.10 era errónea). Tras `tower_gods_sea` (mar 0 26, Link cae al
agua) ningún teletransporte funcionó y los siete sitios siguientes midieron el mismo mar; esa
parada se quita. En todos los sitios el worker gasta 7-12 ms por fotograma en la fase `2d`:
~110 dibujos, de los que solo ~22 se unen; el motivo más común es la carga de la matriz de
posición de cada imagen (`vita-dirty 2d` L454).

- 2D FLAT MATRIX (ON por defecto): `J2DPicture::drawTexCoord` (las imágenes del HUD) transforma
  las 4 esquinas en la CPU y dibuja con la matriz identidad, igual para todas, para que imágenes
  vecinas puedan unirse (colores y texturas ya se unen). Mismas posiciones.
- Log: `vita-j2d-flat enabled quads_per_frame`; `vita-settings-0311` añade `j2d_flat`.
- Ya no se escribe `vita-shader-dump.txt`.

Parche: `switchwaker-vita-j2d-flat.patch` (+ `mh3-aurora-vita-no-sky-dump.patch` actualizado).

## 03.12 — HUD: un mismo TEV para todas las imágenes

Log de la 03.11: 2D FLAT MATRIX quita la matriz como motivo de corte, pero el HUD sigue en ~108
dibujos por fotograma (7,7 ms del worker con ON y con OFF): cada imagen cambia también su TEV
(número de etapas, entradas de alfa, color negro/blanco, color de vértice) y eso cambia el
pipeline. Estudio completo 03.11 (14 sitios, fps BASE): Isla Taura 21,1; Ciudad Taura 20,3; Isla
del Dragón 15,2; Bosque Prohibido (isla) 15,8; Fortaleza Maldita (mar) 17,7; Bosque Kolog 13,4;
Cueva del Dragón 21,1; Bosque Prohibido 19,0; Torre de los Dioses 15,7; Fortaleza Maldita 15,3;
Hyrule 15,2; Templo de la Tierra 28,7; Templo del Viento 19,1; Torre de Ganon 28,8.

- 2D SHARED TEV (ON por defecto, necesita 2D FLAT MATRIX): las imágenes de una textura usan
  siempre `lerp(C0=negro, C1=blanco, textura) * color de vértice` (2 etapas). Con valores neutros
  da exactamente lo mismo que el TEV original (el lerp entero del TEV con 0 y 255 y su redondeo
  devuelven la entrada; un color de vértice blanco multiplica sin cambiar). Así todas comparten
  uno de dos pipelines (alfa de textura o A2 = 255 para texturas opacas), y negro/blanco solo
  cambian los registros de color 0/1, que la unión de color del worker ya junta (como las
  texturas, hasta 4).
- Log: `vita-j2d-flat ... shared_tev shared_per_frame`; `vita-settings-0312`.

Parche: `switchwaker-vita-j2d-flat.patch` (actualizado).


## 03.13 — Primer dibujo nativo: imágenes del HUD

Primer paso fuera de la emulación del GX. Hasta ahora cada imagen del HUD pasaba por todo el
camino GX del worker: buscar el pipeline, montar un bloque de uniformes, subir sus arrays y grabar
un dibujo GX (~50–60 µs cada uno). Ahora:

- El juego (`J2DPicture::drawTexCoord`) manda las 4 esquinas ya transformadas, con su color y sus
  coordenadas de textura, en un comando propio (`GXVitaNativeQuad`, subcomando aurora 0x0039).
- El worker no decodifica nada: solo resuelve la textura 0 (con las cachés de siempre), proyecta
  las esquinas con la misma cuenta que los shaders GX (proyección, corrección de centro de píxel de
  7/12, volteo de Y) y las deja como `AuroraNativeVertex`. Las imágenes seguidas con la misma
  textura y el mismo estado (fusión, z, cull) se juntan en un solo dibujo.
- El hilo de render las dibuja con el programa fijo de Vita `textura * color` (el de MH3), sin
  uniformes.
- Solo se usa con 1 textura con alfa y colores negro/blanco por defecto (el TEV da exactamente
  `textura * color de vértice`); el resto sigue por GX.
- Menú: `2D NATIVE (HUD)` (ON por defecto; necesita 2D FLAT MATRIX y 2D SHARED TEV).
- Log: `vita-j2d-native enabled game_quads_per_frame worker_quads draws joined alpha_test no_tex`;
  `vita-settings-0313` añade `j2d_native`.

Parches: `switchwaker-vita-j2d-native.patch`, `mh3-aurora-vita-native-2d.patch`.

## 03.14 — 2D nativo: arreglo del volteo vertical

En la 03.13 las imágenes nativas del HUD salían reflejadas de arriba abajo: objetos y botón A
desplazados hacia abajo (sus sombras, que siguen por GX, en su sitio) y el logo y "Press Start"
del título boca abajo. El programa nativo ya se dibuja derecho en Vita (convención de MH3); el
volteo de Y que hacen los shaders GX (`aur_position`) sobraba. Ahora la Y no se niega.

Parche: `mh3-aurora-vita-native-2d.patch` (actualizado).

## 03.15 — 2D nativo para casi todas las imágenes del HUD

Log de la 03.14: el HUD nativo ya se ve bien, pero solo ~17 de ~80 imágenes por fotograma (172
en la selección de partida) cumplían las condiciones (1 textura con alfa y colores negro/blanco
por defecto).

- Programa fijo propio para el 2D (`gxm/utility/...9_v.cg` y `...a_f.cg`): hace todo el TEV de
  `J2DPicture::setTevMode` en una expresión: mezcla de 2 texturas con sus factores (KCOLOR0/2),
  alfa de textura u opaca, `lerp(negro, blanco, ...)` y color de vértice. Negro, blanco y los
  factores van en cada vértice (40 bytes), así que imágenes con colores distintos se siguen
  uniendo en un dibujo si comparten textura.
- Ahora va nativo todo `J2DPicture::drawTexCoord` con 1 o 2 texturas (iconos de objetos de 2
  texturas incluidos). Las de 1 textura muestrean la misma en las dos unidades.
- Build: `build-vita-gxm` se configura con `-DBUILD_SHARED_LIBS=OFF` (zlib compartida y estática
  generaban el mismo `libz.a` al reconfigurar por los shaders nuevos).

Parches: `switchwaker-vita-j2d-native.patch`, `mh3-aurora-vita-native-2d.patch` (actualizados).

## 03.16 — Medición: en qué gasta el worker cada fase (para Link)

Log de la 03.15: HUD nativo correcto en todo (colores, texturas, posiciones). Fase 2d del worker:
selección de partida 8,9 -> 6,1 ms; mar 7,0 -> 5,6 ms; tienda 6,0 ms con 95 imágenes nativas.

Link (`opa_p`) cuesta 5-10 ms con solo ~56 dibujos (54 ya con geometría nativa): ~175 µs por
dibujo, tres veces lo que costaba una imagen del HUD por GX. Por fotograma decodifica ~4000 BP,
~1100 XF y ~900 CP de sus materiales y matrices. Antes de reescribirlo hay que saber qué parte
pesa, así que esta versión solo mide (con CPU PROFILE):

- `vita-worker-phase-kinds-0.1ms(merged/unmerged/bp/cp/xf/idx/other)`: tiempo del worker por
  tipo de comando dentro de cada fase.
- `vita-worker-phase-draw-0.1ms(arrays/pipeline/textures/bind_groups/uniforms/record)`: el coste
  de construir cada dibujo GX, por fase.

Parche: `mh3-aurora-vita-phase-kinds.patch`.

## 03.17 — Materiales: solo los registros que cambian

Log de la 03.16 (mar, Bosque Prohibido): Link (`opa_p`) 8-10 ms en todos los sitios. Por tipo de
comando: BP 4,2-5,2 ms, XF 1,4-1,8, CP 0,7-0,9, resto (dibujos nativos, texturas) 1,2-1,7; montar
los dibujos GX apenas pesa (~1,7 ms). Con ~1 µs de reloj por medición incluida, el coste real va
por número de comandos: ~4000 BP por fotograma solo para Link, y el 62 % (~2500) repiten el valor
que ya tenía el registro. Lo mismo en el resto de fases: ~9000 BP repetidos por fotograma en el mar
(actores, decorado, transparentes).

- MATERIAL BP FILTER (ON por defecto): las listas de material de J3D ya no se copian tal cual al
  worker. El hilo del juego las recorre y manda cada escritura BP por el filtro de registros que ya
  usaban las llamadas GX normales (`fifo::write_bp`): las que no cambian nada no se envían, y la
  copia de registros del hilo del juego sigue siendo válida (antes se olvidaba tras cada lista). CP,
  XF y texturas de la lista se copian igual. Un comando desconocido termina el recorrido: el resto
  se copia entero y se olvida la copia, como antes.
- Log: `vita-material-bp-filter enabled lists_per_frame fallbacks bp_in bp_sent`;
  `vita-settings-0317` añade `material_bp_filter`.

Parche: `mh3-aurora-vita-material-bp-filter.patch`.

## 03.18 — Filtro de BP también en las listas de forma

Log de la 03.17: sin fallos visuales, pero el filtro solo quitaba el 18 % de los BP (Link: 4200 ->
3700; fps igual). Motivo: las listas de preparación de cada forma (VCD/VAT, matrices) que no van
preparadas seguían borrando la copia de registros del hilo del juego, así que cada material
empezaba con la copia vacía y casi todo pasaba.

- MATERIAL BP FILTER ahora recorre todas las listas no preparadas (también las de forma). Solo se
  olvida la copia si la lista tiene algo desconocido (p. ej. vértices) y en lo que queda hay algún
  byte 0x61 (posible escritura BP).
- Log: `vita-material-bp-filter ... shape_lists`.

Parche: `mh3-aurora-vita-material-bp-filter.patch` (actualizado).


## 03.19 — Dibujado nativo: texto, ventanas y materiales de Link (paso 1)

Plan acordado: terminar el dibujado nativo por hitos (punto 2: todo el 2D; punto 1: modelos),
sin perseguir cada cuello de botella. Esta versión cierra el punto 2 y empieza el 1 con Link.

- 2D NATIVE TEXT/WINDOWS (ON por defecto; necesita 2D NATIVE (HUD) ON): cada letra
  (`JUTResFont::drawChar_scale`) y cada trozo de marco y fondo con textura de las ventanas
  (`J2DWindow::drawFrameTexture`, `drawContentsTexture`) se manda como un cuadro nativo, igual que
  las imágenes del HUD desde la 03.14. Los colores son los del TEV que usaba GX (negro/blanco de
  `setGX`, colores por vértice, transparencia de la textura y de la ventana). Como estas posiciones
  no se transforman en la CPU, el worker les aplica la matriz de posición cargada (marca 0x100 en
  `numTextures`). El rectángulo de color liso de las ventanas sigue por GX.
- LINK NATIVE (ON por defecto): los materiales de los modelos del archivo `Link` se mandan al
  renderer una sola vez (copia propia, ya descompuesta en sus registros) y luego cada llamada es
  una ficha de 7 bytes. El hilo del juego ya no copia ni filtra ~500 bytes por material y el
  worker no los vuelve a leer byte a byte; por fotograma solo viaja lo que cambia (matrices,
  texturas, y una lista con contenido nuevo si un material se anima). Una lista cuyo contenido
  cambia más de 8 veces (colores animados escritos en la misma lista) se queda por GX.
- Log: `vita-j2d-native-text enabled glyphs_per_frame window_quads`;
  `vita-link-native enabled models calls_per_frame tokens fallbacks blocked bp_per_frame cached
  cache_kb rejected_op`; `vita-settings-0319` añade `link_native` y `j2d_native_text`.

Siguiente (03.20): materiales nativos de todos los actores y, para Link, el programa y los
uniformes del material resueltos una vez (por fotograma solo matrices y colores animados).

Parches: `switchwaker-vita-native-text-link.patch`, `mh3-aurora-vita-native-text-link.patch`.


## 03.20 — Materiales nativos de todos los modelos y listas de estado

Log de la 03.19: texto y ventanas nativos (hasta 160 letras y 105 trozos de ventana por fotograma
en menús) sin fallos; materiales de Link: 29 de 29 llamadas como ficha, 0 fallos, 16-19 materiales
guardados (~29 KB). `opa_p` 7,8 -> 7,2 ms; fps igual (el hilo del juego marca el ritmo en el mar).

- ALL MODELS NATIVE (ON): lo de LINK NATIVE para todos los modelos J3D (actores, objetos, salas).
  Las listas compartidas no miran el paquete actual (puede no ser el suyo).
- NATIVE STATE LISTS (ON): las listas de preparación de cada forma que solo escriben registros
  (VCD/VAT, matrices, matrices de textura, colores; ~400 por fotograma en el mar) también se
  mandan una vez y luego como ficha. Las que llevan otra cosa (vértices, punteros a arrays) se
  marcan y siguen por GX sin volver a examinarse.
- Las copias se borran al crear cada escenario (tras vaciar el worker), así cada uno tiene todo el
  presupuesto (8192 copias, 4 MB).
- Log: `vita-all-native enabled other_calls_per_frame stage_resets state_lists state_rejected`;
  `vita-link-native ... link_calls_per_frame tokens_all ...`; `vita-settings-0320` añade
  `native_state_lists` y `all_native`.

Queda del punto 1 (03.21): programa y uniformes de cada material resueltos una vez, con un dibujo
nativo por forma (material + forma + matrices) en lugar del estado GX.

Parches: `switchwaker-vita-native-all-models.patch`, `mh3-aurora-vita-native-all-models.patch`.


## 03.21 — Punto 1: cada dibujo de modelo, solo con lo que cambia

Log de la 03.20: sin fallos visuales (muchos NPC), cambios de escenario bien. Pero sin ganancia
(mar ~15-16 fps, hilo del juego ~60 ms) y la caché se llenaba en el mar en ~30-40 s: unas 80-100
listas por fotograma cambian de contenido cada fotograma (animaciones) y cada una guardaba hasta 8
copias; y ~200-290 listas por fotograma quedaban fuera por llevar cargas de textura (0x50) o
vértices (0x80/0x98).

- Las copias aceptan las cargas de textura y paleta (`GX_LOAD_AURORA` TEXOBJ/TLUT): las listas
  propias de cada forma (J3DShapePacket) ya entran.
- NATIVE ANIMATED PATCHES (ON): si una lista cambia solo en datos (no en comandos) respecto a su
  copia, se manda la ficha de la copia y solo los bytes cambiados; el worker la reproduce desde su
  copia con esos bytes sustituidos. Es lo de "por fotograma solo colores animados y matrices".
- Una lista con contenido nuevo que no se puede parchear se bloquea a la 2.ª copia (antes 8).
- Con esto, cada dibujo de modelo J3D va: geometría preparada (02.69), material y estado
  guardados (03.19-03.20), por fotograma solo matrices (cargas XF) y lo animado. Los programas ya
  los guardaba el worker por configuración; lo que queda es que el worker vuelve a decodificar el
  estado desde las copias, que entra en el hito "worker en general".
- Medición: `vita-cpu-j3d` separa `predraw` (VCD/VAT de la forma) y `packet_dl` (lista propia
  de la forma) de `mat_load`.
- Log: `vita-all-native ... patched patch_bytes`; `vita-settings-0321` añade `native_patches`.

Parches: `mh3-aurora-vita-native-patches.patch`, `switchwaker-vita-j3d-profile.patch`.


## 03.22 — Cierre del punto 1 y partículas nativas (punto 3, paso 1)

Log de la 03.21: sin fallos visuales; 50-85 listas animadas por fotograma como parche (~2-3 KB);
120-160 listas de estado como ficha; mar ~15-20 fps. La caché aún se llenaba en el mar (~60-70 s):
listas animadas en direcciones nuevas cada fotograma (memoria temporal), sin contenido anterior
en esa dirección que parchear. Hilo del juego en el mar: modelos ~8-9 ms (mat_load ~2,3, predraw
~0,9, packet_dl ~2,2, formas ~3-4); el resto, entorno y partículas.

- Punto 1: cuando la caché se llena, se vacía al final del fotograma (tras vaciar el worker).
  Log: `vita-all-native ... full_resets`.
- NATIVE PARTICLES (ON): las partículas JPA de 4 vértices (billboards, giradas, eje Y,
  direccionales...; 8 formas en JPADrawVisitor.cpp) se mandan en un bloque con los bytes exactos
  del dibujo GX (solo si el formato es posición F32 + coordenada F32 directas). El worker las dibuja
  con el programa nativo del 2D, juntando las seguidas, si el TEV es una etapa `d + lerp(a, b, c)`
  con c la textura (o constante) y a, b, d constantes (registros TEV, 0, 1, 1/2), sin niebla,
  prueba alfa, indirecta ni segunda textura; aplica la matriz de posición y la de textura. Si no,
  procesa los mismos bytes como el dibujo GX: nunca cambia lo que se ve.
- Log: `vita-native-particles enabled game_quads_per_frame native gx last_gx_reason`
  (1 etapas/indirecta, 2 orden/swap, 3 texgen, 4 niebla, 5 prueba alfa, 6 operación, 7/8 args de
  color/alfa, 9 fuera de 0-1); `vita-settings-0322` añade `native_particles`.

Parches: `mh3-aurora-vita-native-particles.patch`, `switchwaker-vita-native-particles.patch`.


## 03.23 — Memoria de programas GXM y partículas nativas que sí entran

Log de la 03.22 (sesión larga: mar, Abship, M_NewD2, M_DragB, kindan, kinBOSS, Siren, SirenB,
MajyuE, Hyrule, Hyroom): cierre controlado al entrar al castillo de Hyrule, `aurora fatal: GXM
patch vertex program ... failed: 805b0023`. Tras ~650 shaders compilados en la sesión, el patcher
de shaders de GXM se queda sin sus zonas fijas (4 MB datos, 2 MB programas de vértice, 4 MB de
fragmento). Partículas: 0 nativas; casi siempre motivo 8 (el alfa de JPA es `textura × A0`, con la
textura en b y A0 en c, caso no contemplado).

- Patcher: 8 MB datos, 6 MB programas de vértice, 8 MB de fragmento (CDRAM; quedaban ~21 MB
  libres). El error fatal ya incluye el uso de cada zona. Log: `vita-shader-patcher host_kb
  buffer_kb vertex_usse_kb fragment_usse_kb`.
- Partículas: el TEV se acepta si es `d + a*(1-c) + b*c` con cualquiera de a, b, c, d como la
  textura (solo una) y el resto constantes; se reduce a lerp(lo, hi, textura) por componente.

Parche: `mh3-aurora-vita-patcher-memory-particle-tev.patch`.


## 03.24 — Crash en la Torre de Ganon y truco de inventario completo

Log y volcado de la 03.23: el patcher ya pasa de 2 MB de programas de vértice (2381 KB de 6144):
la ampliación de la 03.23 era necesaria. Crash (data abort) al entrar en GanonA sala 1, hilo de
render, en `depth_peek::encode_frame_snapshot`: el `new` de 1,35 MB para la lectura de profundidad
devolvió nulo (el operator new de la Vita no lanza) y el vector escribió en él. Causa: el montón
de 96 MB lleno. El compilador de shaders toma del montón lo que no cabe en su bloque, con un tope
que era como mínimo 40 MB aunque el juego ya usara ~67 MB; en la torre (shaders nuevos) llegó a
24,5 MB y el montón se quedó a cero (`vita-heap ... arena_kb=98284 free_kb=291`).

- Compilador: el tope deja al juego 12 MB (6 MB si así no quedan ni 16 MB para el compilador);
  sin suelo de 40 MB.
- Lectura de profundidad: si no hay memoria para la instantánea, se salta.
- Trucos: FULL INVENTORY (ALL UPGRADES), una vez cada vez que se activa: todos los objetos por
  `execItemGet` (como un cofre), espada maestra a plena potencia, escudo espejo, brazaletes,
  flechas de fuego/hielo/luz, bolsas y carcaj mayores, cartera máxima, magia doble, 4 botellas,
  amuletos, perlas, Trifuerza, 20 corazones, las 6 canciones; vida, magia, flechas y bombas llenas.

Parches: `mh3-aurora-vita-compiler-cap.patch`, `switchwaker-vita-cheat-inventory.patch`.


## 03.25 — Crash de Puppet Ganon y prueba alfa en partículas nativas

Log y volcado de la 03.24 (Gohma, Molgera, Torre de Ganon, Puppet Ganon con inventario completo):
crash (data abort) al entrar en GanonK, hilo del juego: `daPy_lk_c::dProcTool` ->
`J3DAnmLoaderDataBase::load` -> `J3DAnmKeyLoader_v15::load`, bloque TTK1 con el objeto de animación
NULL. La cinemática pone a Link la Espada Maestra a plena potencia (`setSwordModel`): espada, brillo,
punta y sus btk/brk/bpk van a los montones de equipo de Link, de 0xE600 bytes como en GameCube; en la
Vita los objetos J3D son mayores y el `new J3DAnmTextureSRTKey` devolvió NULL. Es el cuelgue de
Puppet Ganon aparcado desde la 03.08/03.09 (allí se protegió la animación de textura de la cara).

- Montones de equipo de Link: 0xE600 x 2 en PC. Log: `vita-sword-heap master free` (lo que queda
  tras cargar la espada).
- Partículas nativas: la prueba alfa (una comparación >, >=, <, <= con el otro lado siempre, AND)
  va al programa nativo (`test` por vértice, `discard`). Si la profundidad se escribe antes de la
  textura con prueba activa, sigue por GX. Era el motivo 5, ~20 % de las partículas.
- Molgera (intro, kazeB): 7,5 fps; la GPU tarda ~100 ms por fotograma (`begin_frame` del worker
  ~100 ms, `vita-gxm-wait-ms staging=100`, hilo del juego esperando). Gohma: 12 fps, 33 ms de espera
  de GPU. Para el punto 5 / GPU: medir con GPU HW PROFILE.

Parches: `switchwaker-vita-player-item-heap.patch`, `mh3-aurora-vita-particle-alpha-test.patch`.


## 03.26 — Arreglo del cierre al arrancar la 03.25

La 03.25 se cerraba al arrancar: `Cg compiler error: expected an identifier but found keyword
'pass'` al compilar el programa nativo (`000000000000000a_f`); `pass` es palabra reservada de Cg.
Renombrada a `alphaOk`. Sin más cambios.

Parche: `mh3-aurora-vita-native-cg-keyword.patch`.


## 03.27 — El programa nativo corregido no se volvía a compilar

La 03.26 se cerraba igual: `skipped: every version broke the shader compiler (see failed.txt)`. El
fallo de la 03.25 quedó apuntado en `failed61.txt` por id (`000000000000000a_f`), no por fuente, y
el programa ya corregido se saltaba. Los programas propios de aurora (id < 0x100) ya no miran esa
lista; si fallan, el error sigue siendo fatal.

Parche: `mh3-aurora-vita-utility-failed-list.patch`.


## 03.28 — La causa real del crash de Puppet Ganon

03.27 arrancó y el programa nativo compiló; mismo crash al entrar en GanonK (no sale
`vita-sword-heap`: no era la espada). Desensamblado: `dProcTool` lee la animación del cuerpo de la
cinemática por id del archivo de demo de Link y la carga en el montón de animación del cuerpo; el
archivo leído era un btk (bloque TTK1), no un bck. El juego monta `LkD00.arc` o `LkD01.arc` según
el evento 2D01 (segunda mitad del juego, `d_s_play.cpp`); con el teletransporte se llega a Puppet
Ganon sin él, con LkD00 montado, y el id apunta a otro archivo.

- `dProcTool`: la animación del cuerpo debe ser un bck; si no lo es (o no se lee), se deja la actual
  y se apunta `vita-player-demo-bck-missing id`.
- FULL INVENTORY activa también el evento 2D01: el siguiente cambio de escenario monta LkD01.
- La ampliación de los montones de equipo (03.25) se queda: no hace daño.

Parche: `switchwaker-vita-demo-bck-check.patch`.


## 03.29 — Memoria de texturas en la batalla de Ganondorf

03.28: Puppet Ganon y Ganondorf ya entran. Al empezar la batalla de Ganondorf, cierre controlado:
`Native texture residency exhausted CDRAM and bounded spill arenas` (`vita-textures
cdram_used_kb=35050 cdram_kb=35840`, 674 texturas). Las zonas del patcher de la 03.23 (8/6/8 MB)
salieron de la arena de texturas (de ~47 a 35 MB), y la arena no tenía desbordamiento.

- Patcher: 1/4/2 MB (datos, vértice, fragmento). En los logs: datos 0 KB, vértice hasta 2,4 MB,
  fragmento hasta 0,3 MB. La arena de texturas vuelve a ~50 MB.
- Desbordamiento de texturas a phycont, 16 MB (TWW deja ~26 MB sin usar): las texturas frías se
  mueven allí en vez de parar cuando la arena se llena.

Parche: `mh3-aurora-vita-texture-memory.patch`.


## 03.30 — Punto 3: el resto de partículas

03.29: capturas de GPU (ver PENDING). Partículas: 142 de 248 por fotograma nativas; el resto por
prueba alfa no simple (5) o varias etapas (1).

- Prueba alfa completa en el programa nativo: las dos comparaciones (los 8 `GXCompare`) y su
  operación (AND, OR, XOR, XNOR), sobre el alfa de 8 bits. Sigue por GX solo si la profundidad se
  escribe antes de la textura con prueba activa.
- Cruces de 8 vértices (`JPADrawExecDirectionalCross`, `RotDirectionalCross`, `DirBillBoard`...,
  3 formas) como dos cuadros nativos.
- Estelas y cintas (`GX_TRIANGLESTRIP`, una llamada por emisor), puntos y líneas: siguen por GX; ya
  son un dibujo por emisor.
- Log: `vita-native-particles ... gx_by_reason(...)`: partículas por GX de cada motivo.
- Los programas Cg se validan en el PC con `cgc -profile fp40/vp40` (nvidia-cg-toolkit) antes de
  cada VPK: habría detectado el `pass` de la 03.25.

Parches: `mh3-aurora-vita-particle-alpha-full.patch`, `switchwaker-vita-particle-cross.patch`.


## 03.31 — Punto 4: vértices del entorno (mar)

El mar dibuja su malla principal vértice a vértice (64 tiras × 130 vértices, ~8.300 llamadas
`GXPosition1x16`/`GXTexCoord2f32` por fotograma), cada una con su comprobación de formato.

- BULK VERTICES (SEA): `daSea_packet_c::draw` monta cada tira como bytes GX ya listos (big-endian)
  en un búfer y la envía con `GXVitaBulkDraw` en una sola escritura. Aurora comprueba antes que el
  formato de vértice (posición índice16 + textura F32) coincide; si no, el mar dibuja como antes.
- FAST VERTICES: atajo en `GXPosition3f32`, `GXPosition1x16` y `GXTexCoord2f32` cuando el
  atributo esperado es el que llega (bordes del mar, lluvia, nieve y demás dibujos inmediatos).
- Log: `vita-vertices fast=... fast_writes_per_frame=... bulk=... bulk_blocks_per_frame=...
  bulk_kb_per_frame=...`.

Parches: `mh3-aurora-vita-bulk-vertices.patch`, `switchwaker-vita-sea-bulk.patch`.


## 03.32 — Punto 4/5: lluvia y clima nativos

03.31 (log en el mar): BULK VERTICES funciona (un bloque de 81 KB por fotograma en vez de ~8.000
llamadas). Con lluvia el fotograma pasa de 50 a 67-70 ms: el hilo del worker espera hasta 27 ms en
`begin_frame` (la GPU va llena) y el pintor del clima (`filter`) gasta 5,5 ms de CPU.

- NATIVE WEATHER (RAIN/SNOW): las gotas de lluvia (4 cuadros por gota), salpicaduras, veneno, polvo
  (housi), ceniza (kazanbai) y nieve de `d_kankyo_rain.cpp` van como un bloque de partícula nativa
  (`GXVitaNativeParticle`) en vez de un `GXBegin` cada una. Coordenadas de textura en F32 (los
  valores S16 / 256). Si el bloque no cabe, el mismo cuadro por GX.
- SKIP NO-OP ALPHA TEST: en partículas nativas, la prueba "alfa > 0" con mezcla SRC_ALPHA /
  INV_SRC_ALPHA y sin escritura de profundidad no cambia nada; el programa dibuja sin `discard`
  (más rápido en la GPU de la Vita). Lo usan la lluvia, la nieve y casi todas las partículas.
- Log: `vita-weather native=... quads_per_frame=... gx_quads_per_frame=... noop_alpha_test=...
  alpha_tests_skipped_per_frame=...`.

Parches: `mh3-aurora-vita-noop-alpha-test.patch`, `switchwaker-vita-weather-native.patch`.


## 03.33 — Caché de cuadros nativos

03.32 (log con lluvia en el mar): NATIVE WEATHER ON era peor (68 ms frente a 62-64 ms con OFF). El
pintor del clima baja de 5,2 a 2,6 ms, pero el worker pasa de 1,8 a 18 ms en `filter`: ~16 µs por
cuadro nativo (1.125 gotas por fotograma) frente a ~1,6 µs por cuadro GX fusionado. El coste es
resolver texturas, grupos de enlace y estado ráster en cada cuadro.

- NATIVE QUAD CACHE: texturas, grupos de enlace, estado ráster y proyección del cuadro nativo
  anterior se reutilizan mientras ningún comando haya cambiado el estado (contador de generación:
  sube con cada BP salvo los colores TEV 0xE0-0xE7, CP, XF, comandos aurora salvo los cuadros
  nativos y cada dibujo GX) dentro del mismo juego de staging. Sirve para lluvia, nieve, partículas
  y 2D nativo.
- SKIP NO-OP ALPHA TEST no cambió nada medible (la escena estaba limitada por CPU, no por GPU).
- Log: `vita-native-quad-cache enabled=... hits_per_frame=... misses_per_frame=...`.

Parche: `mh3-aurora-vita-native-quad-cache.patch`.


## 03.34 — Arreglo del cierre al entrar al mar con lluvia (03.33)

03.33 se cerraba al cargar el mar con el truco de lluvia (weather=5): fallo de datos en el worker de
GX dentro de `vita_native_quad_data`, al escribir los vértices en un búfer de staging inválido
(`map_verts` devolvió 0x66072101).

- Las partículas nativas (y la lluvia) ya no llaman a `ensure_staging_space` desde dentro del
  decodificador: si el lote de staging está lleno devuelven `BatchFull` y la admisión del FIFO parte
  el lote y repite el comando, como los dibujos GX (`split_staging_batch` dice que nunca se llame
  con el decodificador dentro). Con 1.125 gotas (~200 KB de vértices por fotograma) el corte de
  lote dentro del decodificador era mucho más frecuente.
- NATIVE QUAD CACHE: el acierto pide además el mismo fotograma (`current_frame`) y que el grupo de
  texturas siga registrado (`find_bind_group`); si no, se reconstruye (`stale`).
- Log: `vita-native-quad-cache ... stale=... batch_full=...`.

Parche: `mh3-aurora-vita-native-quad-staging.patch`.


## 03.35 — Causa real del cierre al entrar al mar con lluvia

El volcado de la 03.34 repite el fallo en el mismo sitio y aclara la causa: el puntero de vértices
(0x66074553) es memoria CDRAM válida pero no alineada a 4. Las escrituras de coma flotante (VFP)
fallan en una dirección no alineada. Los vértices GX se añaden al búfer de staging con cualquier
longitud (p. ej. 3 vértices × 6 bytes), así que el siguiente cuadro nativo podía empezar desalineado.

- `map_verts` (solo lo usan los cuadros nativos) alinea a 4 el inicio antes de reservar.
- Los cambios de la 03.34 (no partir el lote desde el decodificador, caché más estricta) se quedan.

Parche: `mh3-aurora-vita-native-quad-align.patch`.


## 03.36 — Puntos 1-4: lotes de clima, caché más fina, listas nativas automáticas, censo GX

03.35 (log): ya no se cierra. Con lluvia (1.125 gotas): la caché baja el `filter` del worker de 20 a
9 ms y el fotograma de 70 a 61 ms; NATIVE WEATHER ON y OFF quedan casi iguales (61 frente a 62 ms):
un cuadro nativo cuesta ~7 µs en el worker frente a ~1,5 µs de la gota GX fusionada. En el Bosque
Prohibido (Omori) la caché falla 417 veces por fotograma: el polvo carga la misma textura en cada
cuadro, y eso contaba como cambio de estado.

- WEATHER BATCH (punto 4): lluvia, salpicaduras y nieve mandan hasta 48 cuadros por bloque
  (`GXVitaNativeParticles`, token 0x003C) con el color TEV de cada gota dentro del bloque (las dos
  escrituras BP de `GXSetTevColor`), en vez de un token y dos BP sueltos por gota. El hilo de juego
  anota esas escrituras en su sombra BP, así que el filtro BP sigue sabiendo lo que tiene el worker.
- QUAD CACHE SAME-VALUE SKIP (puntos 1 y 3): una escritura BP que repite el último valor del
  registro, o una carga de textura idéntica byte a byte para el mismo mapa, ya no invalida la caché
  de cuadros nativos. Las escrituras de máscara (0xFE) y de acción (copias, tokens, invalidaciones)
  siempre cuentan. El acierto ya no busca el grupo de texturas (lo añadió la 03.34 buscando el
  cierre, que era otra cosa).
- AUTO NATIVE LISTS (puntos 2 y 4): una lista de visualización solo de geometría (hierba, árboles,
  flores, piezas de objetos y modelos J3D sin preparar) se copia una vez como forma preparada (el
  camino de Link, modo 0: estado y arrays actuales) y después va como token. Se exige que todos los
  atributos sean índices (como las salas). La lista se comprueba con un hash en cada llamada; si
  cambia, se quita y sigue por GX. Máximo 256 listas; se vacían al crear cada escenario.
- GXBEGIN CENSUS (LOG): los 10 llamadores de `GXBegin` con más llamadas por fotograma (dirección,
  llamadas y vértices), para encontrar lo que aún dibuja por GX en modo inmediato (2D, entorno).
- Logs: `vita-weather-batch`, `vita-auto-lists`, `vita-gx-begin(...)`.

Parches: `mh3-aurora-vita-native-batch-autolists.patch`, `switchwaker-vita-weather-batch.patch`.


## 03.37 — Arreglo del cierre al entrar a la partida (03.36)

03.36 se cerraba al pasar de la selección de archivo a la partida: `heap overlap` en
`JKRExpHeap.cpp:1718`. Causa: la tabla de AUTO NATIVE LISTS era un `std::unordered_map`; sus nodos
se reservaban en el hilo de juego, es decir, en el montón JKR actual (el de la escena de nombre).
Ese montón se destruyó con nodos dentro y la siguiente inserción escribió en memoria liberada.

- La tabla es ahora un array fijo de 1.024 entradas (sin reservas de memoria).
- `vita-auto-lists` cuenta por qué se rechaza una lista: `rejected_direct` (atributos directos o
  NBT), `rejected_not_geometry` (no es solo geometría o el formato no cuadra), `rejected_full`.
  En 03.36 solo se registró 1 lista de 164-196.

Censo GXBegin de 03.36 (título y selección de archivo), lo que aún dibuja por GX inmediato:
`drawWave` (destellos del mar, 47 llamadas/fotograma), `drawVrkumo` (nubes, 63+21),
`mDoExt_3DlineMat1_c::draw` (líneas 3D, 15), `dMCloth_c::draw/plot` (telas y banderas, 4×4),
`JPADrawExecStripeCross` (estelas de partículas, 2,4), `J2DPicture::draw` y
`J2DGrafContext::fillBox` (2D, <1).

Parche: `mh3-aurora-vita-auto-lists-table.patch`.


## 03.38 — Puntos 1 y 3 (y gran parte del 4): AUTO NATIVE IMMEDIATE; logs para 2 y 4

03.37 (log, mar/Omori/kindan): AUTO NATIVE LISTS registró 18 listas pero no dibujó ninguna
(`tokens_per_frame=0`, probablemente presupuesto de formas preparadas lleno) y rechazó ~840 por
atributos directos. WEATHER BATCH no cambió el `filter` del worker (9 ms con y sin): el coste está
dentro del cuadro nativo. El censo GXBegin dio la lista completa de lo que aún dibuja por GX.

- AUTO NATIVE IMMEDIATE (GXVert.cpp `GXEnd`): todo dibujo GXBegin/GXEnd con posición directa (XY o
  XYZ, cualquier tipo), TEX0 directa (cualquier tipo) y opcionalmente color de vértice directo se
  decodifica en cuadros (x, y, z, s, t[, rgba]) y se sustituye por un token (0x003D) que lleva
  también el dibujo GX original. El worker dibuja los cuadros nativos si el TEV cabe (una etapa,
  registros de color, textura y ahora también el color rasterizado RASC/RASA, con iluminación
  apagada y material del vértice o del registro; color y blanco/negro por vértice) y, si no, el
  dibujo original por GX. Tiras, abanicos y triángulos pasan a cuadros con los mismos triángulos
  (tira: (i+1, i+3, i+2, i); un triángulo suelto = cuadro con el último vértice repetido).
  Cubre: estelas JPA (`JPADrawExecStripe/StripeCross`), `dPa_ripple/smoke/stripes`, marcos y
  dibujos de `J2DWindow`/`J2DPicture::drawTexCoord`, mapa (`dMap_2DMtMapSpcl`), nubes
  (`drawVrkumo`), destellos del mar (`drawWave`), sol, líneas 3D sin normales.
  No cubre (por ahora): dibujos sin textura (`fillBox`, `dMap_2DTri`, estrellas), dos texturas
  (`dDlst_2Dm`), normales (telas), líneas y puntos.
- AUTO LISTS DIRECT ATTRS: las listas automáticas aceptan posición, normal, colores y TEX0
  directos (tamaños desde VAT 0). Presupuesto de formas preparadas del modo 0: 2 → 4 MiB.
- Logs nuevos: `vita-auto-immediate` (convertidos, rechazos por motivo, nativos/GX del worker y
  motivo TEV), `vita-native-quad-timing` (µs por cuadro nativo: preparación, vértices, registro),
  `vita-prepared-register` (registros correctos, fallos por motivo, KB del modo 0), y el censo
  GXBegin ahora da llamadas y tokens nativos por llamador.

Parche: `mh3-aurora-vita-auto-immediate.patch`.


## 03.39 — Teletransporte a Isla Initia; resultado de la 03.38

- TELEPORT: nuevo destino OUTSET ISLAND (Isla Initia: `sea`, punto 0, sala 44, como la gira de
  estudio de la 03.06).

03.38 (log, sea_T/mar con tormenta/Omori/kindan): sin diferencias visuales (confirmado por el
usuario), pero:
- El cuadro nativo cuesta 11-20 µs en el worker (`vita-native-quad-timing`: preparación 5-14 µs,
  vértices ~3,6 µs, registro 2-3,5 µs), frente a ~1,5 µs por cuadro GX fusionado. Por eso los
  dibujos convertidos no ganan: con AUTO NATIVE IMMEDIATE los fotogramas de la tormenta van igual o
  algo peor. Antes de convertir más hay que abaratar el cuadro nativo (lotes en el worker: un solo
  estado/texturas por bloque y vértices escritos de una vez, como MH3).
- AUTO NATIVE IMMEDIATE: la mayoría de los dibujos se rechazan por formato (normales, índices de
  matriz, segunda textura); de los convertidos, el worker vuelve a GX por la etapa/canal (motivo 1)
  y por la niebla (motivo 4).
- AUTO NATIVE LISTS: 0 dibujos; todas las listas rechazadas llevan algo más que geometría
  (`rejected_not_geometry`). El registro de formas preparadas funciona (489 correctas, 0 fallos):
  el camino de listas automáticas no aporta y se retirará.

Parche: `switchwaker-vita-teleport-outset.patch`.


## 03.40 — NATIVE BLOCKS: el cuadro nativo barato

03.38 midió 11-20 µs por cuadro nativo en el worker (preparación 5-14, vértices ~3,6, registro
2-3,5), frente a ~1,5 µs por cuadro GX fusionado.

- NATIVE BLOCKS (GXVert.cpp): cada cuadro de partícula nativo (JPA, clima) va a un bloque 0x003C.
  Mientras el bloque no se ha publicado y detrás solo hay escrituras de color TEV (BP 0xE0-0xE7,
  las que JPA y el clima hacen entre cuadros), el siguiente cuadro se une a él: esas escrituras
  pasan a su registro y la cabecera crece (hasta 128 cuadros). La FIFO lleva una generación
  (`vita_buffer_generation`) que cambia al compactar o vaciar; nunca se crece el búfer al unir.
- Worker: `vita_native_quads` dibuja n cuadros con el mismo estado de una vez: estado mirado una
  vez, vértices e índices reservados y escritos juntos (cada cuadro se monta en memoria normal y
  se copia de golpe; el staging es memoria write-combined) y un solo comando de dibujo. Los
  bloques de partículas se parten en tramos nativos; un cuadro que no cabe va por GX entre medias,
  en orden. AUTO NATIVE IMMEDIATE dibuja todos los cuadros de un dibujo en un bloque.
- AUTO NATIVE LISTS: retirado del menú y apagado (ninguna lista era solo geometría).
- Logs: `vita-native-blocks` (bloques, cuadros, unidos, BP movidas) y `vita-native-quad-timing`
  (µs por cuadro en preparación, vértices y registro, bloques por fotograma y cuadros por bloque).

Parche: `mh3-aurora-vita-native-blocks.patch`.


## 03.41 — Roadmap paso 2: más cosas caben en el camino nativo

03.40 (log, mar): el cuadro nativo baja a 4,5-7,5 µs (antes 11-20) y NATIVE BLOCKS une ~5 cuadros
por bloque en la tormenta. Los fps no cambian: el worker espera 18-26 ms por fotograma en
`begin_frame` (la GPU va llena). Acordado con el usuario: seguir el roadmap y validar cada paso
por los logs (cobertura, µs, tiempo de trabajo del worker), no por los fps.

- NATIVE FOG: la niebla GX se calcula por vértice (factor desde z y w de recorte del vértice, como
  la variable de niebla de los shaders GX: perspectiva a*2^24*w/(P*w+Q*z), ortográfica R+S*z/w;
  lineal, exp, exp2 y sus inversas) y se mezcla en el negro y el blanco de cada vértice (la salida
  del TEV es lineal en ellos; el alfa no cambia). Sin ajuste por rango (eso sigue por GX). Vale
  para partículas, bloques y AUTO NATIVE IMMEDIATE.
- NATIVE NO-TEXTURE QUADS: una etapa sin textura (sin texgen, mapa nulo, sin TEXC/TEXA) es una
  constante (negro = blanco); necesita alguna textura cargada en el mapa 0 (no se usa su valor).
- AUTO NATIVE IMMEDIATE acepta normales directas (se saltan; el canal debe ir sin iluminación si
  el TEV usa el color rasterizado), índices de matriz de posición por vértice (cada vértice con
  su matriz) y dibujos sin TEX0.
- El motivo 1 de vuelta a GX se separa en 11 etapas, 12 indirecto, 13 texgens, 14 canal/iluminación.
- Logs: `vita-auto-immediate` con `fog_quads_per_frame` y `notex_quads_per_frame`, y
  `vita-auto-immediate-gx-why` con todos los motivos.

Parche: `mh3-aurora-vita-native-fog-notex.patch`.


## 03.42 — Niebla con rango y quién sigue por GX

03.41 (log: mar, Omori, Bosque Prohibido, Isla Initia): sin cierres. Partículas JPA 100 % nativas
(hasta 1.160 por fotograma, 0 por GX, ~3,6-4 µs por cuadro): punto 3 cerrado. La niebla nativa
funciona en Omori y el Bosque (~30 cuadros con niebla y ~30 sin textura por fotograma). En el mar de
Isla Initia y el título la niebla seguía por GX (15.000-21.000 rechazos por informe): usa ajuste
por rango. Lo demás que vuelve a GX: varias etapas TEV (~900), canal con iluminación (~400),
coordenadas de textura generadas (~130).

- NATIVE RANGE FOG: la niebla con ajuste por rango también se pliega por vértice (fórmula de los
  shaders GX con la x de ventana del vértice). Como los shaders GX, se respeta el ajuste FOG: sin
  niebla con FOG OFF y sin rango salvo con la niebla completa.
- AUTO NATIVE IMMEDIATE lleva el llamador de GXBegin en el token; el worker cuenta los dibujos que
  vuelven a GX por llamador y motivo: `vita-auto-immediate-gx-callers(caller:draws/frame:why)`.

Parche: `mh3-aurora-vita-range-fog-callers.patch`.


## 03.43 — Colores konst y motivos detallados

03.42 (log: mar día/noche, Isla Initia, Dragon Roost Cavern): sin cierres. Partículas JPA 100 %
nativas (hasta 811 por fotograma). Nativos ya: nubes (`drawVrkumo`), sombras de nubes
(`drawCloudShadow`, ~198 por fotograma), mapa (`dMap_2DMtMapSpcl`), niebla en Dragon Roost (~99
cuadros con niebla por fotograma). Lo que aún vuelve a GX, por llamador (`vita-auto-immediate-gx-callers`):
- Punto 4: `drawWave` (destellos del mar, 90-130 por fotograma, motivo 7: argumento de color no
  soportado), bordes de `daSea_packet_c` (varias etapas), `mDoExt_3DlineMat1` y telas
  (`dMCloth_c`, `dCloth_packet_c`) por formato.
- Punto 3: callbacks de partículas del juego: `dPa_trackEcallBack` (varias etapas),
  `dPa_ripple/smoke/stripes` por formato.
- Punto 1: `J2DWindow::draw_private` y `J2DGrafContext::fillBox` (canal), `J2DPicture::drawTexCoord`
  (varias etapas), `dMap_2DSQ` (argumento alfa), `dMap_2DTri/2DT2` y `dDlst_2Dm` por formato.
- Punto 5 (después): `dDlst_shadowReal_c`.

Cambios:
- TEV konst: `GX_CC_KONST` y `GX_CA_KONST` (fracciones fijas y componentes de los registros konst)
  en el camino nativo (motivo probable de `drawWave`).
- Motivo de canal separado: 14 RAS usado dos veces, 15 id/número de canales, 16 iluminación,
  17 color y alfa de fuentes distintas, 18 falta color de vértice.
- El censo GXBegin dice por llamador qué atributo rechazó el formato (atributo*10+tipo).

Parche: `mh3-aurora-vita-konst-reasons.patch`.


## 03.44 — Varias etapas TEV, vértices indexados, color rasterizado por pase

03.43 (log: mar, Isla Initia, Omasao, Dragon Roost): sin cierres. `drawWave` (destellos del mar)
ya va nativo con los colores konst. Lo que queda por GX: varias etapas TEV (`dPa_trackEcallBack`
35-39 por fotograma, bordes del mar, `J2DPicture::drawTexCoord`), "RAS dos veces" (`J2DWindow`,
`fillBox`: en realidad RASC en el color y RASA en el alfa, un uso por pase), formato con posición
indexada (`mDoExt_3DlineMat1`, telas: atributo 93) y TEX1 (`dDlst_2Dm`: 141), coordenadas
generadas (sombras, punto 5), y `dPa_ripple/waveEcallBack` (más de 256 vértices).

- NATIVE TEV STAGES: hasta 4 etapas cuando las siguientes son afines en la anterior (como mucho un
  argumento CPREV/APREV, el resto constantes, sin textura nueva, todas a PREV): el negro y el
  blanco pasan por cada etapa. El color solo puede seguir al alfa anterior si ese alfa es
  constante. Los konst se leen de la etapa que se evalúa.
- El color rasterizado se cuenta por pase (color y alfa por separado) y sumado sobre las etapas.
- AUTO NATIVE IMMEDIATE lee POS/NRM/CLR0/TEX0 indexados (8 o 16 bits) de una copia de los arrays
  en el hilo de juego (`GXSetArray` fuera de listas; se olvida al llamar a una lista), con su
  orden de bytes. Hasta 1.024 vértices por dibujo (antes 256).

Parche: `mh3-aurora-vita-stages-indexed.patch`.


## 03.45 — Iluminación por vértice nativa; estado de los puntos 1, 3 y 4

03.44 (log: título, mar; "todo correcto a nivel visual"): las ventanas 2D, `drawTexCoord`, los
destellos y las nubes ya van nativos; las ondas (`dPa_ripple/wave`) y las cuerdas convierten en
parte. Lo que queda por GX, por llamador:
- Textura indirecta (motivo 12): estela del barco (`dPa_trackEcallBack`, ~39 por fotograma), bordes
  del mar (`daSea_packet_c`) y `JPADrawExecStripe`. El programa nativo no hace indirectas: pasan a
  la fase de shaders fijos de GPU (estela y mar).
- Iluminación (motivo 16): telas y velas (`dMCloth_c`, 4 x 8 por fotograma).
- `mDoExt_3DlineMat1` (normal indexada con el array olvidado tras una lista), `dDlst_2Dm` (TEX1).
- Sombras reales (punto 5).

Cambios:
- NATIVE VERTEX LIGHTING: un canal con luces se calcula por vértice como en los shaders GX
  (ambiente + luces con atenuación NONE/SPOT/SPEC y difusa NONE/SIGN/CLAMP, pasos de 8 bits, por
  el material), con la normal del vértice (GXEnd la manda ahora: S8/64, S16/16384, F32) y la
  matriz de normales. El color resultante entra como color rasterizado por vértice.
- La copia de arrays del hilo de juego solo se olvida si la lista llamada escribe registros de
  array (búsqueda de 0x08 0xA0-0xBF).
- El censo GXBegin marca 1001 (más de 1.024 vértices), 1002 (bytes que no cuadran con el formato)
  y 1003 (vértices escritos distintos del número declarado).
- Log: `lit_quads_per_frame` en `vita-auto-immediate`.

Parche: `mh3-aurora-vita-vertex-lighting.patch`.

## 03.46 — Censo de modelos por GX (punto 2)

- `GXDispList.cpp` cuenta las listas de formas no preparadas que se llaman por GX
  (`GXVitaShapeCensus`: dirección, llamadas, bytes, primer comando).
- El juego anota cada lista de forma de los modelos de los archivos (`tww_vita_note_model_lists`
  en `prepare_world_archive`) con el nombre del archivo y su tipo (0 preparable, 1 NBT,
  2 atributos directos, 3 skinned desactivado).
- Log: `vita-gx-shapes(archive:kind:first_cmd:bytes:calls/frame)` con las 12 más llamadas.
- No cambia nada del dibujado: sólo mide.

Parches: `switchwaker-0346-shape-census.patch`, `mh3-aurora-0346-shape-census.patch`.

## 03.47 — Cuerdas, listas del código y primera medida de GPU

- NATIVE LATE TEXTURE (menú, ON): `particle_tev` acepta la textura en una etapa posterior a la 0
  si las anteriores dan un valor constante (`mDoExt_3DlineMat1_c`, cuerdas con material toon).
  Log: `vita-native-late-texture draws_per_frame=` y la forma TEV del último rechazo por razón 2.
- `vita-gx-shapes` escribe la dirección de las listas que no vienen de archivos y `data_base`
  (`tww_vita_shape_stats`) para traducirlas con `nm`.
- CLEAR DEPTH FIRST (menú, ON): en un borrado completo de color y profundidad se borra antes la
  profundidad; la escena empieza desde la profundidad borrada sin cargar la guardada.
  `vita-gpu-scene-shapes` añade `cb=` (escenas iniciadas por un borrado de color, con carga) y
  `db=` (iniciadas por un borrado de profundidad, sin carga).
- GPU TIMING: `vita-gpu-scene` añade `p=` (programa de la escena).

Parche: `mh3-aurora-0347-late-texture-clear-depth.patch`.

## 03.48 — Log asíncrono, tirones, lectura de profundidad dispersa

- ASYNC LOG (menú, ON): `logv` guarda las líneas en un anillo de 256 KB; el hilo
  `tww_vita_log_writer` (prioridad baja) las escribe cada 50 ms, juntando las seguidas del mismo
  fichero. Hitos, errores y un anillo lleno lo vacían en el acto. Log `vita-async-log`.
- `vita-hitches`: cada frame de 150 ms o más con el momento, la duración, shaders cargados de la
  caché o compilados desde el anterior, si coincidió con el informe y el log pendiente.
- SPARSE DEPTH PEEK (menú, ON): la instantánea de profundidad para `GXPeekZ` solo pinta parches
  de 32x32 alrededor de los puntos consultados (y su fila espejo); una completa cada 16 o si no
  hay puntos. Log `vita-depth-peek-sparse`.
- `vita-gpu-frame-sequence`: las escenas de un frame en orden (tamaño, dibujos, carga/guardado de
  profundidad, cómo empieza, programa).

Parche: `mh3-aurora-0348-sparse-depth-peek-frame-sequence.patch`.

## 03.49 — Arreglo de SPARSE DEPTH PEEK

La 03.48 se cerraba al entrar en el juego (`GXM draw exact pixel clip mask failed: 805b001f`): los
parches de la lectura de profundidad usaban recortes (scissor), y en GXM un recorte dibuja una
máscara que necesita superficie de profundidad, que el destino de la lectura no tiene. Ahora cada
parche de 32x32 es el viewport (el shader usa `gl_FragCoord`, así que lee los mismos píxeles).

Parche: `mh3-aurora-0349-depth-peek-viewport.patch`.

## 03.50 — Hilo del log y profundidad borrada sin carga

- ASYNC LOG: el hilo escritor no se creaba (prioridad fuera del rango de usuario); ahora usa
  0x10000100 + 20. `vita-async-log thread=` da el resultado de crearlo. Sin hilo, el log se vacía
  cada 16 KB (antes al llenarse los 256 KB).
- CARRY CLEARED DEPTH (menú, ON): cuando una escena solo borra la profundidad (ningún dibujo la
  escribe), la siguiente escena sobre ella empieza desde ese valor en vez de cargarla de memoria.
  En el mar, la escena principal cargaba cada frame la profundidad que la escena 0 acababa de
  borrar. Log `vita-carry-cleared-depth scenes_per_frame=`.

Parche: `mh3-aurora-0350-carry-cleared-depth.patch`.

## 03.51 — Banco de shaders en la VPK y profundidad borrada por superficie

- La VPK lleva el banco de shaders capturado en la Vita (`shader-bank/cache.pack`, 15 MiB, y
  `glsl.index`; se empaquetan con `-DTWW_VITA_SHADER_BANK_DIR=...`, no están en el repositorio).
  El límite de lectura del banco sube de 8 a 32 MiB. Una tarjeta sin caché propia recibe una
  copia del banco al arrancar (así no se guarda dos veces en memoria); una con caché la conserva.
  `vita-shader-window bank_install=` (1 copiado, 2 caché ya presente, 3 sin banco, 4 fallo).
- CARRY CLEARED DEPTH recuerda hasta 4 superficies de profundidad; en la 03.50 solo una, y en el
  mar la escena de las nubes borraba la suya y anulaba la de la escena principal.

Parche: `mh3-aurora-0351-bank-install-carried-depth.patch`.

## 03.52 — Truco de viento a favor

- FAVOURABLE WIND (menú de trucos, OFF por defecto): mientras Link va en el barco, el viento sopla
  en la dirección del barco (como la vela rápida de la versión HD). No toca el viento de la
  canción ni el de los eventos (`dKyw_wind_set`, d_kankyo_wether.cpp).

Parche: `switchwaker-0352-favourable-wind.patch`.

## 03.53 — GPU PROFILE PROGRAMS

Para saber qué programas de shader cuestan más píxeles antes de escribir shaders fijos.

- Opción GPU PROFILE PROGRAMS (SLOW, LOG), activa GPU TIMING. Ciclo de 13 ventanas de 10 s:
  la ventana 0 dibuja todo y ordena los programas por dibujos (`vita-gpu-program-rank
  slot:program:label:draws/frame`); las ventanas 1-12 recortan todos los píxeles del programa de
  ese puesto (`sceGxmSetRegionClip` ALL al prepararlo; los vértices siguen) y escriben
  `vita-gpu-program-skip slot=… clipped_draws_per_frame=…`. Comparando `vita-gpu-frame-ms` de
  cada ventana con la 0 sale el coste en píxeles de cada programa.

Parche: `mh3-aurora-0353-gpu-program-profile.patch`.

## 03.54 — Volcado de los programas caros

GPU PROFILE PROGRAMS (03.53) señaló `GX Shader bf025a13` (al recortarlo la GPU baja ~15 ms en el
mar y ~25 ms en Dragon Roost) y `GX Shader b4a947ee` (el que más dibuja). Sus fuentes (vértice y
fragmento) se escriben una vez en `ux0:data/tww/vita-shader-dump.txt` para escribirles un shader
fijo.

Parche: `mh3-aurora-0354-costly-shader-dump.patch`.

## 03.55 — MASKED NO FOG

El volcado de la 03.54 mostró que `bf025a13` son los volúmenes de sombra en tiempo real
(`l_shadowVolDL`, cuatro pasadas por sombra que solo escriben alfa/stencil) y que su fragmento
calcula la niebla por píxel aunque el color no se escriba.

- Opción MASKED NO FOG (ON): en `populate_pipeline_config` (aurora `lib/gx/gx.cpp`), si
  `colorUpdate` está apagado el programa se pide con `fogType = GX_FOG_NONE`. La niebla solo
  cambia rgb, así que la imagen es la misma. Log `vita-masked-no-fog draws_per_frame=`.

Parche: `mh3-aurora-0355-masked-no-fog.patch`.

## 03.56 — Sombras: recorte de vuelta y limpieza en su rectángulo

- La huella de cada sombra admite 4096 puntos (antes 1024, se desbordaba sobre el mar). Si aun así
  falla o queda detrás de la cámara, las pasadas se limitan al rectángulo del volumen en vez de a
  toda la pantalla. Log `vita-shadow-why`.
- Opción SHADOW CLEAR RECT (ON): la pasada que limpia el alfa de destino tras cada sombra se
  limita al mismo rectángulo que las de marcado, que son las únicas que lo escribieron.

Parche: `switchwaker-0356-shadow-fallback-clear-rect.patch`.

## 03.57 — Huella de sombra recortada en el plano cercano

- La huella de cada sombra se pasa a espacio de ojo y se recorta en el plano cercano antes de
  proyectarla: con la cámara pegada a la sombra ya no cae a pantalla completa. `near_clipped` en
  `vita-shadow-why`.
- Volcado único de las listas de material de las sombras (`vita-shadow-mat`).

Parche: `switchwaker-0357-shadow-near-clip.patch`.

## 03.58 — SHADOW MERGE FRONT

Con los materiales volcados en la 03.57: las dos pasadas de caras frontales del volumen de sombra
(+A con z LEQUAL, luego -A sin z) equivalen a una sola que resta A donde la cara frontal queda
detrás de la escena (z GREATER). La lista se construye una vez a partir de las del disco
(`frontZ` con la función de z cambiada y la mezcla de `frontNoZSub`); si no son como se espera,
se dibujan las dos pasadas originales. Opción SHADOW MERGE FRONT (ON), log
`vita-shadow-merge-front`. El volcado `vita-shader-dump.txt` queda desactivado.

Parches: `switchwaker-0358-shadow-merge-front.patch`, `mh3-aurora-0358-no-shader-dump.patch`.

## 03.59 — Settings en orden alfabético

- El menú Settings mantiene SHOW FPS y RESOLUTION arriba y ordena el resto por su nombre.
- Guardado de `ux0:data/tww/settings.txt` arreglado: el texto (~1,7 KB) no cabía en el búfer de
  1024 bytes y la escritura se salía de él. Ahora 8 KB y sin pasarse del final.

## 03.60 — SHADER DICTIONARY

Diccionario de shaders para elegir los shaders fijos (como en MH3) por coste real.

- Opción SHADER DICTIONARY (LOG), OFF. Cada shader de fragmento recibe un contador de la prueba de
  visibilidad de GXM (`sceGxmSetVisibilityBuffer`, índice por shader, incremento en caras
  delanteras y traseras): píxeles que sombrea. Del binario GXP se leen sus instrucciones USSE
  (primarias en 0x3c, secundarias en 0x44). Cada 10 s se ordenan por píxeles x instrucciones:
  `vita-shader-dict-total` y `vita-shader-dict(...)` (25 primeros); la fuente (main()) de cada uno
  se escribe una vez en `ux0:data/tww/vita-shader-dict.txt`.

Parche: `mh3-aurora-0360-shader-dictionary.patch`.

## 03.61 — Diccionario con 128 índices de visibilidad

La 03.60 colgaba la GPU al entrar al mar. El diccionario usa ahora la disposición de vitaGL: 128
índices de prueba de visibilidad (512 bytes por núcleo), prestados a los shaders que dibujan en la
ventana y devueltos cuando un shader pasa una ventana sin dibujar. Un shader sin índice libre se
cuenta pero no se mide (prueba apagada para ese dibujo). La prueba se apaga al empezar cada escena
y en los clears, para que solo cuenten los dibujos del diccionario. Log: `measured=`,
`unmeasured_draws_per_frame=` y `vita-shader-dict-unmeasured(...)`.

Parche: `mh3-aurora-0361-dictionary-128-indices.patch`.

## 03.62 — Diccionario sin prueba de visibilidad

La prueba de visibilidad de GXM colgaba la GPU al entrar al mar tanto con 1024 como con 128
índices (03.60 y 03.61), así que queda desactivada. El diccionario sigue contando dibujos e
instrucciones por shader (`vita-shader-dict-draws`, ordenado por dibujos x instrucciones) y
guardando sus fuentes.

Parche: `mh3-aurora-0362-dictionary-no-visibility.patch`.

## 03.63 — Sin banco duplicado y FLOAT INDIRECT NATIVE

- Cierre de la 03.62 (M_Dai): con el banco ya en la tarjeta, el primer fallo de la caché local
  leía y copiaba también el banco de la VPK (~30 MiB) y `malloc` fallaba. Ahora el banco de la
  VPK solo se consulta si no se instaló ni hay caché local.
- FLOAT INDIRECT NATIVE (NEXT START, ON): los materiales nativos con textura indirecta usan la
  ruta en floats de la 02.70/02.93 (antes solo los de GX); el diccionario los mostró con ~150
  instrucciones por píxel en la ruta entera. Log `vita-float-indirect-native built=`.

Parche: `mh3-aurora-0363-float-indirect-native-no-seed.patch`.

## 03.64 — FOG PER VERTEX

Opción FOG PER VERTEX (NEXT START, ON). La niebla en perspectiva de GX,
Ze = a*2^24*w / (P*w + Q*z), se calcula en el vértice y llega al píxel interpolada con corrección
de perspectiva; el fragmento solo resta, recorta y mezcla. Es exacta cuando la niebla es lineal en
la profundidad del ojo (el caso de GXSetFog con el near/far de la cámara). Ahorra la división y
los productos por píxel en casi todos los materiales con niebla (los dos más usados del
diccionario, 27-28 instrucciones, la llevan).

Parche: `mh3-aurora-0364-fog-per-vertex.patch`.

## 03.65 — FOG PER VERTEX solo en materiales nativos

En la 03.64 la niebla por vértice también cambió los shaders de vértice de la ruta GX, que leen
los vértices de una textura y tienen ~15 KB de Cg: 164 shaders de vértice compilados en la Vita
(~34 min) y tres que agotaron la memoria del compilador y no se dibujaban (un enemigo del Templo
del Viento). La niebla por vértice queda para los materiales nativos del mundo (sus shaders de
vértice son pequeños y son los más usados); la ruta GX vuelve a sus shaders del banco.

Parche: `mh3-aurora-0365-fog-per-vertex-native-only.patch`.

## 03.66 — Margen de memoria del compilador y FIFO sin cierre

- El compilador de shaders toma memoria del heap del juego cuando su bloque propio no basta, y
  si falla con un shader de vértice grande no la devuelve (03.65: ~28 MB en el Templo del
  Viento). Ahora se le deja al juego un margen de 24 MB (16 MB cuando queda poco).
  `Compiler returned ... kept_kb=` dice cuánto sigue reteniendo tras cada compilación.
- La FIFO de GX, si no puede crecer por falta de memoria, descarta lo que el worker ya procesó
  (como ya hacía a partir de 8 MB) en vez de cerrar el juego.

Parche: `mh3-aurora-0366-compiler-margin-fifo-fallback.patch`.

## 03.67 — Composición de las nubes ajustada a su rectángulo

En las capturas de la 03.65, el dibujo más caro de la GPU en el mar, la Isla del Bosque y el
Bosque Prohibido era uno solo: el rectángulo a pantalla completa con el que LOW-RES CLOUDS mezcla
sus nubes sobre el cielo (4,5-5,8 ms por fotograma). Cubría toda la pantalla y llevaba una prueba
de alfa (`discard`), aunque las nubes ocupan solo una parte.

- CLOUD COMPOSITE FIT (ON por defecto): al dibujar las nubes se proyecta cada esquina de cada
  sprite con la proyección en uso, y el rectángulo de composición cubre solo esa zona (más un
  margen de dos texeles del objetivo de baja resolución). Sin prueba de alfa: el objetivo está
  premultiplicado y limpio a 0, así que un texel de alfa 0 no suma nada con ONE / INV_SRC_ALPHA.
  Si una esquina queda detrás de la cámara se usa la pantalla completa; si no se dibujó ninguna
  nube, no se compone.
- Log `vita-cloud-fit enabled composites full empty avg_rect_pct` cada 10 s.

Lectura del log de la 03.65 por zonas: en el mar la GPU espera solo 2-3 ms por fotograma; el
límite son los dos hilos de CPU (juego 47 ms, GX 50 ms). En Hyroom el hilo GX pasa 132 ms por
fotograma (97 ms en la fase `opa`). Hyrule, el Templo del Viento y la Caverna del Dragón sí
esperan a la GPU. Detalle en `PENDING.md`.

Parche: `switchwaker-0367-cloud-composite-fit.patch`.

## 03.68 — Medición de la fase `opa` del worker y de la CPU del cielo

Con la 03.67 sin perfilador, la GPU apenas espera: todas las zonas probadas las limita la CPU. El
worker GX pasa 97 ms por fotograma en la fase `opa` de Hyroom (277 dibujos nativos) y 36 ms en la
sala 1 del Bosque Prohibido (47), pero la medición por tipo de comando solo explicaba unos 6 ms:
los tokens nativos (partículas, quads inmediatos, lotes de clima, formas preparadas) salían del
bucle con `continue` y nunca se cronometraban. Además, el muestreo de 1 comando de cada 8 iba a
paso fijo y, en una escena que repite los mismos comandos, podía no caer nunca en el caro.

- Con CPU PROFILE activado, cada token nativo se cronometra por fase:
  `vita-worker-tokens-0.1ms(particle/immediate/weather/prepared us;n;slow)`. `slow` = formas
  preparadas de más de 1 ms por fotograma.
- `vita-worker-prepared-top(us:verts:indices:mode:phase:fallback)`: las 8 formas preparadas más
  lentas de cada informe.
- El muestreo 1 de 8 pasa a ser aleatorio.
- `vita-sky-cpu-0.01ms sun lensflare stars clouds`: tiempo del hilo del juego de cada paquete
  del cielo (la fase `sky` del pintor era de 6-7 ms).
- `PENDING.md` tiene ahora una lista única de pendientes.

Parches: `mh3-aurora-0368-worker-token-profile.patch`, `switchwaker-0368-sky-cpu-timers.patch`.

## 03.69 — Iluminación por vértice más rápida en el worker

El log de la 03.68 encontró la fase `opa` de Hyroom: 48-63 ms por fotograma en el worker van a
los quads inmediatos nativos, 100-133 tokens con ~1.200 quads iluminados (`mDoExt_3DlineMat0_c`,
las líneas 3D con luz). Cada vértice se iluminaba cuatro veces (una por componente, recorriendo
todas las luces cada vez) y su ajuste TEV (negro/blanco por vértice) se calculaba dos veces.

- FAST VERTEX LIGHTING (ON por defecto): el color de un canal se ilumina en una sola pasada por
  las luces (mismas operaciones en el mismo orden); el ajuste TEV de cada vértice se calcula una
  vez y se guarda para los quads, y un vértice con el mismo color que el anterior reutiliza su
  ajuste. OFF = camino anterior.
- Log `vita-imm-lit fast tokens_per_frame verts_per_frame light_ms tev_ms tev_fits_per_frame`.

Otros datos del log de la 03.68: en el mar el worker gasta ~14 ms en los lotes de clima (~800
quads de lluvia/salpicaduras) y ~4 ms en las formas preparadas de Link (`opa_p`). El cielo en
el hilo del juego: nubes 1-2 ms, estrellas hasta 2 ms; el resto de la fase `sky` es la cúpula.

Parche: `mh3-aurora-0369-fast-vertex-lighting.patch`.

## 03.70 — Más recorte en la iluminación por vértice (Hyroom)

Con la 03.69 en Hyroom: ON 9,7 fps / OFF 7,3 fps; el worker baja de 133 a 100 ms por fotograma.
Siguen 12,8 ms de luz y 9,5 ms de ajuste TEV para ~5.200 vértices iluminados (líneas 3D
`mDoExt_3DlineMat0_c`); el ajuste solo se reutilizaba en la mitad de los vértices.

- Con FAST VERTEX LIGHTING, el alfa se ilumina en la misma pasada que el color cuando su canal
  tiene la misma configuración y las mismas luces, y el redondeo es en línea (no la llamada
  `lround` de la biblioteca; solo difiere si x + 0,5 redondea en float, muy por debajo de un
  paso de color).
- Caché de ajustes TEV por token: 256 entradas indexadas por el color rasterizado en 8 bits por
  canal (todos esos colores son múltiplos exactos de 1/255, así que la clave es exacta).
- Mismo log `vita-imm-lit`: `light_ms`, `tev_ms` y `tev_fits_per_frame` deberían bajar.

Parche: `mh3-aurora-0370-light-alpha-fit-cache.patch`.

## 03.71 — Vértices repetidos y partículas de clima

Con la 03.70 en Hyroom: ON 11,0 fps / OFF 7,5-7,9. El ajuste TEV bajó de 9,5 a 2,2 ms (310
ajustes por fotograma en vez de 2.600) y el worker a ~87 ms; la luz sigue en 12,4 ms. El hilo
del juego está en 72 ms. Esta versión ataca dos cosas a la vez, cada una con su opción:

- FAST VERTEX LIGHTING, además: los quads de una tira repiten vértices (dos por quad). Un vértice
  con los mismos bytes de posición, color, índice de matriz y normal que uno de los ocho últimos
  toma su color ya iluminado (las coordenadas de textura no entran en la luz). Exacto.
  Log `vita-imm-lit ... lit_reused_per_frame`.
- FAST WEATHER QUADS (ON): en el mar el worker gastaba ~14 ms en ~800 quads de lluvia y
  salpicaduras (~17 us cada uno), y cada quad repetía el ajuste TEV aunque ningún registro
  hubiera cambiado. Ahora un quad sin escrituras de registros delante reutiliza el ajuste del
  anterior (el ajuste solo depende del estado GX). Log `vita-weather-fit reuse reused_per_frame
  fits_per_frame`.

Parche: `mh3-aurora-0371-lit-vertex-reuse-weather-fit.patch`.

## 03.72 — Isla Initia: medición de referencia y desglose del hilo del juego

Medición de la 03.71 en cinco puntos fijos de Isla Initia (sin perfilador para los fps):

| Punto | fps | Hilo del juego (CPU) | Worker GX | Espera GPU | GPU estimada |
|---|---|---|---|---|---|
| 1. Puente de madera (torre) | 13,8 | 65 ms | 48 ms | 0 | 13-18 ms |
| 2. Lo alto de la torre | 10,2 | 86 ms | 85 ms | 0 | 16-19 ms |
| 3. Dentro de la casa (Omasao) | 26 | 21 ms | 24 ms | 12 ms | 13-17 ms |
| 4. Fuera de esa casa | 10,7 | 83 ms | 74 ms | 0 | ~16-25 ms |
| 5. Bosque (A_mori) | 9-14 | 58-97 ms | 56-99 ms | ~0 | 36-39 ms |

- Fuera de la casa la GPU no limita (salvo el bosque): son los dos hilos de CPU.
- Hilo del juego en el punto 2: modelos J3D (`J3DMatPacket`, 148 por fotograma) 38 ms
  (material 10, lista del paquete 11, listas de forma 13 ms), hierba 4-15 ms, actores 14 ms.
- Worker en el punto 2: `opa` 38 ms (249 dibujos por GX), Link `opa_p` 15 ms, `xlu_bg` 10 ms.
- `dMap_2DAGBScrDsp_c::draw` hace 254 `GXBegin` por fotograma, sin camino nativo.

Esta versión mide lo que faltaba para atacar el hilo del juego:

- Con CPU PROFILE: `vita-game-lists-0.1ms` (GXCallDisplayList en el hilo del juego por paso:
  estado sucio, tokens, censo, copia a la FIFO y total; llamadas y KB; materiales y formas) y
  `dirty_all` (__GXSetDirtyState desde cualquier sitio).
- Con CPU PROFILE: `vita-grass-cpu-0.1ms build call vertices lists` (hierba rápida).
- LIST CENSUS (LOG), OFF por defecto: el censo por lista (hash byte a byte de cada lista,
  quién llama a las listas GX, censo de formas) ya no corre siempre. Sus líneas del log quedan
  vacías salvo que se active.

Parches: `mh3-aurora-0372-game-list-profile.patch`, `switchwaker-0372-grass-cpu-profile.patch`.

## 03.73 — Caché de búsqueda de formas preparadas

Medición de la 03.72 en Initia (punto 2, lo alto de la torre):

- LIST CENSUS en OFF: 10,7-10,9 fps frente a 10,2 en la 03.71.
- Listas de forma en el hilo del juego: 1.155 llamadas por fotograma, 11 ms; de ellos 6,7 ms en
  los intentos de token (buscar si la lista tiene forma preparada), 1,5 ms en la copia a la FIFO,
  1,1 ms en estado sucio. Las listas de material no pasan por ahí (van por el camino nativo).
- Hierba rápida: 1,9 ms construyendo + 0,4 ms enviando (5.652 vértices). El resto del paquete de
  hierba (hasta 13 ms en la 03.71) está fuera de ese bucle.
- J3D: material 4,8, predraw 2,2, lista del paquete 6,0, listas de forma 14,6 ms.

La búsqueda de forma preparada tomaba un mutex y buscaba en un mapa por cada lista, en el hilo del
juego (1.155 por fotograma) y en el worker (cada dibujo preparado), y los dos hilos competían por
ese mutex.

- PREPARED LOOKUP CACHE (ON): cada hilo guarda una copia directa (1.024 entradas por dirección de
  la lista) de sus respuestas, también las negativas. Vale mientras no cambie una generación que
  sube cada vez que se registra o se retira una forma (bajo el mutex). El worker vacía su copia
  entera cuando la generación cambia, para no mantener vivas formas retiradas.
- Log `vita-prepared-cache enabled game_hits game_misses worker_hits worker_misses` por fotograma.

Parche: `mh3-aurora-0373-prepared-lookup-cache.patch`.

## 03.74 — Salir del GX, paso 1: matrices nativas

Resultado de la 03.73 en Initia: PREPARED LOOKUP CACHE ON/OFF da 12,5/12,6 fps (sin ganancia; el
coste de los 7 ms no estaba en la búsqueda). El perfil por funciones (03.73-prof) reparte el
hilo del juego en lógica de actores 35 % (colisión `dBgS_Acch::CrrPos` 14 %) y pintor 39 %
(modelos J3D 20 %); el worker en formas preparadas 18 %, quads nativos 17 %, dibujos GX 14 %,
reaplicar materiales 12 %, registros BP/XF 21 %, texturas 9 %. Los núcleos 2 y 3 están ~40 %
libres; los dos hilos principales, al 93-97 %. Conclusión: el coste es el doble paso por el GX
(el juego escribe comandos, el worker los vuelve a leer), repartido entre miles de dibujos.

Primer paso para quitarlo:

- NATIVE MATRICES (ON): las cargas de matrices de J3D (`J3DFifoLoadPosMtxImm`,
  `J3DFifoLoadNrmMtxImm`, `...3x3`) van a la FIFO como un token con los floats en orden del host
  (`GX_LOAD_AURORA_NATIVE_XF`), en vez de un comando XF que el juego invierte float a float y el
  worker vuelve a interpretar. El worker los guarda con la misma copia XF. Log
  `vita-native-xf enabled written_per_frame processed_per_frame`.
- Con CPU PROFILE: `vita-collision-cpu-0.1ms crrpos calls` (coste real de la colisión de actores
  en la compilación normal).

Parches: `mh3-aurora-0374-native-matrices.patch`,
`switchwaker-0374-native-matrices-collision-cpu.patch`.

## 03.75 — Arreglo del cierre de la 03.74 en el título

La 03.74 se cerraba en la pantalla de título (aborto de datos en `aurora::gfx::map_verts`, desde
`vita_native_quads`, en el worker). El token nuevo `GX_LOAD_AURORA_NATIVE_XF` tenía el id 0x003C,
que ya usaba `GX_LOAD_AURORA_NATIVE_PARTICLES`: los lotes de partículas se leían como cargas de
matrices y el resto del flujo quedaba desalineado. Ahora es 0x003E (libre). Nada más cambia.

Parche: `mh3-aurora-0375-native-xf-token-id.patch`.

## 03.76 — NATIVE MATRICES fuera de las listas grabadas

La 03.75 seguía cerrándose en el título, con el mismo fallo. El log lo explica: el worker leyó una
lista con `50 00 3e 04 00 00 09 ...` (el token de matrices) como si fueran comandos GX ("indexed
XF load with invalid source array", "truncated draw"), y el flujo quedó desalineado. Las cargas de
matrices de J3D también se hacen mientras el juego graba una display list; ese token acababa
dentro de la lista, y los lectores de listas del lado del juego (filtro de materiales, listas de
estado nativas, listas preparadas y automáticas) solo conocen comandos GX.

- El token solo se escribe en la FIFO en directo, nunca mientras se graba una display list
  (`fifo::in_display_list()`); ahí se escribe el comando XF de siempre.

Parche: `mh3-aurora-0376-native-xf-not-in-lists.patch`.

## 03.77 — NATIVE MATRICES: lectura del token corregida

La 03.76 seguía desalineando el flujo GX con NATIVE MATRICES activado (cierre en el título,
congelación al activarla en partida). La causa real era la lectura del token en el worker: tras el
byte de opcode vienen subcomando (2), dirección XF (2) y número de floats (2), así que los floats
empiezan 6 bytes después; el worker los leía desde el 7.º y avanzaba un byte de más. Ese byte era
el 0x50 del token siguiente, y el resto se interpretaba como comandos GX (`00` = NOP, `3e` = carga
XF indexada con idx=1024 dst=0x0009, que es justo lo que mostraban los logs).

- Lectura y avance con el tamaño correcto (`pos + 6`). La protección de la 03.76 (sin token dentro
  de display lists grabadas) se mantiene.

Parche: `mh3-aurora-0377-native-xf-offset.patch`.

## 03.78 — NATIVE ARRAY LISTS (modelos J3D: listas de estado de forma en nativo)

El log de la 03.77 (Initia, puntos 2 y 4) mostró que `J3DMatPacket::draw` se lleva ~30 ms del
hilo del juego (149 paquetes por imagen) y que ~490 listas de estado de forma por imagen se
rechazaban como listas nativas (`vita-all-native state_rejected`) e iban al worker como bytes GX
(~650 KB copiados por imagen en el juego; ~5.700 BP + 5.700 CP + 2.900 XF releídos en el worker).
El motivo registrado era el token `GX_LOAD_AURORA_ARRAYBASE` (`rejected_op=10010`): las listas
de J3DShape llevan los punteros de los arrays de vértices.

- NATIVE ARRAY LISTS (menú, ON): el analizador de listas preparadas acepta `ARRAYBASE + atributo`
  (13 bytes: dirección, tamaño, endianness). Los bytes del puntero son datos, así que una lista
  cuyos arrays cambian se envía como parche (`PATCHED_MATERIAL`).
- Log nuevo `vita-native-arrays`: motivo de cada lista nueva rechazada (tamaño, truncada, comando de
  dibujo, otro token Aurora, otro opcode, vacía) y el último código de cada tipo.
- NATIVE MATRICES (03.77) se queda en ON: sin cambio medible, pero correcta.

Parche: `mh3-aurora-0378-native-array-lists.patch`; probe: `vita_menu.cpp`, `vita_gxm_frames.cpp`.

## 03.79 — menú: NATIVE ARRAY LISTS en orden alfabético

- Solo mueve la opción a su sitio (entre NATIVE ANIMATED PATCHES y NATIVE BLOCKS).
- Resultado 03.78 (Initia, puntos 2 y 4): sin errores visuales. Con CPU PROFILE ON, la lista de
  estado nativa gana poco: juego ~1-2 ms (copia 1,2 → 0,8 ms, tokens 8,1 → 6,8 ms,
  J3DMatPacket 28,7 → 26,8 ms) y worker ~2 ms (BP 8,5 → 7,6 ms, XF 4,2 → 3,7 ms). fps sin cambio
  apreciable (punto 2 ~12,8, punto 4 ~11,3). Siguen yendo por GX ~310-350 listas por imagen:
  rechazadas por llevar dibujos (`0x98`, triángulos en tira) o por tamaño (>2 KB). Son geometría
  sin forma preparada: sombras (~80-95), translúcidos del fondo (~140), opacos (~100-130).

## 03.80 — GRASS PALETTE y PLANT BATCH (10 matrices GX por dibujo)

El censo de la 03.79 (Initia, puntos 2 y 4) puso nombre a las listas que aún iban por GX: casi todas
son plantas. Punto 4, llamadas por imagen: `l_OhanaDL` 57, `l_Ohana_highDL` 22 (flores),
`g_dTree_Oba_kage_32DL` 55 (sombras de árbol/arbusto), `l_Oba_swood_a_hapaDL`/`mikiDL` 46+46
(árboles), `l_Oba_swood_b*DL` 9+9 (arbustos); y la sombra simple `dDlst_shadowSimple_c` (51+17+16).
La hierba rápida (FAST GRASS) transforma ~20.000 vértices en la CPU y envía ~290 KB: 6,3 ms de
construcción + 5,7 ms de `GXCallDisplayList` en el hilo del juego.

Pasarlas a "forma preparada" no compensaba: en el worker una forma preparada cuesta ~68 µs y un
dibujo GX de estos ~20-50 µs (con CPU PROFILE). Lo caro es el número de dibujos, no el camino.

- `d_vita_palette.h` / `d_grass.cpp` (`dVitaPal_get`, `dVitaPalBatch`): cada lista se convierte una
  vez en 10 copias con `GX_VA_PNMTXIDX` delante de cada vértice (GX_PNMTX0..9). Por imagen solo se
  cargan matrices y se copian bytes; un `GXCallDisplayList` dibuja hasta 10 matrices. Mismo orden
  de plantas y de listas que el original (mezcla y empates de profundidad iguales). Una lista que
  no sea solo primitivas FMT0 deja el camino original (`not_understood`).
- Comprobado en PC con el código real: 600 secuencias aleatorias, mismos vértices, matriz y orden.
- Menú: GRASS PALETTE (ON; en OFF vuelve FAST GRASS) y PLANT BATCH (ON; árboles, arbustos, flores y
  sus sombras). GRASS DENSITY sigue funcionando.
- Log: `vita-palette-batch` (listas juntadas, dibujos, KB por imagen, listas no entendidas).
- Queda por GX: `dDlst_shadowSimple_c` (~9 listas por personaje).
- AUTO NATIVE LISTS (03.36) fallaba con estas listas porque las funciones GF escriben el VCD
  directo a la FIFO sin pasar por `__gx`, y el tamaño de vértice salía mal.

Parche: `switchwaker-0380-palette-batch.patch`; probe: `vita_menu.cpp`, `vita_runtime_hooks.cpp`.

## 03.81 — FAST PIPELINE LOOKUP (worker) y árboles en PLANT BATCH

03.80 (Initia, CPU PROFILE OFF, ON frente a OFF): punto 2 13,0 / 12,5 fps; punto 4 11,4 / 11,2 fps.
El hilo del juego baja (punto 4: 80 → 75 ms de CPU; paquete de hierba 12,2 → 2,8 ms con perfil),
pero el worker no (81,5 ms en ambos) y es el que limita: c1 al 95 %, `game_wait` 2,9 → 11,9 ms.
Los árboles no se juntaron (`not_understood=1`): lo más probable es que sea `l_Oba_swood_noneDL`,
que cada árbol entero llama y no lleva vértices; en `xlu_bg` seguían ~97 dibujos (92 copas y troncos).

- Árboles: una lista que solo carga registros se llama tal cual una vez por tanda (se repite al
  cambiar de sala o de alfa). `vita-palette-batch ... last=` dice qué lista se rechazó.
- FAST PIPELINE LOOKUP: `resolve_pipeline_state` corre en cada cambio de material y no salía en
  ninguna etapa de `vita-worker-unmerged` (una forma preparada cuesta ~72 us y las etapas suman ~40).
  Ponía a cero, rellenaba, resumía (XXH3) y comparaba ~2,7 KB, de los que ~2,1 KB son las 16 etapas
  TEV. Ahora la configuración se conserva entre llamadas, con lo no usado en sus valores por
  defecto; un resumen barato de la parte usada elige candidata y una comparación exacta (NEON) la
  acepta. Las primeras 4.096 respuestas se comprueban contra el camino completo; si una falla, la
  opción se apaga sola (`wrong`).
- Log: `vita-fast-pipeline` (kept/found/long por imagen, checked/wrong, us por búsqueda con perfil;
  con la opción OFF mide el camino antiguo).

Parches: `mh3-aurora-0381-fast-pipeline-lookup.patch`, `switchwaker-0381-tree-register-list.patch`.

## 03.82 — FAST LIST CALLS (los dos hilos) y árboles de verdad en PLANT BATCH

03.81 (Initia, CPU PROFILE OFF, FAST PIPELINE LOOKUP ON frente a OFF): punto 2 ~13,7 / ~13,0 fps;
punto 4 ~12,0 / ~11,7 fps. Worker 80 → 69 ms en el punto 4 (33 → 10,7 us por búsqueda, 4.096
comprobadas, 0 mal). Ahora limita el hilo del juego (74,5 ms, `game_wait` ~0).

Corrección de lo dicho en 03.81: la lista que dejaba los árboles fuera no era `l_Oba_swood_noneDL`
sino `l_Oba_swood_a_cuttDL` (tronco cortado, 0xA0): empieza escribiendo el modo de mezcla y sigue
con vértices. `dTree_packet_c::draw` exigía entender las cinco listas aunque no hubiera ninguno
cortado. Ahora esa se dibuja sola, como siempre, y las demás se juntan.

FAST LIST CALLS, en `GXCallDisplayList` (~1.155 listas de formas y 703 KB por imagen en el punto 4):

- Cada lista se leía entera, byte a byte, buscando escrituras de punteros de arrays (03.44), también
  la geometría preparada que ya nadie lee. Quedaba fuera de `vita-game-lists` (se mide después), y
  por eso `mat_load + predraw + packet_dl + shape_dl` (~29 ms) no cuadraba con sus 12,8 ms. Ahora
  solo se busca en las listas que viajan como bytes GX; una nativa lo sabe por su copia.
- Una lista nativa sin cambios se comparaba dos veces; ahora una, con NEON. Las parcheadas se
  comparan por palabras.
- La caché de listas nativas llevaba atascada en 4.095 KB: al no caber la siguiente no se vaciaba, y
  ~27 listas por imagen se resumían y decodificaban para nada. Sube a 8 MB y, si se llena, se vacía
  (como mucho una vez cada 300 imágenes).
- Una lista que empieza dibujando (cada tanda de plantas) ya no se resume antes de rechazarla.
- Registros BP que no cambian: se descartan sin llamada en los dos hilos.
- Log: `vita-fast-lists` (KB leídos y ahorrados, listas reutilizadas, sin sitio, vaciados).

Parches: `mh3-aurora-0382-fast-list-calls.patch`, `switchwaker-0382-tree-mixed-list.patch`.

## 03.83 — Núcleos 2 y 3: SLEEPING THREADS y WORKER HELPER

03.82 (Initia, CPU PROFILE OFF, FAST LIST CALLS ON frente a OFF): punto 2 15,5 / 13,4 fps; punto 4
14,1 / 11,7 fps. El hilo del juego baja en el punto 4 de 74,6 a 62,8 ms. Los árboles se juntan
(`xlu_bg` 97 → 15 dibujos). El worker, 65 ms, vuelve a limitar por poco: para subir de aquí hay que
bajar los dos hilos.

SLEEPING THREADS (`vita_cores.cpp`). Los núcleos 2 y 3 estaban al 60 % y buena parte era para nada:
`vita-threads-cpu` daba el mismo tiempo, 1,7-2,4 ms por imagen, a cada uno de los 13 hilos dormidos
del juego. La espera cancelable de la librería pthread (toda `std::condition_variable`) es un bucle:
mira una marca de cancelación, espera 500 us al semáforo y vuelta a empezar. Nadie cancela hilos en
el port, así que se enlaza con `--wrap` a la espera normal. Un hilo que ya duerme cuando se pone en
OFF no sondea hasta que despierte.

WORKER HELPER (`lib/gx/vita_fill.cpp`). Primer trabajo del worker que sale a otro núcleo: cuando una
tanda de tiras se une al último dibujo solo queda copiar vértices y crear índices en un sitio ya
decidido. El worker reserva el sitio, apunta el trabajo y sigue. Quien necesita el resultado
(`fill_wait`, antes de devolver bytes de la FIFO y antes de pasar nada al hilo de render) hace él
mismo lo que nadie haya cogido, así que un ayudante lento no lo para. Los bytes son los mismos.

- Prueba en PC contra los bucles de `prepare_idx_template`: ~900.000 trabajos, 0 diferencias, con
  ASan/UBSan y con TSan.
- Log: `vita-worker-helper` y `fill` en `vita-threads-cpu`.
- CMake: al reconfigurar `build-vita-gxm` salen dos reglas para `libz.a` (zlib y zlibstatic); hay que
  borrar la segunda de `build.ninja`.

Parche: `mh3-aurora-0383-worker-helper.patch`; probe: `vita_cores.cpp`, `vita_menu.cpp`,
`vita_gxm_frames.cpp`, `CMakeLists.txt`.

## 03.84 — FAST REGISTERS (worker) y SKIP MATRIX ARRAYS (los dos hilos)

03.83 (Initia, CPU PROFILE OFF), fps en el punto 2 / punto 4: todo ON 17,2 / 14,9; WORKER HELPER OFF
17,2 / 15,3; SLEEPING THREADS OFF 15,9 / 14,3 (03.82: 15,4 / 14,1). Sin problemas de sonido ni de imagen.

- SLEEPING THREADS gana +1,3 / +0,6 fps: los 13 hilos dormidos pasan de ~1,7-2,4 ms por imagen a 0 y
  c2/c3 quedan libres al ~57-60 % (antes ~37-40 %).
- WORKER HELPER quita 1-2 ms al worker, no da fps y gasta 5,6 ms en los núcleos 2-3: queda OFF por
  defecto (clave nueva `worker_helper2`). El sistema de reparto funciona (`by_helper` ~ `jobs`,
  `wait_us` < 25); hacen falta trabajos más grandes.

Lo que costaba de verdad en el worker: repetir las listas nativas, ~480 por imagen y ~29.500
registros, ~19 ms, unos 0,65 us por registro (`vita-worker-real aurora`). Causa: el censo de
`vita-dirty`, siempre activo, buscaba la línea de código en una lista de hasta 64 cada vez que
cambiaba un registro, y se expandía en ~60 sitios.

FAST REGISTERS:
- El censo solo corre con la opción en OFF. Con ella en ON `vita-dirty` da solo `draws` y `clean`.
- Tamaño del código: `handle_bp` 25,1 → 6,9 KB, `handle_xf` 22,7 → 4,2, `handle_cp` 8,8 → 2,1,
  `copy_xf_data` 7,7 → 3,3, `handle_aurora` 7,6 → 4,0. La caché de instrucciones es de 32 KB.
- Los registros de textura salen de una tabla hecha al compilar, no de hasta 56 comparaciones.
- Cambiar la dirección de un array ya no obliga a buscar otra vez el pipeline (~490 búsquedas por
  imagen, ~9,6 us cada una): la configuración solo lee el paso y el orden de bytes del array.

SKIP MATRIX ARRAYS: J3D manda la dirección de sus arrays de matrices antes de cada forma y por cada
matriz, y nadie los lee (`xf_indexed=0`). Se guardan y solo se envían si llega una carga indexada.
Los demás arrays van en una escritura en vez de ocho. Log: `vita-fast-registers`.

Parches: `mh3-aurora-0384-fast-registers.patch`, `switchwaker-0384-matrix-arrays.patch`.

## 03.85 — MODELS ON TWO CORES: los paquetes de modelos, entre dos núcleos

03.84 (Initia, CPU PROFILE OFF), CPU del worker con FAST REGISTERS ON / OFF: punto 2 45 / 51,5 ms;
punto 4 51,3 / 58,7 ms. Los fps no se mueven con ella (17,0 y 15,8) porque limita el hilo del juego:
53 / 57,7 ms. SKIP MATRIX ARRAYS: ~1,4 ms del juego en el punto 4 (15,8 frente a 15,1 fps), nada en
el punto 2; `kept_back` ~1.990 por imagen, `sent=0`.

`J3DMatPacket::draw` es la pieza mayor del hilo del juego (~160 paquetes, ~16,6 ms con perfil).
`vita/probe/vita_model_recorder.cpp`:

- `J3DDrawBuffer::drawHead/drawTail` dan la lista entera. El hilo del juego dibuja desde el principio
  y otro (`models`, núcleos 2-3) prepara los bytes de la FIFO desde el final; al encontrarse, el juego
  solo los añade. El orden en la FIFO es el mismo. El ayudante no puede retrasarlo más que el paquete
  que tenga a medias.
- El ayudante no usa `j3dSys`, ni los estáticos de J3D, ni escribe en las formas (compartidas entre
  las copias de un modelo): es `J3DMatPacket::draw` + `drawFast` + las cargas de matriz reescritas con
  estado propio. De las tablas de Aurora solo lee.
- Lo que no conoce lo deja: carteles (billboards), relieve (NBT), matrices indexadas, listas nuevas.
- Las texturas las carga el hilo del juego al añadir el paquete: pasan por el estado de la API GX.
- Comprobación: los primeros 4.096 paquetes, y 1 de cada 256 después, se dibujan también por el camino
  normal y se comparan byte a byte. Una diferencia apaga la opción.
- Log: `vita-model-recorder` y, si falla, `vita-model-recorder-wrong`.

También en el log, con CPU PROFILE: `vita-phase-run`, CPU propia del hilo del juego por fase; la
diferencia con `vita-phase` es tiempo dormido (c0 está parado un 4-6 % aunque el juego limita).

Parches: `mh3-aurora-0385-model-recorder.patch`, `switchwaker-0385-model-recorder.patch`; probe:
`vita_model_recorder.cpp/.h`, `vita_cores.cpp`, `vita_menu.cpp`, `vita_runtime_hooks.cpp`,
`vita_gxm_frames.cpp`, `CMakeLists.txt`.

## 03.86 — FAST LIST TABLES y MODEL LISTS WITHOUT OS LOCK (hilo del juego)

03.85 (Initia, CPU PROFILE OFF), MODELS ON TWO CORES ON / OFF: punto 2 18,7 / 17,5 fps, juego 48,1 /
52,2 ms; punto 4 16,5 / 15,8 fps, juego 53,8 / 58 ms. 5.110 paquetes comparados, `wrong=0`; sin
problemas de sonido ni de imagen avisados. En el punto 4 el ayudante prepara ~90 paquetes por imagen,
el juego dibuja ~35 y otros ~28 se quedan sin preparar.

- Esos ~28 (`left_by` 4 de material + 24 de forma): la tabla de listas nativas tenía 4.096 huecos de
  una lista, y con ~650 por imagen unas 100 se turnan con otra. FAST LIST TABLES: 4.096 grupos de dos.
  Igual la tabla de formas preparadas del juego (247 fallos por imagen de ~1.030, cada uno con candado).
- El hilo del juego duerme: `vita-phase` menos `vita-phase-run` son ~9 ms por imagen con perfil en
  `game` (c0 parado 9 %; sin perfil, 5-7 %). Sospecha: `J3DDisplayListObj::beginDL/endDL` desactiva
  las interrupciones, que aquí es un candado único para todo el sistema, y los hilos de sonido lo cogen
  a la vez. MODEL LISTS WITHOUT OS LOCK: la librería GD, que es lo que hay que proteger, tiene el suyo.
  Los otros dos sitios que escriben con la lista global (`mDoExt_modelTexturePatch`, `dRes_info_c`)
  usan el mismo.
- `GXLoadTexObj`: sus datos (37 bytes) en una escritura, no en once. Sin opción: los bytes son iguales.
- Log: `vita-os-lock` (esperas del juego y de los demás por el candado del sistema, y el sueño del
  limitador de imágenes).

Parches: `mh3-aurora-0386-list-tables.patch`, `switchwaker-0386-gd-lock.patch`; probe: `vita_cores.cpp`.

## 03.87 — STATIC PLANT BATCHES (los dos hilos)

03.86 (Initia, CPU PROFILE OFF), fps en el punto 2 / punto 4: todo ON ~19,8 / ~17,8; FAST LIST TABLES
OFF ~18,8 / ~17,6; MODEL LISTS WITHOUT OS LOCK OFF ~18,0 / ~16,5. Era el candado: `draw_pass` 17,6 →
14,1 ms con perfil. Los paquetes que el ayudante deja sin hacer bajan de ~28 a ~3 por imagen, y los
fallos de la tabla de formas preparadas de ~247 a ~1.

- El juego (50,6 ms en el punto 4) y el worker (51,8) van empatados.
- Nuevo: `begin_frame` del worker, siempre 0,1 ms hasta la 03.85, pasa a 2-6 ms en el punto 4 (`staging`):
  espera a que la GPU suelte una imagen. La GPU puede ser el siguiente límite allí. Falta medirla con
  GPU TIMING y con menos resolución.

STATIC PLANT BATCHES: los vértices de una tanda de plantas dependen solo de qué listas junta y en qué
orden, y son casi siempre las mismas. Cada imagen se montaban, se enviaban (~150 KB), se copiaban a la
memoria de la GPU y se creaban sus índices. Una tanda vista 40 veces se registra como forma preparada
(mismo camino que los modelos) y desde entonces viaja un aviso de 11 bytes y sus matrices. Hasta 96
tandas y 256 KB; el resto sigue como antes. Log: `vita-static-plants`.

También, sin opción: lectura adelantada (prefetch) de los registros al repetir una lista en el worker.

Parches: `switchwaker-0387-static-plants.patch`, `mh3-aurora-0387-replay-prefetch.patch`.

## 03.88 — Cierre al cambiar RESOLUTION; la GPU limita en el punto 4

03.87 (Initia, CPU PROFILE OFF), STATIC PLANT BATCHES ON / OFF:

- Punto 2: 20,5 / 19,6 fps; worker 41 / 44,3 ms, juego 44,7 / 45,8 ms.
- Punto 4, 100 %: 17,9 / 17,8 fps aunque el worker baja 50,3 → 43,5 ms y el juego 50 → 47,2: lo ganado
  se va en esperar a la GPU (`begin_frame` 2 → 9 ms). Con 50 %: 19,1 fps, espera 0,1 ms, limita el juego.
  La GPU tarda unos 55 ms por imagen en el punto 4 a 100 %.

Cierre al pasar por 37-50-62-75 % en el menú (volcado): el hilo de render liberaba la lista de grupos de
texturas retirados con el inicio ya a cero. `aurora_vita_apply_efb_scale` corre en el hilo del juego
"entre imágenes", pero el worker aún grababa la anterior: `clear_caches()` vaciaba esas listas a la vez.
Además crecían en el montón del juego. Ahora espera a que el worker acabe y coge el candado del
renderer. Es anterior a la 03.87 y también afecta a RESOLUTION AUTO.

Parche: `mh3-aurora-0388-resolution-change-race.patch`.

## 03.89 — orden de dibujo de la escena principal

Medición de la 03.88 en Initia, punto 4, 100 %, con GPU PROFILE AUTO y GPU TIMING. Base ~69 ms por
imagen, ~56 en la escena principal. Tiempo que baja el total al quitar cada grupo (se solapan):

| Sin... | ms menos |
|---|---|
| actores (incluye hierba, árboles y flores) | ~22 |
| dibujos con recorte de alfa | ~17,5 |
| dibujos mezclados | ~14 |
| cielo (nubes ~3,7, resto ~6) | ~9,4 |
| mundo opaco | ~3,3 |
| mundo translúcido | ~2,2 |
| 2D, partículas, post | 0-1 |

Sombreando solo una ventana de 240x136, la escena principal baja de ~56 a ~21,5 ms: unos 34 ms son píxeles.
GRASS PALETTE y PLANT BATCH en OFF: 58,9 ms y 750 dibujos (ON: 56,4 y 590) y 15,4 fps frente a 17,6.
Las tandas de hierba no son una regresión en la GPU.

- SKY AFTER GROUND (ON): el cielo se pintaba primero, sin prueba de profundidad y mezclado: la GPU lo
  sombreaba entero aunque el terreno lo tapara. Ahora van antes los dibujos opacos que le siguen (hasta el
  primero que no escriba color y profundidad) y el cielo se dibuja en el plano lejano, con prueba.
- SOLID BEFORE CUTOUTS (ON): en cada serie de dibujos opacos, los que no descartan píxeles van antes que
  los recortes. A igual profundidad gana el último, así que ahí podría cambiar algo.
- SKIP EMPTY SCENES (ON): el borrado de profundidad previo a la copia de la imagen ya no abre escena, y se
  quita la pasada final vacía del destino de sombras.
- Log `vita-draw-order` (totales de la ventana).
- Prueba en PC del orden (clase real, rasterizador de una línea, ASan/UBSan): 200.000 pasadas
  aleatorias, 193.393 reordenadas, 0 diferencias de color, alfa o profundidad (sin profundidades iguales).

Corrección a lo dicho en la 03.88: las escenas de 480x272 no están vacías, son las nubes a baja
resolución (sus dibujos no entraban en el contador). `cdram_draws` tampoco es 0: ~18 % en el punto 4.

Parche: `mh3-aurora-0389-draw-order.patch`.

## 03.90 — la copia negra del principio de cada imagen

Log de la 03.89 (Initia, 100 %): punto 2 19,8-20 fps, punto 4 17,9 fps. Con GPU TIMING, 68,6-72 ms con las
tres opciones ON y 67,7-68,5 en OFF, pero en los tramos ON las nubes ocupaban el 31-100 % de la pantalla y
en OFF el 16-17 %: extrapolando al mismo tamaño no hay diferencia. Dos de las tres no llegaron a actuar:

- SKY AFTER GROUND pide que la escena empiece con la profundidad borrada, y empezaba con un dibujo de
  borrado, detrás de la copia de abajo. SKIP EMPTY SCENES tampoco reconocía ese borrado. SOLID BEFORE
  CUTOUTS no dio diferencia medible. `vita-draw-order` solo salía con CPU PROFILE.
- En el punto 4 sí limita la GPU: el worker la espera 8-11 ms por imagen (en el 2, 0,1 ms).

Cambios:

- SKIP DISPLAY COPY (ON): el juego llama a `GXCopyDisp` al empezar la imagen, cuando la EFB está recién
  borrada, y la Vita enseña la propia EFB: era copiar una imagen negra que nadie ve (borrar y guardar la
  profundidad ~1,65 ms, copiar 960x540 ~2,95 ms). Ahora solo se aplica su borrado. Si ya hubiera dibujos, se
  copia como antes (`made`). Con esto la escena principal empieza borrada y el cielo puede moverse.
- SKIP FINAL DEPTH STORE (ON): la última escena no guarda la profundidad si el juego no ha pedido leerla.
- SKIP EMPTY SCENES reconoce las pasadas que solo borran.
- `vita-draw-order` y `vita-scenes-saved` salen siempre.

Parche: `mh3-aurora-0390-display-copy.patch`.

## 03.91 — el cielo, con el valor real de borrado

Log de la 03.90 (Initia, 100 %, por defecto):

| | 03.89 | 03.90 |
|---|---|---|
| Punto 2 | 19,8-20 fps | 20,2-20,3 fps |
| Punto 4 | 17,9 fps | 19,0 fps |
| Espera del worker a la GPU, punto 4 | 8-11 ms | 1-2,6 ms |
| GPU TIMING, punto 4 | ~68 ms | ~61,7 ms |

- SKIP DISPLAY COPY: `spared` en todas las imágenes, `made=0`. SKIP FINAL DEPTH STORE: 7 de cada 8 (la
  octava parte la escena la copia de 320x240). SKIP EMPTY SCENES: 1,5 pasadas por imagen.
- SKY AFTER GROUND siguió sin actuar (`no_clear` en todas): GX borra la profundidad a 0xFFFFFF/0x1000000,
  que aquí es 2^-24, y se exigía 0. Ahora el cielo se dibuja al doble del valor real de borrado.
- SOLID BEFORE CUTOUTS pasa a OFF (clave `solid_first2`): movía ~230 dibujos por imagen y, con las nubes
  iguales, la escena principal costaba lo mismo (56,7 y 56,5-56,7 ms).
- Prueba en PC repetida con el valor real: 60.531 pasadas con el cielo movido, 0 diferencias.

Parche: `mh3-aurora-0391-far-plane.patch`.

### 03.91 probada (22 dic) — el cielo ya se mueve

- `vita-draw-order`: `moved` = `passes` jugando, ~47 dibujos opacos antes del cielo; lo corta siempre el
  primer dibujo mezclado (`stop_other`).
- GPU TIMING, punto 4: 56,3-56,5 ms con SKY AFTER GROUND y 63,1-66,4 sin él (escena principal 48,6 y
  55,6-58,6). Con él, el tamaño de las nubes apenas cambia el tiempo.
- Sin medir: punto 2 20,1-20,3 fps, punto 4 18,9-19,0. El worker ya no espera a la GPU (`begin_frame` 0,1 ms
  en los dos). Limita el hilo del juego: 45,4 y 48,8 ms de CPU; el worker, 41 y 44,5.

## 03.91-pgo — tercera versión de entrenamiento PGO

El perfil de la 02.98 ya no describe el código de los caminos calientes: al compilar
`command_processor.cpp` con `-Wmissing-profile`, 81 avisos de función sin perfil y 17 con contadores que no
cuadran. Entre ellas `handle_prepared_shape_body`, `replay_material`, `vita_native_quads` y
`fast_pipeline_state`. En `common.cpp` 19 avisos, `renderer.cpp` 14, `d_grass.cpp` 7.

- Código de la 03.91 con contadores (`build-vita-gxm-pgogen`, `build-vita-game-pgogen`). En el log,
  `vita-build-03.91-pgo`. Escribe `ux0:data/tww/pgo-0391-N.stream`.
- `TWW_VITA_SHADER_BANK_DIR` va ahora también en la compilación de entrenamiento.

## 03.92 — Perfil PGO nuevo

Mismo código que la 03.91, compilado con el perfil de la 03.91-pgo (`vita/pgo/pgo-0391-1.stream`: ~12 min
en Initia, puntos 2 y 4, y ~1,5 min dentro de la casa).

- `gcov-tool merge-stream` no crea las carpetas de destino: hay que hacer antes `mkdir` de `game` y `gxm`.
- `vita/tools/merge_pgo.py` fusiona por función con el perfil de la 02.98 (mar, cuevas, Taura...): si el
  identificador y las dos sumas de control coinciden, suma los contadores viejos escalados (Aurora 0,119,
  juego 0,207). Con perfil viejo: 12.159 funciones, 3.717 de ellas sin contar en la sesión nueva; 1.721
  descartadas porque su código cambió. El perfil anterior queda en `pgo-data-0298` en la máquina.
- Avisos `-Wmissing-profile`/`-Wcoverage-mismatch` de `command_processor.cpp`, `common.cpp`, `renderer.cpp`
  y `d_grass.cpp`: 0 (antes 81, 19, 14 y 7 funciones sin perfil).
- Los objetos no dependen de los `.gcda`: hay que borrar los `.obj` para que ninja recompile.

03.92 medida (23 dic, 100 %): punto 2 20,9-21,2 fps y punto 4 19,6-19,8 (03.91: 20,1-20,3 y 18,9-19,0).
`game_run` 43,5 y 47,0 ms, `worker_run` 38,7 y 42,4 ms.

## 03.93 — DRAW OVERLAP: el juego calcula una imagen mientras otro núcleo dibuja la anterior

El painter (`mDoGph_Painter`, ~19-20 ms) recorre las listas que dejó el último draw pass; después el hilo
del juego ejecuta los actores (~16 ms). Con DRAW OVERLAP en ON, el painter va en un hilo propio
(`tww_painter`, núcleos auxiliares) a la vez que los actores. OFF por defecto. SERIAL: mismo hilo, pero el
juego lo espera (para separar fallos del hilo de fallos del solape). Código: `vita/probe/vita_overlap.cpp`,
`game/include/vita_overlap.h`, `fpcM_Management`, y `lib/gx/fifo.cpp` de Aurora.

- Papel de productor GX: Aurora distingue hilos por el rango de pila; mientras dibuja el painter, el rango
  "del juego" es el suyo. Si el hilo del juego necesita el renderer, espera antes al painter.
- `j3dSys` y la pila de matrices (`mDoMtx_stack_c`) tienen una segunda copia para el hilo del juego. Se
  elige por la pila y sin saltos, así que el perfil PGO sigue valiendo.
- Los actores no empiezan hasta que el painter ha dejado atrás las sombras, el cielo y el mar (`opa_bg`).
- El juego espera al final del painter antes de la cámara, el HUD y los mensajes (lista 0xB en adelante),
  de liberar memoria o vaciar un heap, de pedir una sombra desde un execute, de `mDoExt_modelUpdateDL`, y de
  calcular un modelo que se dibuja leyendo sus huesos o vértices hechos por CPU.
- Emisores de partículas: cerrojo entre crear/borrar y dibujar.
- Se dibuja como antes (`alone`) sin escena o jugador, con procesos creándose, borrándose o cambiando de
  prioridad, en eventos y diálogos, con el menú, en cambios de escena y al hacer una foto.
- Log: `vita-overlap`, `vita-overlap-joins` y `vita-overlap-processes` (los campos, en
  `tww_vita_overlap_report`). Una espera de 3 s escribe `vita-overlap-stall`.
- `vita/tools/overlap_audit.py`: del ELF, las variables globales que tocan a la vez los execute y el dibujo,
  y el GX alcanzable desde un execute por llamadas directas (las virtuales no las sigue).

03.93 medida (23 dic): sin crashes ni `vita-overlap-stall`, pero con ON los modelos se deforman y algunas
partes se estiran por la pantalla.

| | OFF | SERIAL | ON |
|---|---|---|---|
| Punto 2 | 20,7-20,9 fps | 16,9-17,1 | 21,5-22,0 |
| Punto 4 | 17,8-17,9 (sin MODELS ON TWO CORES) | 15,5-15,9 | 19,7-19,9 |

- Causa: los modelos del juego (opción de carga 0x20) no tienen matrices de dibujo propias; sus formas
  multiplican las de huesos y envolventes por la vista mientras se dibujan. Los actores calculaban la pose
  siguiente encima. Las envolventes son sumas hechas en el sitio: una a medias estira el modelo. La
  comprobación de 03.93 miraba 0x10 (`J3DMdlDataFlag_ConcatView`); el nombre está cambiado respecto al de
  `J3DShapeFactory.cpp`, donde ConcatView es 0x20.
- MODELS ON TWO CORES compara algunos paquetes dibujándolos dos veces; con las poses cambiando debajo
  encontró diferencias y se apagó solo (`models=0` en `vita-threads-cpu` desde el primer tramo ON).
- El painter tardaba 30-33 ms con ~22 de CPU (19,4 en el hilo del juego): sin ese ayudante, y compartiendo
  los núcleos 2 y 3 con el audio y el hilo de render.

## 03.94 — DRAW OVERLAP: el painter dibuja una copia de las poses

- `J3DModel` tiene punteros a las matrices que lee el painter (`getPaintAnmMtx`). Al final del draw pass se
  copian huesos y envolventes de todos los modelos con `viewCalc`; al acabar el painter vuelven a apuntar a
  las vivas, antes de que se pueda borrar ningún modelo. Si no caben (8.192 matrices), esa imagen no solapa.
- Painter en el núcleo 3 solo y con más prioridad que audio y render, que tienen el 2.
- MODELS ON TWO CORES: si su comprobación falla, se apaga hasta el siguiente arranque sin tocar la opción
  guardada. Clave nueva `model_recorder2`, porque la 03.93 pudo guardar OFF.
- Log: `vita-overlap-poses` (modelos, matrices, us, y `checked`/`wrong` de esa comprobación).

03.94 medida (23 dic, 100 %), sin crashes ni `vita-overlap-stall`:

| | OFF | ON |
|---|---|---|
| Punto 2 | 20,4-20,9 fps | 22,0-22,7 |
| Punto 4 | 19,8-19,9 | 22,2-22,6 |

- Con ON el hilo del juego baja de 44-46 a ~35 ms de CPU. El painter usa ~18 ms de CPU pero tarda 28-29;
  2,2 son espera al worker y el resto no se sabe. El worker está ocupado 38-39 ms de cada ~44.
- MODELS ON TWO CORES se volvió a apagar: 1 paquete distinto de 5.534, al empezar a moverse.
- Ataque circular en la hierba: 15-17 fps de media y fotogramas de 150-208 ms. El worker espera a la GPU
  (`begin_frame` 11-18 ms de media, 0,1 en reposo). Las partículas suben de ~33 a ~214 quads de media.

## 03.95 — Medir la hierba cortada y las esperas del painter

- `vita-particle-census` (`vita_particle_census.cpp`): superficie de pantalla que cubren las partículas,
  media y fotograma peor, con los efectos (id de `dPa_name`) que más cubren.
- `vita-overlap-painter-us`: por fase del painter, tiempo de reloj y de CPU, uno de cada cuatro fotogramas.
- Las esperas entre hilos giran hasta ~1,5 ms antes de dormir (antes dormían cada 4.096 vueltas), solo con
  el reparto de núcleos MH3 y el núcleo 3 abierto.
- La copia de poses incluye las marcas de escala de los huesos. Una diferencia de MODELS ON TWO CORES con
  los actores en marcha se cuenta (`wrong`, `where`) pero ya no lo apaga.

03.95 medida (23 dic, DRAW OVERLAP ON): 21,0 fps en los tramos con 384-388 (x0,1 ms) de worker y 19,2 en
los de 422, peor que la 03.94 (22,0-22,7 y 22,2-22,6). Sin crashes; `wrong` = 0.

- El painter tarda 31-34 ms con 21-22 de CPU. La diferencia está en las fases que usan MODELS ON TWO CORES
  (`shadow_image`, `sky`, `opa_bg`, `opa_p`, `opa`), no en partículas. El ayudante podía despertar en el
  núcleo 3, detrás del painter, y el painter lo esperaba allí. Las esperas que giran de la 03.95 lo empeoran.
- Prioridades: la biblioteca pthread crea los hilos con 319 - 160 = 159 y el painter tenía 159 también.
- Hierba: el efecto es `ID_IT_JN_O_KUSA_KEN` (0x03DA), 720 quads en el fotograma peor. Su superficie salió 0
  porque el censo tomaba las esquinas como si ya estuvieran en la vista. 167 y 189 ms en dos fotogramas.

## 03.96 — El ayudante de modelos fuera del núcleo del painter; prueba de la hierba cortada

- Con el painter en su hilo, `tww_models` va solo en el núcleo 2 con prioridad 158; el painter, 157 en el 3.
- Un trabajo que el ayudante no ha empezado se retira en vez de esperarlo (`withdrawn`, por fotograma).
- CUT GRASS TEST: NORMAL, TINY (las hojas a 1/8 de tamaño: mismos quads, casi sin píxeles), HIDDEN.
- El censo de partículas lleva las esquinas a la vista con la matriz de cada efecto.

03.96 medida (23 dic, DRAW OVERLAP ON): 23,6-24,1 fps en los tramos con 390 (x0,1 ms) de worker (03.95:
21,0) y 21,2-21,6 en los de 422-427 (03.95: 19,2). Imagen bien según el usuario; el sonido se cortó alguna vez.

- Painter 25,5 y 28 ms, de ellos ~7-8 esperando a que el worker acabe la imagen anterior: limita el worker,
  con el núcleo 1 parado solo el 5-8 %. `withdrawn` = 0, `wrong` = 0.
- Hierba cortada: con NORMAL, 7 fotogramas de 176-247 ms y 12,4 pantallas de hojas en el peor; con TINY y
  HIDDEN, ninguno. Es relleno, de hojas pegadas a la cámara.
- Dentro de la hierba la GPU sigue alta sin hojas (`begin_frame` 16-20 ms de media con HIDDEN).

## 03.97 — Audio primero; hojas sobre la cámara

- Los hilos de la biblioteca pthread van a 159. JAudio (`os2`) y el DSP pasan a 155 y el reloj del DMA a 154,
  por delante del painter (157) y de `tww_models` (158).
- `vita-audio`: pasos del reloj con más de 5 ms de hueco, el mayor, y veces que la salida se quedó sin nada.
- HIDE LEAVES ON CAMERA (ON): una hoja de hierba cortada que por sí sola cubre más de 1/10 de pantalla no se
  dibuja. `vita-particle-census`: `hidden` y `hidden_screens_x100`. Se quita CUT GRASS TEST.

## 03.98 — Sonido entrecortado, cuadros nativos ligeros y hojas cortadas

Log de la 03.97 (DRAW OVERLAP ON): punto 2 a 23,2-23,8 fps y punto 4 a 22,0-22,4. El sonido seguía
entrecortándose y las hojas cortadas seguían dando cuadros de 150-250 ms.

**Corrección a la 03.97:** aquella sección dice que el hilo del DSP pasó a prioridad 155. No fue así:
siguió a 159, por detrás del pintor y del ayudante de modelos. Lo hace la 03.98.

**Sonido (SOUND BUFFER: 40 MS / 80 MS / OFF; 40 MS por defecto).** El log no podía ver los cortes:
`dry=0` solo contaba la cola vacía del todo. SDL toma 1024 muestras (32 ms) de una vez y rellena con
silencio lo que falta. Además, el reloj de la DMA se retrasaba hasta 19 ms y luego lanzaba varios
finales de bloque seguidos; si JAudio no había contestado al primero, sonaba otra vez un bloque viejo.
Ahora:
- se mantienen 40 (u 80) ms de sonido preparados, además del bloque del dispositivo;
- un final de bloque espera a que JAudio haya contestado al anterior y a que el DSP tenga su trama
  (60 ms como mucho).

Simulado en el PC con retrasos parecidos: sin el colchón hay cortes y bloques repetidos; con él,
ninguno. El sonido sale unas decenas de ms más tarde. Log: `vita-audio-cuts` (`cuts`, `stale` y
`dsp_late` son los fallos que se oyen; se cuentan también con OFF).

**LIGHT QUADS (ON).** Todos los cuadros nativos (HUD, partículas, clima) pasaban por un programa de GPU
que lee dos texturas y resuelve cualquier comparación alfa de GX en cada píxel. Los de una textura, sin
prueba alfa o con una que sea un intervalo, usan dos programas cortos (una lectura y una mezcla). Si
no compilan, se sigue con el de antes. Log: `vita-light-quads`.

**CUT GRASS LEAVES (LIMITED / FULL / TINY / HIDDEN)**, en lugar de HIDE LEAVES ON CAMERA. LIMITED (por
defecto) oculta las que cubren más de un 10 % de la pantalla y encoge todas cuando juntas pasarían de
una pantalla de superficie.

Sin probar en consola. Parches: `switchwaker-0398-sound-leaves.patch`, `mh3-aurora-0398-light-quads.patch`.

## 03.98 probada (23 dic) — hierba y sonido

- **LIGHT QUADS**, ataques circulares con CUT GRASS LEAVES en FULL: con OFF, 6 fotogramas de 153-207 ms
  (pico de 8,5 pantallas de partículas) y 17,5 fps de media en 10 s; con ON, el más largo de 75 ms con picos
  de 10 a 13,8 pantallas, y 24,3-26,0 fps.
- **Sonido**: `cuts`, `stale`, `dsp_late` y `forced` a 0 en todas las ventanas de juego con SOUND BUFFER 40 MS
  (un corte en el arranque). El reloj de la DMA ya no pasa de ~6-7 ms en las ventanas miradas. No se probó OFF.
- Zonas lentas: 22,6-23,3 y 20,7-21,7 fps. LIGHT QUADS no cambia nada ahí: limita el worker (~41 ms) y el
  hilo del juego va casi igual (~41 ms de CPU).

## 03.99 — SKIP OFF-SCREEN SHAPES

El juego descarta los modelos que la cámara no ve, pero no las formas sueltas de uno que ve en parte
(la isla, una casa). Cada una costaba al worker pipeline, texturas, uniformes y dibujo. Al preparar una
forma se guarda la caja de sus vértices (una por matriz) y el worker no la dibuja si todas quedan más
allá del mismo lado de la vista, tomada un 5 % más ancha. Solo formas con vértices fijos ya preparados.
Comprobado en el PC con 300.000 cajas al azar: ninguna visible descartada.
Log: `vita-offscreen-shapes` (probadas y saltadas por fotograma).

CUT GRASS LEAVES pasa a FULL por defecto (clave nueva en los ajustes).

Sin probar en consola. Parche: `mh3-aurora-0399-offscreen-shapes.patch`.

## 03.99 probada (23 dic) — casi no ahorra

SKIP OFF-SCREEN SHAPES se salta 37 y 41 formas de ~360 por fotograma, casi todas de `opa_bg`, que eran
baratas: el worker baja 0,3-0,5 ms en esa fase y los fps no cambian (22,5-22,7 con ON y 22,4-23,0 con OFF en
un punto; 22,3-22,9 y 22,0-22,5 en el otro). A la vista, bien. Se deja en ON.

El tiempo está en las formas que sí se ven: `opa` ~15 ms (44 dibujos GX y ~210 nativos) y `opa_p` ~6,8 (86).

El menú de elegir partida va a 30 fps desde la 03.98 (antes ~20); encaja con LIGHT QUADS, el único cambio
de GPU de esa versión, pero no se ha medido con la opción en OFF.

## 04.00 — WORKER SAMPLES (LOG)

CPU PROFILE lee el reloj varias veces por dibujo (0,7 us cada vez) y baja el juego a ~18 fps, así que no dice
bien qué cuesta. Ahora el worker y el hilo del juego apuntan en una variable qué están haciendo (unas pocas
instrucciones) y otro hilo la mira ~1000 veces por segundo. Es tiempo real: quien espera, cuenta donde está.
- `vita-samples-worker-0.01ms` (centésimas de ms por fotograma): `all`, `opa_p`, `opa`, `shadow` y `2d`.
- `vita-samples-game-0.01ms`: nombre de proceso en hexadecimal (0x1000 en su dibujo); 2001 painter, 2002 altas y
  bajas, 2003 pasada de ejecución, 2004 espera al painter, 2005 pasada de dibujo, 2006 cierre, 0 fuera de ahí.

Las marcas de las funciones más usadas no tienen destructor: con él cambiaba su grafo y perdían el perfil PGO.
Es una versión para medir, no debería cambiar los fps. Sin probar en consola.
Parches: `mh3-aurora-0400-worker-samples.patch`, `switchwaker-0400-game-samples.patch`.

## 04.00 probada (23 dic) — dónde se va el tiempo

WORKER SAMPLES no cuesta fps (22,2-22,5 con ON y con OFF). En los puntos de prueba, por fotograma (~44,5 ms):

- **Hilo del juego:** 14-14,5 ms en `2003` (pasada de ejecución fuera de los procesos). Es espera: 4,4 ms a que
  el painter salga del cielo y 9,2-10 a que termine, antes de la cámara y el HUD. La espera gira, así que
  `game_run` la contaba como trabajo. El painter tarda 28 ms de reloj y solo corre ~17.
- **Worker** (ms): uniformes 4,1; listas de material 3,7; despacho 3,2; XF 2,9; grupos de texturas 2,7;
  inmediatos 2,7; formas preparadas 2,5; cuadros 2,1 + 1,2; BP 1,7; matrices nativas 1,7; arrays 1,6; dibujo
  1,4; texturas 1,4; pipeline 2,5 en total. Parado 3,8-5.

## 04.01 — AUDIO OFF PAINTER CORE y FAST WORKER STATE

**AUDIO OFF PAINTER CORE** (ON). El painter tiene el núcleo 3 para él, pero los hilos del sonido van antes y
corrían en el 2 y el 3: cada vez que uno caía en el 3, el painter se paraba y el juego lo esperaba. Mientras
el painter dibuja, el sonido usa el 2 y el 0 (donde al juego le sobra ese tiempo); luego, el 2 y el 3.

**FAST WORKER STATE** (ON):
- los uniformes se montan en memoria con caché y se copian de una vez a la de la GPU; un bloque igual al
  anterior se reutiliza (salvo los de tabla de colores);
- las listas de material se recorren por tramos y los valores BP se leen de su lista compacta;
- una luz igual a la cargada no se vuelve a leer, y solo se normalizan las que cambian (antes, las ocho);
- matrices XF de cuatro en cuatro floats;
- los dueños de memoria de cada dibujo se recuerdan en vez de buscarlos entre cientos.

Log: `vita-0401` y `vita-samples-*`. Sin probar en consola. Parche: `mh3-aurora-0401-fast-state.patch`.

## 04.01 probada (23 dic) — el reparto gana, los uniformes no

- **AUDIO OFF PAINTER CORE**: ON 22,2-22,5 fps, OFF 20,8-21,7. El painter baja de ~30 a ~26,5 ms de reloj y
  la espera del juego (`2003`) de ~16-17,5 a ~8,5-9,5. Sonido sin cortes en el log.
- **FAST WORKER STATE**: ON es algo peor (22,2-22,5 contra 22,5-22,7 en un punto; 21,1-21,5 contra 21,4-21,7 en
  el otro). Montar los uniformes en memoria con caché cuesta más: 5,3-6,3 ms contra 4,1-4,7. Las listas de
  material, igual (~3,8). Luces, matrices y dueños de memoria ganan unas décimas.
- Ahora limita el worker: 41-44 ms de trabajo y ~2-2,5 parado.

## 04.02 — REMEMBER MATERIAL LISTS y REMEMBER PIPELINES

Fuera los uniformes en caché y el recorrido por tramos de la 04.01; FAST WORKER STATE conserva lo demás.

Lo que guardan los registros BP se resume en un número de 64 bits que cada cambio actualiza.
- **REMEMBER MATERIAL LISTS** (ON): qué escrituras de una lista cambian algo depende de la lista y de los
  registros de antes, y las dos cosas se repiten cada fotograma. Se guarda la lista corta y no se leen las
  demás (unas 12.000 de 21.000 por fotograma). Los colores, que cambian con la hora, no cuentan en el número y
  van siempre. Comprobado en el PC con 80.000 listas al azar: mismos registros y mismo orden.
- **REMEMBER PIPELINES** (ON): el pipeline se busca con ese número y unas pocas palabras más, sin rellenar y
  comparar la configuración entera (~2,5 ms). Se comprueba por el camino largo 4096 veces y luego una de cada
  128; si difiere, se apaga sola (`wrong`).

Log: `vita-memos`. Sin probar en consola. Parche: `mh3-aurora-0402-memos.patch`.

## 04.02 probada (23 dic) — STUDY TOUR completo y cierre después

- **REMEMBER PIPELINES**: +0,7-1 fps (23,1-23,7 contra 22,1-22,7; 21,3-21,6 contra 20,3). `wrong` = 0.
- **REMEMBER MATERIAL LISTS**: sin ganancia. Deja fuera ~190 escrituras por fotograma, no las ~12.000 que se
  estimaron: casi todas las repetidas llegan por otro camino. OFF por defecto desde la 04.03.
- **GPU TIMING**, segundo punto: 46,7-47,0 ms por imagen (56,3 en la 03.91). Infla el total.
- STUDY TOUR, fps medios de las ventanas `base`, contra la 03.06:

| Zona | 03.06 | 04.02 |
|---|---|---|
| Isla Initia (llegada) | — | 29,6 |
| Isla Taura | 20,9 | 25,9 |
| Isla del Dragón | 15,1 | 19,0 |
| Bosque Prohibido (isla) | 15,8 | 27,4 |
| Fortaleza Maldita (mar) | 17,2 | 23,0 |
| Bosque Kolog | 13,3 | 23,8 |
| Cueva del Dragón | 20,9 | 29,5 |
| Bosque Prohibido | 18,8 | 28,9 |
| Torre de los Dioses | 16,3 | 27,1 |
| Fortaleza Maldita | 15,2 | 29,6 |
| Castillo de Hyrule | 17,6 | 23,2 |
| Templo de la Tierra | 28,6 | 29,7 |
| Templo del Viento | 17,4 | 29,4 |
| Torre de Ganon | 28,9 | 29,0 |

  Isla del Dragón, la del Bosque y parte de la Fortaleza se midieron con un evento en marcha, que apaga
  DRAW OVERLAP (`alone` = evento). El tour mide quieto en el punto de llegada.

**Cierre** (pasado el tour, en GanonE): memoria agotada, `encode_frame_snapshot` escribió en un puntero nulo. El
compilador de shaders falló con `e7887ac7f5df65c8_v` (GX Shader 37fb1e99) al llegar justo a su tope de 23,7 MB y
se los quedó: el montón pasó de 49 a 76 MB y acabó en 94,4 de 98,3.

## 04.03 — Memoria del compilador de shaders

- Tras un error fatal, el compilador ya no se usa más en esa partida: ahora devuelve todo lo que tenía.
- Su bloque propio no se creaba nunca (pedía 32 + 12 MB libres y hay 43): ahora prueba también de 30 a 16 MB. Y
  deja al juego 14 MB del montón en vez de 24. Pasa de ~24 a ~65 MB.
- `failed403.txt`: los programas que se dieron por perdidos con poca memoria tienen otra oportunidad, sin
  simplificar. Uno puede ser el del enemigo que no se dibuja, sin confirmar.

Log: `vita-shader-compiler-memory`, `vita-shader-compiler-released`, `vita-shader-failed`. Sin probar en consola.
Parche: `mh3-aurora-0403-compiler-memory.patch`.

## 04.04 — El caballero esqueleto del Templo del Viento (Stalfos)

Log probado con la 04.02 (no la 04.03), en `kaze` sala 0: `St.arc` tiene 26 modelos y 30 formas, todas con camino
nativo. Aun así:
1. al crear cada material se mandaba compilar también su programa GX, que en esos dibujos solo es el suplente;
2. `b5b667c908302a28_v` (GX Shader b5f29001, 16 KB de Cg) agotó la memoria del compilador (32 + 29 MB) en 15 s;
3. con el compilador roto, diez programas que esperaban detrás se quedaron sin compilar. Los dibujos nativos
   sin programa (~800 por ventana de 10 s, `shader_gx`) no se veían: medio esqueleto.

Ahora:
- un programa GX, al crearse, solo se busca en las cachés; se compila si un dibujo lo necesita de verdad;
- mientras el nativo se compila, el GX hace de suplente solo si ya estaba compilado;
- los de vértices GX van al final de la cola.

Incluye lo de la 04.03 (más memoria para el compilador y devolución si falla). Sin probar en consola.
Parche: `mh3-aurora-0404-native-before-gx.patch`.

## 04.05 — Humo y filtro de profundidad nativos

04.04 probada: el Stalfos sale entero y no queda ningún `vita-shader-failed` ni `vita-shader-deferred`.

Intro de Molgera (`kazeB`, 7,5-12 fps): espera a la GPU 47-100 ms por imagen, con el worker en 19-24. En esas
ventanas hay 200-550 partículas de humo por imagen (`dPa_smokePcallBack`, fase `particle_toon`), grandes y
translúcidas, con un programa GX de tres etapas TEV y dos texturas. Sin humo, la misma sala va a 29,6 fps.

- **NATIVE SMOKE**: programa propio de dos lecturas y una mezcla, `lerp(C0*K1, K0*K1, rampa * sprite)`. La luz se
  calcula por vértice en el worker. Las partículas se juntan en un dibujo aunque cambien de color.
- **NATIVE DEPTH FILTER**: el cuadro a pantalla completa de `drawDepth` (desenfoque; el gris del Hyrule congelado)
  llevaba tres etapas con comparación y `discard`. Ahora dos lecturas. Hyrule exterior esperaba 15-19 ms a la GPU
  con él, y `kenroom` 19-34; cuánto es suyo no se sabe hasta probarlo.
- Si el estado no es exactamente ese, o el programa no se puede crear, dibuja el GX de siempre.

Log: `vita-native-smoke` (partículas y dibujos por imagen, las que siguen en GX y por qué). Sin probar en consola.
Parche: `mh3-aurora-0405-native-smoke.patch`.

### 04.05 probada (23 dic)

- Isla Initia: 23,4-23,7 y 22,8-23,8 fps. Worker 39,6-40,8 ms; painter 22,9-24,4.
- Intro de Molgera: igual (7,8-12 fps, espera a la GPU 46-94 ms). Por cada partícula de humo hay dos dibujos: el de color
  ya es nativo, y otro sigue por GX (`gx` = `particles`, `why` 2: otro número de etapas TEV; puede ser la pasada de
  profundidad, `isZDraw`, sin confirmar). Aplazado a petición del usuario.
- Hyrule exterior: NATIVE DEPTH FILTER sin efecto claro (25,8-27,3 con ON, 25,2-25,9 con OFF; sitios distintos).

## 04.05-pgo — cuarta versión de entrenamiento PGO

Código de la 04.05 con contadores. En el log, `vita-build-04.05-pgo`. Escribe `ux0:data/tww/pgo-0405-N.stream`.
Es solo para entrenar: va más lenta. Si CMake reconfigura `build-vita-gxm-pgogen`, quitar la segunda regla de `libz.a`.

## 04.06 — Perfil PGO nuevo y fotos de la cámara luminográfica

**PGO.** Entrenado con la 04.05-pgo (`vita/pgo/pgo-0405-1..3.stream`): todas las zonas del teletransporte menos Puppet
Ganon y Ganondorf, el mar, Isla del Bosque. Fusionado con el perfil anterior por `merge_pgo.py`. Juego: 14.045 funciones entrenadas y
536 solo en el perfil viejo; Aurora: 3.458 y 18. `command_processor.cpp`, `common.cpp` y `renderer.cpp`: 0 funciones
sin perfil o que no cuadran (en la 04.05, 24 solo en el primero). El perfil anterior queda en `pgo-data-0392` en la máquina.

**PICTO BOX PHOTOS** (ON). Las fotos salían grises y sin reconocer a nadie.
- La copia del EFB se lee de la GPU al acabar su fotograma (`aurora_vita_read_copy`, `vita_photo.cpp`) y se escribe como
  la lee `encode_s3tc` (I8 o RGB565).
- El motivo: el juego dibuja cada personaje con su número en el alfa (`GXSetDstAlpha`) y mira qué número hay en cada
  punto. GXM no sabe mezclar un alfa constante y esos dibujos no escribían nada. Ahora el número sale como alfa del TEV.

Log: `vita-photo picture` (formato, fallo, luma), `vita-photo judged` (personajes registrados y vistos, con
`foto:píxeles/proporción`, y el resultado) y `readback_us`. Sin probar en consola.
Parches: `mh3-aurora-0406-read-copy.patch` y `switchwaker-0406-photo-numbers.patch`.

### 04.06 probada (23 dic, logs a047dee1 y ed661676)

- Perfil PGO nuevo: sin ganancia apreciable. Puntos 2 y 4: 23,5-24,1 y 22,8-23,2 fps (04.05: 23,4-23,7 y 22,8-23,8); worker 38,6-39,2 y
  39,7-40,3 ms.
- Punto nuevo, camino del bosque: 21,0-21,3 fps (worker 43,3-43,9, painter 26,6-27,5). Se dibujan los vecinos del
  pueblo (NPC_YM1, YM2, YW1, BM1, OB1, KO1, KO2, P1, P2, ZL1), que están en el encuadre aunque un monte los tape. En las ventanas
  buenas del mismo camino (28,9 fps) casi ninguno.
- Fotos: la imagen se lee bien, pero nadie reconocido en 5 fotos con 1 a 15 personajes registrados. Los números no llegan a la
  copia del alfa; la causa exacta no se ha encontrado.

## 04.07 — Actores tapados, fotos por profundidad y truco aparte

- **HIDE ACTORS BEHIND SCENERY** (ON, `vita_hidden.cpp`): no se dibuja un actor si ninguno de diez puntos de su caja se ve
  desde la cámara, según las colisiones fijas del juego (`dBgS_CamLinChk`). Su lógica sigue. Dos pruebas fallidas para ocultar y una
  buena para mostrar. Nunca Link, enemigos, a menos de 500 unidades, cajas de más de 600, en eventos ni tras un salto de cámara.
  Log: `vita-hidden-actors` (ocultos, rayos y µs por imagen, y qué procesos).
- **PICTO BOX PHOTOS**: se lee la profundidad (Z24X8) de la zona del obturador y los cilindros de `dSnap_Obj` se dibujan por
  CPU encima, con su número (`vita_snap_raster.hpp`). No depende del alfa. El rasterizador está probado en la máquina con un
  cilindro solo, tapado y con un cuerpo dentro. Log: `vita-photo judged`, con los motivos de la historia aunque no se vean.
- Trucos: FULL INVENTORY ya no activa el evento 2D01. Lo hace **PUPPET GANON AND GANONDORF FLAG**; al apagarlo, lo quita.

Sin probar en consola. Parches: `mh3-aurora-0407-depth-copy.patch`, `switchwaker-0407-hidden-photo-cheats.patch`.

### 04.07 probada (23 dic, logs dfc7e593 y ee5ba6ce)

- Fotos: la del buzón, aceptada por el personaje del encargo (motivo 01: 4.076 píxeles, proporción 0,99). La primera lectura tardó 2,6 s, porque
  compila el programa de la copia de profundidad; la siguiente, 84 ms.
- Camino del bosque, HIDE ACTORS BEHIND SCENERY ON / OFF: 21,9-22,0 / 20,6-20,9 fps. Worker 25,3-26,3 / 44,4-44,7 ms, painter
  18,3-19,0 / 27,9-28,3 y 209 / 527 dibujos de actores, con 30 ocultos. Pero las ~100 líneas de colisión por imagen costaban 9 ms en
  el hilo del juego, que pasó a ser el límite. En Taura, 16-20 ocultos y 6,4-8 ms.
- Punto 2, 24,6-24,8 fps; punto 4, 22,7-23,3 (5 ocultos, 2,4 ms de líneas).
- Taura: el hilo del juego espera ~10 ms por imagen al painter por el barco (`vita-overlap-processes a7:5`): su cuerpo se deforma por CPU.

## 04.08 — Líneas recordadas y el barco sin esperar

- **HIDE ACTORS BEHIND SCENERY**: se recuerda el triángulo que tapó cada línea y se comprueba antes de pedir otra. Como mucho 6 líneas de
  colisión por imagen. Los ocultos se miran en todas las imágenes. La cuenta del triángulo, comprobada en la máquina con 200.000 casos.
- **DEFER SKINNED VERTICES** (ON): los vértices de un modelo con `J3DSkinDeform` simple (el cuerpo del barco) se hacen cuando el painter
  acaba, en vez de esperarlo a mitad del execute. `dBgWDeform`, que también es colisión, sigue esperando.
  Log: `vita-overlap-deferred` (modelos y µs por imagen).

Sin probar en consola. Parche: `switchwaker-0408-defer-skinned.patch`.

### Jefes con la 04.07 (23 dic, log 3daec90b, todos menos Puppet Ganon y Ganondorf)

| Jefe | En combate | Qué limita |
|---|---|---|
| Gohma (`M_DragB`) | 20-25 fps; 7-14 en escenas | Espera de Link 16-24 ms; en escenas, GPU 30-104 ms |
| Kalle Demos (`kinBOSS`) | 19-23 | Espera de Link 18-23 ms |
| Gohdan (`SirenB`) | 27,5-29,7 | - |
| Jalhalla (`M_DaiB`) | 22,7-29,5 | Espera de Link 9-15 ms |
| Molgera (`kazeB`) | 21,5-24; 7-15 en escenas | Espera de Link 12-16 ms y actor `dc` 13 ms; en escenas, GPU 23-114 ms |

- Espera de Link: el escudo espejo lleva un `J3DSkinDeform` simple, como el barco. DEFER SKINNED VERTICES (04.08) debería quitarla.
- Los bichos de Molgera y el gancho no salían: `d72144cea10187e4_v`, en Jalhalla, agotó la memoria del compilador de shaders
  (32 MB de bloque y 20,8 del heap) y nada más compiló hasta reiniciar.
- GPU en las escenas: con el desenfoque de movimiento encendido, LOW-RES MIST no se aplicaba, y los ~100 sprites de niebla se dibujaban a
  tamaño completo. Coincide en todas las ventanas de Gohma y Molgera: 100 sprites por imagen y 55-114 ms de GPU con desenfoque; 200 (dos
  pasadas pequeñas) y ~0 de espera sin él. Es el mismo coste que la 02.46 midió en la Caverna del Dragón (~75 ms). No era el humo.

## 04.09 — Niebla con desenfoque y memoria del compilador

- **LOW-RES MIST WITH BLUR** (ON): la niebla a baja resolución también con el desenfoque. Se excluía por el alfa del EFB, que el
  desenfoque no lee: mezcla una copia RGB565 con una tasa constante. Log: `vita-mist`.
- **SHADER COMPILER RESERVE** (ON): cuando el bloque se llena, el compilador usa hasta 24 MB de memoria contigua (`phycont`, 26 MB libres en
  todos los logs) antes de tocar el heap del juego, y los devuelve al acabar. Si entre todo no llega a 54 MB, un programa de vértices GX grande se
  aplaza 20 s sin contar como fallo. Log: `reserve_peak_kb`, `vita-shader-postponed`.

Sin probar en consola. Parches: `mh3-aurora-0409-compiler-reserve.patch`, `switchwaker-0409-mist-blur.patch`.

### 04.09 probada (23 dic, log 4ff7c78d: Initia, Gohma, Jalhalla y Molgera)

- Shaders: 17 compilados, ninguno fallido ni aplazado. `9124166cd0724d15_v` pidió 27,7 MB además del bloque (24,3 de la reserva y 3,4 del
  heap, con tope de 24,1): sin la reserva habría roto el compilador.
- Intro y escenas de Molgera: 24-28,5 fps (antes 7,7-11), espera de GPU 2-10 ms (55-114). Confirmado por el usuario.
- La espera de Link por el escudo (`a9:5`) ya no aparece.
- Jalhalla 28-29,7 fps. Gohma 22,8-29. Molgera en combate 19-26: juego 33 ms, worker 35 y painter 31, con 322 dibujos de humo por imagen
  (`particle_toon`: painter 9,7 ms, worker 10,5). La mitad iba por GX: es la pasada de profundidad (`JPADraw::zDraw`), de una etapa TEV.
- Final de Gohma: 14-17,6 fps con 40 ms de espera de GPU, sin niebla con desenfoque. Causa sin mirar.
- Initia: 24-25 en los puntos lentos, 28 en el resto. Con las dos colas a ~37 (worker) y ~33 ms (juego).
- Medli en Jalhalla y Makar en Molgera durante el combate: solo por FULL INVENTORY. El juego los crea si Link ya tiene la Espada Maestra de
  nivel 2 o 3, que se dan tras esos jefes.

## 04.10 — Estado guardado, menú corto y humo

- **SAVE STATE** (`vita_state.cpp`, ON): cruceta arriba + R guarda, abajo + L carga (`ux0:data/tww/state.bin`, el anterior en `state.bak`).
  Guarda `dSv_info_c` entero, zonas de las salas, escenario, sala y posición de Link y del barco; carga con el cambio de escenario del juego
  y el punto -3, el de la Song of Passing. No es una copia de la memoria: los enemigos de un combate a medias vuelven a empezar.
  Se niega en eventos, menús, minijuegos o sin vida. Log: `vita-state`.
- **Menú**: SHOW FPS, RESOLUTION, SCREEN y ADVANCED SETTINGS, con todo lo demás en orden alfabético.
- Ajustes: el fichero se leía con 2.048 bytes y ya ocupaba más; los últimos volvían a su valor por defecto en cada arranque.
- **NATIVE SMOKE**: también la pasada de profundidad, y los seis vértices del abanico se escriben de una vez.
- Medli y Makar no salen en las salas de Jalhalla y Molgera hasta vencer al jefe.

Sin probar en consola. Parches: `mh3-aurora-0410-smoke-depth.patch`, `switchwaker-0410-state-npc-smoke.patch`.

### 04.10 probada (23 dic, log a4e75cf8 y volcado)

- Dragon Roost, sala de lava: 24,3-25,4 fps; GPU 8 ms de espera, juego 28,8, worker 31 (66 cuerdas por GX, `mDoExt_3DlineMat1_c`, ~8 ms).
  Sala 1: 29-29,7. Al pasar de una a otra, un parón de 182 ms mientras cargan las salas vecinas.
- Molgera: escenas 24-29,5; combate 15-27 con 1.000-1.765 abanicos de humo por imagen, ya todos nativos (`gx=0`). Por abanico, el painter pasa
  de ~28 a 8,4 µs; el worker, ~20 µs.
- Hyrule: exterior 28-29; interior (`Hyroom`) 27-29,8; `kenroom` 29,5 y, con las llamas, 14-19,8.
- Llamas de `kenroom`: 831 partículas con textura indirecta por imagen, un dibujo cada una por GX; 8,4 pantallas de relleno. GPU 28-31 ms de
  espera, worker 11 ms. Salen por tener la Trifuerza completa (capa 4 del escenario), que deja FULL INVENTORY en la partida.
- Cierre en Puppet Ganon: `daPy_lk_c::draw`, material sin animador. Estaba montado `LkD00.arc` y no `LkD01.arc` (evento 2D01 sin activar). La
  animación pedida no era un btp, pero ya se había leído encima del búfer de la que estaba en uso.

## 04.11 — Fuego nativo, humo por tandas y escenas de Ganon

- **NATIVE FIRE** (ON): las partículas con una etapa indirecta se juntan en un dibujo, con un programa de dos lecturas (`0e_v`, `10_f`). Las
  coordenadas y la matriz van en el vértice, como medias precisiones. Conversión comprobada en la máquina con 4 millones de valores.
  Log: `vita-native-fire`.
- **NATIVE SMOKE**: los abanicos seguidos (hasta 32) comparten las comprobaciones de estado y salen en una llamada.
- Escenas de Ganon: `GanonA`-`GanonM` y `GTower` montan siempre `LkD01.arc`, sin tocar la partida. Las animaciones de cara se leen aparte y
  solo se copian si son del tipo pedido.
- Log: `vita-gx-tev`, el estado de los dibujos inmediatos que siguen por GX, para pasar las cuerdas a nativo.

Sin probar en consola. Parches: `mh3-aurora-0411-native-fire.patch`, `switchwaker-0411-ganon-scenes.patch`.

### 04.11 probada (23 dic, log c3d88430): el castillo con enemigos

- No es una regresión de la 04.11: mismos ajustes, NATIVE FIRE sin usarse (0 partículas). En la 04.10 la partida tenía la Trifuerza
  completa y `Hyroom` salía sin enemigos; esta vez se cargan `Mo2` (Moblins), `Tn` (Darknuts), `Tkwn` y `Spear`. Las 04.02-04.05 ya daban 14-19 fps así.
- Con enemigos: 18,5-20,7 fps; evento 19-25. Worker 45-50 ms, juego 37-42, painter 30-36, GPU sin esperas.
- La crin de los Moblins son 96 tiras (`mDoExt_3DlineMat0_c`), 16 por cada uno: ~16 ms de worker (6,9 en iluminar 3.468 vértices, la mitad
  repetidos), más el painter y 96 rayos de colisión.

## 04.12 — Tiras nativas

- **NATIVE LINES** (ON): cada tira viaja con sus posiciones y el worker lee, ilumina y aplica la niebla una vez por vértice. También la usan
  las cuerdas de Puppet Ganon. Log: `vita-native-lines`.
- Luces: se saltan las negras y las que quedan detrás de la superficie, que sumaban cero. Mismo resultado.
- Juego: `update` de las tiras con flotantes sueltos (100.000 casos comparados, diferencia máxima 1e-5) y los pelos del Moblin sin
  arcotangentes ni matrices; un rayo de suelo por cada cuatro pelos.

Sin probar en consola. Parches: `mh3-aurora-0412-native-lines.patch`, `switchwaker-0412-native-lines.patch`.

## 04.13: la pantalla negra de Puppet Ganon y grupos de líneas

Log f0ad4366 (04.12), castillo con enemigos y Puppet Ganon:

- **Pantalla negra**. En la pelea el decodificador encuentra un dibujo de quads de 65532 vértices, dos veces
  seguidas (`truncated draw cmd=0x80`). Es el rastro del bumerán (`numTrailSegments * 4 + 4`) con el contador
  en -2: con DRAW OVERLAP se pinta mientras `procWait` ya le resta 5 para la imagen siguiente. El
  decodificador tiraba el resto del lote (hasta 214 KB) con las marcas de sus tareas, las tareas se quedaban en la cola
  y desde ahí cada marca ejecutaba la de otra anterior: 135 dibujos por imagen de la escena iban al destino de
  256x256 de la sombra. Seguía así al cambiar de zona.
  - `d_a_boomerang.cpp` y el rastro de la espada (`daPy_swBlur_c`) se pintan de una copia hecha en `_draw`.
  - `fifo.cpp`: cada tarea sabe dónde quedó su marca; las que falten al acabar un lote se ejecutan entonces
    (`overdue_tasks` en `vita-native-lines`, aviso `vita-overdue-task`).
- **LINE GROUPS** (`aurora_vita_line_groups`): NATIVE LINES costaba 96 us por tira, 13,7 ms de worker por
  imagen con 141 tiras (Hyroom, Moblins congelados). Estado y luces una vez por grupo, TEV por
  valor de canal guardado, y cada vértice proyectado una vez. Log: `line_groups`, `groups`, `fits`.

Sin probar en consola.

## 04.14: el reflejo de Puppet Ganon, una vez por pieza

Log 77c3b7c3 (04.13): las tres formas de Puppet Ganon y Ganondorf completos, `overdue_tasks=0`.

- El grupo `sky` de la primera forma es su reflejo en el agua (`mDoExt_J3DModelPacketS`). El buffer de dibujo
  encadena las piezas con el mismo material y el bucle sigue la cadena desde cada pieza: n * (n + 1) / 2
  dibujos. Hasta 396 por imagen (~115.000 vértices), 20 ms de worker y 64-73 ms de espera a la GPU en los
  tramos de 8-9 fps. **REFLECTIONS ONCE** (`tww_vita_reflect_once`): cada pieza dibuja solo su forma. Log
  `vita-reflections` (`drawn`, `left_out`).
- LINE GROUPS: ~3,3 us por vértice (4,8 en la 04.12), en tiras de 10 vértices. Falta medirlo en el castillo.

Sin probar en consola.

## 04.15: los vídeos con dos núcleos y en tiempo real

Log 497a735b (04.14), partida nueva:

- Vídeos (Abril, barril, torre): 17,5-25 fps en los tramos malos con el hilo del juego a 40-54 ms, el worker a 24-36 y sin espera a la
  GPU. El juego dibujaba (15-21 ms) y calculaba en el mismo hilo, porque la 03.93 dejó fuera los eventos.
  **DRAW OVERLAP IN EVENTS** (`tww_vita_overlap_events`): los solapa como el resto.
- Sincronía. `dDemo_manager_c::update` descartaba las pausas de más de 250 ms y lo que no cabía en 4 fotogramas: el desfase quedaba para el
  resto de la escena. Ahora recupera hasta 3 s. Y **EVENTS IN REAL TIME** (`tww_vita_event_realtime`): en un evento (modo
  DEMO) que debe un fotograma entero, `fpcM_Management` calcula uno más sin dibujar (como mucho uno por imagen).
- Fuego (`sea/11`, `kenroom`): ~825 llamas y ~370 dibujos, NATIVE FIRE con `gx=0`. En la historia tapan 18 pantallas enteras por
  imagen (GPU, 20 ms de espera); en el castillo 5 (worker, 34-41 ms). **SORT ADDITIVE PARTICLES**: los emisores aditivos dibujan
  sus partículas agrupadas por textura.
- `GTower` con GPU TIMING: niebla a 240x135, unos 13 ms (~190 cuadros); escena principal 29-35 ms. Los 1.125 cuadros de
  `vita-weather` son lluvia, no niebla (corrige la nota de la 04.13). **FAST MIST**: la niebla en bloques y sin los cuadros de alfa 0.
  **NATIVE RIPPLES**: las ondas del agua, nativas.
- REFLECTIONS ONCE: 404 -> 54 dibujos; dos ventanas de combate a 24,5 y 26 fps (antes 15-24).
- Log: `vita-events` y `vita-particle-sort`.

Sin probar en consola.
