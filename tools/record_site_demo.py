#!/usr/bin/env python3
"""Records what the website shows moving (site/demo.json): the disk and the visuals of the real program, read from a pseudo terminal.

    python3 tools/record_site_demo.py --mousiki build/mousiki          # Linux / macOS; needs ffmpeg and pyte

Run it again after a change of the disk or a visual. The music is made here (a beat and two voices), the lyrics are the program's own
"Meow" lines, and the profile is a temporary folder: nothing of yours is read or changed.
"""
import argparse, fcntl, json, math, os, pty, random, shutil, struct, subprocess, sys, tempfile, termios, threading, time, wave
from pathlib import Path

import pyte

ROOT = Path(__file__).resolve().parent.parent
# the lines of the Settings preview (src/settings_preview.cpp), repeated over the title
LYRICS = ["Meow, Meooooow", "Meow meow Meeeeow meow", "Mrrrow, meooow, mew mew", "Meow... Meeeoooow!"]
FIELD = (80, 1, 149, 16)      # left, top, right, bottom: the field beside the meta data at 150 x 45
DISK = (4, 1, 38, 16)         # the disk of the top pane
BARS = (48, 11, 149, 17)      # where the spectrum bars are; the empty columns around them are cut off


def viz(name, *more):
    return ["ElimentLyrics=false", "VizDefault=" + name, "LyricViz=" + name, "NoLyricsViz=" + name] + list(more)


# name, title, note, size (cols, rows), region, config lines, keys after the start, seconds before recording, colours
# ("theme": the site colours it with the chosen theme; "own": the program's colours are kept)
SCENES = [
    ("disk", "Disk", "", (150, 45), DISK, ["ElimentLyrics=true"], b"", 4, "theme"),
    ("lyrics", "Synced lyrics", "Lines follow the song, word by word.", (150, 45), FIELD, ["ElimentLyrics=true"], b"", 4, "own"),
    ("karaoke", "Karaoke", "The same lines in big letters.", (100, 30), None, ["ElimentLyrics=true"], b"k", 4, "own"),
    ("bars", "Spectrum bars", "Under the meta data.", (150, 45), BARS, ["VizLyricsField=false", "VisualizerStyle=hifi"], b"", 4, "theme"),
    ("sphere", "Sphere", "A ball that reacts to the music.", (150, 45), FIELD, viz("sphere"), b"", 4, "theme"),
    ("osci-xy", "Oscilloscope XY", "Left against right channel.", (150, 45), FIELD, viz("osci", "OsciStyle=braille", "OsciMode=xy"), b"", 4, "theme"),
    ("osci-yt", "Oscilloscope YT", "The wave over time.", (150, 45), FIELD, viz("osci", "OsciStyle=braille", "OsciMode=yt"), b"", 4, "theme"),
    ("spectrogram", "Spectrogram", "Frequencies over time.", (150, 45), FIELD,
     viz("spectro", "SpectroStyle=braille", "SpectroTimeSpan=10"), b"", 12, "own"),
    ("waterfall", "Waterfall", "The spectrogram as a 3D landscape.", (150, 45), FIELD,
     viz("spectro", "SpectroStyle=braille", "SpectroView=waterfall", "SpectroTimeSpan=10"), b"", 12, "own"),
    ("chladni", "Chladni figures", "Sand on a vibrating plate.", (100, 30), None, ["ChladniStyle=braille", "UseChladni=true"], b"\x07", 5, "theme"),
]


