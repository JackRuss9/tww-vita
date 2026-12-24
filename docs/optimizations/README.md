# How the port reaches its speed

SwitchWaker is a native port of the game's decompiled code, so nothing here is about emulating a CPU. The problem is
the rest: a 444 MHz Cortex-A9 with three or four usable cores, and an SGX543 GPU, have to do what the GameCube did with
a 486 MHz PowerPC, a fixed-function geometry engine and a GPU programmed through a stream of register writes (GX).
A straight build ran Outset Island at 4.5 fps, as slow at 37% of the resolution as at 100%: it was all CPU.

The work follows one rule: **do less work for the same picture**. Lower resolutions, thinner grass and shorter draw
distances exist as options and are not used by default. Only things without detail of their own are drawn small: the
mist and the sky's cloud sprites.

Every technique has a row in ADVANCED SETTINGS and counters in the log, and stayed only if a log from a real console
showed that it paid. The ones that did not are listed too.

| Page | What it covers |
|---|---|
| [Threads](threads.md) | from one busy core to four: the GX worker, the render thread, drawing one frame while computing the next |
| [Leaving GX](leaving-gx.md) | materials, models, matrices, 2D, particles, weather, hair, smoke and fire without the register stream |
| [GPU](gpu.md) | shaders, passes, shadows, sky, overdraw |
| [Game thread](game-thread.md) | display lists, plants, collision, hidden actors |
| [Time, sound and memory](time-sound-memory.md) | cutscenes in step with the music, audio, the shader compiler, save states, photos |

## Where it stands

100% resolution (960x544), default settings, stock clocks of the port (444/222/222/166 MHz). Averages over 10 seconds,
from console logs of versions 04.02 to 04.15.

| Place | fps | What limits it |
|---|---|---|
| Interiors on Outset, Forsaken Fortress and Windfall | 27-30 | |
| Outset Island, outdoors | 22-29 | GX worker |
| Forsaken Fortress, outdoors | 22-29 | GX worker |
| Cutscene at the top of the Forsaken Fortress | 28-29 | |
| Cutscenes of Aryll's kidnapping and the barrel | 17-25 | game thread; measured before DRAW OVERLAP IN EVENTS |
| Dragon Roost Cavern, lava room | 24 | GX worker |
| Forest Haven | 21-24 | game thread |
| Gohma, Kalle Demos, Jalhalla, Molgera | 24-30 | GPU in the largest attacks |
| Hyrule Castle, main hall without enemies | 29-30 | |
| Hyrule Castle, fighting Moblins and Darknuts | 25-29, dips to 18 | GX worker |
| Hyrule Castle, throne room in flames | 17-24 | GPU and GX worker |
| Puppet Ganon | 19-29 | GX worker |
| Ganondorf | 18-23 | GPU |

## Largest single gains

| Technique | Effect, as measured |
|---|---|
| [GX worker and core layout](threads.md#the-gx-worker) | Outset 133-160 → 75-128 ms a frame of game thread |
| [DRAW OVERLAP](threads.md#draw-overlap) | +2 to +3 fps outdoors; the legend of Ganondorf 17-20 → 22-23 fps |
| [Prepared textures](leaving-gx.md#textures) | texture hashes a frame ~175 → ~1 |
| [LOW-RES CLOUDS](gpu.md#sky) | storm at sea 14 → 19 fps |
| [LIGHT QUADS](gpu.md#small-shaders-for-common-draws) | cutting grass: frames of 153-207 ms → 75 ms at most |
| [Mist under the blur](gpu.md#mist) | Molgera's introduction 7.7-11 → 24-28.5 fps |
| [Fire](gpu.md#fire) | the legend of Ganondorf 2-3 → 22-23 fps |
| [REFLECTIONS ONCE](leaving-gx.md#draws-the-game-repeats) | Puppet Ganon 404 → 54 reflected draws, 15-24 → 24-26 fps |
| [Vertex lighting](leaving-gx.md#immediate-quads-lines-and-hair) | Hyrule Castle's hall, GX worker 133 → 87 ms |

## Tried and turned off

| Technique | Why |
|---|---|
| Whole sky at half size | flickering stars and visible edges |
| Fire at half size | looked different and came out in front of Ganondorf |
| Solid draws before cut-outs | moved ~230 draws a frame for nothing (56.7 against 56.5 ms) |
| Skipping material lists already applied | the check cost as much as the list |
| A helper core copying vertices for the worker | the waits ate the gain |
| Mipmaps for the clouds | the time was fill, not texture reads |
| Compressed textures kept compressed | no measurable change; kept on for the memory |
