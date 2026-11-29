#!/usr/bin/env python3
"""
Mousiki Plus performance runs for Linux and macOS: CPU, memory and startup time for the visuals, video, MilkDrop,
the track buffer, the spectrogram history, the idle modes and a large library. Writes results.csv, results.json,
report.md and every run's log. The same scenarios (and the same report) as mousiki_perf.ps1 for Windows.

Every run uses its own throw-away profile (HOME points into the results folder), so your own settings, history and
library are never read or changed. The test media are made with ffmpeg: a 3-minute music-like MP3, a 5-minute MP3, a
720p30 H.264 clip and, for the library runs, N tagged MP3s made as hard links (they take almost no disk space).

Mousiki runs on a pseudo terminal made by this script (140x45 or 240x67 characters), with its null audio device, so the
runs are silent and comparable. The terminal side (the CPU of the terminal program that draws what Mousiki sends) is not
measured here: unlike Windows Terminal in mousiki_perf.ps1, there is none. With --gfx kitty Mousiki is told that the
terminal speaks the Kitty graphics protocol, so it makes (and counts) real pictures for the video and MilkDrop runs.

Measured per run, after a warm-up, over a fixed window: CPU of mousiki and its child processes (ffmpeg decoders ...) in %
of ONE core and of the whole machine; memory of mousiki (resident set at the end, private memory at the end, highest
resident set seen); the startup time (start -> `mousiki --status` answers, playing when the run plays); with --gfx kitty its
own frame log (pictures per second, build time per frame, KiB per frame).

Do not use the machine while it runs. A full run takes about 30-50 minutes (--quick: about 8). Needs Python 3.8+, ffmpeg and
a mousiki binary; Linux reads /proc (nothing else to install), macOS uses `ps` (or psutil when installed).

  python3 mousiki_perf.py --mousiki /path/to/mousiki
  python3 mousiki_perf.py --quick --only "viz-*,buf-*"
  python3 mousiki_perf.py --repeat 3 --library-tracks 100000
"""
import argparse, csv, json, os, platform, pty, re, shutil, signal, statistics, struct, subprocess, sys, termios, fcntl, threading, time
from datetime import datetime

SCRIPT_VERSION = "1.2"
FIELDS = ["Scenario", "Run", "Description", "Size", "Terminal", "StartupSec", "CpuPlayerPct", "CpuChildrenPct", "CpuTotalPct", "CpuMachinePct",
          "CpuTerminalPct", "WorkingSetMB", "PrivateMB", "MaxWorkingSetMB", "Threads", "PicturesPerSec", "FrameBuildMs", "KiBPerFrame",
          "MilkDropFrameMs", "Tracks", "CheckSec", "Status", "WindowSec"]


def parse_args():
    p = argparse.ArgumentParser(description="Mousiki Plus performance runs for Linux and macOS")
    p.add_argument("--mousiki", default="", help="path of the mousiki binary (default: next to this script, build/mousiki of the repository, then PATH)")
    p.add_argument("--cols", type=int, default=140); p.add_argument("--rows", type=int, default=45)
    p.add_argument("--large-cols", type=int, default=240); p.add_argument("--large-rows", type=int, default=67)
    p.add_argument("--warmup", type=int, default=10); p.add_argument("--seconds", type=int, default=20)
    p.add_argument("--library-tracks", type=int, default=100000); p.add_argument("--library-warmup", type=int, default=60)
    p.add_argument("--repeat", type=int, default=1)
    p.add_argument("--quick", action="store_true", help="shorter windows, 20000 library tracks, only the normal size")
    p.add_argument("--only", default="", help="comma-separated scenario names or wildcards, e.g. 'viz-*,buf-*' (--list shows them)")
    p.add_argument("--list", action="store_true")
    p.add_argument("--gfx", choices=["none", "kitty"], default="none", help="kitty: Mousiki draws real pictures (Kitty graphics) and counts them")
    p.add_argument("--out", default="", help="results folder (default: ./mousiki-perf-<date>)")
    p.add_argument("--keep", action="store_true", help="keep the generated media and profiles")
    a = p.parse_args()
    if a.quick:
        if "--seconds" not in sys.argv: a.seconds = 10
        if "--warmup" not in sys.argv: a.warmup = 6
        if "--library-tracks" not in sys.argv: a.library_tracks = 20000
        if "--library-warmup" not in sys.argv: a.library_warmup = 20
    return a


