# Mousiki Plus performance runs (Linux)

Measured with `mousiki_perf.py` on 2026-11-29 05:49.

| | |
|---|---|
| Mousiki | Mousiki Plus v5.2.0 (/home/claude/mp/build/mousiki) |
| OS | Ubuntu 24.04.5 LTS (kernel 6.18.44-fc-v880) |
| CPU | Intel(R) Xeon(R) Processor @ 2.10GHz - 2 logical cores |
| RAM | 7.8 GB |
| Terminal | pseudo terminal made by the script (Kitty graphics on) |
| Audio | null device (MOUSIKI_NULL_AUDIO=1) |
| ffmpeg | ffmpeg version 6.1.1-3ubuntu5 Copyright (c) 2000-2023 the FFmpeg developers |
| Script | mousiki_perf.py v1.2, warm-up 10 s, window 20 s, repeat 1 |
| MilkDrop files | found (/usr/local/share/projectM/presets) |

CPU is in % of one logical core (100 % = one core busy), the median over 1 run(s); "machine" = the same in % of all 2 threads.
Memory is mousiki's resident set at the end of the window (max = the highest seen during the run); private = its private memory.
The terminal program's own CPU is not measured here (there is none: Mousiki runs on a pseudo terminal made by the script).
Pictures/s, build ms and KiB per frame come from Mousiki's own frame log and only appear while it draws pictures (`--gfx kitty`).

