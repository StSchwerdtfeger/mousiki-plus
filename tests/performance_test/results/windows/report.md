# Mousiki Plus performance runs (Windows)

Measured with `mousiki_perf.ps1` on 2026-11-29 05:32.

| | |
|---|---|
| Mousiki | Mousiki Plus v5.2.0 (C:\Users\stsch\mousiki\build\Release\mousiki.exe) |
| Windows | Microsoft Windows 11 Home 10.0.26200 (build 26200) |
| CPU | AMD Ryzen 9 7940HS w/ Radeon 780M Graphics - 8 cores / 16 threads |
| RAM | 31,2 GB |
| GPU | NVIDIA GeForce RTX 4090 Laptop GPU (driver 32.0.16.2124); AMD Radeon 780M Graphics (driver 31.0.14084.3001) |
| Power plan | GUID des Energieschemas: 381b4222-f694-41f0-9685-ff5bb260df2e  (Ausbalanciert) |
| Terminal | Windows Terminal 1.25.3131.0 |
| Audio | null device (MOUSIKI_NULL_AUDIO=1) |
| Defender realtime | on |
| Results drive | C: NTFS, Fixed |
| ffmpeg | ffmpeg version N-125875-g5d4d3bdc61-20260731 Copyright (c) 2000-2026 the FFmpeg developers |
| MilkDrop files | found (projectM-4.dll, milkdrop\presets) |
| Script | mousiki_perf.ps1 v1.1, warm-up 10 s, window 20 s, repeat 1 |

CPU is in % of one logical core (100 % = one core busy), the median over 1 run(s); "machine" = the same in % of all 16 threads.
Memory is mousiki.exe's working set at the end of the window (max = the highest seen during the run).
Pictures/s, build ms and KiB per frame come from Mousiki's own frame log and only appear while it draws pictures (Sixel).

| Scenario | Shows | Size | Startup s | CPU player | CPU children | CPU total | machine | CPU terminal | Memory MB | max MB | Pictures/s | build ms | KiB/frame | Tracks | Check s | Status |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| idle-paused | track loaded, paused | 140x45 | 0.85 | 0.4 % | 0.0 % | 0.4 % | 0.03 % | 0.3 % | 49 | 50 | - | - | - | - | - | running |
| viz-sphere | playing, sphere | 140x45 | 1.57 | 3.4 % | 0.0 % | 3.4 % | 0.21 % | 2.7 % | 60 | 60 | - | - | - | - | - | playing |
| viz-osci | playing, oscilloscope | 140x45 | 1.72 | 5.7 % | 0.0 % | 5.7 % | 0.36 % | 2.4 % | 61 | 61 | - | - | - | - | - | playing |
| viz-spectro | playing, spectrogram | 140x45 | 1.43 | 6.8 % | 0.0 % | 6.8 % | 0.43 % | 6.5 % | 60 | 61 | - | - | - | - | - | playing |
| viz-osci-large | playing, oscilloscope | 240x67 | 1.68 | 4.6 % | 0.0 % | 4.6 % | 0.29 % | 3.8 % | 60 | 60 | - | - | - | - | - | playing |
| viz-spectro-large | playing, spectrogram | 240x67 | 1.62 | 5.3 % | 0.0 % | 5.3 % | 0.33 % | 5.7 % | 60 | 61 | - | - | - | - | - | playing |
| video | 720p30 H.264 video in the field | 140x45 | 1.60 | 38.7 % | 19.8 % | 58.5 % | 3.66 % | 19.1 % | 97 | 97 | 25.2 | 6.2 | 67 | - | - | playing |
| video-large | 720p30 H.264 video in the field | 240x67 | 1.41 | 30.0 % | 14.9 % | 44.9 % | 2.81 % | 12.3 % | 97 | 97 | 25.2 | 5.8 | 69 | - | - | playing |
| milkdrop-default | MilkDrop, 480 px, 30 fps (defaults) | 140x45 | 1.52 | 39.3 % | 0.0 % | 39.3 % | 2.46 % | 16.4 % | 205 | 205 | 27.0 | 4.5 | 107 | - | - | playing |
| milkdrop-large | MilkDrop, 480 px, 30 fps (defaults) | 240x67 | 1.47 | 35.6 % | 0.0 % | 35.6 % | 2.23 % | 11.4 % | 200 | 201 | 21.3 | 5.0 | 155 | - | - | playing |
| milkdrop-960-60 | MilkDrop, 960 px, 60 fps | 140x45 | 1.37 | 60.8 % | 0.0 % | 60.8 % | 3.80 % | 18.4 % | 187 | 187 | 35.6 | 4.9 | 126 | - | - | playing |
| milkdrop-320-15 | MilkDrop, 320 px, 15 fps | 140x45 | 1.44 | 25.9 % | 0.0 % | 25.9 % | 1.62 % | 12.9 % | 198 | 201 | 15.2 | 6.7 | 229 | - | - | playing |
| milkdrop-40-presets | MilkDrop, 480 px, 30 fps, only 40 presets | 140x45 | 1.48 | 42.8 % | 0.0 % | 42.8 % | 2.68 % | 13.0 % | 181 | 181 | 21.3 | 4.6 | 97 | - | - | playing |
| memory-empty | empty library, nothing playing | 140x45 | 0.44 | 0.1 % | 0.0 % | 0.1 % | 0.00 % | 0.2 % | 23 | 23 | - | - | - | - | - | running |
| memory-play-5min | playing a 5-minute MP3 | 140x45 | 1.44 | 6.1 % | 0.0 % | 6.1 % | 0.38 % | 3.4 % | 60 | 60 | - | - | - | - | - | playing |
| library-first | 100000 tracks, first start (no tag cache) | 140x45 | 1.07 | 71.9 % | 0.0 % | 71.9 % | 4.50 % | 0.8 % | 176 | 195 | - | - | - | 100000 | - | running |
| library-second | 100000 tracks, second start (tag cache) | 140x45 | 0.94 | 0.8 % | 0.0 % | 0.8 % | 0.05 % | 0.8 % | 145 | 197 | - | - | - | 100000 | - | running |
| library-check | 100000 tracks, Messy Library? check (sizes, hashes, duplicate groups) | 140x45 | 1.06 | 140.6 % | 0.0 % | 140.6 % | 8.79 % | 3.9 % | 181 | 194 | - | - | - | 100000 | 37.3 | check done |

Notes

- Every run used a throw-away profile (HOME inside the results folder), lyrics and the update check off, the help wizard skipped.
- Startup = from starting the terminal window until Mousiki answers `mousiki --status` (playing, when the run plays). Mousiki scans its music folders before it answers, so in the library runs this is also the time until the list is there.
- Not covered by this script: lyrics on, audio books, radio (mousiki_radio), a second MilkDrop window, the wide three-pane layout. Windows' own console (conhost) has no Sixel, so picture runs need Windows Terminal.
- library-check = time from `mousiki --cmd library-check` until the check is done; the library is hard links of a few files, so nearly every file is an identical copy (the worst case for duplicate groups).
- The library runs use 100000 tagged MP3s made as hard links of a few files: the disk cache is warm, so a first start from a cold disk or a network share is slower. Windows Defender (realtime: on) scans files Mousiki opens the first time.
- Windows Terminal is one process for all its windows: the terminal CPU also counts other open tabs.
- Raw data: results.csv / results.json; each run's Mousiki log: logs\.
