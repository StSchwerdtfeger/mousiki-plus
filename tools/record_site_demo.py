#!/usr/bin/env python3
"""Records the turning disk of the website (site/demo.json) from the real program, read from a pseudo terminal.

    python3 tools/record_site_demo.py --mousiki build/mousiki          # Linux / macOS; needs ffmpeg and pyte

Run it again after a change of the disk. The profile and the music are temporary: nothing of yours is read or changed.
"""
import argparse, fcntl, json, os, pty, shutil, struct, subprocess, sys, tempfile, termios, threading, time
from pathlib import Path

import pyte

ROOT = Path(__file__).resolve().parent.parent
COLS, ROWS = 150, 45
DISK = (4, 1, 38, 16)   # left, top, right, bottom: the disk of the top pane
FRAMES, FPS = 90, 10    # more than one turn; the loop is cut where the disk is back at its start


class Terminal:
    def __init__(self, binary, home):
        master, slave = pty.openpty()
        fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack("HHHH", ROWS, COLS, 0, 0))
        env = dict(os.environ, HOME=str(home), XDG_CONFIG_HOME=str(home / ".config"), XDG_CACHE_HOME=str(home / ".cache"),
                   MOUSIKI_NULL_AUDIO="1", TERM="xterm-256color", COLORTERM="truecolor")
        self.proc = subprocess.Popen([binary], stdin=slave, stdout=slave, stderr=subprocess.DEVNULL, env=env)
        os.close(slave)
        self.fd = master
        self.screen = pyte.Screen(COLS, ROWS)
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

    def disk(self):
        left, top, right, bottom = DISK
        with self.lock:
            return {"t": ["".join(self.screen.buffer[y][x].data for x in range(left, right)) for y in range(top, bottom)]}

    def close(self):
        self.proc.kill()
        self.proc.wait()


def one_turn(shots):
    """Cuts the turning disk where it is back at its start, so that the loop has no jump."""
    def differ(a, b):
        return sum(x != y for p, q in zip(a["t"], b["t"]) for x, y in zip(p, q))
    best = min(range(len(shots) // 2, len(shots)), key=lambda i: differ(shots[0], shots[i]))
    return shots[:best]


def record(binary, work):
    home = work / "home"
    config = home / ".config" / "mousiki"
    config.mkdir(parents=True)
    (work / "music").mkdir()
    subprocess.run(["ffmpeg", "-loglevel", "error", "-f", "lavfi", "-i", "sine=duration=60", str(work / "music" / "Meow Song.flac")],
                   check=True)
    lines = ["LocalMusicPath=%s" % (work / "music"), "UseTerminalSettings=true", "AutoPlay=true", "UseLyrics=false"]
    (config / "config.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    term = Terminal(binary, home)
    try:
        time.sleep(4)
        for _ in range(3):   # the help wizard of a first start
            if "HELP WIZARD" in term.text():
                term.send(b"\x1b", 1.2)
        term.send(b"\r", 4.0)
        shots = []
        for _ in range(FRAMES):
            shots.append(term.disk())
            time.sleep(1.0 / FPS)
    finally:
        term.close()
    return one_turn(shots)


def main():
    ap = argparse.ArgumentParser(description="Record the disk of the website")
    ap.add_argument("--mousiki", default=str(ROOT / "build" / "mousiki"))
    ap.add_argument("--out", default=str(ROOT / "site" / "demo.json"))
    a = ap.parse_args()
    binary = os.path.abspath(a.mousiki)
    if not os.path.isfile(binary):
        sys.exit("record_site_demo.py: %s does not exist (--mousiki)" % binary)
    work = Path(tempfile.mkdtemp(prefix="mousiki-demo-"))
    try:
        shots = record(binary, work)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    # (0: the same picture as the one before)
    frames = [0 if i and shot == shots[i - 1] else shot for i, shot in enumerate(shots)]
    scene = {"cols": DISK[2] - DISK[0], "rows": DISK[3] - DISK[1], "fps": FPS, "frames": frames}
    Path(a.out).write_text(json.dumps(scene, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    print("%s: %d frames, %.0f kB" % (a.out, len(frames), Path(a.out).stat().st_size / 1e3))


if __name__ == "__main__":
    main()
