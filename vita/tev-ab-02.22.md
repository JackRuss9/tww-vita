# Vita 02.22 fixed WORLD shader test on Dragon Roost Island

The Vita run used WORLD, 100% resolution, draw distance and grass, FULL real shadows, FAST fog, PIXEL texture coordinates, fast colour mixing, and CMPR as DXT1. The tester reported no visible artifacts. The camera stayed on `sea` room 13 during the stable sample. Each included interval reported approximately 10 GXM scenes and 3 copies per frame. The comparison uses presented frames over elapsed time. Startup, warmup, and windows that straddled a toggle are excluded.

| Fixed WORLD shader | Log windows | Seconds | Presented FPS | GX worker ms/frame | Fixed packets/frame |
| --- | --- | ---: | ---: | ---: | ---: |
| OFF | 18–21 | 40.041 | 18.106 | 52.12 | 0 |
| ON | 25–30 | 60.171 | 18.364 | 51.62 | 14 |
| OFF | 32–34 | 30.037 | 18.511 | 51.00 | 0 |

ON used the fixed shader for all 15,498 eligible packets, with no pending or failed binds in those six windows. Those packets accounted for 38.9% of the 39,811 direct WORLD packets in the ON sample. The ON FPS sits between the two OFF samples. This run validates the substitution in the captured view and shows no repeatable steady-state FPS benefit.

The first activation queued fragment `05a7b615cf93653b_f` with vertex `53230ef697e2a7b7`. The compiler reported a successful 788 ms invocation. The next presentation windows dropped to 3.20 and 0.29 FPS before recovering. Their elapsed time includes work outside the compiler timer. The log lacks timings to attribute the full interruption to compilation, queueing, or program preparation.

Keep the experiment OFF by default. Measure first-use shader preparation and precompiled bank coverage before expanding fragment substitutions for FPS. Track steady-state frame times separately from cold stalls.
