#!/usr/bin/env python3
"""Every MusicBrainz request of the helper scripts goes through mb_gate.wait() (one request per second for all processes together); the
Cover Art Archive does not. Offline: the network is a fake.
usage: test_mb_scripts.py [scripts folder]"""
import io
import os
import sys
import urllib.request

scripts = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "scripts"))
sys.path.insert(0, scripts)
import mb_gate  # noqa: E402
import fetch_cover  # noqa: E402
import fetch_meta  # noqa: E402
import lookup_artist_name  # noqa: E402

calls = []
mb_gate.wait = lambda *a, **k: calls.append(1)


class Fake(io.BytesIO):
    headers = {"Content-Type": "application/json"}

    def __enter__(self):
        return self

    def __exit__(self, *a):
        return False


urllib.request.urlopen = lambda req, timeout=None: Fake(b'{"releases": [], "artists": []}')
fail = []


def expect(name, run, want):
    before = len(calls)
    try:
        run()
    except Exception:
        pass   # (what the fake answer makes of the rest does not matter here)
    got = len(calls) - before
    if got != want:
        fail.append("%s: %d waits, wanted %d" % (name, got, want))


expect("fetch_cover: MusicBrainz", lambda: fetch_cover.get("https://musicbrainz.org/ws/2/release/?query=x&fmt=json"), 1)
expect("fetch_cover: Cover Art Archive", lambda: fetch_cover.get("https://coverartarchive.org/release/abc"), 0)
expect("fetch_meta: recording", lambda: fetch_meta.mb_releases("00000000-0000-0000-0000-000000000000"), 1)
expect("fetch_meta: genre (search)", lambda: fetch_meta.mb_json("recording", {"query": "x"}), 1)
expect("lookup_artist_name", lambda: lookup_artist_name.get("https://musicbrainz.org/ws/2/artist/?query=x&fmt=json"), 1)


# the genre lookup (by artist and title): the answers of MusicBrainz are made up
def fake_mb(path, params):
    if path == "recording":
        return {"recordings": [
            {"id": "r0", "title": "Other Song", "artist-credit": [{"name": "Band", "artist": {"id": "a1", "name": "Band"}}]},
            {"id": "r1", "title": "Blue Train", "artist-credit": [{"name": "John Coltrane", "artist": {"id": "a1", "name": "John Coltrane"}}]}]}
    if path == "recording/r1":
        return {"genres": [{"name": "hard bop", "count": 3}, {"name": "jazz", "count": 9}, {"name": "Jazz", "count": 1}]}
    if path.startswith("recording/"):
        return {"genres": []}
    if path == "artist/a1":
        return {"genres": [{"name": "bebop", "count": 2}]}
    return {}


fetch_meta.mb_json = fake_mb
names, note = fetch_meta.genre_lookup("John Coltrane", "blue train")
if names != ["Jazz", "Hard Bop"] or note:
    fail.append("genre_lookup: got %r %r" % (names, note))
names, note = fetch_meta.genre_lookup("Somebody", "Blue Train")
if names or "no song" not in note:
    fail.append("genre_lookup (wrong artist): got %r %r" % (names, note))
fetch_meta.mb_json = lambda path, params: (fake_mb(path, params) if path != "recording/r1" else {"genres": []})
names, note = fetch_meta.genre_lookup("John Coltrane", "Blue Train")
if names != ["Bebop"] or "artist" not in note:
    fail.append("genre_lookup (artist fallback): got %r %r" % (names, note))
if fail:
    print("FAIL: " + "; ".join(fail))
    sys.exit(1)
print("ok")