def make_media(folder):
    (folder / "lyrics").mkdir(parents=True)
    raw = folder / "raw.wav"
    with wave.open(str(raw), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(44100)
        data = bytearray()
        noise = random.Random(1)   # (a little noise, so that the spectrum has something everywhere)
        for i in range(44100 * 45):
            t = i / 44100
            kick = math.sin(2 * math.pi * 55 * t) * math.exp(-6 * (t % 0.5))
            sweep = .2 * math.sin(2 * math.pi * (600 + 400 * math.sin(t)) * t)
            left = .35 * math.sin(2 * math.pi * 220 * t) + sweep
            right = .35 * math.sin(2 * math.pi * 330 * t)
            hat = noise.uniform(-.3, .3) * math.exp(-12 * ((t + .25) % 0.5))
            left, right = left + hat, right + hat
            data += struct.pack("<hh", int(12000 * (kick * .8 + left)), int(12000 * (kick * .8 + right)))
        w.writeframes(bytes(data))
    track = folder / "Meow Song.flac"
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(raw), "-metadata", "title=Meow Song", "-metadata",
                    "artist=The Meows", str(track)], check=True)
    raw.unlink()
    lines = ["[%02d:%02d.00]%s" % (s // 60, s % 60, LYRICS[(s // 3) % len(LYRICS)]) for s in range(0, 45, 3)]
    (folder / "lyrics" / "Meow Song.lrc").write_text("\n".join(lines) + "\n", encoding="utf-8")


class Terminal:
    def __init__(self, binary, home, cols, rows):
        master, slave = pty.openpty()
        fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack("HHHH", rows, cols, 0, 0))
        env = dict(os.environ, HOME=str(home), XDG_CONFIG_HOME=str(home / ".config"), XDG_CACHE_HOME=str(home / ".cache"),
                   MOUSIKI_NULL_AUDIO="1", TERM="xterm-256color", COLORTERM="truecolor")
        self.proc = subprocess.Popen([binary], stdin=slave, stdout=slave, stderr=subprocess.DEVNULL, env=env)
        os.close(slave)
        self.fd = master
        self.screen = pyte.Screen(cols, rows)
        self.stream = pyte.ByteStream(self.screen)
        self.lock = threading.Lock()
        threading.Thread(target=self._drain, daemon=True).start()

    def _drain(self):
        while True:
            try:
                chunk = os.read(self.fd, 65536)
            except OSError:
                return
            with self.lock:
                self.stream.feed(chunk)

    def send(self, keys, wait):
        os.write(self.fd, keys)
        time.sleep(wait)

    def text(self):
        with self.lock:
            return "\n".join(self.screen.display)

    def grab(self, region, palette):
        """One picture: the rows of text and, per row, runs of [cells, colour, background] (numbers into the palette; 0 = none)."""
        left, top, right, bottom = region

        def number(c):
            if c == "default":
                return 0
            c = "#" + c if len(c) == 6 and all(ch in "0123456789abcdef" for ch in c) else c
            if c not in palette:
                palette.append(c)
            return palette.index(c)

        rows, runs = [], []
        with self.lock:
            for y in range(top, bottom):
                line, row = "", []
                for x in range(left, right):
                    cell = self.screen.buffer[y][x]
                    line += cell.data
                    fg, bg = cell.fg, cell.bg
                    if cell.reverse:
                        fg, bg = bg if bg != "default" else "000000", fg if fg != "default" else "dcdcdc"
                    key = [number(fg), number(bg)]
                    if row and row[-1][1:] == key:
                        row[-1][0] += 1
                    else:
                        row.append([1] + key)
                rows.append(line)
                runs.append(row)
        return {"t": rows, "c": runs}

    def close(self):
        self.proc.kill()
        self.proc.wait()


LONG = {"lyrics": 120, "karaoke": 120}   # frames: four lines of the song
NO_REPEAT = ("disk",)


def used_columns(shots):
    """The columns that hold anything in any picture."""
    used = [x for shot in shots for line in shot["t"] for x, ch in enumerate(line) if ch not in " \u2800"]
    return (min(used), max(used) + 1) if used else (0, 1)


def crop(shot, left, right):
    runs = []
    for row in shot["c"]:
        out, x = [], 0
        for n, fg, bg in row:
            inside = min(x + n, right) - max(x, left)
            if inside > 0:
                out.append([inside, fg, bg])
            x += n
        runs.append(out)
    return {"t": [line[left:right] for line in shot["t"]], "c": runs}


def one_turn(shots):
    """Cuts a turning picture where it is back at its start, so that the loop has no jump."""
    def differ(a, b):
        return sum(x != y for p, q in zip(a["t"], b["t"]) for x, y in zip(p, q))
    best = min(range(len(shots) // 2, len(shots)), key=lambda i: differ(shots[0], shots[i]))
    return shots[:best]


def record(binary, work, scene, frames, fps):
    frames = LONG.get(scene[0], frames)
    if scene[0] in NO_REPEAT:
        frames = 90
    name, title, note, (cols, rows), region, lines, keys, settle, colours = scene
    home = work / ("home-" + name)
    config = home / ".config" / "mousiki"
    config.mkdir(parents=True)
    base = ["LocalMusicPath=%s" % (work / "music"), "UseTerminalSettings=true", "AutoPlay=true", "LyricsBetterSource=false"]
    (config / "config.txt").write_text("\n".join(base + lines) + "\n", encoding="utf-8")
    term = Terminal(binary, home, cols, rows)
    try:
        time.sleep(4)
        for _ in range(3):   # the help wizard of a first start
            if "HELP WIZARD" in term.text():
                term.send(b"\x1b", 1.2)
        term.send(b"\r", 1.0)
        if keys:
            term.send(keys, 0.5)
        time.sleep(settle)
        region = region or (0, 0, cols, rows)
        palette, shots = [""], []
        for _ in range(frames):
            shots.append(term.grab(region, palette))
            time.sleep(1.0 / fps)
    finally:
        term.close()
    if name == "disk":
        shots = one_turn(shots)
    if name in ("bars", "lyrics"):
        left, right = used_columns(shots)
        if name == "lyrics":   # (some air beside the lines, the same on both sides)
            left, right = max(0, left - 4), min(len(shots[0]["t"][0]), right + 4)
        shots = [crop(shot, left, right) for shot in shots]
    width, height = len(shots[0]["t"][0]), len(shots[0]["t"])
    print("%-12s %d x %d, %d frames" % (name, width, height, len(shots)))
    # (0: the same picture as the one before)
    packed = [0 if i and shot == shots[i - 1] else shot for i, shot in enumerate(shots)]
    return {"id": name, "title": title, "note": note, "cols": width, "rows": height, "fps": fps, "colours": colours,
            "palette": palette, "frames": packed}


def main():
    ap = argparse.ArgumentParser(description="Record the moving pictures of the website")
    ap.add_argument("--mousiki", default=str(ROOT / "build" / "mousiki"))
    ap.add_argument("--out", default=str(ROOT / "site" / "demo.json"))
    ap.add_argument("--only", default="", help="comma-separated scene names")
    ap.add_argument("--frames", type=int, default=40)
    ap.add_argument("--fps", type=int, default=10)
    a = ap.parse_args()
    binary = os.path.abspath(a.mousiki)
    if not os.path.isfile(binary):
        sys.exit("record_site_demo.py: %s does not exist (--mousiki)" % binary)
    work = Path(tempfile.mkdtemp(prefix="mousiki-demo-"))
    try:
        make_media(work / "music")
        only = [s for s in a.only.split(",") if s]
        scenes = [record(binary, work, s, a.frames, a.fps) for s in SCENES if not only or s[0] in only]
    finally:
        shutil.rmtree(work, ignore_errors=True)
    Path(a.out).write_text(json.dumps(scenes, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    print("%s: %.0f kB" % (a.out, Path(a.out).stat().st_size / 1e3))


if __name__ == "__main__":
    main()
