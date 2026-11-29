# Vita 02.23 shader bank hardware run

The Vita boot log covers 85 reporting windows at 100% resolution and draw distance, WORLD, FAST fog, PIXEL texture coordinates and CMPR as DXT1. The saved game entered sea sector 13 and subsequently loaded interior `Atorizk`. The bundled bank was enabled and parsed 1,210 programs and 1,053 index entries in 505 ms.

| Count across the run | Value |
| --- | ---: |
| Indexed local cache hits | 260 |
| Bundled bank hits | 0 |
| Successful compilations | 5 |
| Frame-end gaps of at least 250 ms | 25 |
| Longest gap between frame endings | 12.041 s |

The lookup prefers the local cache. With the warm local cache and older bank in this run, the bank did not serve a program. This run does not measure its benefit on a Vita with an empty local cache. Reuse new captures as seed input when available.

All five jobs began queueing around entry into `Atorizk`. The last job waited 136.7 s in the queue and became ready after 161.1 s from its request. Three programs were vertex shaders. Measured Cg translation per job took 0.58–1.34 s, and the compiler invocation took 0.74–22.80 s. The wider compile and file I/O section took an additional 21.6–23.2 s per job beyond the logged invocation time. It includes cache file operations and other work outside the timer. The log does not isolate individual file operations, scheduling, or logging. Check clock agreement and instrument those stages separately. Prioritize making the validated binary available to the renderer before persisting diagnostic files and cache data, while preserving cache integrity and source capture.

PAIR FRAMEBUFFER COPIES was enabled and recorded zero matching pairs in every reported ON window. ASYNC DEPTH READBACK was enabled and recorded zero submissions and completions in its ON windows. Those segments cannot establish either optimization's effect on FPS. Keep the existing defaults until tested in scenes that exercise the paths.