def scenarios(a):
    normal, large = f"{a.cols}x{a.rows}", f"{a.large_cols}x{a.large_rows}"
    viz = lambda v: [f"VizDefault={v}", f"LyricViz={v}", f"NoLyricsViz={v}", "ElimentLyrics=false"]
    video = ["VideoMode=true", "VizDefault=video", "VideoAuto=true", "VideoView=true"]
    milk = ["UseMilkDrop=true", "MilkDropAuto=true"]
    n = a.library_tracks
    def S(name, desc, media, lines, size=None, kind="play", aspect=None, presets=None):
        return dict(name=name, desc=desc, media=media, lines=lines, size=size or normal, kind=kind, aspect=aspect, presets=presets)
    return [
        S("idle-paused", "track loaded, paused", "music", ["AutoPlay=false"]),
        S("viz-sphere", "playing, sphere", "music", viz("sphere")),
        S("viz-osci", "playing, oscilloscope", "music", viz("osci")),
        S("viz-spectro", "playing, spectrogram", "music", viz("spectro")),
        S("viz-osci-large", "playing, oscilloscope", "music", viz("osci"), large),
        S("viz-spectro-large", "playing, spectrogram", "music", viz("spectro"), large),
        S("video", "720p30 H.264 video in the field", "video", video),
        S("video-large", "720p30 H.264 video in the field", "video", video, large),
        S("milkdrop-default", "MilkDrop, 480 px, 30 fps (defaults)", "music", milk, kind="milk"),
        S("milkdrop-large", "MilkDrop, 480 px, 30 fps (defaults)", "music", milk, large, "milk"),
        S("milkdrop-960-60", "MilkDrop, 960 px, 60 fps", "music", milk + ["MilkDropResolution=960", "MilkDropFrameRate=60"], kind="milk"),
        S("milkdrop-320-15", "MilkDrop, 320 px, 15 fps", "music", milk + ["MilkDropResolution=320", "MilkDropFrameRate=15"], kind="milk"),
        S("milkdrop-40-presets", "MilkDrop, 480 px, 30 fps, only 40 presets", "music", milk, kind="milk", presets=40),
        S("buf-3min-64", "3-min MP3, Track Buffer 64 MB (the old default: held whole)", "music", ["TrackBufferMB=64"], aspect="buffer 3 min"),
        S("buf-3min-24", "3-min MP3, Track Buffer 24 MB (the new default: a window)", "music", ["TrackBufferMB=24"], aspect="buffer 3 min"),
        S("buf-3min-8", "3-min MP3, Track Buffer 8 MB (the smallest)", "music", ["TrackBufferMB=8"], aspect="buffer 3 min"),
        S("lowres-3min", "3-min MP3, Low Resource Mode", "music", ["LowResourceMode=true"], aspect="buffer 3 min"),
        S("buf-5min-64", "5-min MP3, Track Buffer 64 MB (the old default)", "five", ["TrackBufferMB=64"], aspect="buffer 5 min"),
        S("buf-5min-24", "5-min MP3, Track Buffer 24 MB (the new default)", "five", ["TrackBufferMB=24"], aspect="buffer 5 min"),
        S("buf-5min-8", "5-min MP3, Track Buffer 8 MB", "five", ["TrackBufferMB=8"], aspect="buffer 5 min"),
        S("lowres-5min", "5-min MP3, Low Resource Mode", "five", ["LowResourceMode=true"], aspect="buffer 5 min"),
        S("hist-sphere-on", "playing, sphere on screen, SpectroHistory=true (the default)", "music", viz("sphere") + ["SpectroHistory=true"], aspect="spectrogram history"),
        S("hist-sphere-off", "playing, sphere on screen, SpectroHistory=false", "music", viz("sphere") + ["SpectroHistory=false"], aspect="spectrogram history"),
        S("hist-spectro-on", "playing, spectrogram on screen, SpectroHistory=true", "music", viz("spectro") + ["SpectroHistory=true"], aspect="spectrogram history"),
        S("hist-spectro-off", "playing, spectrogram on screen, SpectroHistory=false", "music", viz("spectro") + ["SpectroHistory=false"], aspect="spectrogram history"),
        S("hist-lowres", "playing, sphere, Low Resource Mode (no history)", "music", viz("sphere") + ["LowResourceMode=true"], aspect="spectrogram history"),
        S("idle-reduce-on", "paused, Reduce Motion When Paused on (the default)", "music", ["AutoPlay=false", "ReduceMotionWhenPaused=true"], aspect="idle"),
        S("idle-reduce-off", "paused, Reduce Motion When Paused off", "music", ["AutoPlay=false", "ReduceMotionWhenPaused=false"], aspect="idle"),
        S("idle-lowres", "paused, Low Resource Mode", "music", ["AutoPlay=false", "LowResourceMode=true"], aspect="idle"),
        S("memory-empty", "empty library, nothing playing", "empty", ["AutoPlay=false"]),
        S("memory-play-5min", "playing a 5-minute MP3", "five", []),
        S("library-first", f"{n} tracks, first start (no tag cache)", "library", ["AutoPlay=false"], kind="library"),
        S("library-second", f"{n} tracks, second start (tag cache)", "library", ["AutoPlay=false"], kind="library"),
        S("library-check", f"{n} tracks, Messy Library? check (sizes, hashes, duplicate groups)", "library", ["AutoPlay=false"], kind="libcheck"),
    ]


