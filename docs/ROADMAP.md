# Roadmap

The aim is 30 fps everywhere at full resolution, with the picture and the sound of the original.

## Speed

| Place | Now | What is in the way |
|---|---|---|
| Ganondorf, introduction and fight | 18-23 | GPU: the main pass takes 29-35 ms, waterfalls included, and the mist about 13. Which materials is still unknown |
| Hyrule Castle in flames | 17-24 | GPU fill, then the GX worker. TRIM PARTICLES (04.16) is not measured |
| Legend of Ganondorf | 22-23 | GPU fill, the same |
| Puppet Ganon | 19-29 | introduction: 29 ms of GPU wait not explained; fight: worker |
| Hyrule Castle with enemies | 18-29 | worker; Moblins 8-10 ms and Darknuts 7-8 ms of game thread. LINE GROUPS is not measured there |
| Outset Island, outdoors | 22-29 | worker: uniforms, replay, dispatch |
| Dragon Roost Cavern, lava room | 24 | rope bridges still go through GX |
| Forest Haven | 21-24 | one actor waits ~14 ms a frame for the painter; GPU in its cutscenes |
| Molgera | 24-28 | 13-17 ms of the boss's own code |
| Sea | 23-29 | sky and waves |

## Faults

- White foam on the sea shows black stripes.
- The first photo of a session can stop the game for 2-3 seconds while a shader compiles.
- New areas stutter the first time, for the same reason.

## To check

- A complete playthrough without cheats.
- Memory in very long sessions.
- The kidnapping and the barrel in step with the sound since 04.15. The tower scene is.

## Tidying up

- Fewer rows in ADVANCED SETTINGS: many techniques no longer need a switch.
