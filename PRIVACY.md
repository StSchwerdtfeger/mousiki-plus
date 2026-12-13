# Privacy policy - Mousiki Plus

*Applies to Mousiki Plus (all versions) - last updated 2026-12-13*

Mousiki Plus is a free, open-source terminal music, radio and audio-book player by Steffen Schwerdtfeger. It runs on **your computer**, with your
user rights. It has **no account, no server of its own, no analytics and no telemetry**. The author does not receive, collect or store any data
about you or your use of the program. Feedback can be given via opening or participating in discussions or reporting issues on github. 

Contact for privacy questions: open an issue at https://github.com/StSchwerdtfeger/mousiki-plus/issues (or see `SECURITY.md` for private reports).

## 1. What is stored on your computer

Everything below stays in your user profile (the program's config / cache folder) and is never sent anywhere by Mousiki itself:

| Data | Why | Where |
|---|---|---|
| Settings (`config.txt`, `radio_config.txt`) | keeps your setting choices | config folder |
| Playlists and the play queue | so they are there on the next start | config folder or the manually set folder via Settings->Paths for playlists |
| Listening history, play counts, last-played session state | the History list, resume, "recently played" | config folder or set folder |
| Log files | troubleshooting; they can contain file names, track titles and error messages | cache folder |
| Cache (covers, lyrics, metadata answers, downloaded videos / helper tools) | speed, offline use | cache folder |
| Credentials you enter yourself (a Last.fm session key, a ListenBrainz token (in case current one becomes invalid), AcoustID token (in case current one becomes invalid) the Remote app PIN) | the features you switched on | config folder |

**Retention and deletion:** the data stays until you delete it. Mousiki keeps it for as long as the files exist and has no automatic expiry. There is no
"delete all my data" command in the program in order to avoid unintentional data loss: you delete the folders/files by hand, by removing the files or folders listed above in your user profile (on Linux and macOS the
settings are in `~/.config/mousiki/`; on Windows in your user profile's Mousiki folder; the cache folder holds the cache and the logs). Deleting a single playlist
or file there removes just that. Uninstalling the program does not remove this folder on purpose (so a reinstall keeps your settings); delete it to remove everything.
Nothing is held anywhere else, so there is nothing to request from the author.

## 2. What is sent over the network, and only when you use the feature

Mousiki contacts a service **only** when you use the feature that needs it. Requests go directly from your computer to that service; the author is
not a party in between. Each service has its own privacy policy and receives what any web request contains (your IP address, the time) plus the data named here.

| Feature (default) | Service ("processor") | What is sent |
|---|---|---|
| Internet radio search / station lists (when you open radio mode) | radio-browser.info servers | your search text, the station chosen |
| Playing a station | the station's own stream server | a normal stream request |
| YouTube search, playback, video fetch (when you use them) | YouTube / Google, through `yt-dlp` | search text, video ID |
| Lyrics (when you open lyrics) | lrclib.net, lyrics-api.boidu.dev | artist, title, album, duration |
| Lyrics translation (when you use it) | translate.googleapis.com or api.mymemory.translated.net | the lyric text to translate |
| Metadata and cover fetch (when you use it) | MusicBrainz, Cover Art Archive, AcoustID (an audio fingerprint of the file), Bandcamp | artist / album / title, fingerprint |
| Scrobbling (**off** by default; you log in first) | Last.fm (ws.audioscrobbler.com) and / or ListenBrainz (api.listenbrainz.org) | what you play (artist, title, album, time) to **your own** account |
| Update check / download of helper tools (when you use them) | GitHub (api.github.com, github.com), PyPI | a normal web request; no data about you |

Anything not listed is not sent. Mousiki can be used completely offline with local files.

**Consent:** nothing in the table runs in the background without your action, and scrobbling needs your explicit login. You withdraw consent by not using
the feature, switching it off in the Settings (lyrics engine is on by default!), or (scrobbling) logging out and revoking the key at Last.fm / ListenBrainz.

## 3. The Remote app (phone remote) - off by default

When you switch it on in Settings, Mousiki runs a small web server on your computer so a phone **on your network** can control it. After you scan the
QR code and enter the PIN, the phone is shown the current track, the queue, the library lists and playlists (titles, artists, cover pictures) so it can display them.
This data goes **only** to the device you paired, over your local network; it is not sent to the internet and not to the author. Anyone who knows the PIN
and can reach your computer on the network can see it, so keep the PIN private and switch the Remote app off when you do not need it (Settings, or close the program).
Details of how it is protected are in `THREAT_MODEL.md`.

## 4. Children, sale of data, profiling

Mousiki is not aimed at children, does not sell or share data (it has none), does not profile you and uses no advertising or tracking.

## 5. Changes

Changes to this policy are published in this file (the full history is in the repository). The date at the top says when it last changed.
