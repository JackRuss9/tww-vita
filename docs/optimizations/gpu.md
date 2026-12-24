# GPU

The Vita's GPU shades in tiles, so hidden solid pixels are cheap. What costs is blending, `discard`, passes, and long shaders.

`aurora-main/lib/gxm/`, `aurora-main/lib/gfx/common.cpp`, `native/src/pc/game_hooks/pc_gpu_hooks.cpp` in the game.

## Small shaders for common draws

- Colour combiners are **floating point**, not emulated integers, and in 16-bit precision where the shader compiler
  accepts it. Displaced textures in float took the legend of Ganondorf from 2-3 to 8-9 fps.
- **Fog** uses constants prepared by the CPU and, in native materials, is worked out per vertex.
- **`discard` is avoided**: an alpha test on a blended draw that changes nothing is dropped (~150 → ~45 such draws a frame
  in Dragon Roost Cavern).
- **LIGHT QUADS**: native quads without an alpha test use a much shorter shader. Cutting grass with a spin attack covers
  the screen up to 14 times with leaves: 17.5 → 24-26 fps.

## Short programs

A material of the GameCube is a chain of colour stages, and each was written in full: `clamp((0 + 0 + mix(a, b, c)) * 1, 0, 1)`, even
where `a` is zero, the result cannot leave 0..1 or nobody reads it. The usual material of the scenery ran 27-28 instructions a pixel
for one or two textures. SHORT SHADERS (04.25) writes each stage with its constants folded, clamps only where a value can leave the
range and drops the halves of stages that do not reach the picture (an alpha that is neither tested, blended with nor stored). A test
of 60,000 random chains gives the same values to 1.2e-7. The console has to compile them again: until the short program of a
material is ready, the previous one draws.

## Passes

- The GameCube's **display copy** is not made: the frame is shown from where it was drawn.
- **Empty passes** are not submitted, a depth buffer known to be clear is **cleared instead of loaded**, and the last pass does
  not store a depth nobody reads.
- Copies of the frame that no draw samples are skipped, and the vertical filter of full-screen copies is off
  (6.9 → 2.7 ms).
- The worker's wait for the GPU in front of the house on Outset went from 8-11 to 1-2.6 ms with these.

## Sky

- **Drawn after the solid world**, at the far plane, only where it shows.
- **LOW-RES CLOUDS**: up to 165 cloud sprites took 25 ms in a storm. They are drawn at half size and mixed over the rectangle
  they cover. Storm at sea: 14 → 19 fps, with no visible change.
- All the stars are one draw.

## Shadows

A real shadow is the character's shape in a 256x256 target and a volume drawn over the world.

- Shapes have a target of their own, redrawn every other frame.
- The volume's passes are cut to the shadow's **footprint** on the screen, and clear only that rectangle.
- Two passes over the front faces are the same as one with the depth test reversed.

- **STENCIL SHADOWS** (04.23). The original marks the pixels inside the volume in the destination alpha, darkens by it and clears
  it: three passes over the footprint and one over the ground, each running a program on every pixel. A shadow near
  the camera covers the whole picture, and Ganondorf's fight has four. The mark is now a stencil bit, one per shadow: the volume is
  two depth-only passes with the fragment program off, nothing is cleared, and the ground runs its program only where the mark is.

## Mist

The mist needs its colour and how much it covers. They were two passes with every sprite in each; since 04.23 one pass blends
colour and alpha with different factors (MIST IN ONE PASS).

Up to a hundred screen-sized sprites. They have no detail and are drawn at a quarter of the size. That used to be turned off
while the motion blur was on, for the framebuffer's alpha, which the blur turned out not to read. Molgera's introduction
went from 7.7-11 to 24-28.5 fps.

## Fire

The flames of the legend of Ganondorf and of Hyrule Castle cover the screen 5 to 18 times.

| Step | Legend of Ganondorf |
|---|---|
| Start | 2-3 fps (GPU 300-500 ms) |
| Displacement in floating point | 8-9 |
| Half precision, native quads with a two-read shader | 17-20 |
| Sorted by texture, drawn on another core | 22-23 |
| TRIM PARTICLES | to be measured |

**TRIM PARTICLES** (04.16): a flame fills part of its square texture and the rest is blended for nothing. The box of
texels that are not transparent is worked out once per texture, and each quad is cut to it, leaving room for bilinear
filtering and for the whole displacement. It applies to every particle and to the mist. A test program compared it with full
quads: 826,000 samples outside the cut quads, none visible.
