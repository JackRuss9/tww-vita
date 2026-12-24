# Game thread

## Display lists

The game calls thousands of small display lists a frame, most of them the same ones. The first call of a list parses it; later
calls find it in a direct table, know what state it leaves, and copy it (FAST LIST CALLS, FAST LIST TABLES). On
the watchtower, 13.4 → 15.5 fps.

## Plants

Grass, flowers, bushes and trees were one draw per plant, each with its matrix.

- **Grass** of a room is one list per texture. It was transformed by the CPU at first (20,000 vertices, 12 ms).
- **GRASS PALETTE and PLANT BATCH** use what GX has for skinning: ten matrices in a draw, and an index in each vertex.
- **STATIC PLANT BATCHES** keep the batches of plants that did not move.

The density is always the original.

## Collision and hidden actors

- Actors behind walls and hills are not drawn. A few lines are cast against the world's collision for each, and the triangle
  that hid it last time is tried first, so at most six real queries a frame are needed. It never applies to
  Link, enemies, large objects or anything within 500 units, nor in cutscenes.
- Collision passes of actors at rest leave early.

## Compiler

GCC with a **profile** recorded on the console over Outset, the sea in all weathers, dungeons, bosses and towns
(`vita/pgo`). The training build only counts branches, as VitaSDK's libgcov lacks the other profilers.

The original code reads past the end of some arrays, which works with the layout of its own compiler. GCC takes that as a
promise that loops end sooner: `-fno-aggressive-loop-optimizations` everywhere.
