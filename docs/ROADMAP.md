# Roadmap

The aim is 30 fps everywhere at full resolution, with the picture and the sound of the original.

## Speed

| Place | Now | What is in the way |
|---|---|---|
| Ganondorf, fight | 17-29 | with the rain, worker 34-38 ms and GPU; after it, GPU: up to four shadows over the whole picture, ~20 ms, and the mist, 12 (04.22). Both are lighter in 04.23, not measured |
| Hyrule Castle in flames | 20-25 | GX worker: a third of it, particles. GROUP PARTICLES (04.17) is not measured |
| Puppet Ganon | 17-29 | introduction: 28 ms of GPU wait not explained; fight: worker, strings and particles |
| Hyrule Castle with enemies | 23-29 | worker 25-33 ms; Moblins 7-9 ms and Darknuts 5-7 ms of game thread (04.18). FAST COLLISION (04.23) is not measured |
| Kalle Demos | 27-30 | nearly there (04.18); the worker when it moves its tentacles |
| Outset Island, outdoors | 22-29 | worker: uniforms, replay, dispatch |
| Dragon Roost Cavern, lava room | 24 | rope bridges went through GX until 04.23, not measured |
| Forest Haven | 23-26 | the Great Deku Tree waits no more; GPU (~10 ms of wait) and worker, 26-30 ms (04.18) |
| Molgera | 26-30 | the sand is down to ~10 ms of game thread; GPU with the motion blur (04.18) |
| Last cutscene of the tower | 20-25 | worker 36-45 ms, 14 of them the colours of 2456 water particles (04.22); shared in 04.23, not measured |
| Kidnapping and barrel cutscenes | 23-29 | game thread, 28-35 ms spread over many actors; the Bokoblins are 5-6 of them (04.20) |
| Sea | 25-30 | game thread 24-28 ms. Stretches at 23-26 wait 16-20 ms for the GPU when a real shadow covers half of the picture (04.22); STENCIL SHADOWS (04.23) should help |

## Faults

None known.

## To check

- A complete playthrough without cheats.
- Memory in very long sessions.
