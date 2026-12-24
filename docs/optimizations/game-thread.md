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

**FAST COLLISION** (04.23). The collision world has 256 places, and every ray, ground, roof and wall question looked at all of them
(the walls three times over). A list of the used ones, in the same order, is remade when an object enters or leaves. For walls, a triangle
farther than a circle can reach is left out before its square root and divisions; for rays, the test against each box of
the tree looks for a separating direction instead of cutting the line with six planes. The answers are the same.

## Skeletons

Samples of 04.23 put 5.5-6 ms of a group of Moblins or Darknuts in the animation of their skeletons, out of 8-11. FAST ANIMATIONS (04.24):

- A skin has many weights and each multiplied its joint's matrix by the joint's inverse again. The product is made once per joint.
- Enemies turn each joint three times by the angles of a reaction to a blow, nearly always 0. A turn of 0 is left out, and the others
  mix two columns instead of multiplying matrices.
- Products and copies of matrices use NEON.

## Waits that protected nothing

Emptying a heap waits until the painter and the GX worker have finished with the models in it. Link empties one at every change of
animation, and those only hold animation tracks, which no draw reads. While Hyrule Castle gets its colour back he did it in every
picture, 15 ms each time. The Great Deku Tree is skinned by the CPU, and waited 15 ms for the painter not to draw
vertices being written; the engine already kept two copies of them, so the painter now draws the other one (both 04.17).

## Molgera's sand

The arena is a grid of 4225 vertices that moves every frame, with 8192 collision planes: 15-25 ms. The arithmetic is the same, without a
matrix and several calls per vertex, and the lists of ground triangles, always equal, are made once (04.17, not measured).

## Compiler

GCC with a **profile** recorded on the console over Outset, the sea in all weathers, dungeons, bosses and towns
(`vita/pgo`). The training build only counts branches, as VitaSDK's libgcov lacks the other profilers.

The original code reads past the end of some arrays, which works with the layout of its own compiler. GCC takes that as a
promise that loops end sooner: `-fno-aggressive-loop-optimizations` everywhere.