| Scenario | Shows | Size | Startup s | CPU player | CPU children | CPU total | machine | Memory MB | private MB | max MB | Pictures/s | build ms | KiB/frame | Tracks | Check s | Status |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| idle-paused | track loaded, paused | 140x45 | 0.33 | 1.1 % | 0.0 % | 1.1 % | 0.55 % | 40 | 37 | 40 | - | - | - | - | - | running |
| viz-sphere | playing, sphere | 140x45 | 0.43 | 5.1 % | 0.0 % | 5.1 % | 2.53 % | 50 | 48 | 50 | - | - | - | - | - | playing |
| viz-osci | playing, oscilloscope | 140x45 | 0.43 | 5.5 % | 0.0 % | 5.5 % | 2.76 % | 51 | 48 | 51 | - | - | - | - | - | playing |
| viz-spectro | playing, spectrogram | 140x45 | 0.42 | 5.3 % | 0.0 % | 5.3 % | 2.63 % | 51 | 49 | 51 | - | - | - | - | - | playing |
| viz-osci-large | playing, oscilloscope | 240x67 | 0.42 | 6.9 % | 0.0 % | 6.9 % | 3.43 % | 52 | 49 | 52 | - | - | - | - | - | playing |
| viz-spectro-large | playing, spectrogram | 240x67 | 0.42 | 7.0 % | 0.0 % | 7.0 % | 3.48 % | 52 | 49 | 52 | - | - | - | - | - | playing |
| video | 720p30 H.264 video in the field | 140x45 | 0.43 | 45.5 % | 13.8 % | 59.3 % | 29.63 % | 90 | 86 | 90 | 25.1 | 7.6 | 61 | - | - | playing |
| video-large | 720p30 H.264 video in the field | 240x67 | 0.43 | 39.3 % | 13.4 % | 52.7 % | 26.36 % | 90 | 86 | 90 | 25.2 | 6.3 | 50 | - | - | playing |
| milkdrop-default | MilkDrop, 480 px, 30 fps (defaults) | 140x45 | 0.84 | 90.7 % | 0.0 % | 90.7 % | 45.34 % | 182 | 179 | 182 | 27.5 | 9.4 | 151 | - | - | playing |
| milkdrop-large | MilkDrop, 480 px, 30 fps (defaults) | 240x67 | 0.42 | 95.1 % | 0.0 % | 95.1 % | 47.53 % | 186 | 183 | 186 | 28.5 | 12.2 | 169 | - | - | playing |
| milkdrop-960-60 | MilkDrop, 960 px, 60 fps | 140x45 | 0.42 | 135.7 % | 0.0 % | 135.7 % | 67.85 % | 185 | 182 | 185 | 44.3 | 12.2 | 158 | - | - | playing |
| milkdrop-320-15 | MilkDrop, 320 px, 15 fps | 140x45 | 0.43 | 42.2 % | 0.0 % | 42.2 % | 21.08 % | 206 | 204 | 206 | 15.2 | 6.8 | 63 | - | - | playing |
| milkdrop-40-presets | MilkDrop, 480 px, 30 fps, only 40 presets | 140x45 | 0.42 | 84.2 % | 0.0 % | 84.2 % | 42.08 % | 179 | 176 | 179 | 29.2 | 10.6 | 185 | - | - | playing |
| buf-3min-64 | 3-min MP3, Track Buffer 64 MB (the old default: held whole) | 140x45 | 0.43 | 5.0 % | 0.0 % | 5.0 % | 2.51 % | 87 | 84 | 87 | - | - | - | - | - | playing |
| buf-3min-24 | 3-min MP3, Track Buffer 24 MB (the new default: a window) | 140x45 | 0.43 | 5.5 % | 0.0 % | 5.5 % | 2.73 % | 51 | 48 | 51 | - | - | - | - | - | playing |
| buf-3min-8 | 3-min MP3, Track Buffer 8 MB (the smallest) | 140x45 | 0.43 | 5.5 % | 0.0 % | 5.5 % | 2.73 % | 35 | 32 | 35 | - | - | - | - | - | playing |
| lowres-3min | 3-min MP3, Low Resource Mode | 140x45 | 0.42 | 2.9 % | 0.0 % | 2.9 % | 1.47 % | 25 | 23 | 35 | - | - | - | - | - | playing |
| buf-5min-64 | 5-min MP3, Track Buffer 64 MB (the old default) | 140x45 | 0.43 | 5.5 % | 0.0 % | 5.5 % | 2.73 % | 68 | 65 | 68 | - | - | - | - | - | playing |
| buf-5min-24 | 5-min MP3, Track Buffer 24 MB (the new default) | 140x45 | 0.42 | 5.6 % | 0.0 % | 5.6 % | 2.80 % | 51 | 49 | 51 | - | - | - | - | - | playing |
| buf-5min-8 | 5-min MP3, Track Buffer 8 MB | 140x45 | 0.42 | 5.9 % | 0.0 % | 5.9 % | 2.95 % | 35 | 33 | 35 | - | - | - | - | - | playing |
| lowres-5min | 5-min MP3, Low Resource Mode | 140x45 | 0.43 | 3.1 % | 0.0 % | 3.1 % | 1.57 % | 26 | 23 | 35 | - | - | - | - | - | playing |
| hist-sphere-on | playing, sphere on screen, SpectroHistory=true (the default) | 140x45 | 0.42 | 4.9 % | 0.0 % | 4.9 % | 2.43 % | 51 | 49 | 51 | - | - | - | - | - | playing |
| hist-sphere-off | playing, sphere on screen, SpectroHistory=false | 140x45 | 0.42 | 4.3 % | 0.0 % | 4.3 % | 2.16 % | 41 | 38 | 50 | - | - | - | - | - | playing |
| hist-spectro-on | playing, spectrogram on screen, SpectroHistory=true | 140x45 | 0.44 | 5.6 % | 0.0 % | 5.6 % | 2.81 % | 51 | 49 | 51 | - | - | - | - | - | playing |
| hist-spectro-off | playing, spectrogram on screen, SpectroHistory=false | 140x45 | 0.43 | 5.9 % | 0.0 % | 5.9 % | 2.93 % | 52 | 49 | 52 | - | - | - | - | - | playing |
| hist-lowres | playing, sphere, Low Resource Mode (no history) | 140x45 | 0.42 | 2.7 % | 0.0 % | 2.7 % | 1.34 % | 25 | 23 | 35 | - | - | - | - | - | playing |
| idle-reduce-on | paused, Reduce Motion When Paused on (the default) | 140x45 | 0.22 | 1.0 % | 0.0 % | 1.0 % | 0.52 % | 40 | 38 | 40 | - | - | - | - | - | running |
| idle-reduce-off | paused, Reduce Motion When Paused off | 140x45 | 0.21 | 3.2 % | 0.0 % | 3.2 % | 1.59 % | 40 | 38 | 40 | - | - | - | - | - | running |
| idle-lowres | paused, Low Resource Mode | 140x45 | 0.21 | 1.1 % | 0.0 % | 1.1 % | 0.55 % | 24 | 22 | 24 | - | - | - | - | - | running |
| memory-empty | empty library, nothing playing | 140x45 | 0.21 | 0.9 % | 0.0 % | 0.9 % | 0.47 % | 13 | 11 | 13 | - | - | - | - | - | running |
| memory-play-5min | playing a 5-minute MP3 | 140x45 | 0.43 | 5.7 % | 0.0 % | 5.7 % | 2.86 % | 51 | 49 | 51 | - | - | - | - | - | playing |
| library-first | 100000 tracks, first start (no tag cache) | 140x45 | 0.75 | 1.0 % | 0.0 % | 1.0 % | 0.52 % | 118 | 115 | 123 | - | - | - | 100000 | - | running |
| library-second | 100000 tracks, second start (tag cache) | 140x45 | 0.54 | 1.1 % | 0.0 % | 1.1 % | 0.55 % | 118 | 115 | 156 | - | - | - | 100000 | - | running |
| library-check | 100000 tracks, Messy Library? check (sizes, hashes, duplicate groups) | 140x45 | 0.74 | 95.3 % | 0.0 % | 95.3 % | 47.66 % | 158 | 155 | 158 | - | - | - | 100000 | 9.1 | check done |

