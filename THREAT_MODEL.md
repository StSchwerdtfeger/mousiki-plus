# Threat model

A short, honest description of what Mousiki Plus protects, from whom, and where the limits are. It is meant for people who
want to judge the risk before installing, and for reviewers who want to know where to look. How to report a problem is in
[`SECURITY.md`](SECURITY.md).

## What Mousiki is

A terminal music, radio and audio-book player that runs as **you**, on **your computer**, with your user rights. It is not a
service, has no account of its own, no cloud part and no telemetry (scrobbling to *your* Last.fm / ListenBrainz account is opt-in, see below). A hobby project by one person: there is no audit, and the
measures below are what is done, not a guarantee.

## What is protected

- Your computer and your files (a crash, a write outside the library or cache, a started program that should not run).
- Your music library and your settings (`config.txt`, playlists, history, cache).
- The Remote app PIN, and who can control the player over the network.
- The scrobbling credentials (a Last.fm session key, a ListenBrainz user token): someone holding one can post listens to your account.

## What is trusted

- The person at the keyboard, and the operating system the program runs on.
- The files that ship in the release and are listed in `SHA256SUMS.txt` / the SBOM.
- Your own settings and the tools you chose to point the program to.

## What is *not* trusted (and what is done about it)

| Input from outside | Risk | What is done |
|---|---|---|
| Audio files and their tags (MP3, FLAC, OGG/Opus, MP4/M4A, WAV, SID, ...), cover images | Crafted file → crash or memory error in a native reader | Bounds-checked readers; libFuzzer targets (`fuzz/`) under ASan/UBSan, run weekly and on every parser change; the normal tests damage real files of each kind on every run |
| Playlists (`.m3u`, `.pls`, `.cue`), `.lrc` lyrics, `.milk` presets | Same, plus paths pointing elsewhere | Same fuzzing and mutation tests; paths are only opened for reading as a track |
| JSON (web answers, `yt-dlp` output, own files) | Deep nesting, huge numbers | Own parser with a depth limit (200) and size checks; fuzzed |
| Internet radio / YouTube / lyrics / MusicBrainz answers | Hostile server, odd text | Treated as data only, length-limited, never run; HTTPS where the service offers it |
| File names, tags and URLs handed to other programs | Argument or command injection | Programs are started without a shell (`posix_spawnp` / `CreateProcessW`) with each argument separate; Windows `.cmd`/`.bat` shims get the extra quoting that stops "BatBadBut"-type tricks |
| Downloaded helper tools (ffmpeg, yt-dlp, Python, ...) | Tampered download | Pinned versions and SHA-256 hashes in the build scripts; `pins-watch` and `vendored-watch` report outdated ones |
| Release files | Tampered package | `SHA256SUMS.txt` per release, SBOM; the Windows installer is **not** code-signed (SmartScreen warns) |

## The Remote app (the one network-facing part)

Off by default. When switched on it is a small web server for a phone app:

- Answers only peers on a **local network** address (loopback, 10/8, 172.16/12, 192.168/16, link-local; 100.64/10 only on request, see below); the
  **Host** header must match (DNS-rebinding), GET/HEAD only, requests capped at 8 KB and 3 s, no CORS.
- A **PIN** is needed for everything except a minimal "this is Mousiki" answer; 10 wrong PINs lock that device for 60 s; 30 wrong PINs from devices that never showed the right one shut the door to new devices for 10 minutes, doubling each time (up to 12 hours; a new PIN ends it). The overlay warns about PINs under 6 digits.
  Only a fixed list of player commands exists: no files, no shell, no settings, no paths.
- **Limits you should know:** the connection is plain HTTP and the PIN travels with every request (the page sends it in the header `X-Mousiki-Pin`; a script may still put it into the URL, where logs and histories keep it), so anyone who can *read the traffic
  of your network* (an open Wi-Fi, a hostile device on it) can read the PIN and then control playback (play, pause, skip,
  volume, queue). Use it only on a network you trust, and switch it off when you do not need it. It is not meant to be
  exposed to the internet (port forwarding, a public IP): do not.
- The page is served with a **Content-Security-Policy** (its own address only, no framing, no forms, no base tag); the PIN is compared
  without stopping at the first wrong digit. Commands from the network (`/api/cli`) come from an **allow-list**: every row of the
  command tables has a `net` flag that is false until someone opens that command (player and radio alike).
