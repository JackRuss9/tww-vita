# Leaving GX

Each GX draw costs the worker 10-50 us: decode the registers, work out textures, uniforms and pipeline, look for a draw
to join. Outset has hundreds a frame. Aurora's stream has a private command (`GX_LOAD_AURORA`), and the port uses it to send
*what the game wants to draw* instead of the registers that describe it. The worker keeps the GX path for whatever does
not fit, in the same order, so nothing has to be converted all at once.

`aurora-main/lib/gx/command_processor.cpp`, `aurora-main/lib/dolphin/gx/GXVert.cpp`,
`aurora-main/include/dolphin/gx/GXAurora.h` (the list of tokens).

## Rooms and models

- **Room shapes** are converted once, when the room loads, into GPU vertex buffers that stay in memory.
- **Material lists** are parsed once. Later draws compare the new values with the last ones and apply only what differs.
- **Matrices** travel as floats. The game used to turn them into register writes and the worker back into floats.
- **Pipelines** are found from the part of the state that changed (33 → 10.7 us a search).
- **Off-screen shapes** are tested against the view on the worker before any of this.

## Textures

Whether a texture had changed was found by hashing it. Writes to the memory of textures are tracked instead, and textures
that come from the disc are taken as constant: about 175 hashes a frame became one, and 4.8 ms of worker 3.2.

## 2D

Every HUD picture, letter and window was a draw with its own matrix, combiner setup and texture. They share one matrix and
one setup, and become quads joined by texture.

## Particles, weather, smoke and fire

A particle whose colour combiner reduces to *black + (white - black) x texture* needs no combiner. The worker checks it
(`particle_tev`), folding fog and constant stages into the two colours, and writes four vertices.

- Consecutive particles are gathered into **blocks of up to 128**, colour changes included, and resolve their state once.
- **Rain and snow** build blocks of 48 drops; the 1,125 drops of a storm took 20 ms of worker at first.
- **Toon smoke** has a two-texture shader of its own.
- **Fire** displaces its picture with a second texture. The displacement matrix goes in the vertices, and the generated shader
  became two reads.
- **Sorted flames.** Each flame is at its own frame of the texture animation, so nearly every one was a draw. Light
  that is only added gives the same sum in any order: they are drawn texture by texture (372 → 114 draws a frame).

A block of particles was cut whenever something other than a colour came between two of them. In the boss fights, 1200 blocks a frame had
1.6 quads each and took 12-19 of the worker's 40 ms. Two things cut them: each particle loaded its texture again even
if it was the same, and moving textures loaded a matrix each. Since 04.17 the first is left out and the second goes into
the corners' coordinates.

## Immediate quads, lines and hair

What the game draws vertex by vertex is examined when the draw ends: four vertices with a simple material become a native
quad, with GX's lighting worked out per vertex.

**Lighting** was the largest cost of Hyrule Castle's hall: 133 ms of worker a frame. Lights that cannot reach the vertex
are skipped before the square roots and results are reused between equal vertices, which left 87.

**Hair and strings** (Moblin manes, Puppet Ganon's strings) are strips of 10 to 20 vertices, up to 141 a frame in
the castle. As native lines they took 96 us each. Strips of one object now share state, lights and a table of combiner
results per colour value, and each vertex is projected once: 4.8 → 3.3 us a vertex, measured
outside the castle.

**Ropes and tentacles** use several combiner stages, with registers written on the way. Since 04.23 the worker works out the whole
chain for five values of the texture: if the result is a straight line between two colours, the draw is a native quad like the rest.

## Draws the game repeats

The draw buffer chains the shapes that share a material. The code that draws Puppet Ganon's reflection follows the chain
from *every* part, so n parts take n(n+1)/2 draws: up to 404 a frame, blended one over another, for 54 shapes. Each part
draws only itself now. On the console, the GPU wait of the worst moments went from 64-73 ms to 3-7.
