# Security policy

Mousiki Plus is a hobby project by one person, so there is no bug bounty and no guaranteed response time, but security
reports are taken seriously and fixed as soon as possible.

## Supported versions

Only the **latest release** gets security fixes. Please update before reporting.

## Reporting a vulnerability

Please do **not** open a public issue for a security problem.

Use GitHub's private reporting instead: open the **Security** tab of this repository, choose **Report a vulnerability**
and describe what you found, how to reproduce it (a sample file or the steps) and which version and system you used.
You will get an answer there. Once a fix is released, the report can be made public together with credit to you, if you wish.

What is protected, from whom and where the limits are: see the [threat model](THREAT_MODEL.md).

## What matters most

Areas where a flaw would be serious:

- **Files and data from outside:** audio and tag parsing, playlists, `.lrc` lyrics, WAV files read by the Creator, downloaded
  images and the internet-radio / YouTube responses (crashes, memory errors, writing outside the cache or library).
- **The Remote app** (off by default): a small web server on your local network with a PIN. Anything that bypasses the PIN
  or the lockout, or reaches files or commands through it.
- **Starting other programs:** `ffmpeg`, `ffprobe`, `yt-dlp`, `fpcalc` and Python scripts are started with quoted arguments;
  any way to inject extra arguments or commands through a file name, a tag or a URL counts.
- **Supply chain:** each release has an SBOM (`Mousiki-<version>-sbom.cdx.json`) listing the vendored libraries and the bundled tools; the weekly workflow `vendored-watch` opens an issue when a library in `third_party/` is behind upstream.
- **The release files:** a mismatch between a package and `SHA256SUMS.txt`, or a bundled tool that is not what the build
  script pinned.

## Verifying a download

Every release carries three independent checks. Any one of them shows the file is intact; together they show who made it
and where it was built.

**1. Checksum.** `SHA256SUMS.txt` lists the SHA-256 of every file. Compare it with the file you downloaded
(`certutil -hashfile <file> SHA256` on Windows, `sha256sum <file>` on Linux, `shasum -a 256 <file>` on macOS). This catches
a damaged or incomplete download, but on its own it does not prove who published the file.

**2. GPG signature.** Every package and `SHA256SUMS.txt` has a detached signature next to it (`<file>.asc`), made with the
release key `mousiki-release-key.asc` (also attached to the release). Key fingerprint:

```
0C8F 861B 48F4 7145 EE64  30F6 DE24 4FF4 9A0F 0902
```

```
gpg --import mousiki-release-key.asc
gpg --fingerprint            # compare with the fingerprint above
gpg --verify SHA256SUMS.txt.asc SHA256SUMS.txt
gpg --verify <file>.asc <file>
```

`Good signature` with the fingerprint above means the file was signed by the holder of the release key. A warning that the
key is not certified is normal: you have not personally signed it, so compare the fingerprint instead.

**3. Build provenance.** Each release also has a GitHub build-provenance attestation: a signed record of which repository,
commit and workflow run built each file. It shows the package came out of this repository's public workflow
(`.github/workflows/build-installers.yml`) and not from someone's own computer. With the [GitHub CLI](https://cli.github.com/):

```
gh attestation verify <file> --repo StSchwerdtfeger/mousiki-plus
```

The release also contains the attestation as a file, `mousiki-release.intoto.jsonl`, so the check works offline too:
add `--bundle mousiki-release.intoto.jsonl` to the command above.

The Windows installer is not signed with a purchased code-signing certificate, so Windows SmartScreen will warn (and macOS
Gatekeeper may too); the checks above are how to confirm it is the file that was published.

## Third-party components

The bundled tools (FFmpeg, yt-dlp, Python, SDL2) and the vendored libraries (miniaudio, miniz, KISS FFT, stb_truetype,
Chromaprint) are listed in `THIRD_PARTY_LICENSES.txt`. Their versions are fixed by hash in `packaging/pins.json`. A problem in one of them is best reported to that project; tell me too, so a new
version can be bundled.
