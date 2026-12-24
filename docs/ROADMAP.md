# Roadmap

The aim is 30 fps everywhere at full resolution, with the picture and the sound of the original.

## Speed

| Place | Now | What is in the way |
|---|---|---|
| Ganondorf, fight | 20-27 | first phase 22: worker 33-38 ms and GPU; second 24: GPU (04.23). The scenery, mostly waterfalls, is over 10 ms of GPU (04.24). SHORT SHADERS (04.25) is not measured |
| Hyrule Castle in flames | 20-25 | GX worker: a third of it, particles. GROUP PARTICLES (04.17) is not measured |
| Puppet Ganon | 17-29 | introduction: 28 ms of GPU wait not explained; fight: worker, strings and particles |
| Hyrule Castle with enemies | 26-30 | game thread; skeletons are down from 11 to 8 ms with several enemies. Worker (04.24) |
| Kalle Demos | 22-29 | worker 28-40 ms when the tentacles move (04.24). Their groups (04.25) are not measured |
| Outset Island, outdoors | 22-29 | worker: uniforms, replay, dispatch |
| Dragon Roost Cavern, lava room | 24-29 | worker 27-32 ms (04.23) |
| Forest Haven | 23-26 | the Great Deku Tree waits no more; GPU (~10 ms of wait) and worker, 26-30 ms (04.18) |
| Molgera | 26-30 | the sand is down to ~10 ms of game thread; GPU with the motion blur (04.18) |
| Last cutscene of the tower | 24 | worker 38 ms, 14 of them 2400 water particles (04.23) |
| Master Sword cutscene | 22-30 | GPU, 15-30 ms of wait with close-ups (04.23) |
| Kidnapping and barrel cutscenes | 23-29 | game thread, 28-35 ms spread over many actors; the Bokoblins are 5-6 of them (04.20) |
| Sea | 25-30 | game thread 24-28 ms. Stretches at 23-26 waited 16-20 ms for the GPU with a real shadow over half of the picture (04.22); not seen in 04.23 |

## Faults

None known.

## To check

- A complete playthrough without cheats.
- Memory in very long sessions.
