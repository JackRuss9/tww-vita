# Threads

| Core | Runs |
|---|---|
| 0 | the game thread, alone |
| 1 | the GX worker, alone |
| 2 | the render thread (GXM calls), the model helper, disc, log and shader compiler |
| 3 | the painter, and audio when the painter is idle. Needs CapUnlocker; without it, the helpers share 1 and 2 |

`vita/probe/vita_cores.cpp`, `vita/probe/vita_overlap.cpp`, `vita/probe/vita_model_recorder.cpp`, and
`aurora-main/lib/gx/fifo.cpp`.

## The GX worker

The game writes its drawing as the GameCube expects: a stream of register writes and vertices. Aurora translates that
stream into draws. In the first builds it did so inside each `GXEnd`, and took 40-48% of the game thread.

The stream is now a buffer that another core reads. What made it work:

- **Copies of the framebuffer are tasks in the stream**, not waits. Each carries a snapshot of its state.
- **The end of the frame is a task too**, so the game starts the next frame while the last one is translated.
- **The buffer is compacted, never grown without bound**: past 8 MB the game waits for the worker.
- **Tasks know their place in the stream.** A malformed draw makes the decoder drop the rest of a batch. Task
  markers in it were lost, and every later marker then ran the task of an earlier one: the picture went into the
  shadow's target and the screen stayed black. Whatever is overdue at the end of a batch now runs there.

## The render thread

Recording the GXM commands moved from the worker to core 2, one pass behind.

## Draw overlap

The game's main loop draws the lists of the last draw pass (the *painter*, about 20 ms) and then runs the actors
(about 16 ms). They are independent enough to run at the same time:

- `j3dSys` and the matrix stack are scratch state used by both. The game thread gets a second copy, chosen by the stack the
  code runs on, without a branch.
- Models are drawn from a **copy of their joint matrices** taken at the end of the draw pass. Envelope matrices are sums built
  in place: half of one stretched the model across the screen.
- Actors wait until the painter has left the shadows, the sky and the sea, which read what actors are about to change.
- The game waits for the painter to finish before the camera, the HUD and messages, and before freeing any memory.
- Skinned vertices made by the CPU are put off until the painter ends, instead of waiting for it halfway.
- A packet that reads a counter of its actor keeps its own copy. The boomerang's trail did not: 5 was taken from
  its count while it was being drawn, and -2 made a draw of 65,532 vertices.

| Outset | off | on |
|---|---|---|
| On the watchtower | 20.4-20.9 fps | 22.0-22.7 fps |
| In front of the house | 19.8-19.9 fps | 22.2-22.6 fps |

**In events.** Cutscenes were left out at first, to be safe. That made them the slowest part of the game: 40-54 ms on
the game thread with 24-36 on the worker and an idle GPU. With the overlap, the scene at the top of the Forsaken Fortress
went from 26-28 to 28-29.5 fps, and the legend of Ganondorf, with its fire, from 17-20 to
22-23.

## Models on two cores

`J3DDrawBuffer` draws a list of model packets. The game thread starts from the front and a helper prepares packets from
the back into private buffers; they meet in the middle and the result is joined in order. Model lists are also written
without the emulated OS interrupt lock, which both threads were fighting for (17.6 → 14.1 ms of draw pass).

## Sleeping threads

Thirteen of the game's threads kept waking up to look for work, 2 ms a frame between them. They sleep until there is some:
+1.3 fps on the watchtower.