def step(text): print("[%s] %s" % (datetime.now().strftime("%H:%M:%S"), text), flush=True)


def find_mousiki(given):
    here = os.path.dirname(os.path.abspath(__file__))
    cands = [given] if given else [os.path.join(here, "mousiki"), os.path.join(here, "..", "..", "build", "mousiki"), shutil.which("mousiki") or ""]
    for c in cands:
        if c and os.path.isfile(c) and os.access(c, os.X_OK): return os.path.abspath(c)
    sys.exit("mousiki not found: pass --mousiki /path/to/mousiki")


def ffmpeg(*args):
    r = subprocess.run(["ffmpeg", "-hide_banner", "-v", "error", "-y", *args], capture_output=True, text=True)
    if r.returncode != 0: sys.exit("ffmpeg failed: %s\n%s" % (" ".join(args), r.stderr))


# ---- process measurement -----------------------------------------------------------------------------------------------------
HAVE_PROC = os.path.isdir("/proc/self")
CLK = os.sysconf("SC_CLK_TCK") if hasattr(os, "sysconf") else 100


def children(pid):
    out = []
    try:
        for k in subprocess.run(["pgrep", "-P", str(pid)], capture_output=True, text=True).stdout.split():
            out.append(int(k)); out += children(int(k))
    except Exception: pass
    return out


def cpu_seconds(pid):
    try:
        if HAVE_PROC:
            f = open(f"/proc/{pid}/stat").read().rsplit(")", 1)[1].split()
            return (int(f[11]) + int(f[12])) / CLK
        t = subprocess.run(["ps", "-o", "time=", "-p", str(pid)], capture_output=True, text=True).stdout.strip()   # macOS: [[dd-]hh:]mm:ss.cc
        if not t: return None
        d = 0
        if "-" in t: d, t = t.split("-", 1)
        parts = [float(x) for x in t.split(":")]
        s = 0.0
        for x in parts: s = s * 60 + x
        return s + 86400 * int(d)
    except Exception: return None


def mem_mb(pid):
    """(resident MB, private MB, peak resident MB, threads)"""
    try:
        if HAVE_PROC:
            rss = hwm = 0.0; thr = 0
            for l in open(f"/proc/{pid}/status"):
                if l.startswith("VmRSS"): rss = int(l.split()[1]) / 1024
                elif l.startswith("VmHWM"): hwm = int(l.split()[1]) / 1024
                elif l.startswith("Threads"): thr = int(l.split()[1])
            priv = 0.0
            try:
                for l in open(f"/proc/{pid}/smaps_rollup"):
                    if l.startswith(("Private_Clean", "Private_Dirty")): priv += int(l.split()[1]) / 1024
            except Exception: priv = float("nan")
            return rss, priv, hwm, thr
        out = subprocess.run(["ps", "-o", "rss=", "-p", str(pid)], capture_output=True, text=True).stdout.strip()
        rss = int(out) / 1024 if out else 0.0
        return rss, float("nan"), rss, 0
    except Exception: return None


def drain_forever(fd):
    def run():
        try:
            while True:
                if not os.read(fd, 65536): break
        except OSError: pass
    threading.Thread(target=run, daemon=True).start()


def median(v):
    v = [x for x in v if x is not None and x == x]
    return statistics.median(v) if v else float("nan")


def rnd(x, d=1):
    return None if x is None or x != x or x in (float("inf"), float("-inf")) else round(x, d)


def fmt(x, d=1):
    return "-" if x is None or x != x else f"{x:.{d}f}"