## Buffer, spectrogram history and idle

The same track or screen with the setting changed; the differences are against the first row of each group (the old default for the buffer, the history on, Reduce Motion on).

**buffer 3 min**

| Scenario | Setting | Memory MB | diff MB | private MB | max MB | CPU total | diff CPU |
|---|---|---|---|---|---|---|---|
| buf-3min-64 | 3-min MP3, Track Buffer 64 MB (the old default: held whole) | 87 | (base) | 84 | 87 | 5.0 % | (base) |
| buf-3min-24 | 3-min MP3, Track Buffer 24 MB (the new default: a window) | 51 | -36 | 48 | 51 | 5.5 % | +0.5 |
| buf-3min-8 | 3-min MP3, Track Buffer 8 MB (the smallest) | 35 | -52 | 32 | 35 | 5.5 % | +0.5 |
| lowres-3min | 3-min MP3, Low Resource Mode | 25 | -62 | 23 | 35 | 2.9 % | -2.1 |

**buffer 5 min**

| Scenario | Setting | Memory MB | diff MB | private MB | max MB | CPU total | diff CPU |
|---|---|---|---|---|---|---|---|
| buf-5min-64 | 5-min MP3, Track Buffer 64 MB (the old default) | 68 | (base) | 65 | 68 | 5.5 % | (base) |
| buf-5min-24 | 5-min MP3, Track Buffer 24 MB (the new default) | 51 | -17 | 49 | 51 | 5.6 % | +0.1 |
| buf-5min-8 | 5-min MP3, Track Buffer 8 MB | 35 | -33 | 33 | 35 | 5.9 % | +0.4 |
| lowres-5min | 5-min MP3, Low Resource Mode | 26 | -42 | 23 | 35 | 3.1 % | -2.4 |

**spectrogram history**

| Scenario | Setting | Memory MB | diff MB | private MB | max MB | CPU total | diff CPU |
|---|---|---|---|---|---|---|---|
| hist-sphere-on | playing, sphere on screen, SpectroHistory=true (the default) | 51 | (base) | 49 | 51 | 4.9 % | (base) |
| hist-sphere-off | playing, sphere on screen, SpectroHistory=false | 41 | -10 | 38 | 50 | 4.3 % | -0.6 |
| hist-spectro-on | playing, spectrogram on screen, SpectroHistory=true | 51 | (base) | 49 | 51 | 5.6 % | +0.7 |
| hist-spectro-off | playing, spectrogram on screen, SpectroHistory=false | 52 | +1 | 49 | 52 | 5.9 % | +1.0 |
| hist-lowres | playing, sphere, Low Resource Mode (no history) | 25 | -26 | 23 | 35 | 2.7 % | -2.2 |

**idle**

| Scenario | Setting | Memory MB | diff MB | private MB | max MB | CPU total | diff CPU |
|---|---|---|---|---|---|---|---|
| idle-reduce-on | paused, Reduce Motion When Paused on (the default) | 40 | (base) | 38 | 40 | 1.0 % | (base) |
| idle-reduce-off | paused, Reduce Motion When Paused off | 40 | (base) | 38 | 40 | 3.2 % | +2.2 |
| idle-lowres | paused, Low Resource Mode | 24 | -16 | 22 | 24 | 1.1 % | +0.1 |

A track whose decoded audio is not bigger than the Track Buffer is held whole (a 3-minute stereo MP3 is about 63 MB decoded: whole at 64 MB, a window at 24 and 8); a bigger one plays from a moving window as long as the buffer holds (20 s to 2 min). SpectroHistory keeps the spectrogram analysing while another visual is on screen (about 11 MB); Low Resource Mode switches it off, caps the buffer at 8 MB and the screen at 15 fps.

Notes

- Every run used a throw-away profile (HOME inside the results folder), lyrics and the update check off, the help wizard skipped.
- Startup = from starting Mousiki until it answers `mousiki --status` (playing, when the run plays); `--status` itself takes about half a second, so this is accurate to that. Mousiki scans its music folders before it answers, so in the library runs this is also the time until the list is there.
- Not covered: lyrics on, audio books, radio (mousiki_radio), a second MilkDrop window, the wide three-pane layout.
- library-check = time from `mousiki --cmd library-check` until the check is done; the library is hard links of a few files, so nearly every file is an identical copy (the worst case for duplicate groups).
- The library runs use 100000 tagged MP3s made as hard links of a few files: the disk cache is warm, so a first start from a cold disk or a network share is slower.
- Raw data: results.csv / results.json; each run's Mousiki log: logs/.
