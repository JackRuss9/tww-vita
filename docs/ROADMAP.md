# Roadmap

The aim is 30 fps everywhere at full resolution, with the picture and the sound of the original.

## Speed

| Place | Now | What is in the way |
|---|---|---|
| Ganondorf, fight | 19-24 | GPU: with three frames of draw buffers the worker still waits 10-17 ms for it. The worker itself needs 30-38 ms (04.18) |
| Hyrule Castle in flames | 20-25 | GX worker: a third of it, particles. GROUP PARTICLES (04.17) is not measured |
| Puppet Ganon | 17-29 | introduction: 28 ms of GPU wait not explained; fight: worker, strings and particles |
| Hyrule Castle with enemies | 23-29 | worker 25-33 ms; Moblins 7-9 ms and Darknuts 5-7 ms of game thread (04.18) |
| Kalle Demos | 27-30 | nearly there (04.18); the worker when it moves its tentacles |
| Outset Island, outdoors | 22-29 | worker: uniforms, replay, dispatch |
| Dragon Roost Cavern, lava room | 24 | rope bridges still go through GX |
| Forest Haven | 23-26 | the Great Deku Tree waits no more; GPU (~10 ms of wait) and worker, 26-30 ms (04.18) |
| Molgera | 26-30 | the sand is down to ~10 ms of game thread; GPU with the motion blur (04.18) |
| Kidnapping and barrel cutscenes | 20-26 | game thread, 33-39 ms, of them 3-8 waiting for the sky (SKY WITHOUT WAITING, 04.20, not measured) |
| Sea | 23-29 | sky and waves |

## Faults

- White foam on the sea shows a dark grid (04.19 should fix it; not confirmed).

## To check

- A complete playthrough without cheats.
- Memory in very long sessions.
- The first photo of a session: it once stopped the game for 2-3 seconds. In the logs of 04.16 no pause coincides with a shader being compiled.
- The cutscenes still in step with the sound with ONE LOGIC PASS IN CUTSCENES (04.17). They were with two passes.
- Skipping cutscenes (04.17): the story goes on as if it had been watched.

## Tidying up

- Fewer rows in ADVANCED SETTINGS: many techniques no longer need a switch.