# ---- one run ----------------------------------------------------------------------------------------------------------------
class Runner:
    def __init__(self, a, exe, work, logdir, media):
        self.a, self.exe, self.work, self.logdir, self.media = a, exe, work, logdir, media
        self.started = []
        self.ncpu = os.cpu_count() or 1

    def env_for(self, home):
        env = dict(os.environ, HOME=home, MOUSIKI_PERF_LOG="1", MOUSIKI_NULL_AUDIO="1", MOUSIKI_NO_YTDLP_CHECK="1", TERM="xterm-256color")
        for k in ("XDG_CONFIG_HOME", "XDG_CACHE_HOME", "XDG_DATA_HOME", "WT_SESSION", "KITTY_WINDOW_ID"): env.pop(k, None)
        if self.a.gfx == "kitty": env.update(TERM="xterm-kitty", KITTY_WINDOW_ID="1")
        return env

    def status(self, env, key=None):
        try:
            r = subprocess.run([self.exe, "--status"] + ([key] if key else []), env=env, capture_output=True, text=True, timeout=30)
            return r.stdout.strip() if r.returncode == 0 else None
        except Exception: return None

    def run(self, s, run_no, home, fresh):
        a = self.a
        cols, rows = [int(x) for x in s["size"].split("x")]
        if fresh and os.path.isdir(home): shutil.rmtree(home, ignore_errors=True)
        cfgdir = os.path.join(home, ".config", "mousiki"); os.makedirs(cfgdir, exist_ok=True)
        logfile = os.path.join(home, ".cache", "mousiki", "logs", "console.log")
        if os.path.exists(logfile): os.remove(logfile)
        auto = "AutoPlay=false" not in s["lines"]
        lines = [f"LocalMusicPath={self.media[s['media']]}", "WizardSeen=true", "UpdateCheck=false", "UseLyrics=false"]
        if auto: lines.append("AutoPlay=true")
        lines += s["lines"]
        if s["presets"]: lines.append(f"MilkDropPresets={self.media['presets40']}")
        cfg = os.path.join(cfgdir, "config.txt")
        if fresh or not os.path.exists(cfg): open(cfg, "w", encoding="utf-8").write("\n".join(lines) + "\n")
        env = self.env_for(home)

        t0 = time.time()
        pid, fd = pty.fork()
        if pid == 0:
            try: os.execvpe(self.exe, [self.exe], env)
            finally: os._exit(127)
        fcntl.ioctl(fd, termios.TIOCSWINSZ, struct.pack("HHHH", rows, cols, 0, 0))
        drain_forever(fd)
        self.started.append(pid)
        # ready = it answers --status (with the playing state when AutoPlay is on)
        ready = None
        while ready is None and time.time() - t0 < 300:
            out = self.status(env)
            if out and (m := re.search(r"state=(\w+)", out)):
                if not auto or m.group(1) == "playing": ready = time.time()
            if ready is None: time.sleep(0.1)
        startup = (ready - t0) if ready else float("nan")
        tracks = None
        if s["kind"] in ("library", "libcheck"):
            for _ in range(15):
                v = self.status(env, "library_tracks")
                if v and v.isdigit(): tracks = int(v); break
                time.sleep(1)
        time.sleep(a.library_warmup if s["kind"] in ("library", "libcheck") else a.warmup)

        kids = set(children(pid))
        start = {p: cpu_seconds(p) for p in [pid, *kids]}
        last = dict(start)
        max_ws = end_ws = end_priv = 0.0; threads = 0
        w0 = time.time(); check_sec = float("nan"); note = ""
        if s["kind"] == "libcheck":
            subprocess.run([self.exe, "--cmd", "library-check"], env=env, capture_output=True)
        while True:
            if s["kind"] == "libcheck":
                if time.time() - w0 > 900: note = "check not done after 900 s"; break
                lc = self.status(env, "library_check")
                if lc == "done": check_sec = time.time() - w0; break
                if lc is None and time.time() - w0 > 20: note = "this Mousiki has no library check (needs 5.3.0 or newer)"; break
            elif time.time() - w0 >= a.seconds: break
            time.sleep(1.0)
            for k in children(pid): kids.add(k)
            for p in [pid, *kids]:
                c = cpu_seconds(p)
                if c is not None:
                    last[p] = c; start.setdefault(p, 0.0)
            m = mem_mb(pid)
            if m is None: break
            end_ws, end_priv, peak, threads = m
            max_ws = max(max_ws, end_ws, peak)
        wall = time.time() - w0
        cpu_of = lambda ids: 100.0 * sum((last[p] - (start.get(p) or 0.0)) for p in ids if p in last and last[p] is not None) / wall
        cpu_main = cpu_of([pid]); cpu_kids = cpu_of(list(kids))

        status_ok = "-"
        st = self.status(env)
        if st is not None:
            m = re.search(r"state=(\w+)", st)
            status_ok = (m.group(1) if m else "no state") if auto else "running"
            if s["kind"] == "libcheck": status_ok = note or "check done"
            if s["kind"] in ("library", "libcheck") and tracks is not None and tracks < a.library_tracks: status_ok += f" (only {tracks} of {a.library_tracks} tracks found)"
        else: status_ok = "not answering"

        subprocess.run([self.exe, "--cmd", "quit"], env=env, capture_output=True)
        end = time.time() + 8
        while time.time() < end:
            try:
                if os.waitpid(pid, os.WNOHANG)[0]: break
            except ChildProcessError: break
            time.sleep(0.2)
        self.stop(pid)

        fps = build = kib = milk = float("nan")
        if os.path.exists(logfile):
            shutil.copy(logfile, os.path.join(self.logdir, f"{s['name']}-run{run_no}.log"))
            hits = re.findall(r"pictures: ([\d.]+)/s, per frame build ([\d.]+) ms.*?, ([\d.]+) KiB;.*?MilkDrop ([\d.]+) ms", open(logfile, errors="replace").read())[-3:]
            if hits:
                fps, build, kib, milk = (median([float(h[i]) for h in hits]) for i in range(4))
        return dict(Scenario=s["name"], Run=run_no, Description=s["desc"], Size=s["size"], Terminal="pty" if a.gfx == "none" else "pty+kitty",
                    StartupSec=rnd(startup, 2), CpuPlayerPct=rnd(cpu_main), CpuChildrenPct=rnd(cpu_kids), CpuTotalPct=rnd(cpu_main + cpu_kids),
                    CpuMachinePct=rnd((cpu_main + cpu_kids) / self.ncpu, 2), CpuTerminalPct=None, WorkingSetMB=rnd(end_ws, 0), PrivateMB=rnd(end_priv, 0),
                    MaxWorkingSetMB=rnd(max_ws, 0), Threads=threads, PicturesPerSec=rnd(fps), FrameBuildMs=rnd(build), KiBPerFrame=rnd(kib, 0),
                    MilkDropFrameMs=rnd(milk), Tracks=tracks, CheckSec=rnd(check_sec), Status=status_ok, WindowSec=rnd(wall))

    def stop(self, pid):
        for p in [*children(pid), pid]:
            try: os.kill(p, signal.SIGKILL)
            except Exception: pass
        try: os.waitpid(pid, 0)
        except Exception: pass


