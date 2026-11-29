# Wind Waker Vita 02.21 shader survey

This Vita sample used WORLD at 100% resolution and draw distance, with FAST fog, PIXEL texture coordinates, CMPR as DXT1 and float TEV. It covers the sea sectors 11–13 and five interiors. The counts below use complete survey windows 5–242, starting after the first gameplay entry. Per-sector figures exclude windows that cross a stage or room transition. Repeated views contribute in proportion to their draw count.

The sample contains 13,498,274 replayed draw packets, 120 structural TEV families, 167 fragment hashes and 197 vertex hashes. The top five TEV families account for 42.0% of packets and the top ten for 61.0%. The Cg archive contains 165 of the 167 observed fragment hashes, accounting for 99.998% of packets. The survey reported no table overflow or skipped base frames and logged 144 packets whose pipelines could not bind. Packet and index counts measure usage. GPU timings need a separate test.

## First fixed fragment candidate for direct draws

WORLD submitted 1,039,831 draw packets. Family `f4a97dca6b1879ff` accounted for 550,576 of those packets (52.9%) and 807,796,053 of 1,007,112,705 submitted indices (80.2%). It covers 70.2%, 58.0%, and 43.9% of WORLD packets in complete windows for sectors 11, 12, and 13, respectively.

All six observed WORLD fragment variants for this family have the same two emitted TEV stages and the same fast fog logic. They split into two alpha paths in this sample.

| Fragment variant | WORLD packets | Alpha test |
| --- | ---: | --- |
| `e95d5cb915c71d7c` | 489,907 | Always |
| `8af17f44af417540` | 25 | Always |
| `c51f1f55bc5b18a6` | 251 | Always |
| `5d506b76b85816d0` | 41,344 | Greater or equal |
| `e49c7b41560007cb` | 125 | Greater or equal |
| `33eafc270cc122ec` | 18,924 | Greater or equal |

Start with the alpha-always path (47.1% of WORLD packets in the sample). Verify the vertex/fragment interface, uniform bindings, texture coordinates and texture lookup inputs before substituting a fixed shader. Keep the alpha-test path available for cutouts and preserve fog and raster state. Repeated texture reads are a candidate for simplification when sampler and coordinates match. The most frequent fragment overall, `f2a4266a623fd9de`, runs only via ordinary GX in this sample and averages around 1 pipeline bind per 108 packets. A fixed WORLD shader does not cover those draws.

## Cold shader compilation

The log shows 32 successful runtime compilations, including 29 vertex programs. The compiler reported 88.7 seconds of accumulated job time, and two vertex invocations took 23.3 and 22.6 seconds. These figures are compiler time across jobs. The log also records four watchdog warnings that recovered. Prioritize measuring how much an offline bank reduces those pauses. Check whether newly compiled vertex variants can share layouts and uniform interfaces before merging them. The previous Cg archive does not include the 29 vertex programs compiled in this capture.

Test the fixed path on the same save, view and settings, with a warmed cache for an FPS comparison. Measure cold compilation separately and keep a runtime fallback for unsupported layouts and material state.
