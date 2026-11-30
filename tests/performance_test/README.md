# Performance tests

Two scripts that measure what Mousiki Plus costs: CPU, memory, start-up time and (for pictures) the frame rate, for the visuals, video, MilkDrop, the track buffer, the spectrogram history, the idle modes and a library of 100,000 tracks. Both write the same report, so a Windows and a Linux / macOS run can be compared row by row.

| Script | For | Needs |
|---|---|---|
| [`mousiki_perf.ps1`](mousiki_perf.ps1) (+ [`run_mousiki_perf.cmd`](run_mousiki_perf.cmd)) | Windows 10 / 11 | PowerShell 5.1+, ffmpeg (Mousiki's own `bin\ffmpeg.exe` is used first), Windows Terminal for picture runs |
| [`mousiki_perf.py`](mousiki_perf.py) | Linux and macOS | Python 3.8+, ffmpeg, a `mousiki` binary |

Every run uses a **throw-away profile** (`HOME` points into the results folder) and Mousiki's **null audio device**, so your settings, history and library are never read or changed, nothing is audible, and runs are comparable between machines. The test media (a 3-minute and a 5-minute MP3, a 720p30 H.264 clip, and 100,000 tagged MP3s made as hard links, which take almost no disk space) are generated with ffmpeg.

## How to run

**Windows** (do not use the machine meanwhile: each run opens a terminal window; plug a laptop in, plan "Balanced" or "High performance"):

```
run_mousiki_perf.cmd -Terminal wt
powershell -ExecutionPolicy Bypass -File .\mousiki_perf.ps1 -Terminal wt -Repeat 3
powershell -ExecutionPolicy Bypass -File .\mousiki_perf.ps1 -Only "buf-*,lowres-*,hist-*,idle-*"
```

`-Terminal wt` uses Windows Terminal (pictures via Sixel, so video and MilkDrop runs report pictures per second); the default `conhost` has no Sixel. Other options: `-Quick` (about 5 minutes), `-Only "<names or wildcards>"`, `-List`, `-Repeat n` (the report shows the median), `-RealAudio`, `-OutDir`, `-Mousiki <path>`. A full run takes 15-25 minutes.

**Linux / macOS** (the script runs Mousiki on a pseudo terminal of its own):

```
python3 mousiki_perf.py --mousiki /path/to/mousiki
python3 mousiki_perf.py --gfx kitty --repeat 3          # Mousiki makes (and counts) real pictures
python3 mousiki_perf.py --quick --only "viz-*,buf-*"
```

A full run takes 30-50 minutes (`--quick`: about 8). `--list` shows the scenarios, `--keep` keeps the generated media. The terminal program's own CPU is not measured on Linux / macOS (there is none in the test). While it runs the script writes `results.partial.json` after every run.

Each run leaves `report.md` (the table below and notes), `results.csv`, `results.json` and one Mousiki log per run in `logs/`.

## What is measured

After a warm-up (10 s) over a fixed window (20 s): CPU of Mousiki, of its child processes (ffmpeg decoders) and (Windows) of the terminal host, in % of **one** core (100 % = one core busy) and in % of the whole machine; the memory of Mousiki at the end (and the highest value seen); the start-up time (start -> `mousiki --status` answers); and, when Mousiki draws pictures, its own frame log (pictures per second, build time per frame, KiB per frame).

| Group | Scenarios |
|---|---|
| Visuals | `idle-paused`, `viz-sphere`, `viz-osci`, `viz-spectro` (+ `-large` at 240x67) |
| Video | `video`, `video-large` (720p30 H.264 in the field) |
| MilkDrop | `milkdrop-default` (480 px, 30 fps), `-large`, `-960-60`, `-320-15`, `-40-presets` |
| Track buffer | `buf-3min-64/24/8`, `buf-5min-64/24/8` (the old default, the new default, the smallest), `lowres-3min/5min` (Low Resource Mode) |
| Spectrogram history | `hist-sphere-on/off`, `hist-spectro-on/off`, `hist-lowres` |
| Idle | `idle-reduce-on/off` (Reduce Motion When Paused), `idle-lowres` |
| Library | `memory-empty`, `memory-play-5min`, `library-first` (no tag cache), `library-second` (tag cache), `library-check` (the *Messy Library?* check: sizes, hashes, duplicate groups) |

## Results

The raw reports are in [`results/windows/`](results/windows) and [`results/linux/`](results/linux) (`report.md`, `results.csv`, `results.json`).

| | Windows | Linux |
|---|---|---|
| Machine | Windows 11 Home, AMD Ryzen 9 7940HS (8 cores / 16 threads), 31 GB, AMD Radeon 780M Graphics | Ubuntu 24.04 in a virtual machine, Intel Xeon @ 2.1 GHz, **2 logical cores**, 7.8 GB |
| Terminal | Windows Terminal 1.25 (Sixel pictures) | pseudo terminal of the script (Kitty graphics on) |
| Script | v1.1 (no buffer / history / idle scenarios) | v1.2, one run |
| Defender | real-time protection on | - |

Read the two columns as two different machines, not as "Windows vs. Linux": the Linux machine has two weak virtual cores (so "machine %" is large and MilkDrop is software-rendered), the Windows machine has 16 threads and a real GPU. What carries over between them is the **shape** of the numbers.

### Windows (Windows 11, Windows Terminal, 140x45; script v1.1)

| Scenario | CPU Mousiki | + children | Terminal | Memory | Notes |
|---|---|---|---|---|---|
| paused, track loaded | 0.4 % | - | 0.3 % | 49 MB | |
| sphere / oscilloscope / spectrogram | 3.4 / 5.7 / 6.8 % | - | 2.4-6.5 % | 60 MB | 240x67: 4.6 / 5.3 % |
| video 720p30 | 38.7 % | 19.8 % (ffmpeg) | 19.1 % | 97 MB | 25 pictures/s, 6 ms and 67 KiB per picture |
| MilkDrop 480 px / 30 fps | 39.3 % | - | 16.4 % | 205 MB | 27 pictures/s |
| MilkDrop 960 px / 60 fps | 60.8 % | - | 18.4 % | 187 MB | 36 pictures/s |
| MilkDrop 320 px / 15 fps | 25.9 % | - | 12.9 % | 198 MB | 15 pictures/s |
| empty library | 0.1 % | - | 0.2 % | 23 MB | |
| playing a 5-minute MP3 | 6.1 % | - | 3.4 % | 60 MB | the 64 MB buffer of the time |
| 100,000 tracks, first start | 71.9 % | - | 0.8 % | 176 MB | up after 1.07 s; the tags are read in the background |
| 100,000 tracks, second start | 0.8 % | - | 0.8 % | 145 MB | up after 0.94 s (tag cache) |
| *Messy Library?* check, 100,000 tracks | 140.6 % | - | 3.9 % | 181 MB | 37.3 s |

What this says:

- **Playing music is cheap**: 3-7 % of one core of a 16-thread machine (0.2-0.4 % of the machine) with a visual on screen; paused it is 0.4 %. Large terminals (240x67) cost no more than the normal size.
- **Video is the expensive part**: 58 % of a core in total, of which a third is the ffmpeg decoder and a third the terminal (Windows Terminal decoding the Sixel pictures). The picture rate is 25 a second at the 30 fps source.
- **MilkDrop** costs 26-61 % of one core depending on size and rate; the picture rate follows the setting (15 / 27 / 36 pictures a second for 15 / 30 / 60 fps, the 60 fps run is limited by the terminal). Its memory (about 200 MB) is projectM's.
- **The library**: 100,000 tracks are listed after about one second (it took about 25 s before the folder scan stopped resolving every file's real path, which makes a virus scanner check each file). The first start keeps one core busy in the background while the tags are read; the second start uses the tag cache and is idle (0.8 %).
- **The *Messy Library?* check** is the slowest thing (37 s for 100,000 files, 1.4 cores busy). Windows Defender's real-time scan (on during the run) very likely is part of that, since the check opens and reads every file; this was not measured separately.

The first Windows run was made with script v1.1, before the buffer, history and idle scenarios existed; those were run later (below).

**Windows, a second run (2026-11-29 23:41, script v1.1, build 5.3.0, classic console `conhost`, Defender real-time on, balanced power plan, null audio device)** on the same machine (Ryzen 9 7940HS, AMD Radeon 780M Graphics, 31 GB RAM). Only one scenario was measured so far (one run, 20 s window after a 10 s warm-up):

| Scenario | CPU Mousiki | + children | Machine | Terminal | Memory | Start-up |
|---|---|---|---|---|---|---|
| idle-paused (track loaded, 140x45) | 1.7 % | 0.0 % | 0.11 % | 0.7 % | 49 MB | 0.90 s |

The memory is the same as in the first run (49 MB). The CPU of the paused player is 1.7 % of a core here against 0.4 % in the first run; the two runs differ in the terminal (the classic console instead of Windows Terminal), so they are not directly comparable, and one 20-second run does not say how much of the difference is noise. Still 0.11 % of the whole machine. The remaining scenarios (`buf-*`, `lowres-*`, `hist-*`, `idle-*`) are still to be run on Windows. (The report's Status column says "running" for this row; the script did not write a final state, the numbers are those of the window.)

**Windows, the buffer, history and idle scenarios (2026-11-30 02:26, script v1.2, same machine; one run each, 20 s window after a 10 s warm-up).** These are the numbers the script printed; its report file was not written because of a script error (a hashtable without an `Aspect` entry under strict mode, fixed in v1.3), so the terminal and the other setup lines of this run are not recorded:

| | CPU of one core | Memory |
|---|---|---|
| 3-minute MP3, Track Buffer 64 MB (the old default: the track is held whole) | 6.6 % | 96 MB |
| 24 MB (the new default: a moving window) | 5.1 % | 60 MB (**-36**) |
| 8 MB (the smallest) | 5.3 % | 44 MB (-52) |
| Low Resource Mode | 3.3 % | 34 MB (-62) |
| 5-minute MP3, 64 MB / 24 MB / 8 MB / Low Resource | 6.4 / 4.2 / 7.3 / 2.9 % | 77 / 60 / 44 / 34 MB |
| spectrogram history on (default) / off, sphere on screen | 4.9 / 4.3 % | 60 / 50 MB (-10) |
| history on / off, spectrogram on screen | 4.6 / 4.4 % | 60 / 61 MB (no difference: it is shown anyway) |
| Low Resource Mode (sphere, no history) | 3.2 % | 34 MB |
| paused, Reduce Motion When Paused on (default) / off | **1.4 / 2.9 %** | 49 / 49 MB |
| paused, Low Resource Mode | **0.8 %** | 33 MB |
| paused, track loaded (`idle-paused`) | 1.8 % | 49 MB |

On Windows the numbers say the same as on Linux: the 24 MB buffer saves 36 MB for a 3-minute track at about the same CPU (the single 8 MB and 5-minute readings are within the noise of a 20-second window: 5.3 % and 7.3 % against 5.1 % and 4.2 %), Low Resource Mode takes the process from 96 MB to 34 MB (-62, the same saving as on Linux) and the CPU from 5-6 % to about 3 %, the spectrogram history costs about 10 MB while another visual is shown, and Reduce Motion When Paused halves the CPU of a paused player (1.4 % against 2.9 %). The absolute memory is higher than on Linux (49 MB paused, 60 MB with the default buffer, against 40 and 51 MB), which is mostly the Windows runtime and its DLLs.

### Linux (Ubuntu 24.04 VM, 2 virtual cores, `--gfx kitty`; script v1.2)

| Scenario | CPU Mousiki | + children | Memory | Notes |
|---|---|---|---|---|
| paused, track loaded | 1.1 % | - | 40 MB | |
| sphere / oscilloscope / spectrogram | 5.1 / 5.5 / 5.3 % | - | 50-51 MB | 240x67: 6.9 / 7.0 % |
| video 720p30 | 45.5 % | 13.8 % | 90 MB | 25 pictures/s, 7.6 ms, 61 KiB per picture |
| MilkDrop 480 px / 30 fps | 90.7 % | - | 182 MB | 27.5 pictures/s (software-rendered on this VM) |
| MilkDrop 960 px / 60 fps | 135.7 % | - | 185 MB | 44 pictures/s |
| MilkDrop 320 px / 15 fps | 42.2 % | - | 206 MB | 15 pictures/s |
| empty library | 0.9 % | - | 13 MB | |
| playing a 5-minute MP3 | 5.7 % | - | 51 MB | the 24 MB buffer |
| 100,000 tracks, first / second start | 1.0 / 1.1 % | - | 118 MB | up after 0.75 / 0.54 s |
| *Messy Library?* check, 100,000 tracks | 95.3 % | - | 158 MB | **9.1 s** |

**Buffer, spectrogram history and idle** (the same track or screen, one setting changed; Windows and Linux):

| | Memory | CPU of one core |
|---|---|---|
| 3-minute MP3, Track Buffer 64 MB (the old default, the track is held whole) | 87 MB | 5.0 % |
| 24 MB (the new default: a moving window) | 51 MB (**-36**) | 5.5 % |
| 8 MB (the smallest) | 35 MB (-52) | 5.5 % |
| Low Resource Mode | 25 MB (-62) | 2.9 % |
| 5-minute MP3, 64 MB / 24 MB / 8 MB / Low Resource | 68 / 51 / 35 / 26 MB | 5.5 / 5.6 / 5.9 / 3.1 % |
| spectrogram history on (default) / off, sphere on screen | 51 / 41 MB (-10) | 4.9 / 4.3 % |
| history on / off, spectrogram on screen | 51 / 52 MB (no difference: it is shown anyway) | 5.6 / 5.9 % |
| Low Resource Mode (no history) | 25 MB | 2.7 % |
| paused, Reduce Motion When Paused on (default) / off | 40 / 40 MB | **1.0 / 3.2 %** |
| paused, Low Resource Mode | 24 MB | 1.1 % |

What this says:

- **The smaller default buffer saves memory without costing CPU.** A 3-minute stereo MP3 is about 63 MB decoded: at the old 64 MB it was held whole (87 MB for the process), at the new 24 MB a moving window (51 MB). A longer track (5 minutes) was already a window at 64 MB, so there the saving is 17 MB. The CPU difference (+0.1 to +0.5 points) is within the noise of a 20-second window.
- **Low Resource Mode** halves the CPU (about 3 % instead of 5.5 %) and takes the process from 51 to 25 MB: 8 MB buffer, no spectrogram history, at most 15 frames a second.
- **The spectrogram history** (it keeps the spectrogram analysing while another visual is on screen) costs about 10 MB and 0.6 points of CPU; with the spectrogram on screen it makes no difference.
- **Reduce Motion When Paused** is worth it: a paused player uses 1.0 % instead of 3.2 % of a core (the screen redraws less while nothing moves).
- **The library check is faster on Linux** (9.1 s vs. 37 s): no real-time virus scanner opens each file, and the files and the disk cache of the VM are fast. (It was not measured why the Windows run is four times slower; the virus scanner is the main suspect.) Start-up with 100,000 tracks is under one second on both.
- **Video and MilkDrop** cost a similar share of a core on both systems for video (45 % + 14 % children vs. 39 % + 20 %), and about twice as much for MilkDrop on the VM (no GPU): projectM renders in software there. With a real GPU, as on the Windows machine, MilkDrop is much cheaper.

### Windows vs. Linux, in short

| | Windows (16 threads, GPU) | Linux (2 vCPU) |
|---|---|---|
| Music with a visual | 3-7 % of a core, 60 MB | 5-7 % of a core, 50 MB |
| Paused | 0.4 %, 49 MB | 1.1 %, 40 MB |
| Video 720p30 | 58 % (+19 % terminal), 97 MB | 59 %, 90 MB |
| MilkDrop 480 px / 30 fps | 39 % (+16 % terminal), 205 MB | 91 %, 182 MB |
| 100,000 tracks, start | 1.07 s / 0.94 s | 0.75 s / 0.54 s |
| *Messy Library?* check | 37.3 s | 9.1 s |

The differences come from the machines (cores, GPU, virus scanner), not from the program: where the work is the same (playback, visuals, video decoding, memory) the numbers agree.

## Caveats

- One run of 20 seconds per scenario (the Windows run: 1, the Linux run: 1; use `-Repeat 3` / `--repeat 3` for a median). Differences of a few tenths of a point are noise.
- The library runs use hard links of a few files, so the disk cache is warm and nearly every file is an identical copy (the worst case for duplicate groups); a first start from a cold disk or a network share is slower.
- Windows Terminal is one process for all its windows: the terminal column also counts your other tabs.
- Not covered: lyrics on, audio books, radio (`mousiki_radio`), a second MilkDrop window, the wide three-pane layout.

## macOS results are welcome

There is no macOS result here yet. If you run `mousiki_perf.py` on a Mac (`python3 mousiki_perf.py --mousiki /path/to/mousiki`, add `--repeat 3` if you can), please post the `report.md` (and `results.json`) in the project's **GitHub Discussions**, with the Mac model, the macOS version and the terminal you use. The same goes for other Windows and Linux machines, and for the Windows run of the buffer, history and idle scenarios (`-Only "buf-*,lowres-*,hist-*,idle-*"`). Results that arrive will be added to this folder.
