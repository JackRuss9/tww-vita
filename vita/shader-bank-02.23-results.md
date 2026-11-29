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

All five jobs began queueing around entry into `Atorizk`. The last job waited 136.7 s in the queue and became ready after 161.1 s from its request. Three programs were vertex shaders. The two standard GX program pairs accounted for four of the five jobs. The fifth was the WORLD vertex variant of the first pair. Measured Cg translation per job took 0.58–1.34 s, and the compiler invocation took 0.74–22.80 s. The wider compile and file I/O section took an additional 21.6–23.2 s per job beyond the logged invocation time. It includes cache file operations and other work outside the timer. The log does not isolate individual file operations, scheduling, or logging. Check clock agreement and instrument those stages separately. Prioritize making the validated binary available to the renderer before persisting diagnostic files and cache data, while preserving cache integrity and source capture.

PAIR FRAMEBUFFER COPIES was enabled and recorded zero matching pairs in every reported ON window. ASYNC DEPTH READBACK was enabled and recorded zero submissions and completions in its ON windows. Those segments cannot establish either optimization's effect on FPS. Keep the existing defaults until tested in scenes that exercise the paths.

## Captured shader bank update

The follow-up archive `shaders(2).zip` contains the five programs compiled
on entry to `Atorizk` and the experimental fragment program from the
[02.22 fixed shader test](tev-ab-02.22.md). All six have Cg, GXP,
origin and cache-version files, a matching GXP in the pack and a
matching indexed source digest.

| Program | Route | GXP bytes | Queue (s) | Compiler invocation (s) | Ready after request (s) |
| --- | --- | ---: | ---: | ---: | ---: |
| `c659b2970d9a9d35_v` | GX | 14,912 | 0.002 | 22.798 | 47.983 |
| `4a311f9573037082_f` | GX | 6,312 | 47.986 | 1.727 | 72.933 |
| `04a2cd574a26135d_v` | WORLD | 7,276 | 72.933 | 2.194 | 98.442 |
| `99420eb6dacc229d_v` | GX | 8,036 | 98.432 | 13.630 | 136.705 |
| `7d4e23607de30399_f` | GX | 1,620 | 136.709 | 0.743 | 161.089 |
| `05a7b615cf93653b_f` | Fixed WORLD, 02.22 | 1,436 | — | 0.788 | — |

| Bank content | 02.23 bundled input | Follow-up capture | Change |
| --- | ---: | ---: | ---: |
| Vertex GXP programs | 333 | 378 | +45 |
| Fragment GXP programs | 877 | 886 | +9 |
| Total GXP programs | 1,210 | 1,264 | +54 |
| Programs with matching indexed digest | 1,053 | 1,155 | +102 |
| Pack bytes | 5,482,860 | 5,716,320 | +233,460 |

Every previous pack record and index entry is present with identical
contents. The 102 extra index mappings cover the 54 new programs and
48 binaries already present in the old pack. The refreshed pack has
109 records without a matching index digest. The remaining two
per-file captures marked `incomplete` are unchanged and have no pack
record. All 32 programs compiled during the [02.21 survey](tev-survey-02.21.md)
now have archived Cg and GXP files. This also fills the two fragment Cg
gaps from the earlier survey, `17e2c83686863a93_f` and `0da51036f2feca0e_f`.

Both bundled bank files should come from the same capture. Use the new
pair as input to `TWW_VITA_SHADER_BANK_DIR`. The prior five jobs are
candidates for indexed loads if the build emits the same source
identities and keeps the same translator and cache version. Verify on
Vita using the same scene and a separate test cache that lacks those
entries. A repeat with the player's warm cache will prioritize local
hits by design.

| Input from `shaders(2).zip` | Bytes | SHA-256 |
| --- | ---: | --- |
| `cache.pack` | 5,716,320 | `295baace049adbf6af759ec02d61c48d9035297273615faa12c9ff41a3bc6b77` |
| `glsl.index` | 18,480 | `6461c77e726175c852deb09eef09fc9e86bdf062c49b1c1d470e8ad3de746f1e` |
