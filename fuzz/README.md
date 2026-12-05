# Fuzzing

The parsers that read input from outside -- lyrics (`.lrc` and plain text), JSON from the web services, playlists (the program's own and
imported M3U / M3U8), the `.cue` file of an audio book, the requests to the remote app's web server, the ID3 writer and the answers and files of scrobbling -- are fuzzed with
[libFuzzer](https://llvm.org/docs/LibFuzzer.html) under AddressSanitizer and UndefinedBehaviorSanitizer.

| Target | Entry point (see `fuzz_cases.h`) |
|:---|:---|
| `mousiki_fuzz_lyrics` | `lyrics_read_lines`, `lyrics_plain_lines` |
| `mousiki_fuzz_json` | `tinyjson::parse`, `tinyjson::parse_answer` |
| `mousiki_fuzz_remote` | a whole request head as it comes in (request line and headers, read by `parse_request` as the server does), answered by `handle_request` twice: with `/api/cli` off, and on -- a line with the right PIN (`123456`) then goes through the server's queue to a stand-in of the player (`network_line_answer`: the network allow-list and argument checks of `cli_commands.h`) and back as JSON; the peer's address comes from the last byte |
| `mousiki_fuzz_playlist` | `PlaylistManager::load`, `import_parse_m3u` |
| `mousiki_fuzz_tags` | the tag and length readers of the audio files: `probe_duration_native`, `probe_id3v2_native`, `probe_flac_native`, `probe_ogg_native`, `probe_mp4_native`, `probe_wav_native`, `read_sid_header` (first byte of the input = kind of file) |
| `mousiki_fuzz_decoder` | miniaudio's own MP3 / FLAC / WAV decoders (`ma_decoder_init_memory`, read, seek), as `waveform.cpp` uses them (first byte = where the seeks go) |
| `mousiki_fuzz_cue` | `BookCue::load` / `get` / `set` / `save`, `parse_bookmark` |
| `mousiki_fuzz_scrobble` | the answers of Last.fm and ListenBrainz (`lastfm_reply`, `listenbrainz_submit_reply`, `listenbrainz_validate_reply`; first byte = HTTP status), what curl printed (`curl_result`), `scrobble.json` / `scrobble_queue.json` (`accounts_from_json`, `queue_from_json`), a request body in the curl config (`curl_config`: it must stay one quoted value) and the SCROBBLING overlay's paste and keys; aborts when a server text is not printable or a kept key / token fails its check |
| `mousiki_fuzz_id3` | the ID3 writer on an MP3 (any bytes): `id3_edit_text_frames` (the frame walk of the tag that is there, a new tag, the ID3v1 tag at the end), `id3v1_with_edits`; the edits follow the first byte |

## Run it (Clang needed)

```sh
cmake -S . -B build-fuzz -DCMAKE_BUILD_TYPE=Debug -DMOUSIKI_FUZZ=ON -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build-fuzz --target mousiki_fuzz_lyrics mousiki_fuzz_json mousiki_fuzz_remote mousiki_fuzz_playlist mousiki_fuzz_cue mousiki_fuzz_tags mousiki_fuzz_decoder mousiki_fuzz_id3 mousiki_fuzz_scrobble
mkdir -p work/lyrics
build-fuzz/mousiki_fuzz_lyrics -max_total_time=300 work/lyrics fuzz/corpus/lyrics
```

On Ubuntu the sanitizer runtime is the package `libclang-rt-dev` (`libclang-rt-18-dev`). A crash is written as `crash-<hash>` into the folder
(`-artifact_prefix=crashes/`); run the target with that file as its only argument to see it again.

`fuzz/corpus/` holds valid examples to start from. The GitHub workflow **Fuzz** (`.github/workflows/fuzz.yml`) runs every target once a week
and on demand. What the fuzzers found interesting is kept as the artifact `fuzz-corpus` of each run and downloaded by the next one, so the
coverage builds up from week to week; `fuzz/corpus/` stays the start.

## The same cases in the normal tests

`tests/test_parser_robustness.cpp` feeds the same functions thousands of damaged copies of valid texts on every test run (fixed random seed, a
second or two), so the Linux ASan + UBSan job of the CI checks them on every push. `tests/test_remote_server.cpp` also has the tests with real
sockets: a header far over the limit, connections that send nothing, requests in a row, many at once.

## Not covered yet

Of the vendored libraries only miniaudio's decoders are fuzzed (`mousiki_fuzz_decoder`). That target is built with the float-division and float-to-integer checks of UBSan **off in `miniaudio_impl.cpp`**: dr_flac's binary search for a seek position (`pcmRangeLo` can be 0) divides by zero for some damaged FLAC files and casts the infinity to an integer; the seek then lands in the wrong place, nothing else happens. That is an upstream bug (miniaudio / dr_flac), not patched here. Pictures are decoded by ffmpeg in a process of its own, and ffprobe / yt-dlp output is read through the JSON target only.
