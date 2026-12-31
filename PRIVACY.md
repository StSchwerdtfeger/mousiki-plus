# Privacy policy - Mousiki Plus

*Applies to Mousiki Plus (all versions) - last updated 2026-12-30*

Mousiki Plus is a free, open-source terminal music, radio and audio-book player by Steffen Schwerdtfeger. It runs on **your computer**, with your
user rights. It has **no account, no server of its own, no analytics and no telemetry**. The author does not receive, collect or store any data
about you or your use of the program. Feedback can be given via opening or participating in discussions or reporting issues on github. 

Contact for privacy questions: open an issue at https://github.com/StSchwerdtfeger/mousiki-plus/issues (or see `SECURITY.md` for private reports).

## 1. What is stored on your computer

Everything below stays on your computer and is never sent anywhere by Mousiki itself. Its own two folders are below; some files go next to your music or into
the folders you choose (see the table).

| | Windows | macOS | Linux |
|---|---|---|---|
| **Config folder** | `%USERPROFILE%\.config\mousiki\` | `~/.config/mousiki/` | `$XDG_CONFIG_HOME/mousiki/`, otherwise `~/.config/mousiki/` |
| **Cache folder** | `%USERPROFILE%\.cache\mousiki\` | `~/.cache/mousiki/` | `$XDG_CACHE_HOME/mousiki/`, otherwise `~/.cache/mousiki/` |

(On Linux the `XDG_...` folder is used only when the variable holds an absolute path and the folder exists or no older `~/.config/mousiki` / `~/.cache/mousiki` is in use. Folders you choose yourself in Settings->Paths -- music, playlists, downloads -- are wherever you set them.)

| Data | Why | Where |
|---|---|---|
| Settings (`config.txt`, `radio_config.txt`) | keeps your setting choices | config folder |
| Playlists and the play queue | so they are there on the next start | the playlists folder set in Settings->Paths, else a `playlists` folder in your first music folder, else `playlists` in the cache folder |
| Listening history, play counts | the History list, "recently played" | cache folder (`history/history.json`) |
| Audio book positions, bookmarks and notes | resume where you stopped | in the book's own folder, next to the audio files (`<folder name>.cue` and a notes file), wherever you keep your books |
| Log files | troubleshooting; they can contain file names, track titles and error messages | cache folder |
| Cache (covers, metadata answers, helper tools) | speed, offline use | cache folder |
| Fetched lyrics (`.lrc`) and their translations | shown again without a new request | a `lyrics` folder next to each track (translations in `lyrics/translations`); for online tracks inside the download cache |
| Radio listening history | the radio's history list | `radio_history` in the config folder, or in the history path you set |
| Downloads (YouTube, SoundCloud, Bandcamp audio and videos) and radio recordings | you asked for them | your download folder (Settings->Paths; until you set one, inside the cache folder; videos in `video_down`); the radio can have its own (`radio_downloads`) |
| Download list and library reports | avoids double downloads; your reports | `history` inside the download folder |
| Converted files and exported playlists | you asked for them | the export folders shown when you convert or export |
| Recordings and sounds you make in the sound creator | you asked for them | a `creator` folder in your first music folder |
| Credentials you enter yourself (a Last.fm session key, a ListenBrainz token (in case current one becomes invalid), AcoustID token (in case current one becomes invalid) the Remote app PIN) | the features you switched on | config folder |

**Retention and deletion:** the data stays until you delete it. Mousiki keeps it for as long as the files exist and has no automatic expiry. There is no
"delete all my data" command in the program in order to avoid unintentional data loss: you delete the folders/files by hand, by removing the files or folders listed above in your user profile (the config folder holds the settings, the cache folder holds the cache, the history and the logs; their paths are in the table above). Deleting a single playlist
or file there removes just that. Uninstalling the program does not remove this folder on purpose (so a reinstall keeps your settings); delete it to remove everything Mousiki keeps there.
**Deleting the config and cache folders does not delete** the files in your own folders: the `lyrics` folders next to your tracks, downloads and recordings in a folder of your own,
converted and exported files, playlists, the `creator` folder, a radio history under a path you chose, and audio book notes. Delete those where they are.
Nothing is held by the author, so there is nothing to request from the author.

**Listen (`CTRL+a`, music player) - off until you choose a source.** Listen draws visuals for another sound: everything the computer plays, one window, or a
recording device such as a microphone. Mousiki reads that sound, and for a window also its picture, only while listening is on. Both are processed on your
computer to draw the screen: Mousiki does not record them to a file and does not send the sound or the window's picture over the network.

* To offer the choice, Mousiki reads the list of your open windows (program name and title) and recording devices when you open the list.
* The log file (see "Log files" above) notes which source you listened to. For a window this includes its title, which can name a web page or a document.
  Look through the log before you post it in a bug report.
* A paired phone that is showing a visual (see section 3) can receive drawings made from the sound, but not the sound itself and not the window's picture.
* Your system may ask for permission first (macOS: **Microphone** or **Screen Recording** for your terminal). You can withdraw it in the system settings.

## 2. What is sent over the network

Most requests happen only when you use the feature that needs them. **Two are on by default and run by themselves:** the lyrics lookup and the update check. Requests go directly from your computer to that service; the author is
not a party in between. Each service has its own privacy policy and receives what any web request contains (your IP address, the time) plus the data named here.

| Feature (default) | Service ("processor") | What is sent |
|---|---|---|
| Internet radio search / station lists (when you open radio mode) | radio-browser.info servers | your search text, the station chosen; tuning a station from a search result also counts one click for it (its Radio Browser ID) |
| Playing a station | the station's own stream server | a normal stream request |
| YouTube search, playback, download, video fetch, playlist links (when you use them) | YouTube / Google, through `yt-dlp`; cover pictures from i.ytimg.com | search text, video or playlist ID. If you switch on **Cookies From Browser** (off by default), `yt-dlp` also sends your browser's YouTube sign-in cookies |
| SoundCloud search (`/sc:`), playback, download (when you use them) | SoundCloud, through `yt-dlp` | search text, track address |
| Bandcamp search, playback, download (when you use them) | Bandcamp, through a helper script and `yt-dlp` | search text, track address |
| Lyrics (**on by default:** looked up for each track you play that has none saved) | lrclib.net, lyrics-api.boidu.dev | artist and title; lrclib.net also the length of the track |
| Lyrics translation (when you use it) | translate.googleapis.com or api.mymemory.translated.net | the lyric text to translate |
| Metadata and cover fetch (when you use it) | MusicBrainz, Cover Art Archive, AcoustID (an audio fingerprint of the file), Bandcamp | artist / album / title, fingerprint |
| Scrobbling (**off** by default; you log in first) | Last.fm (ws.audioscrobbler.com) and / or ListenBrainz (api.listenbrainz.org) | what you play (artist, title, album, time) to **your own** account |
| Update check (**on by default:** at start-up, at most once a day) | GitHub (api.github.com) | a normal web request; no data about you |
| Download of helper tools (when you use it) | GitHub, PyPI | a normal web request; no data about you |

Anything not listed is not sent. Mousiki can be used completely offline with local files.

**Your choice:** YouTube, SoundCloud and Bandcamp are contacted only when you search there, open a link or play, download or fetch something from them.
Scrobbling needs your explicit login. You can switch off the lyrics lookup in the Settings, and the update check there or with `UpdateCheck=false`
in `config.txt`. For the rest, you withdraw consent by not using the feature, switching it off, or (scrobbling) logging out and revoking the key at Last.fm / ListenBrainz.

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
