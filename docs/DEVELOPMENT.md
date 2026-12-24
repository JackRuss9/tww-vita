# Development

## The source

| Path | |
|---|---|
| `patches/switchwaker.patch` | changes to the game and to SwitchWaker's PC layer |
| `patches/aurora-gxm.patch` | changes to Aurora and its GXM renderer |
| `patches/aurora-dvd.patch` | the disc service over a CISO |
| `vita/probe/` | this port's own code and the build of the VPK |
| `vita/pgo/` | the compiler profile |
| `vita/tools/` | LiveArea pictures, profiles, reports |
| `scripts/` | [building](BUILDING.md) |

In `vita/probe`:

| File | |
|---|---|
| `vita_game_entry.cpp` | start-up, log, disc check |
| `vita_menu.cpp` | the menus, their settings and the study tour |
| `vita_state.cpp` | save states |
| `vita_overlap.cpp`, `vita_model_recorder.cpp`, `vita_cores.cpp` | the painter thread, models on two cores, core layout |
| `vita_hidden.cpp` | actors behind scenery; many of the log's counters |
| `vita_photo.cpp` | the Picto Box |
| `vita_gxm_frames.cpp`, `vita_samples.cpp`, `vita_prof.cpp` | measurement |
| `vita_card.cpp`, `vita_dvd_platform.cpp`, `vita_pad.cpp` | memory card, disc, buttons |

The first files of the project (`main.c`, `disc.c`, `gpu.c`, `gx_probe.cpp`) are a hardware test that still builds as a
target of its own.

Changes for the Vita in shared code are under `__vita__`. The version is `TWW_VITA_GAME_VERSION` in
`vita/probe/CMakeLists.txt`.

## Rules that have worked

- **Measure on the console before and after.** Several ideas that had to work did not.
- **Every technique has a row in ADVANCED SETTINGS** (`kItems` in `vita_menu.cpp`, in alphabetical order) and a counter in the log.
  One row turns it off without a new build, on somebody else's console.
- **Never less resolution, grass or distance** as a way to go faster.
- **The GX path stays.** A native path takes what it is sure of, says why it left the rest (`why=` in the log), and keeps the
  order.
- Nothing taken from the disc goes into the repository, nor do shader banks or LiveArea pictures.

## The log

`ux0:data/tww/tww.log` gets a block every ten seconds. The lines to start with:

| Line | |
|---|---|
| `tev-location` | stage and room |
| `vita-frames` | frames shown and elapsed time |
| `vita-thread-cpu-0.1ms` | work of the game thread (`game_run`) and of the GX worker (`worker_run`), in tenths of a millisecond a frame |
| `vita-worker-wall-0.1ms` | `begin_frame` is the wait for the GPU |
| `vita-overlap` | frames drawn beside the actors, and why others were not (`alone`: scene, processes, event, menu, scene change, photo, poses) |
| `vita-overlap-processes` | actors that had to wait for the painter |
| `vita-worker-phase-0.1ms` | the worker's time in each part of the picture |
| `vita-samples-game`, `vita-samples-worker` | where each thread is, sampled. In the first, numbers are process ids; 0x1000 is added while drawing |
| `vita-events` | cutscenes: extra steps and how late they were |
| `vita-hitches` | long frames, with the shaders compiled in them |

What limits a place: a thread near the length of the frame, or a high `begin_frame` for the GPU. Then:

- **GPU TIMING** gives the time of each pass (`vita-gpu-scene`).
- **GPU PROFILE AUTO** hides a group of draws at a time.
- **CPU PROFILE** adds detail, and several milliseconds.
- **STUDY TOUR** visits the towns, dungeons and castle by itself. `vita/tools/study_report.py` makes a table of its log.

Compare frame rates only with these four off.

## Crashes

Dumps are `ux0:data/psp2core-*.psp2dmp`. [vita-parse-core](https://github.com/xyzz/vita-parse-core) reads them with the ELF
of the same build, `work/build-game/switchwaker-vita`; keep one for each version you hand out. The log has the load address
of the run in `vita-code-addr`, to turn the addresses in it into lines with `arm-vita-eabi-addr2line`.
