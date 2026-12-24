# Roadmap

The aim is 30 fps everywhere at full resolution, with the picture and the sound of the original.

## Speed

| Place | Now | What is in the way |
|---|---|---|
| Ganondorf, introduction and fight | 14-23 | GPU, ~58 ms at worst: ~16 go to a dozen draws with transparent cutouts, probably the waterfalls, and ~10 to the mist. 04.17 logs which |
| Hyrule Castle in flames | 20-25 | GX worker: a third of it, particles. GROUP PARTICLES (04.17) is not measured |
| Puppet Ganon | 17-29 | introduction: 28 ms of GPU wait not explained; fight: worker, strings and particles |
| Hyrule Castle with enemies | 18-29 | worker; Moblins 8-10 ms and Darknuts 7-8 ms of game thread. LINE GROUPS is not measured there |
| Kalle Demos | 20-22 | GX worker: smoke puffs (04.17 not measured), and the tentacles, lit strips that go through GX |
| Outset Island, outdoors | 22-29 | worker: uniforms, replay, dispatch |
| Dragon Roost Cavern, lava room | 24 | rope bridges still go through GX |
| Forest Haven | 21-24 | the Great Deku Tree waited ~15 ms a frame (04.17, not measured); GPU in its cutscenes |
| Molgera | 19-25 | 15-25 ms of game thread in the sand (04.17, not measured), and the worker's particles |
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
