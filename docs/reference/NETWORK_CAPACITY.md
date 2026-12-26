# How large a network the editor and a run carry

Measured 2026-12-26 (D881), Release build, Linux, 4 cores, the window drawn off screen at 1500 × 900. Networks are
separate copies of the shipped urban corridor side by side (8 junctions, 60 Links, 112 Connectors, 164 routes each).
Times on Windows will differ; the owner has not judged them. Nothing here sets a limit in the program.

| Junctions | Open | One edit, without redrawing the panels | Pan step | Zoom step | Mouse move |
|---:|---:|---:|---:|---:|---:|
| 8 | 0.45 s | 0.07 s | 9 ms | 16 ms | 1 ms |
| 16 | 0.5 s | 0.16 s | 14 ms | 27 ms | 2 ms |
| 32 | 1.2 s | 0.5 s | 8 ms | 27 ms | 3 ms |
| 64 | 3.8 s | 1.8 s | 13 ms | 62 ms | 7 ms |
| 128 | 11.2 s | 5.3 s | 25 ms | 135 ms | 16 ms |

Pan, zoom and mouse are medians of 60 steps at the zoom that fits the network's opening view. Part way through D881's
work the same probe opened 8 junctions in 1.8 s and 32 in 28.6 s (the second while another build ran).

**A run** of 4,500 simulated seconds by `multra-cli`: 8 junctions 18 s (250 times real time), 32 junctions 116 s
(39 times); 64 did not finish in 250 s. A run's cost grows faster than the network; D881 did not change it.

**What this means.** To about 32 junctions the editor stays quick. At 64 an edit takes about two seconds and a zoom step
is felt; at 128 editing is slow. What still grows faster than the network: the check of routes after every edit,
and rebuilding the whole drawing at each zoom step.
