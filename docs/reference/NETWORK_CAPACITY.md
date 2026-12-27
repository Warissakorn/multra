# How large a network the editor and a run carry

Measured 2026-12-27 (D881, D882; zoom again after D886, below), Release build, Linux, 4 cores, the window drawn off screen at 1500 × 900. Networks are
separate copies of the shipped urban corridor side by side (8 junctions, 60 Links, 112 Connectors, 164 routes each).
Times on Windows will differ; the owner has not judged them. Nothing here sets a limit in the program.

| Junctions | Open | One edit, without redrawing the panels | Pan step | Zoom step | Mouse move | Run of 4,500 s |
|---:|---:|---:|---:|---:|---:|---:|
| 8 | 0.3 s | 0.04 s | 7 ms | 13 ms | 1 ms | 7 s |
| 16 | 0.3 s | 0.09 s | 11 ms | 21 ms | 1 ms | not measured |
| 32 | 0.8 s | 0.25 s | 6 ms | 20 ms | 2 ms | 43 s |
| 64 | 2.2 s | 0.75 s | 10 ms | 43 ms | 4 ms | 99 s |
| 128 | 5.8 s | 1.9 s | 17 ms | 93 ms | 10 ms | not measured |

Pan, zoom and mouse are medians of 60 steps at the zoom that fits the network's opening view. A run is `multra-cli`
over 4,500 simulated seconds.

Measured again on 2026-12-27 after D882. The machine was about a quarter faster that day (pan and zoom, which D882 does
not touch, fell by that much), so of the falls below only the rest is the change's. After D881 alone, on 2026-12-26:
an edit took 0.07, 0.5, 1.8 and 5.3 s at 8, 32, 64 and 128 junctions; a run took 18 s at 8 junctions, 116 s at 32, and
did not finish in 250 s at 64. Before D881's last steps the same probe opened 32 junctions in 28.6 s (while another
build ran).

**After D886,** old and new program measured one after the other on a slower machine, so compare across a row, not with the table above:

| Junctions | Zoom step | Ten wheel steps that arrive together | Mouse move |
|---:|---:|---:|---:|
| 8 | 16 → 15 ms | 91 → 19 ms | 1 → 1 ms |
| 64 | 51 → 41 ms | 697 → 117 ms | 5 → 4 ms |
| 128 | 120 → 83 ms | 1,745 → 186 ms | 14 → 10 ms |

Steps that arrive before the next paint are drawn once. The picture is the same pixel for pixel at four zooms of each network.

**What this means.** To about 64 junctions the editor stays quick. At 128 an edit takes about two seconds and a single zoom
step is felt. What still grows with the network: the check of the whole document after every edit, rebuilding the whole
drawing at each zoom step, and a run, which moves every vehicle each step (about 46 times real time at 64 junctions).
