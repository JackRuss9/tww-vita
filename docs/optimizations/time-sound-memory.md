# Time, sound and memory

## Cutscenes in step with the music

The game advances 1/30 s per frame it draws. The sound plays in real time, so at 20 fps a scene ends long after its music.

- **Scripted cutscenes** (JStudio) advance by the clock, several steps in a frame if needed. Pauses of more than 250 ms used
  to be thrown away, and the scene stayed late until its end; up to 3 seconds are made up now.
- **EVENTS IN REAL TIME.** Other scenes, like Link flying in the barrel, are actors counting frames. When an event owes a
  whole frame, the logic runs once more before the draw pass: every actor, collisions, particles, the camera, the buttons and
  the sound's frame, with nothing drawn. At most one extra per frame.

At 28-29 fps that is about three extra steps every ten seconds. The scene in which the bird takes Link away, reported out of
step at 25 fps, is reported in step since.

Those extra passes are for events without a script. The large cutscenes are driven by JStudio, which goes on several
frames of its script when a picture takes long. They had both, so the barrel scene ran its actors twice in every
picture: 50-61 ms of game thread and 15 fps. Since 04.17 they run once.

## Sound

The GameCube's DSP program runs on its own thread. 40 ms of sound are kept ready: the output takes 32 ms at a time and filled
what was missing with silence.

## Shader compilation

Shaders are generated from the game's materials and compiled on the console by Sony's compiler, once; the results are
kept in `ux0:data/tww/shaders`. It happens on another thread, and the object appears when its shader is ready. The first visit to
a place can therefore stutter.

The compiler needs up to 54 MB for the largest programs, in a console with little to spare. It borrows contiguous
memory that games do not use, and gives it back; if there is not enough, that shader is tried again later.

## Save states

The game is native: its memory is full of pointers, GPU objects and threads, and cannot be copied as an emulator does.
`vita/probe/vita_state.cpp` keeps the game's whole save structure, including the temporary switches of the current area, with the
stage, the room and the positions, and goes back with the scene change that the Song of Passing uses.

## Picto Box

Photos are read back from the GPU at the shutter, black and white or colour. The game recognises a subject by counting pixels of
its silhouette, which needs a depth test against the scene: the port redraws the silhouettes on the CPU
(`vita/probe/vita_photo.cpp`), so requests that ask for a photo can be completed.