# ---- media ---------------------------------------------------------------------------------------------------------------------
def make_media(a, work, needed, presets_src, exe_dir):
    media = {k: os.path.join(work, "media", k) for k in ("music", "five", "video", "empty", "library")}
    for d in media.values(): os.makedirs(d, exist_ok=True)
    if "music" in needed and not os.path.exists(os.path.join(media["music"], "track.mp3")):
        step("making the test track (3 min, music-like)")
        ffmpeg("-f", "lavfi", "-i", "aevalsrc='0.3*sin(2*PI*(110+55*floor(mod(t,8)))*t)*(0.6+0.4*sin(2*PI*2*t))+0.2*(random(0)-0.5)*lt(mod(t,0.5),0.05)':s=44100:d=180",
               "-ac", "2", "-c:a", "libmp3lame", "-b:a", "192k", os.path.join(media["music"], "track.mp3"))
    if "five" in needed and not os.path.exists(os.path.join(media["five"], "five_minutes.mp3")):
        step("making the 5-minute track")
        ffmpeg("-f", "lavfi", "-i", "sine=frequency=440:sample_rate=44100:duration=300", "-ac", "2", "-c:a", "libmp3lame", "-b:a", "192k", os.path.join(media["five"], "five_minutes.mp3"))
    if "video" in needed and not os.path.exists(os.path.join(media["video"], "clip.mp4")):
        step("making the test video (720p30 H.264, 2 min)")
        ffmpeg("-f", "lavfi", "-i", "testsrc2=s=1280x720:r=30:d=120", "-f", "lavfi", "-i", "sine=frequency=330:d=120",
               "-c:v", "libx264", "-preset", "veryfast", "-pix_fmt", "yuv420p", "-c:a", "aac", "-shortest", os.path.join(media["video"], "clip.mp4"))
    if presets_src:
        d = os.path.join(work, "media", "presets40"); os.makedirs(d, exist_ok=True)
        media["presets40"] = d
        files = sorted(os.path.join(r, f) for r, _, fs in os.walk(presets_src) for f in fs if f.endswith(".milk"))[:40]
        for f in files: shutil.copy(f, d)
    if "library" in needed:
        marker = os.path.join(media["library"], f"done-{a.library_tracks}.txt")
        if not os.path.exists(marker):
            step(f"making the library: {a.library_tracks} tagged MP3s as hard links (100 per album folder)")
            shutil.rmtree(media["library"], ignore_errors=True); os.makedirs(media["library"])
            src_dir = os.path.join(work, "media", "library-src"); os.makedirs(src_dir, exist_ok=True)
            base = os.path.join(src_dir, "base.mp3")
            ffmpeg("-f", "lavfi", "-i", "sine=frequency=440:duration=5", "-ac", "2", "-c:a", "libmp3lame", "-b:a", "64k", "-id3v2_version", "3",
                   "-metadata", "title=Test Title", "-metadata", "artist=Test Artist", "-metadata", "album=Test Album", "-metadata", "date=2024", base)
            made, per, src = 0, 100, None
            for art in range((a.library_tracks + per - 1) // per):
                if art % 10 == 0:   # (a file can only have so many hard links: a fresh copy every 1000 tracks)
                    src = os.path.join(src_dir, f"src{art}.mp3"); shutil.copy(base, src)
                d = os.path.join(media["library"], f"Artist {art:04d}", "Album"); os.makedirs(d, exist_ok=True)
                for t in range(per):
                    if made >= a.library_tracks: break
                    os.link(src, os.path.join(d, f"{t:02d} Song {t}.mp3")); made += 1
            open(marker, "w").write(str(made))
    return media


def system_info(a, exe):
    def sh(*c):
        try: return subprocess.run(c, capture_output=True, text=True).stdout.strip()
        except Exception: return ""
    info = {}
    info["Mousiki"] = f"{sh(exe, '--version').splitlines()[0] if sh(exe, '--version') else 'mousiki'} ({exe})"
    if platform.system() == "Linux":
        osr = {}
        try:
            for l in open("/etc/os-release"): k, _, v = l.partition("="); osr[k] = v.strip().strip('"')
        except Exception: pass
        info["OS"] = f"{osr.get('PRETTY_NAME', 'Linux')} (kernel {platform.release()})"
        cpu = ""
        try: cpu = next(l.split(":", 1)[1].strip() for l in open("/proc/cpuinfo") if l.startswith("model name"))
        except Exception: pass
        info["CPU"] = f"{cpu} - {os.cpu_count()} logical cores"
        try: info["RAM"] = "%.1f GB" % (int(next(l for l in open("/proc/meminfo") if l.startswith("MemTotal")).split()[1]) / 1048576)
        except Exception: pass
    else:
        info["OS"] = f"{platform.system()} {platform.mac_ver()[0] or platform.release()}"
        info["CPU"] = f"{sh('sysctl', '-n', 'machdep.cpu.brand_string')} - {os.cpu_count()} logical cores"
        try: info["RAM"] = "%.1f GB" % (int(sh("sysctl", "-n", "hw.memsize")) / 2**30)
        except Exception: pass
    info["Terminal"] = "pseudo terminal made by the script" + (" (Kitty graphics on)" if a.gfx == "kitty" else " (no graphics: braille pictures)")
    info["Audio"] = "null device (MOUSIKI_NULL_AUDIO=1)"
    v = sh("ffmpeg", "-version").splitlines()
    info["ffmpeg"] = v[0] if v else "?"
    info["Script"] = f"mousiki_perf.py v{SCRIPT_VERSION}, warm-up {a.warmup} s, window {a.seconds} s, repeat {a.repeat}"
    return info


def main():
    a = parse_args()
    allsc = scenarios(a)
    sc = allsc
    if a.quick:
        sc = [s for s in sc if s["size"] == f"{a.cols}x{a.rows}" and s["name"] not in ("milkdrop-960-60", "milkdrop-320-15", "milkdrop-40-presets", "lowres-5min")
              and not s["name"].startswith("buf-5min-")]
    if a.library_tracks <= 0: sc = [s for s in sc if s["kind"] not in ("library", "libcheck")]
    if a.only:
        pats = [p.strip() for p in a.only.split(",") if p.strip()]
        import fnmatch
        sc = [s for s in allsc if any(fnmatch.fnmatch(s["name"], p) for p in pats)]
        if a.library_tracks <= 0: sc = [s for s in sc if s["kind"] not in ("library", "libcheck")]
        names = [s["name"] for s in sc]
        if "library-second" in names and "library-first" not in names:
            step("note: library-second needs the tag cache of library-first, so library-first runs first")
            sc = [s for s in allsc if s["name"] == "library-first"] + sc
    if a.list:
        for s in sc: print("%-20s %-10s %s" % (s["name"], s["size"], s["desc"]))
        return
    if not sc: sys.exit("no scenario left (check --only; --list shows the names)")
    exe = find_mousiki(a.mousiki)
    if not shutil.which("ffmpeg"): sys.exit("ffmpeg not found on PATH: it is needed to make the test media")
    out = os.path.abspath(a.out or "mousiki-perf-" + datetime.now().strftime("%Y%m%d-%H%M%S"))
    work, logdir = os.path.join(out, "work"), os.path.join(out, "logs")
    os.makedirs(work, exist_ok=True); os.makedirs(logdir, exist_ok=True)
    # MilkDrop: the presets that come with an installed projectM / Mousiki (next to the binary: milkdrop/presets)
    exe_dir = os.path.dirname(exe)
    presets_dir = next((d for d in (os.path.join(exe_dir, "milkdrop", "presets"), "/usr/share/projectM/presets", "/usr/local/share/projectM/presets") if os.path.isdir(d)), "")
    has_milk = bool(presets_dir)
    info = system_info(a, exe)
    info["MilkDrop files"] = f"found ({presets_dir})" if has_milk else "missing: MilkDrop runs are skipped"
    needed = {s["media"] for s in sc}
    media = make_media(a, work, needed, presets_dir if (has_milk and any(s["presets"] for s in sc)) else "", exe_dir)
    runner = Runner(a, exe, work, logdir, media)
    results = []
    step(f"{len(sc)} scenario(s) x {a.repeat} run(s); results in {out}")
    try:
        for r in range(1, a.repeat + 1):
            for s in sc:
                if s["kind"] == "milk" and not has_milk:
                    step(f"skip {s['name']}: no MilkDrop presets found next to mousiki (or in the projectM folders)"); continue
                home = os.path.join(work, "home-" + s["name"]); fresh = True
                if s["name"] == "library-second": home = os.path.join(work, "home-library-first"); fresh = False
                step(f"run {r}/{a.repeat}: {s['name']} ({s['desc']}, {s['size']})")
                try:
                    row = runner.run(s, r, home, fresh)
                    results.append(row)
                    print("    CPU player %s %%, children %s %%   memory %s MB (max %s MB)   startup %s s" % (fmt(row["CpuPlayerPct"]), fmt(row["CpuChildrenPct"]), fmt(row["WorkingSetMB"], 0), fmt(row["MaxWorkingSetMB"], 0), fmt(row["StartupSec"], 2)), flush=True)
                except Exception as e:
                    print("WARNING: %s failed: %s" % (s["name"], e))
                    results.append({**{f: None for f in FIELDS}, "Scenario": s["name"], "Run": r, "Description": s["desc"], "Size": s["size"], "Status": "FAILED: %s" % e})
                for p in list(runner.started): runner.stop(p)
                runner.started.clear()
                try:   # a checkpoint, so a crash or a restart of the machine keeps what was measured
                    json.dump({"system": info, "results": results, "partial": True}, open(os.path.join(out, "results.partial.json"), "w", encoding="utf-8"), indent=2)
                except OSError:
                    pass
                time.sleep(2)
    finally:
        for p in list(runner.started): runner.stop(p)

    with open(os.path.join(out, "results.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=FIELDS); w.writeheader(); [w.writerow({k: r.get(k) for k in FIELDS}) for r in results]
    json.dump({"system": info, "results": results}, open(os.path.join(out, "results.json"), "w", encoding="utf-8"), indent=2)
    write_report(a, info, results, allsc, out, runner.ncpu)
    if not a.keep:
        step("removing the generated media and profiles (keep them with --keep)")
        shutil.rmtree(work, ignore_errors=True)
    step("done: " + os.path.join(out, "report.md"))


def write_report(a, info, results, allsc, out, ncpu):
    md = ["# Mousiki Plus performance runs (%s)" % platform.system(), "", "Measured with `mousiki_perf.py` on %s." % datetime.now().strftime("%Y-%m-%d %H:%M"), "",
          "| | |", "|---|---|"] + ["| %s | %s |" % (k, str(v).replace("|", "/")) for k, v in info.items()]
    md += ["", f"CPU is in % of one logical core (100 % = one core busy), the median over {a.repeat} run(s); \"machine\" = the same in % of all {ncpu} threads.",
           "Memory is mousiki's resident set at the end of the window (max = the highest seen during the run); private = its private memory.",
           "The terminal program's own CPU is not measured here (there is none: Mousiki runs on a pseudo terminal made by the script).",
           "Pictures/s, build ms and KiB per frame come from Mousiki's own frame log and only appear while it draws pictures (`--gfx kitty`).", "",
           "| Scenario | Shows | Size | Startup s | CPU player | CPU children | CPU total | machine | Memory MB | private MB | max MB | Pictures/s | build ms | KiB/frame | Tracks | Check s | Status |",
           "|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|"]
    med = lambda g, k: median([r[k] for r in g if r.get(k) is not None])
    names = list(dict.fromkeys(r["Scenario"] for r in results))
    for n in names:
        rs = [r for r in results if r["Scenario"] == n]; g = [r for r in rs if r.get("CpuTotalPct") is not None]
        if not g:
            md.append("| %s | %s | %s |%s %s |" % (n, rs[0]["Description"], rs[0]["Size"], " |" * 14, str(rs[0]["Status"]).replace("|", "/"))); continue
        status = ", ".join(sorted({r["Status"] for r in g}))
        md.append("| %s | %s | %s | %s | %s %% | %s %% | %s %% | %s %% | %s | %s | %s | %s | %s | %s | %s | %s | %s |" % (
            n, g[0]["Description"], g[0]["Size"], fmt(med(g, "StartupSec"), 2), fmt(med(g, "CpuPlayerPct")), fmt(med(g, "CpuChildrenPct")), fmt(med(g, "CpuTotalPct")),
            fmt(med(g, "CpuMachinePct"), 2), fmt(med(g, "WorkingSetMB"), 0), fmt(med(g, "PrivateMB"), 0), fmt(med(g, "MaxWorkingSetMB"), 0), fmt(med(g, "PicturesPerSec")),
            fmt(med(g, "FrameBuildMs")), fmt(med(g, "KiBPerFrame"), 0), fmt(med(g, "Tracks"), 0), fmt(med(g, "CheckSec"), 1), status))
    aspects = list(dict.fromkeys(s["aspect"] for s in allsc if s["aspect"]))
    have = [x for x in aspects if any(r["Scenario"] in [s["name"] for s in allsc if s["aspect"] == x] and r.get("CpuTotalPct") is not None for r in results)]
    if have:
        md += ["", "## Buffer, spectrogram history and idle", "",
               "The same track or screen with the setting changed; the differences are against the first row of each group (the old default for the buffer, the history on, Reduce Motion on).", ""]
        for x in have:
            md += [f"**{x}**", "", "| Scenario | Setting | Memory MB | diff MB | private MB | max MB | CPU total | diff CPU |", "|---|---|---|---|---|---|---|---|"]
            bm = bc = None
            for s in [s for s in allsc if s["aspect"] == x]:
                g = [r for r in results if r["Scenario"] == s["name"] and r.get("CpuTotalPct") is not None]
                if not g: continue
                m, c = med(g, "WorkingSetMB"), med(g, "CpuTotalPct")
                if bm is None: bm, bc = m, c
                dm = "(base)" if m == bm else "%+.0f" % (m - bm); dc = "(base)" if c == bc else "%+.1f" % (c - bc)
                md.append("| %s | %s | %s | %s | %s | %s | %s %% | %s |" % (s["name"], s["desc"], fmt(m, 0), dm, fmt(med(g, "PrivateMB"), 0), fmt(med(g, "MaxWorkingSetMB"), 0), fmt(c), dc))
            md.append("")
        md.append("A track whose decoded audio is not bigger than the Track Buffer is held whole (a 3-minute stereo MP3 is about 63 MB decoded: whole at 64 MB, a window at 24 and 8); a bigger one plays from a moving window as long as the buffer holds (20 s to 2 min). SpectroHistory keeps the spectrogram analysing while another visual is on screen (about 11 MB); Low Resource Mode switches it off, caps the buffer at 8 MB and the screen at 15 fps.")
    md += ["", "Notes", "",
           "- Every run used a throw-away profile (HOME inside the results folder), lyrics and the update check off, the help wizard skipped.",
           "- Startup = from starting Mousiki until it answers `mousiki --status` (playing, when the run plays); `--status` itself takes about half a second, so this is accurate to that. Mousiki scans its music folders before it answers, so in the library runs this is also the time until the list is there.",
           "- Not covered: lyrics on, audio books, radio (mousiki_radio), a second MilkDrop window, the wide three-pane layout.",
           "- library-check = time from `mousiki --cmd library-check` until the check is done; the library is hard links of a few files, so nearly every file is an identical copy (the worst case for duplicate groups).",
           "- The library runs use %d tagged MP3s made as hard links of a few files: the disk cache is warm, so a first start from a cold disk or a network share is slower." % a.library_tracks,
           "- Raw data: results.csv / results.json; each run's Mousiki log: logs/."]
    open(os.path.join(out, "report.md"), "w", encoding="utf-8").write("\n".join(md) + "\n")


if __name__ == "__main__":
    main()
