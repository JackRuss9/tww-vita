# The Wind Waker for PS Vita

A native port of *The Legend of Zelda: The Wind Waker* (GameCube) to the PS Vita. It builds
[SwitchWaker](https://github.com/centollOS/SwitchWaker), the PC and Switch port of the game's
[decompilation](https://github.com/zeldaret/tww), over a GXM renderer that comes from the Vita port of
[Monster Hunter Tri](https://github.com/Grarak/mh3-wii). There is no emulator in it.

**No game data is included.** You need your own disc: **USA, revision 0 (`GZLE01`)**.

The game runs from the title to the final fight, at the Vita's full 960x544 resolution, in 16:9 and with sound. Interiors
hold 27-30 fps and most of the outdoors 22-29. A complete playthrough without cheats has not been tested yet. What is left
to do is in the [roadmap](docs/ROADMAP.md).

| | |
|---|---|
| [Settings, cheats and save states](docs/SETTINGS.md) | every option, and how to open the menus |
| [Building](docs/BUILDING.md) | from a clean machine to the VPK |
| [How it reaches its speed](docs/optimizations/README.md) | what was changed, why, and what each change gave |
| [Development](docs/DEVELOPMENT.md) | the source, the log, finding a crash |
| [Roadmap](docs/ROADMAP.md) and [changelog](docs/CHANGELOG.md) | |

## Installing

You need a Vita with [HENkaku or h-encore](https://vita.hacks.guide/) and VitaShell.

1. **Shader compiler.** The game needs `libshacccg.suprx` in `ur0:data/`. [ShaRKBR33D](https://github.com/Rinnegatamante/ShaRKBR33D)
   installs it from the console.
2. **CapUnlocker** (recommended). [CapUnlocker](https://github.com/GrapheneCt/CapUnlocker/releases) opens the fourth core,
   which the port uses to draw. Copy it to `ur0:tai/` and add it to `ur0:tai/config.txt`, then restart the console:

   ```
   *KERNEL
   ur0:tai/CapUnlocker.skprx
   ```

3. **The game.** Install the VPK of the [latest release](https://github.com/JackRuss9/tww-vita/releases) with VitaShell.
4. **The disc.** Convert your disc image to **CISO** and copy it to `ux0:data/tww/`, with any name. With
   [Wiimms ISO Tools](https://wit.wiimm.de/):

   ```sh
   wit copy --ciso your-disc.iso tww.ciso
   ```

   If there are several `.ciso` files in that folder, the port opens the one called `tww.ciso`.

The released build brings most shaders compiled. The ones that are missing compile while you play: until then some objects
appear late, and a small text in the lower left corner counts the ones left. They are kept, so it happens once. A build of your
own brings none, and its first hour has many.

## Controls

| Vita | GameCube | |
|---|---|---|
| Left stick, right stick | Control Stick, C Stick | move, camera |
| Cross | A | action |
| Circle | B | sword |
| Square, Triangle, Select | X, Y, Z | items |
| L, R | L, R | target, shield |
| Start | Start | pause |
| D-pad | D-pad | as on the GameCube |

Aiming with the gyroscope is an option in [Settings > CONTROLS](docs/SETTINGS.md#controls), off by default.

| Hold and press | |
|---|---|
| **D-pad right + Square** | [Settings](docs/SETTINGS.md#settings) |
| **D-pad left + Circle** | [Cheats](docs/SETTINGS.md#cheats) |
| **D-pad up + R** | [Save the state](docs/SETTINGS.md#save-states) |
| **D-pad down + L** | [Load the state](docs/SETTINGS.md#save-states) |

## Files on the console

Everything is in `ux0:data/tww/`:

| File | |
|---|---|
| `*.ciso` | your disc. With several, `tww.ciso` |
| `gczelda.card` | the game's own saves; `gczelda.bak` is the previous copy |
| `state.bin` | the save state; `state.bak` is the one before |
| `settings.txt`, `cheats.txt` | the menus. Delete them for the defaults |
| `shaders/` | compiled shaders. Can be deleted; they are compiled again |
| `tww.log` | the log of the last session |

## Reporting a problem

Say where in the game it happened and attach `ux0:data/tww/tww.log`, copied before starting the game again. If the game closed by
itself, attach the newest `ux0:data/psp2core-*.psp2dmp` as well.

## Credits

- [zeldaret/tww](https://github.com/zeldaret/tww): the decompilation.
- [SwitchWaker](https://github.com/centollOS/SwitchWaker), by Pulpparty, depende3000 and contributors: the port this one
  builds on.
- [Aurora](https://github.com/encounter/aurora): GX, sound and system on modern hardware.
- [Grarak/mh3-wii](https://github.com/Grarak/mh3-wii): Aurora's GXM renderer and many of the ideas in how it reaches its speed.
- [vitaShaRK](https://github.com/Rinnegatamante/vitaShaRK), [SceShaccCgExt](https://github.com/bythos14/SceShaccCgExt),
  [taiHEN](https://github.com/yifanlu/taiHEN) and [VitaSDK](https://vitasdk.org).

This repository is under the [GPL-3.0](LICENSE), as the renderer it builds on; the parts of other projects keep their own licences. This is a fan project with no relation to Nintendo.