- The 100.64/10 range (the *shared address space*) is used by Tailscale and some phone hotspots, but also by carrier-grade NAT,
  where other customers of the same provider share it. It is turned away unless `RemoteAppSharedRange=true` is set in
  `config.txt`; the REMOTE APP overlay names the setting when it turned a device of that range away. Set it for Tailscale, not
  on a computer that sits directly in a provider's network (a USB / mobile modem with a 100.64.x address).
- The PIN is random, kept in `config.txt` (readable by your user account), and can be renewed in Settings.

## Scrobbling (the one outgoing connection with your account)

Off by default: nothing is sent before you connect an account in Settings → GENERAL → SCROBBLING (music player only).

- **No password is ever asked for or stored.** Last.fm is connected with its desktop flow: Mousiki asks for a one-time request token,
  you approve it on last.fm in your browser, Mousiki then receives a *session key*. ListenBrainz takes the *user token* you paste.
- **Where the secret lives:** `scrobble.json` in the config folder, written atomically and durably (`durable_rename`), mode 0600 on
  Linux / macOS (in your profile on Windows). Never in `config.txt`, never in the console log (the sending code may not call
  `run_capture`, which logs; a test checks the source for it), shown only masked, not reachable through the CLI, `--cmd` or the
  remote app. A file that holds a value that does not look like a key/token (a hand edit, damage) is ignored rather than sent.
- **No secret on a command line:** the request goes to `curl` on its **stdin** (`curl -q ... --config -`), so other users of the
  computer cannot read it from the process list. The safety options stay in the argument list, where no config can undo them:
  `-q` (no `.curlrc`), `--proto =https`, no redirects followed, connect/total time limits, an answer size limit. TLS certificate
  checks are curl's defaults and are never turned off. Every value in the config is quoted and escaped; a header or address with a
  line break or a non-ASCII byte is refused, so a crafted tag cannot add a curl option or a header (tested).
- **Only what is needed is sent:** artist, title, album, length and start time of a play that counted, only to the connected service.
  Tags are cleaned (control characters, length capped at 512 bytes).
- **Answers are untrusted:** parsed with the size-limited JSON reader (at most 256 KB read), numbers clamped, keys/tokens from the
  server checked for their character set before they are kept, and any server text is reduced to printable characters before it
  reaches the screen (no terminal escapes from a server).
- **Behaviour on errors:** one request at a time, at most one a second; failures back off from 30 s to 30 minutes; a refused
  batch is split in halves until the one scrobble the service does not take is found and only that one is left out (at most two
  in a row: after that the scrobbles are kept and retried later, so a service that refuses everything cannot empty the queue); a
  refused API key stops sending to Last.fm and keeps the queue; a revoked access (Last.fm error 9, ListenBrainz 401) stops sending and deletes the
  useless key. The queue of unsent scrobbles (`scrobble_queue.json`, 0600, at most 3,000) holds listening history but no secret.
- **Disconnect** deletes the key/token from the file at once (and the scrobbles still waiting for that service). Neither service
  offers a way to revoke from the client: the overlay tells you where to revoke it on the site.
- **Limits you should know:** anyone with your user account can read `scrobble.json` (like your browser's cookies). A Last.fm API
  key and secret built into a release are not secret in practice (anyone can extract them from the binary); they identify the
  program, not you, and cannot reach your account without your session key. The browser approval page is shown as a QR code
  too; it carries only the one-time request token, which is useless without your approval on last.fm.

## Out of scope

- An attacker who already has your user account, or who can change files in the program folder.
- A compromised operating system, terminal, or `ffmpeg`/`yt-dlp` build you replaced yourself.
- Denial of service by a person on your own local network (the lockout slows PIN guessing; it is not a firewall).
- The content of the music, lyrics and videos you play (copyright, taste).
- Privacy of what your own requests reveal to the services you use (radio directories, YouTube, MusicBrainz, lyrics sites). Be aware of the lyrics search in particular: it sends the title and artist of every track you play to LRCLIB (`lrclib.net`) and to `lyrics-api.boidu.dev` (LRCLIB also gets the length of the track), and both see your IP address. `LyricsBetterSource=false` limits it to LRCLIB; lyrics already saved next to the track send nothing. The MusicBrainz name lookup is off by default.

## Where to look

`src/remote_server.cpp` (network), `src/scrobble.cpp` / `src/scrobble_service.cpp` (scrobbling), `src/process_util.cpp` (starting programs), `src/tiny_json.h` and the tag readers in
`src/` (parsers), `fuzz/` (fuzz targets), `.github/workflows/` (CodeQL, fuzz, pin and vendor watches, static analysis).
