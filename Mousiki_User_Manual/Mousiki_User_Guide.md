# Mousiki User Guide v5.6.0 (Windows · Linux · macOS) – music (-video) player, radio and audio book player

## Welcome: a quick tour

Mousiki Plus is a music (-video) player, an internet radio and an audio book player in one TUI app. It runs inside your terminal and can be controlled via your keyboard. It visualizes your music as colours, braille pictures and an oscilloscope, and you can steer it from your phone. This page gives you the short introductory version of what it can do and how to use it; the chapters after it explain every key for every player mode and menu/overlay Mousiki Plus offers.

General notice:
Mousiki Plus is a highly upgraded fork of the original v1.0.0 by itzender5820 that started as a Windows port. So far it has been tested well on Windows and WSL (Windows Linux VM), both using the Windows terminal app. Feel free to contribute, e.g. via reporting issues using different OS and terminal apps on https://github.com/StSchwerdtfeger/mousiki-plus. 
See the original authors github repo here https://github.com/itzender5820/mousiki


<img alt="The music player: meta data with the spinning disk, waveform, lyrics and the track list" src="images/Playback_Main_UI_lyrics.jpg" width="510" />

### What you can do with it

- **Play your music and music videos:** add your music folders via the settings paths tab ([s] to open the settings, [TAB] to move to the paths tab) and Mousiki builds a library with fuzzy search over file names and tags (`/`). Plays MP3, FLAC, WAV, M4A, OGG, OPUS, tracker modules, console and C64 music and more.
- **Play the web:** search, stream and download from **YouTube, SoundCloud and Bandcamp**, or add a whole YouTube playlist in one go.
- **Listen to the radio:** press the mode key (`SHIFT` and `+` on a German keyboard, `'` on an English one) and the program becomes an online radio with a tuning dial, stations from Radio Browser, presets, timeshift (pause and rewind live radio) and recording.
- **Listen to audio books:** `SHIFT` and `+` again and the program is an audio book player: your books in one pane, their chapters in the other, an opening book in place of the disk, accelerating seek for long chapters and a tag editor made for books (see [chapter 12](#12-audio-book-mode)).
- **See your music:** an **oscilloscope** (also optimized for oscilloscope music) and a **spectrogram**, as braille pictures or as real images in Kitty / Sixel terminals, in the main screen, full screen or in their own window. A spectrum bar is also included by default, as well as a sphere animation that also interacts with the music played. 
- **Sing along:** **synchronized lyrics** fetched for you, word by word, with translations and a big-letter **karaoke mode**.
- **Organize:** a **queue**, saved **playlists**, a **tag editor** that finds missing titles by audio fingerprint, a **listening history** with top lists and smart lists, a 10-band **equalizer**, loudness normalization and a sleep timer.
- **Make it fit your style:** 32 **colour themes** plus your own creations; most basic key commands can also be rebound. Default keybounds were set using a german keyboard so feel free to report how the default English or other keyboard bindings are working out.
- **Control it from afar:** use your **phone as a remote** (scan a QR code), or use the system's media keys and now-playing widget (Windows, Linux, macOS), or bind global keys with `mousiki --cmd`. `mousiki --selftest-fetch` checks that lyrics, covers and the update check still work.

<img alt="The oscilloscope in the big overlay" src="images/Playback_Main_UI_OSCI_BIG_OVERLAY.jpg" width="510" />

<img alt="The radio: ON AIR sign, tuning dial and the playing song" src="images_radio/radio_main_ui.jpg" width="510" />

### Getting started

1. **Start it.** Open a terminal (on Windows use **Windows Terminal**) and type **`mousiki`** or **`lala`**. The help wizard opens by itself on the first start (`ENTER` goes on, `ESC` closes it); `SHIFT+w` opens it again any time. 
2. **Add your music.** Press **`s`** (Settings), go to the paths tab and add your music folder. Press **`s`** again to save. Your titles appear in the list. Rescan library via **`SHIFT+r`** inside Mousiki after adding new titles to your music paths.
3. **Play something.** When the focus is on the search bar or local audio files pane (◀; can be changed via `TAB`) move with `↑` / `↓` to a song (use `SHIFT+ ↑ / ↓` for a whole page jump) and press **`ENTER`** to play the highlighted title, **`p`** to pause and resume, **`n`** / **`b`** for the next and previous title, `→` / `←` to jump/seek 5 seconds, `+` / `-` for the volume.
4. **Find things.** Press **`/`** and type a few letters of a title, artist or folder; typos are forgiven. Nite that Mousiki also includes transliteration (`SHUFT+w`) and transliterated search for Chinese/Korean/Japanese titles. 
5. **Try the extras.** **`k`** starts the karaoke mode, **`SHIFT+o/i`** opens the oscilloscope/spectrogram settings, `,/.` changes the visualisations or opens the lyrics field, **`SHIFT+p`** the playlist editor, **`SHIFT+h`** your listening history, **`SHIFT+e`** the equalizer. Mousiki also includes a meta data editor that fetches meta data from the web, a cover fetch menu (fetching album covers from the web), a file converter (higher res to lower res) and more...
6. **Switch to the radio.** Press the next-mode key (`SHIFT` and `+` on a German keyboard, the `'` key on an English one). Press it again to come back; your music waits where you left it.
7. **Lost?** **`<`** (German keyboard; `SHIFT+,` on an English one) draws **every menu and overlay** as a menu organigram with its key (the *menu map* below): move with the arrows and press `ENTER` to open the menu of a box. **`?`** shows the cheat sheet with every key you have bound, **`SHIFT+w`** the wizard, **`?`** the cheat sheet and **`q`** quits. Both the help wizard and cheat sheet include a search function as well, so you don't have to seek through rows of commands yourself. 

<img alt="The in-app cheat sheet (?)" src="images/Cheat_sheet.jpg" width="510" />

### Use your phone as a remote

Switch on **Settings → GENERAL → CLI / REMOTE / UPDATES → Remote App, scan the QR code that appears and your phone shows a small Mousiki screen displaying the spinning disk/radio animation/audio book cover or default image, meta data, buttons for functions such as play, next, volume, your lists and playlists, the radio with its stations or books and their chapters. It needs a PIN and works in your home network only; the details are in [chapter 13](#13-remote--cli-control). There is also a .apk you can download from the Github repo, which is essentially just a small web browser app showing the same as you get in your smartphone browser. 

<p align="center"><img width="150" alt="Mousiki on the phone" src="images/Remote_app_phone_player.jpg" /></p>

### How this guide is organised

Mousiki is three programs in one: a terminal music (-video) player (chapters 1 to 10), an online radio (chapter 11) and an audio book player (chapter 12). The player also has an oscilloscope, a spectrogram, a karaoke mode and many more features. Press `SHIFT` and `+` on a German keyboard (the `'` key on an English one) to switch to the next mode and `SHIFT` and `-` (the `;` key on an English one) to go back to the previous one (see [Three modes in one program](#three-player-modes-in-one-program) and [Keyboard layouts](#keyboard-layouts-german-and-english)).

Chapter 13 describes the phone remote, the command-line remote and scrobbling to Last.fm / ListenBrainz, chapter 14 the automated tests and chapter 15 how upgrades treat your settings.

The music player chapters walk through **every entry of the in-app cheat sheet** (`?`) and explain what each command does. Some settings that can only be changed in the config.txt are also discussed at the end of chapter 10. The radio chapter only describes what is new in the radio; everything both modes have in common (equalizer, oscilloscope, loudness normalization, sleep timer …) is explained once in the player chapters.
The key shown for each command is the **default binding**. Your own bindings may differ if you changed them in `config.txt` or under **Settings → Reference**; the cheat sheet always shows the keys you actually have. Not every key is rebindable. Since the default keys were set using a German keyboard, I would love to here your opinion on "Discussions" in my Github repo in order to improve the use of the app in the future for Users outside Germany.

---

## Contents

- **[Welcome: a quick tour](#welcome-a-quick-tour)**
  - [What you can do with it](#what-you-can-do-with-it)
  - [Getting Started](#getting-started)
  - [Use your phone as a remote](#use-your-phone-as-a-remote)
  - [How this guide is organised](#how-this-guide-is-organised)
- **[Before you start](#before-you-start)**
  - [Starting Mousiki: `mousiki` or `lala`](#starting-mousiki-mousiki-or-lala)
  - [Rebindable vs. fixed keys](#rebindable-vs-fixed-keys)
  - [`ALT` on macOS (`Option`)](#alt-on-macos-option)
  - [Uppercase letters](#uppercase-letters)
  - [Keyboard layouts (German and English)](#keyboard-layouts-german-and-english)
  - [Menus with tabs and text boxes](#menus-with-tabs-and-text-boxes)
  - [Three player modes in one program](#three-player-modes-in-one-program)
  - [What can Mousiki play? Audio formats, tracker modules and chiptunes](#what-can-mousiki-play-audio-formats-tracker-modules-and-chiptunes)
  - [The main screen](#the-main-screen)
  - [Playback mode letter](#playback-mode-letter)
- **[Troubleshooting](#troubleshooting)**
- **[The Help Wizard (`SHIFT+w`)](#the-help-wizard-shiftw)**
- **[1. System (main UI)](#1-system-main-ui)**
- **[2. Playback (main UI)](#2-playback-main-ui)**
  - [Sound quality: sample rate and resampling](#sound-quality-sample-rate-and-resampling)
  - [Equalizer overlay (`SHIFT+e`)](#equalizer-overlay-shifte)
  - [Loudness normalization overlay (`SHIFT+v`)](#loudness-normalization-overlay-shiftv)
  - [Sleep timer overlay (`SHIFT+z`)](#sleep-timer-overlay-shiftz)
  - [The play modes (`m`)](#the-play-modes-m)
- **[3. Lyrics, Videos and Visualizations (main UI)](#3-lyrics-videos-and-visualizations-main-ui)**
  - [Navigation & view](#navigation--view)
    - [How the sort mode and `SHIFT+n` work together](#how-the-sort-mode-and-shiftn-work-together)
  - [Lyrics](#lyrics)
    - [Lyrics refetch and version control (`l`)](#lyrics-refetch-and-version-control-l)
    - [How the lyrics form (`l`) works](#how-the-lyrics-form-l-works)
    - [Lyrics timing overlay (`ALT+L`)](#lyrics-timing-overlay-altl)
    - [Read Lyrics overlay (`CTRL+L`)](#read-lyrics-overlay-ctrll)
      - [Add manually (`a` or `CTRL+n`)](#add-manually-a-or-ctrln)
      - [Edit / Add translation (`SHIFT+e`)](#edit--add-translation-shifte)
      - [Export (`e`)](#export-e)
    - [Karaoke overlay (`k`)](#karaoke-overlay-k)
  - [Video](#video)
    - [Video mode (`&`)](#video-mode-)
      - [Library, pairing and the video view](#library-pairing-and-the-video-view)
      - [The VIDEO SETTINGS overlay (`&`)](#the-video-settings-overlay-)
      - [Big video overlay (`v`)](#big-video-overlay-v)
      - [VIDEO OPTION: connect a song and a video by hand](#video-option-connect-a-song-and-a-video-by-hand)
      - [SEARCH YT: quick search and download](#search-yt-quick-search-and-download)
  - [Oscilloscope](#oscilloscope)
    - [The oscilloscope (lyric visual)](#the-oscilloscope-lyric-visual)
    - [Oscilloscope tuning overlay (`SHIFT+o`)](#oscilloscope-tuning-overlay-shifto)
      - [Oscilloscope music mode](#oscilloscope-music-mode)
    - [Oscilloscope full screen (`SHIFT+0`)](#oscilloscope-full-screen-shift0)
    - [Scope window (`)`: German `SHIFT+9`, English `SHIFT+0`)](#scope-window--german-shift9-english-shift0)
    - [Creator overlay (`^`)](#creator-overlay-)
      - [Mode: Text to sound](#mode-text-to-sound)
      - [Mode: Microphone](#mode-microphone)
  - [MilkDrop visuals](#milkdrop-visuals)
    - [MilkDrop window (`;`: German `SHIFT+,`, English `|`)](#milkdrop-window--german-shift-english-)
  - [Spectrogram](#spectrogram)
    - [Spectrogram (`SHIFT+i`, `SHIFT+u`)](#spectrogram-shifti-shiftu)
    - [Spectrogram window (`(`: German `SHIFT+8`, English `SHIFT+9`)](#spectrogram-window--german-shift8-english-shift9)
  - [Spectrum bar](#spectrum-bar)
    - [Spectrum bars overlay (`SHIFT+b`)](#spectrum-bars-overlay-shiftb)
    - [Classic and Hi-Fi](#classic-and-hi-fi)
    - [Motion](#motion)
- **[4. Search (main UI)](#4-search-main-ui)**
  - [Big list overlay (`SHIFT+l`)](#big-list-overlay-shiftl)
  - [Big folder overlay (`SHIFT+f`)](#big-folder-overlay-shiftf)
  - [File conversion overlay (`SHIFT+c`)](#file-conversion-overlay-shiftc)
  - [Latin letters for Japanese, Korean and Chinese text](#latin-letters-for-japanese-korean-and-chinese-text)
  - [Cover fetch overlay (`ALT+c`)](#cover-fetch-overlay-altc)
  - [Fetch videos overlay (`ALT+v`)](#fetch-videos-overlay-altv)
    - [The VIDEO FILES tab](#the-video-files-tab)
    - [Videos nobody uses and no double downloads](#videos-nobody-uses-and-no-double-downloads)
- **[5. Queue (main UI)](#5-queue-main-ui)**
  - [Big queue overlay (`SHIFT+k`)](#big-queue-overlay-shiftk)
  - [Locked queue (`!`)](#locked-queue-)
  - [Undo clear (`CTRL+SHIFT+z`)](#undo-clear-ctrlshiftz)
  - [Queue to playlist (`CTRL+SHIFT+u`)](#queue-to-playlist-ctrlshiftu)
  - [Clear queue prompt (`SHIFT+x`)](#clear-queue-prompt-shiftx)
  - [Bulk add (`SHIFT+g`)](#bulk-add-shiftg)
- **[6. Playlists](#6-playlists)**
  - [Add a track straight to a playlist (`SHIFT+a`)](#add-a-track-straight-to-a-playlist-shifta)
  - [What `ENTER` does in the playlist editor](#what-enter-does-in-the-playlist-editor)
  - [Importing a list from another computer](#importing-a-list-from-another-computer)
  - [Exporting a playlist (M3U8 / M3U)](#exporting-a-playlist-m3u8--m3u)
  - [Leaving](#leaving)
- **[7. Meta editor](#7-meta-editor)**
  - [What `ENTER` does in the meta editor](#what-enter-does-in-the-meta-editor)
  - [The cover in the meta editor: Cover Options](#the-cover-in-the-meta-editor-cover-options)
  - [The cover style of a track: Cover style overlay](#the-cover-style-of-a-track-cover-style-overlay)
  - [Using the AcoustID lookup](#using-the-acoustid-lookup)
  - [Choosing what is fetched: the fetch options](#choosing-what-is-fetched-the-fetch-options)
  - [Album and year: MusicBrainz and the choice overlay](#album-and-year-musicbrainz-and-the-choice-overlay)
- **[8. History](#8-history)**
  - [The four tabs](#the-four-tabs)
  - [ADD SMART HISTORY TO QUEUE](#add-smart-history-to-queue)
- **[9. Downloads](#9-downloads)**
- **[10. Settings (individual tabs)](#10-settings-individual-tabs)**
  - [Moving around and editing (all tabs)](#moving-around-and-editing-all-tabs)
  - [Tab 1: COLORS](#tab-1-colors)
    - [Border gradient (SMOOTHNESS)](#border-gradient-smoothness)
    - [Colour themes](#colour-themes)
  - [Tab 2: GENERAL](#tab-2-general)
  - [Tab 3: ANIMA/VIZ](#tab-3-animaviz)
    - [Gradient vividness at a glance](#gradient-vividness-at-a-glance)
  - [Tab 4: PATHS](#tab-4-paths)
  - [Tab 5: REFERENCE](#tab-5-reference)
  - [Tab 6: ABOUT APP](#tab-6-about-app)
  - [Settings that exist (only) in `config.txt`](#settings-that-exist-only-in-configtxt)
- **[11. Radio mode](#11-radio-mode)**
  - [Switching between player and radio](#switching-between-player-and-radio)
  - [The radio screen](#the-radio-screen)
  - [Keys on the main screen](#keys-on-the-main-screen)
  - [What the radio shares with the player](#what-the-radio-shares-with-the-player)
  - [Searching: stations, station lists and `p:`](#searching-stations-station-lists-and-p)
  - [PRESETS menu (`SHIFT+p`)](#presets-menu-shiftp)
  - [RADIO BROWSER menu (`SHIFT+s`)](#radio-browser-menu-shifts)
  - [STATION LISTS menu (`SHIFT+k`)](#station-lists-menu-shiftk)
  - [Big STATIONS overlay (`SHIFT+l`)](#big-stations-overlay-shiftl)
  - [Timeshift and recording (`SPACE`, `[`, `]`, `{`, `}`, `y`)](#timeshift-and-recording-space-----y)
  - [Listening history (`SHIFT+h`)](#listening-history-shifth)
  - [Radio settings](#radio-settings)
  - [The radio's files](#the-radios-files)
  - [Not done yet](#not-done-yet)
- **[12. Audio book mode](#12-audio-book-mode)**
  - [Switching, setting up and the screen](#switching-setting-up-and-the-screen)
  - [Books, chapters and the keys](#books-chapters-and-the-keys)
  - [The book tag editor (`SHIFT+m`)](#the-book-tag-editor-shiftm)
  - [Bookmarks and book notes](#bookmarks-and-book-notes)
  - [The list of time stamps, the library overlay and the reading history](#the-list-of-time-stamps-the-library-overlay-and-the-reading-history)
  - [Audio book files with chapters inside (.m4b, .mka, MP3 with chapters)](#audio-book-files-with-chapters-inside-m4b-mka-mp3-with-chapters)
  - [Chapter marks and cutting a file into chapters](#chapter-marks-and-cutting-a-file-into-chapters)
  - [Settings in the audio book mode](#settings-in-the-audio-book-mode)
- **[13. Remote & CLI Control](#13-remote--cli-control)**
  - [The remote app (Android / phone browser)](#the-remote-app-android--phone-browser)
  - [System media controls: media keys and now playing (Windows, Linux, macOS)](#system-media-controls-media-keys-and-now-playing-windows-linux-macos)
  - [Scrobbling to Last.fm and ListenBrainz](#scrobbling-to-lastfm-and-listenbrainz)
- **[14. Automated tests](#14-automated-tests)**
- **[15. Upgrades and your settings](#15-upgrades-and-your-settings)**
- **[16. Default values](#16-default-values)**
- **[About this app](#about-this-app)**
  - [Original developer of v1.0](#original-developer-of-v10)
  - [Windows port, incl. extensive modifications up to v5.6.0 (including the radio and audio book modes)](#windows-port-incl-extensive-modifications-up-to-v560-including-the-radio-and-audio-book-modes)
  - [Third-party software and licences](#third-party-software-and-licences)
  
---

## Before you start

### Starting Mousiki: `mousiki` or `lala`

Mousiki starts with either of two commands in a terminal: **`mousiki`** or the shorter **`lala`**. Both open the same program.  

- **Installer / packages:** the Windows installer puts both on your `PATH` when the task *Add Mousiki to PATH* is ticked (`mousiki.cmd` and `lala.cmd`), the Linux `.deb` installs `/usr/bin/mousiki` and `/usr/bin/lala`, on macOS *Install Terminal Commands (optional).command* on the disk image adds `/usr/local/bin/mousiki` and `/usr/local/bin/lala` (Mousiki.app itself needs no command: double-click it). The portable `.zip` contains both launchers (`mousiki` / `lala`, on Windows `mousiki.cmd` / `lala.cmd`). A shortcut to the Mousiki Plus executable can also be found in your App menu using this version. 
- **Portable Version:** Includes the launchers, but you have to add them to your path yourself. 
- **Built yourself:** `setup.sh`  creates both commands in `~/.local/bin`, `setup.ps1` (Windows) in `%LOCALAPPDATA%\Mousiki\bin` and adds that folder to your user `PATH` (open a new terminal afterwards). Pass `--no-install` / `-NoInstall` to skip that.

### The terminal font: braille dots

The disk, the pictures, the waveform and the oscilloscope are drawn with **braille characters**. How full and round their dots look depends on the terminal's **font**: the screenshots in this guide are Windows Terminal with **CaskaydiaMono Nerd Font Mono**, which **Mousiki Mono** is a variation of. When a font has no braille characters, the terminal borrows them from another font and the pictures turn into small, scattered dots. Even plain *Cascadia Mono* does not work properly: it can leave gaps between the lines of dots.

**Mousiki uses its own font**, **Mousiki Mono** (a variation of *CaskaydiaMono Nerd Font Mono*, reduced to what Mousiki draws, about 150 KB per style; the program carries it and installs it for the current user, no administrator rights), for its own window only (Settings -> GENERAL -> TEXT AND TRANSLITERATION -> *Terminal Default Font* switches that off, see below; another font than Mousiki Mono can be named in `config.txt`: `TerminalFont=`), and gives the terminal's font back when it quits. Where that works:

- **macOS Terminal:** yes. Mousiki installs the font into `~/Library/Fonts` the first time it starts. macOS asks once whether Mousiki may control Terminal: allow it, otherwise the window keeps Terminal's font.
- **iTerm2:** yes, through a profile *Mousiki* (your profile with Mousiki Mono; iTerm2 *Dynamic Profiles*) that Mousiki's tab switches to while it runs.
- **Windows Terminal:** through a profile *Mousiki* that the Mousiki launchers open (Start menu, desktop, `mousiki-wt.cmd`). The profile brings its own colour scheme, *Mousiki Retrowave* (black background), for everybody. The status lines are a fixed grey in every terminal, whatever its colour scheme says. A tab opened another way (your own profile) keeps its font and colours: open Mousiki through a launcher or the *Mousiki* profile (`wt -p Mousiki`).
- **The old Windows console window:** yes, for that window.
- **Other terminals** (GNOME Terminal, Konsole, Kitty, WezTerm, Ghostty ...): a program cannot change their font. Choose *Mousiki Mono* in the terminal's profile (Mousiki installs it for you; on Linux into `~/.local/share/fonts`). Ghostty draws braille characters itself, whatever the font.

**Recommended terminals:** Windows Terminal with **PowerShell 7.6**, **iTerm2** on macOS, **Kitty** on Linux.

**Troubleshooting: scattered dots with gaps.** Braille dots are separate dots by design; no font joins them, but with the right font the picture looks full. The font has to be **Mousiki Mono** or **CaskaydiaMono Nerd Font Mono** (which Mousiki Mono is a variation of); plain *Cascadia Mono* and most other fonts leave gaps or borrow the braille characters from another font. If the picture looks scattered:

1. **Is the font really used in that tab?** It must be Mousiki Mono or CaskaydiaMono Nerd Font Mono. Open Mousiki through a launcher or with `wt -p Mousiki`. A tab with another profile keeps that profile's font, and the terminal then borrows braille characters from another font (that is what causes the gaps).
2. **Is Mousiki Mono installed?** Install it by hand (`MousikiMono-Regular.ttf` and `MousikiMono-Bold.ttf` from the link below; or install CaskaydiaMono Nerd Font Mono from nerdfonts.com and choose it in the terminal's profile) and restart the terminal. If you set another font by hand (`TerminalFont=` in `config.txt`, or the terminal's own profile), switch back to one of these two. On Windows 10 also update Windows Terminal (Microsoft Store).
3. **Display scaling and font size:** try another size, and 100% or 200% scaling instead of 125% / 150%.
4. **Renderer:** in Windows Terminal's `settings.json` try `"rendering.graphicsAPI": "direct3d11"` (not software rendering).

**Fonts and a restart.** Mousiki installs the fonts **Mousiki Mono** and **Mousiki Corners** (the round frame corners) for the current user the first time it starts, and shows a message in the status line if that fails. A terminal that was already open may have to be **restarted** before it uses a new font. If a font is still missing, install it by hand and restart the terminal: `MousikiMono-Regular.ttf`, `MousikiMono-Bold.ttf` and `MousikiCorners.ttf` are in https://github.com/StSchwerdtfeger/mousiki-plus/tree/main/packaging/fonts (Windows: open the file and choose Install; macOS: Font Book; Linux: `~/.local/share/fonts`, then `fc-cache -f`).

### Rebindable vs. fixed keys

- **Rebindable keys** have an action name like `HKeyPlay` in `config.txt` and appear under **Settings → Reference**. Change them in either place.
- **Fixed keys** are written as literal key names in the cheat sheet (for example `ESC`, `ENTER`, the arrow keys, `*`, `Y` / `N` in prompts, `CTRL+s`, `CTRL+SHIFT+x`, or the keys inside the playlist and meta editors). These cannot be rebound; *why* is listed under *Settings → REFERENCE*.

### Paging: `PgUp` / `PgDn` and `SHIFT+↑` / `SHIFT+↓`; top / bottom: `CTRL+↑` / `CTRL+↓`

Wherever a list or a page scrolls, **`PgUp` / `PgDn`** turn a whole page, exactly like **`SHIFT+↑` / `SHIFT+↓`**: the lists on the main screen and in the big overlays, the cheat sheet, the Help Wizard, the history, the playlist editor, the Read Lyrics overlay, the meta editor, the settings tabs (the radio's too: ten rows at a time), the chapter list of the audio books and the lists of the radio. **`CTRL+↑` / `CTRL+↓`** (and **`HOME` / `END`**, on a keyboard that has them) jump to the **first / last** row of the list that has the keys: the library and queue panes, the big list, queue and folder overlays, the playlist editor and its lists, the meta editor, the history, the cheat sheet, the Help Wizard (the start / end of a page, the first / last entry of the table of content) and the lists of the radio (its station list, Settings lists, theme list, bookmarks, station lists and more). `HOME` / `END` work in the same lists, but only while no text field has the keyboard (in a search field they move the caret); in the big folder overlay only when its search field is not active. Some desktops use `CTRL+↑↓` themselves (e.g. macOS Mission Control or a workspace switcher); there use `HOME` / `END` or `SHIFT+↑↓`. Not every keyboard has the two keys `PgUp` / `PgDn` without holding `FN` (laptops), and some terminals handle `FN` combinations badly, so the `SHIFT+↑` / `SHIFT+↓` pair does the same everywhere: use whichever works on your keyboard. Same goes fpor F keys - in my case I'd have to use FN to release the FN lock, which I set up in order to use those keys for special functions of my laptop, such as handling the keyboard light, screen light etc. Key bindings where mostly decided to be as universal as possible and avoid such potential problems.

### `ALT` on macOS (`Option`)

This guide writes the modifier as `ALT` (`ALT+C`, `ALT+←` / `ALT+→`). On a Mac that is the **Option (⌥)** key: a macOS build of Mousiki shows `OPTION+C` / `OPTION+LEFT/RIGHT` in the cheat sheet, everything else is identical. Things to know:

- **Lyrics timing overlay and chapter marks: `SHIFT+j` on macOS.** `ALT+L` would need the Option key to be sent as Meta (Terminal.app: *Use Option as Meta key*; iTerm2: *Esc+* for the left Option key), because Option+L types a special character otherwise. So on macOS the overlay opens with `SHIFT+j` by default, in the main screen and in karaoke, and so do the audio book player's chapter marks (they share the key). This default is chosen when `config.txt` is first made; an older file keeps `ALT+L` (then set the Option key as Meta, or rebind it: Settings → Reference → *Lyrics Timing Overlay*). Windows and Linux keep `ALT+L`.
- **Cover fetch overlay: `SHIFT+q` on macOS.** It opens the cover fetch menu by default, so no Option key setting is needed. As with the timing overlay, this default is chosen when `config.txt` is first made; an older file keeps `ALT+C` (rebind it under Settings → Reference → *Open Cover Fetch*). While you type in the search field of the menu, `Q` is just a letter; `SHIFT+q` closes the menu from everywhere else.
- **iTerm2 and picture replies.** iTerm2 answers every kitty picture command with a short reply string (`ESC _ ... ESC \`). Mousiki swallows these replies at the keyboard input, so they are never taken for typed keys (an old version took the `K` of the reply for SHIFT+k and the big queue overlay reopened after `ESC`); the pictures themselves ask for no reply.
- **Option+←/→** (tab switch) is sent as `ESC b` / `ESC f` by Terminal.app and iTerm2 out of the box, and Mousiki understands both that and the xterm form, so it works without any terminal setting.
- **Colours in macOS Terminal before macOS 26.** Mousiki's fades (the disk, borders, visualizations, covers) use 24-bit colours, which macOS Terminal only knows from macOS 26 on; they show as wrong colours there. Mousiki turns them into the nearest of the 256 fixed colours, so the look matches the pictures in this guide, with slightly coarser fades. iTerm2, and macOS Terminal on macOS 26 and later, show the full colours. (`MOUSIKI_COLORS=256` forces the 256 colours in any terminal, `MOUSIKI_COLORS=truecolor` switches the conversion off.)

### Uppercase letters

Several commands use **Shift + letter** (`T`, `N`, `M`, `P`, `H`, `X`) because the plain lowercase letter already does something else. Where this guide writes `SHIFT+t`, it means the uppercase `T` (the cheat sheet writes it the same way). Special signs where mostly avoided, but some choice rely on convenience using a German keyboard (again, I am happy for feedback to change the defaults given other types of keyboards). 

### Keyboard layouts (German and English)

Mousiki reacts to the **character** a key types, not to the key itself. Most commands are letters, digits or arrows and sit in the same place everywhere, but a few symbols are typed with different keys on a German (QWERTZ) and an English (US / UK QWERTY) keyboard. This guide writes those keys as the **character** and, where it matters, names both combinations. The cheat sheets name the switch key and the window keys for the layout Mousiki detects (`MOUSIKI_KEYBOARD=us|gb|de|…` overrides the detection). 

| Character | Command | German keyboard | English keyboard (US / UK) |
|---|---|---|---|
| `*` | Next mode (karaoke: lyrics bigger) | `SHIFT` and `+` | `'` (a config.txt from an older version: `SHIFT+8`) |
| `_` | Previous mode (karaoke: lyrics smaller) | `SHIFT` and `-` | `;` (older: `SHIFT` and `-`) |
| `(` | Spectrogram window | `SHIFT+8` | `SHIFT+9` |
| `;` | MilkDrop window | `SHIFT+,` (right beside `:`) | `\|` (`SHIFT+\`; `;` is a size mode key there) |
| `)` | Oscilloscope window | `SHIFT+9` | `SHIFT+0` |
| `=` | Oscilloscope full screen | `SHIFT+0` | the `=` key |
| `+` | Volume up | the `+` key | `SHIFT` and `=` |
| `-` | Volume down | the `-` key | the `-` key (the radio also takes `_` as long as it is not rebound) |
| `?` | Cheat sheet | `SHIFT` and `ß` | `SHIFT` and `/` |
| `<` | Menus index (all menus and overlays) | the `<` key | `SHIFT+,` |
| `/` | Search | `SHIFT+7` | the `/` key |
| `:` | In the search prefixes (`/r:`, `/a:`, `/y:`, `/sc:`, `/b:`, `/p:`, `/f:`) | `SHIFT` and `.` | `SHIFT` and `;` |
| `#` | Shuffle next / random channel | the `#` key | US: `SHIFT+3`; UK: the `#` key (`SHIFT+3` is `£`) |
| `!` `$` `%` | Queue lock / move to top / to bottom | `SHIFT+1` / `SHIFT+4` / `SHIFT+5` | the same |
| `<` `>` | Equalizer: previous / next preset (also `,` / `.`) | the `<` key / `SHIFT` and `<` | `SHIFT` and `,` / `SHIFT` and `.` |
| `[` `]` | Radio: 30 s back / forward (timeshift) | `ALT GR+8` / `ALT GR+9` | the `[` / `]` keys |
| `{` `}` | Radio: 5 min back / back to live | `ALT GR+7` / `ALT GR+0` | `SHIFT` and `[` / `SHIFT` and `]` |

`.` (lyrics area / scope block cycle), `,`, the letters, digits and arrows are the same on both. A US Mac keyboard is like the US column; on a German Mac `[ ] { }` are `OPTION+5 / 6 / 8 / 9`. Every rebindable key can be moved to one that suits your keyboard (Settings → REFERENCE).

### Menus with tabs and text boxes

The **playlist editor** (`SHIFT+p`), **listening history** (`SHIFT+h`) the **meta editor** (`SHIFT+m`) and the radio's **STATION LISTS** menu (`SHIFT+k` in the radio) all follow the same rule:

- `←` / `→` **switch the tab**. This also works while a text box (playlist name, search box) has the focus, as long as **nothing has been typed into it yet**.
- As soon as you type or edit something in a text box (a character, `BACKSPACE`, `DEL`, `HOME` / `END`, `SHIFT+←/→`, `CTRL+V` …), the box is **in use**: `←` / `→` now move the caret/courser inside it. The legend at the bottom changes from `[←→] Switch Tab` to `[←→] Cursor` and from `[ESC] Exit` to `[ESC] Leave field`, so you can always also indirectly see which of the two is active, apart from th focus indicator "◀".
- `ESC` **leaves the box** (the text stays) and `←` / `→` switch tabs again. `TAB` (focus next pane) and `ENTER` leave it as well. Only an `ESC` *outside* a text box closes the menu; if there are unsaved changes (for example a name you typed for a new playlist) it first asks `Save changes to "…" before exiting?`.
- `ALT+←` / `ALT+→` switch the tab from everywhere, also while you are typing.
- **Undo in every text box:** `CTRL+z` (German keyboard) or `CTRL+y` (QWERTY keyboard) -- both keys do the same -- takes back the last change of the box that has the keyboard, step by step: a run of typed characters is one step, a deletion, a cut or a paste each another one (`UNDONE` in the status line; `nothing to undo` when the history is empty). It works in the search boxes, the playlist name, the meta data field editor, the notes of the audio books, the Settings value editor and the other text boxes of the player and the radio. The history belongs to the box that has the keyboard and starts empty when another box takes it. A text that you paste with the terminal itself (`CTRL+SHIFT+V`, the right mouse button, the Edit menu) is taken as one paste into the box that has the keyboard (in the translation editor line by line into the rows, like `CTRL+v`); when no text box is open it is ignored, so pasted letters never trigger hotkeys.
- `CTRL+s` **saves** (the playlist, the station list, or the meta editor's pending edits after a Yes/No question). It works from every pane, also while typing.
- The **Latin letters** key (`SHIFT+'` on a US keyboard, the `"` key; *Settings → Hotkeys*) also works in the playlist editor (create / edit and manage tabs), also while typing in a text box; so no `"` can be typed there.
- It works in the meta data menu, the cover fetch and fetch videos overlays, the Video Option and the big folder overlay (`SHIFT+f`) too, except while a text field has the keyboard (in the search fields of the Video Option it is taken as the key, so no `"` can be typed there).

The meta editor's **field editor** (FILE, ARTIST, TITLE, ALBUM, YEAR) is a text box you enter on purpose with `ENTER`, so there `←` / `→` always move the caret; `ESC` (or `ENTER`) takes you back to the library.

**Settings** (both modes) keep `TAB` -- and `SHIFT+←` / `SHIFT+→` -- as the tab switch (the previous / next tab) and `←` / `→` for cycling a value or picking a colour cell. While a field is being edited there (after `ENTER`: a colour, a path, a value or a key), `←` / `→` move the caret and `TAB` does nothing; only `ENTER` (apply) or `ESC` (cancel) leave the field. See [Settings](#10-settings-individual-tabs).

### Three player modes in one program

| | Music player | Radio | Audio books |
|---|---|---|---|
| What it plays | Your local files and YouTube, SoundCloud and Bandcamp streams | Internet radio stations | The books in your audio book folder |
| Settings file | `config.txt` | `radio_config.txt` | `config.txt` (the same settings as the player) |
| Guide | Chapters 1 to 10 | Chapter 11 | Chapter 12 |

The **next** mode key is `SHIFT` and `+` on a German keyboard (the character `*`) and the `'` key on an English (US / UK) one. The **previous** mode key is `SHIFT` and `-` on a German keyboard (the character `_`) and the `;` key on an English one. (The English defaults avoid `SHIFT+8`; `[` `]` `{` `}` are taken by the radio's timeshift. A `config.txt` that was written by an older version keeps `*` / `_` - `SHIFT+8` / `SHIFT+-` on an English keyboard - until you change them under Settings → Reference.) By default the order is music player, radio, audio books; **Settings → GENERAL → MODES** switches a mode off (one always stays on) and changes the order (see chapter 10). The `+` key on its own is **volume up** in every mode (`-` is volume down).

The player and the audio book player are **paused and kept in memory** while another mode runs, so coming back is instant; the radio is **closed completely** when you leave it, since it does not automatically record radio stations output to enable instant coming back to where you stopped.... The cheat sheet of both modes shows the switch key as its first line, adapted to your keyboard layout (detected automatically, `MOUSIKI_KEYBOARD=us|de|fr|…` overrides it). The keys can be rebound (Settings → Reference → *Next Mode* / *Previous Mode*). `SHIFT+m` stays the meta editor.

### What can Mousiki play? Audio formats, tracker modules and chiptunes

Besides MP3, FLAC, WAV, OGG, Opus, M4A, **M4B** (audio books), AAC, WMA, AIFF, APE, WavPack, Musepack, AC-3, DSF and MKA (audio in Matroska) and the other usual formats, the player plays **video files** and retro formats from your music folders. They show up in the list, the search and the queue like any other file:

| Kind | Extensions | What it needs |
|---|---|---|
| Video files (music videos) | `.mp4` `.m4v` `.mkv` `.mov` `.avi` `.webm` `.wmv` `.flv` `.mpg` `.mpeg` `.ogv` `.3gp` | **FFmpeg** decodes the sound and the picture (anything FFmpeg can open inside these containers). The picture needs a terminal with **Kitty graphics or Sixel** for a real image; other terminals show braille dots. |
| Tracker modules (Amiga / PC demoscene) | `.mod` `.xm` `.it` `.s3m` `.mptm` `.stm` `.669` `.mtm` `.med` `.okt` `.far` `.ult` `.ams` `.dbm` `.digi` `.dmf` `.dsm` `.gdm` `.imf` `.j2b` `.mdl` `.mt2` `.psm` `.ptm` `.umx` `.plm` | FFmpeg built with **libopenmpt** (most current builds are) |
| Game console music | `.nsf` `.nsfe` (NES), `.spc` (SNES), `.gbs` (Game Boy), `.vgm` `.vgz` (Sega and others), `.ay`, `.hes`, `.kss`, `.sap`, `.gym` | FFmpeg built with **libgme** |
| Commodore 64 SID tunes | `.sid` `.psid` `.rsid` | The **sidplayfp** program on the `PATH` (Linux: package `sidplayfp`; Windows has no official build: the easiest source is MSYS2, `pacman -S mingw-w64-ucrt-x86_64-sidplayfp` in its UCRT64 shell, then copy `sidplayfp.exe` and its DLLs into one folder such as `C:\tools\sidplayfp` and run `setup.ps1` again; `setup.sh` / `setup.ps1` install it or add it to the `PATH`) |

- **Video files** play like any other track: their sound is played, the picture is shown in the video view (see *Video mode* in chapter 3). A video with the same name as a song beside it is paired with that song and not listed twice; `.webm` can also be an audio-only file. Which videos Mousiki downloads itself is covered in chapter 4 (*Fetch videos overlay*).
- The module's title (and for SID: name, author and year from the file header) is used as metadata; the TYPE column says *tracker module*, *game music* or *C64 SID (n tunes)*.
- The **meta editor can edit the tags** of tracker modules and chiptunes, in two places. What the file can hold is written into the file itself: the **title** of a MOD / XM / S3M / IT / MPTM file (the module's song name; the rest of the file is untouched) and the **title and artist** of a SID tune (the PSID header). Everything else (artist, album and year of a tracker module; album and year of a SID tune; all tags of game music such as NSF / SPC / VGM) is saved in a small side file next to the music, in a folder called `chip_tracker_meta data` (file `metadata.json`). Mousiki shows these values in the lists, in the search and in the metadata block like normal tags. The side file follows a renamed file and is removed again when nothing is left in it; copy the folder along with the music if you move it!!  
- A SID tune has no end, so it is rendered once for `SidPlayLength` seconds (default 180, see [Settings that exist only in `config.txt`](#settings-that-exist-only-in-configtxt)) into `~/.cache/mousiki/sid/` and then played from there; the next time it starts at once. Only the first sub-tune is played.
- setup.sh and setup.ps1 take care of the tracker and chiptune tools. They make sure it has libopenmpt and libgme (an FFmpeg that is already installed is only upgraded on request: -UpgradeFfmpeg; --no-upgrade / -NoUpgrade never touches it): setup.ps1 installs the full Gyan.FFmpeg build, setup.sh rebuilds FFmpeg on macOS and otherwise warns. If an older FFmpeg comes first on your PATH, it is the one Mousiki uses, so remove it or put the new one first. For C64 SID tunes they install sidplayfp (Linux: package manager; macOS: built from source) or link it onto the PATH. On Windows the project publishes no sidplayfp build: get a sidplayfp.exe (for example from MSYS2), put it in one of the folders setup.ps1 searches (e.g. C:\tools\sidplayfp or %LOCALAPPDATA%\Mousiki\bin) and run setup.ps1 again, which adds its folder to your PATH.
- Via MSYS2 (get and install it from msys2.org) you can install it via `pacman -S mingw-w64-ucrt-x86_64-sidplayfp` using the MSYS2 UCRT64 shell. You may have to copy it out of the C:\msys64\ucrt64\bin together with the DLLs it needs and put it into your Mousiki folder (e.g. inside a folder called sidplayfp). The DLLs it needs can be listed (before you move it!!) via the MSYS shell command: `ldd /ucrt64/bin/sidplayfp.exe | grep -i ucrt64`
- If the required tool is missing, the status line says which one, and the track is skipped.
- Mousiki does not link any of these libraries: libopenmpt (BSD) and libgme (LGPL) are used through FFmpeg, sidplayfp (GPL) runs as a separate program.

### The main screen

The main screen has a **local/online/playlist list** on the left (titled `LOCAL AUDIO FILES`, `ONLINE RESULTS` or `SAVED PLAYLISTS`), a **Queue** panel, a metadata panel with lyrics or a visualizer, and a search box. Only one pane has **focus** at a time: the search box (while you type), the list or the queue. However, its only half true in the sense that when you focus the search bar, you can still hover over tracks in the library and play them via hitting `Enter`... The focused pane is marked with a small **◀** after its title, in the **FOCUS** colour (Settings > COLORS). Focus decides where the arrow keys work and also some commands (see `TAB` below), but as mentioned for the case of search bars in focues, they also indirectly let you control library/result panes.

**Small windows.** The main screen takes things away as the window shrinks, so nothing runs past the edge. **Narrower:** below about 73 columns the oscilloscope / lyrics field beside the meta data goes, below about 59 columns the disk (or cover) goes as well and the meta data take the whole panel; the progress bar gives up the buttons and the volume bar beside it when there are fewer than about 62 columns. Under **40 columns** the screen is replaced by a note ("Window too narrow"); the keys still work and the screen comes back when the window is wider. **Lower:** when the window has too few rows for the whole meta data panel (disk, oscilloscope and meta data, 17 rows) *and* at least four rows of list and queue beneath progress bar and search box (about 31 rows with the standard progress bar), the **whole meta data panel goes** and the list and queue get its rows; it comes back with a taller window. Resizing repaints the main screen in place (no full erase), so it does not flash; with a cover or scope picture on screen it still redraws completely. Overlays and the other screens are not affected.

**Window size.** The list and queue panes use every row the terminal has left under the metadata panel, progress bar and search box, so a maximised window is filled down to its last line. Resize at any time, also while a menu is open: Settings, Console, the playlist and meta editors and the listening history take the same height as the main screen, and the cheat sheet (`?`) uses the full terminal height. The playlist and meta editors keep a few rows at the bottom for their legend and status messages (a status message and log overlay can be opened via `t`from the main UI). The meta editor's legend is always four rows (plus the status row), at least a 120 x 32 terminal shows every key in full; on narrower terminals the labels get shorter (`Fetch missing tag` becomes `Missing`) and only below about 80 columns the last keys of a row are replaced by `…`.

The same tree-table legend (`┌─ Label │ keys`, labels shortened on narrow terminals) is used by the playlist editor (Move / Tracks or Playlist), the CONVERT and big QUEUE overlays, the Read Lyrics overlay (Move / Translate / Session; it has no status line of its own, its messages go to the status message and log overlay, `t` on the main screen, so the panes never change size), the karaoke screen and, in the radio, the PRESETS menu, the station-list menu and the big stations overlay. E.g. the karaoke legend fills the last two terminal rows in two groups with *Overlay* (close, lyrics size, timing) and *Player* (play/pause, next/previous, seek, volume, mute). The cheat sheet and the listening history keep no empty rows. The history shows a status message in a row of its own only while there is one.

In general, the music player mode is not well tuned to handle the appearencs of status messages well (the radio player is on the other hand) because e.g. the Settings menu overwrites them quickly to show the warning message that changes have not been saved yet (which was prioritized over other messages). So as already mentioned, a log and status messageg overlay was included that can be accessed via `t` from the main UI... Use this when you want to e.g. get notice of missing packages as they are needed to play tracker and chiptune models...

### Playback mode letter

The small box next to the search bar shows the current playback mode as a letter (`LQ`, `SQ` or `Q` while the queue has titles, see *The play modes*); for 2.5 seconds after every change the box itself grows and spells the mode out in the border colour (the search bar gets shorter meanwhile), e.g. *Shuffle Library List*: `L` play along list (local audio file or search list(off an donline search results)), `R` repeat current track, `S` shuffle from list or songs from the queue (you can still search open and play songs from a library list, but the next song will be from the queue again, when tracks are listed there, same goes for the `L`mode which also prioritizes the queue), `O` stop after current track is finished, `Q` play queue then stop.

---

## Troubleshooting

What can go wrong, and what to do about it.

| Problem | What to do |
|---|---|
| Windows: **`MSVCP140.dll`** or **`VCRUNTIME140.dll`** is missing | Only version 5.5.0 and older; from 5.6.0 the runtime is built in. Update Mousiki, or install the Microsoft Visual C++ Redistributable ([x64 package](https://aka.ms/vc14/vc_redist.x64.exe), or `winget install Microsoft.VCRedist.2015+.x64`). Updating Windows Terminal does not help here. |
| Windows SmartScreen or macOS blocks the first start | The files are not signed with a purchased certificate. Windows: **More info**, then **Run anyway**. macOS: **System Settings → Privacy & Security → Open Anyway**. The macOS app needs macOS 13 or newer. |
| `mousiki` is not found | Open a new terminal (the old one does not see the new `PATH`). Windows installer: tick *Add Mousiki to PATH*. |
| `setup.ps1` does not run | It needs PowerShell 7 (`winget install Microsoft.PowerShell`). Scripts blocked: `Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass`, which holds for that window only. |
| Scattered dots, gaps, broken frame corners | The font: see [The terminal font: braille dots](#the-terminal-font-braille-dots). |
| Covers, video or visuals are braille or blocks, not real pictures | The terminal needs **Sixel** or **Kitty graphics**. Windows: Windows Terminal **1.22 or newer** (`winget upgrade Microsoft.WindowsTerminal` or the Microsoft Store); it draws Sixel and does **not** support Kitty graphics, whatever the version. Linux / macOS: Kitty, WezTerm, Ghostty or another terminal with one of the two. If the terminal is not recognised: `OsciImageProtocol=sixel` or `kitty` in `config.txt`. |
| No colours at all | The environment variable `NO_COLOR` is set. |
| Wrong colours (macOS Terminal before macOS 26, old terminals) | Set `MOUSIKI_COLORS=256`. |
| Flicker | Use Windows Terminal, iTerm2 or Kitty. |
| Opus and other formats, the radio or videos do not play | FFmpeg is missing. Windows: `winget install Gyan.FFmpeg`; Linux: the `ffmpeg` package; macOS: `brew install ffmpeg`. Then open a new terminal. |
| YouTube search, streaming or download fails | An old yt-dlp is the usual reason: type `update yt-dlp` in the command line (a copy from a package manager is updated with that tool). *Sign in to confirm you're not a bot*: set **Cookies From Browser** in the settings. |
| No sound, or the wrong device | **Settings → GENERAL → AUDIO → Choose Audio Device**; check the volume of Mousiki and of the system. |
| The library is empty | Add the music folder in the settings (`s`), save and rescan (`SHIFT+r`). `config.txt` needs full paths or `~`; variables such as `%USERPROFILE%` are not expanded. |
| Portable version: settings gone after an update | Keep `portable.txt` and the `data/` folder next to the launcher. |
| A key does nothing or something else | `?` shows the keys of your system; see [Keyboard layouts](#keyboard-layouts-german-and-english). Your terminal or desktop may take a combination first. Rebind under **Settings → Reference**. |
| The phone remote does not connect | Same network, firewall (`f` in the REMOTE APP overlay on Windows), VPN. The remote chapter has the full checklist. |
| High CPU use, slow computer | Switch on **Low Resource Mode**. Video, MilkDrop and large pictures cost the most. |

**Still stuck?** `t` opens the console log (the file is `.cache/mousiki/logs/console.log` in your user folder), and `mousiki --selftest-fetch` checks everything Mousiki downloads. Then open an issue at https://github.com/StSchwerdtfeger/mousiki-plus/issues with your system, terminal, version and the log lines (remove private paths first).

## The Help Wizard (`SHIFT+w`)

Another shorter version of this user guide you are reading is also **inside the program**. `SHIFT+w` opens the **Mousiki Plus Help Wizard** in all player modes (from every menu and overlay that is not taking typed text): a welcome page opens and a **table of content** can interactively use to browse to the chapters. A search can also be used via `/` (`SHIFT+7` on a German Keyboard).

<img alt="The help wizard&#x27;s welcome page" src="images/Help_wizard.jpg" width="510" />

*The welcome page of the help wizard (`SHIFT+w`).*

The help wizard starts with a **welcome page** (includes the spinning disk) and an interactive **table of content**, where you can spawn to from anyware within the wizard via `t`. When closing the help wizard and using `SHIFT+w` to open te help wizard again, you will be brought back to the page you left the last time you closed the wizard. Again, `t` brings you back to table of content. Also use "<" to find your way around. 

| Key | What it does |
|---|---|
| `SHIFT+w` / `ESC` / `q` | Open / close the wizard |
| `→` / `←` | Next / previous page **inside the current main chapter**: from page 3.1 only the pages 3.x can be reached. The way to another chapter is the table of content. The welcome pages and the table of content count as one chapter. |
| `t` or `BACKSPACE` | Back to the **table of content** (`TOC` in the legend), with the entry of the current page highlighted |
| `↑` / `↓` | On the table of content: pick an entry (the page scrolls with it). On any other page that is taller than the terminal: scroll it one row; a scrollbar in the disk's gradient colours at the right edge shows that the page scrolls. |
| `SHIFT+↑` / `SHIFT+↓` | A whole page up / down (on the table of content: jump five entries) |
| `CTRL+↑` / `CTRL+↓` | The start / end of the page (on the table of content: the first / last entry) |
| `ENTER` | On the welcome page: to the table of content. On the table of content: open the highlighted entry. |
| `/` (`SHIFT+7` on a German keyboard) | **Search the whole wizard** via a search function (see below) |

- The **top border** names the chapter: `MOUSIKI PLUS HELP WIZARD ─ 2 MUSIC PLAYER MODE ─ 2.3 CURATING YOUR FILES`; the bottom border lists the keys that work on the current page. Every page starts and ends with an empty line to make it look nicer, so don't confuse this as the text ending at one page (scrollbars also indicate the length of a page since later version)
- Colours: headings use the **header colour**, everything in `[square brackets]` (the keys) uses the **legend colour**, the rest the list colour. 
- The keys the wizard names are the **shipped defaults**, like the cheat sheet's. A key you rebound yourself is shown under **Settings → REFERENCE**.
- Playback keeps running while it is open. The wizard's text is read when you open it and a chapter is formatted when it is first shown (only the last few stay formatted); everything is given back when you close it, so a closed wizard costs no memory and an open one about 1 MB. The wizard takes every key until you close it, like the cheat sheet (`?`), which stays the quick, scrollable list of every key command and needs you to exit the wizard first in order to access.

**Searching (`/`, on a German keyboard `SHIFT+7`).** In the wizard and in the cheat sheet (`?`), in both modes, the search key of the main screen (`HKeySearch`) opens a search field. Type a few words, in any order: the results appear while you type, the best first. The search forgives typos (`plalyist`), finds parts of words (`queu`) and related words (`delete` also finds `remove`), and it marks what matched (based on a baked in table, but it is not a sophisticated  semantic search, e.g. based on a vector database or something like that). In the **cheat sheet** each result is a command line (key, description and category); `ENTER` closes the search and scrolls the table to that line. In the **wizard** each result is a chapter with the title and up to two text fragments around the matches; `ENTER` opens the chapter at the matching line. `↑` / `↓` choose a result (`SHIFT+↑` / `SHIFT+↓` jump over five at a time). The search field is a normal text box (caret, marking, `CTRL+c` / `x` / `v`). `ESC` clears the query first and leaves the search when it is already empty.

**The text is a plain file**, For other developers: `Mousiki_Help_Wizard.txt` in the repository: a page starts with a line `[[New Page]]`, `[[Header]]` colours the capitalised words in front of it, `[[Header_line]]` anywhere in a line colours the whole line, `[KEY]` is drawn in the legend colour, `{VERSION}` is the running version and lines starting with `=>>>` are notes to the author (see the top of the file). It is compiled into the program by `python3 tools/wizard_to_inc.py` (writes `src/wizard_text.inc`). To try an edit without rebuilding, start Mousiki with `MOUSIKI_WIZARD_FILE=/path/to/Mousiki_Help_Wizard.txt`...

## 1. System (main UI)

| Key | Action | What it does |
|---|---|---|
| `*` (German `SHIFT` and `+`, English `'`) | Switch to the radio | Switches to the radio mode or audio book mode (and back from there). The player is paused and waits in the background. See [Three player modes in one program](#three-player-modes-in-one-program) from before... |
| `s` | Open Settings | Opens the Settings panel (see [Settings](#10-settings-individual-tabs) for every tab). Inside Settings, `s` again **saves to `config.txt` and closes**. `ESC` or `q` **discards** the changes made on the screen and closes. |
| `SHIFT+r` | Rescan library | Rescans the music folders, e.g. after files were copied or downloaded in the meantime or after coming back from the radio. Also works in the meta editor, even while the library pane or the fetch list has the focus. |
| `"` (`SHIFT+'` on a US keyboard; German `SHIFT+2`) | Transliteration to latin letters | Switches **Japanese kana, Korean and Chinese text to Latin letters** and back (with lyrics that have a saved translation, in the lyrics field, in the video view and in the big video overlay, four stops: lyrics → Latin → lyrics + translation → Latin + translation; `TAB` in the big video overlay does the same): titles, artists, albums and file names in the lists and panels, the lyrics in the lyrics field, the karaoke overlay and the Read Lyrics overlay (also the translation). **On the main screen, while the lyrics field shows synced lyrics that have a saved translation**, the key has four stops: the lyrics → in Latin letters → the lyrics **+ the translation** → in Latin letters **+ the translation** → the lyrics (the translation follows every line that has one, in `( )`; it lights up with the line's last word; the translation of *Translate To* first, else the one chosen with TAB in the big video overlay); the status line names the stop. See [Latin letters](#latin-letters-for-japanese-korean-and-chinese-text). The key also works while the karaoke or Read Lyrics overlay is open (not while you type in its search or options), and the karaoke title bar follows it. The key can be changed (`HKeyTranslit`); the state is saved (`LatinLetters=` in `config.txt`). |
| `t` | Console / logs / status messages | Opens a view with three panes. The top pane, **CONSOLE / LOGS**, shows what the app has been doing (the commands it ran, sort and filter changes, queue messages, load timings and so on). The pane below, **STATUS MESSAGES** (8 rows), keeps every status message with its time (`[14:03:22] Latin letters: on`), those of the Settings screen and the overlays too; the main screen shows none of them. Each pane keeps its own place: `TAB` switches the pane (the `◀` marks it), `↑`/`↓` scroll it one line (`SHIFT`: a page), `HOME` goes to the oldest line, `END` back to the newest (a pane at the newest line follows new lines). The logs keep the last 4000 lines of this session, **with the end of the last session's log above them** (after a line `===== the last session ... =====`; `HOME` goes to its start; the files are `~/.cache/mousiki/logs/console.log` and `console_previous.log`, the one before that is overwritten), the messages the last 500.<br><br>**`mousiki --perf-log`** (a start option, or `MOUSIKI_PERF_LOG=1`) also logs the timing of the big pictures every 5 seconds (pictures per second, build and terminal write times, memory) for that session.<br><br>**`v` Verbose log for this session** switches the verbose level on and off for this session only (nothing is saved; the title shows `(verbose)`; the setting `ConsoleVerbosity` decides the level at the start): internal and OS-level events are logged as well, such as resizes and audio device events. The third pane at the very bottom, **COMMAND LINE** (5 rows: four reply lines and the line you type; `SHIFT+↑` / `SHIFT+↓` scroll the replies, `↑` / `↓` recall earlier lines), is the same command line as `/c:` in the search bar (see the search table): `TAB` moves to it, then every key is typed (so `t` is text there), `ENTER` runs the line, `↑`/`↓` recall earlier lines, `ESC` clears the line and a second `ESC` closes the console. The log gives up the rows for it (at 120 x 32 the log still shows 12 lines); on a small terminal the status pane shrinks first (down to 2 rows), then goes. Close it with `ESC`, `t` or `T`. |
| `°` (German `SHIFT+^`; other keyboards `&`) | Choose audio device | Opens the **CHOOSE AUDIO DEVICE** overlay: the sound outputs of this computer, the one in use marked; `ENTER` switches at once (the same overlay as Settings -> GENERAL -> AUDIO -> *Choose Audio Device*). Works in the music player, the radio and the audio books. The default key depends on the keyboard: `°` where it is `SHIFT+^` (German, Austrian, Swiss layouts), `&` elsewhere (US / UK keyboards have no `°`; `%` stays the queue's "to the bottom" key). Rebindable (`HKeyAudioDevice`; in the radio `HKeyAudioDevice` in `radio_config.txt`). |
| `SHIFT+w` | Help wizard | Opens the [Help Wizard](#the-help-wizard-shiftw): this guide as tutorial pages. Arrow keys turn the pages, `t` shows the table of content, `ESC` closes. It opens by itself on the first start after an install. Use `/` (`SHIFT+7` on a German keyboard) to open the search function. |
| `?` | Cheat sheet | (German `SHIFT` and `ß`, English `SHIFT` and `/`.) Opens the command list, in **tabs**: **Full** (every command), **Most important** (the keys of a first session and how to open the settings, the wizard, the `<` menus index and the overlays such as the big queue, the playlists or the oscilloscope settings; the audio book mode and the radio have their own version) and one tab per topic (in the player: Playback & Queue, Library & Search, Visuals & Lyrics, Sound & Tools, Editors, System & Settings). `←`/`→` or `TAB` change the tab (when not all tabs fit, `<` and `>` mark the ones out of view). The keys are written with arrow symbols (`↑ ↓ ← →`), the table has a scroll bar and always keeps an empty row at the bottom. Use `↑`/`↓` to scroll (the list is longer than most terminal windows). `/` (`SHIFT+7` on a German keyboard) searches the commands (typos are forgiven, matches are marked, `ENTER` jumps to the line). Close with `?` or `ESC`. |
| `<` | Menus index | (German: the `<` key, English: `SHIFT+,`.) Opens the **menu organigram**: every menu and overlay of the current mode as boxes in a tree (Main, categories, menus, lower menus; the boxes are narrow, and a long row zigzags over two rows (every second box one row lower) under a long bar wherever the rows below have the space for it (otherwise it stays one row, and when even that is too wide the entries hang in several columns; the tree always starts on the same row, so it only grows downwards; the oscilloscope, the spectrogram and the video each form a group) in the colours of the other big overlays: the frame has the border gradient, the boxes on the path from Main to the selection (Main always) have their border and text in the header colour, the branches on the path are in the header colour too and everything off the path (boxes and branches) in its *remaining* colour, the keys in the legend colour (see *The menu map* below).<br><br>`←`/`→` move between the boxes of a row, `↓` goes one level in, `↑` one level back, `ENTER` opens the menu of the box (on a grouping box it goes in), `ESC` or `<` closes. **`SHIFT+t`** switches to the **classic view** (the earlier two-column index as a regular overlay over the main screen, as big as its columns need: every category with all its entries, the categories and their groups in the header colour and not choosable, the keys at the right edge; in the music player the Lyrics category stands in the left column; `↑`/`↓` walk the entries, `←`/`→` change the column) and back; the last view is kept (`MenuIndexClassic=` in `config.txt`). The keys shown are the ones you have bound (rebindable as *Menus / Overlays Index* in Settings → REFERENCE). |
| `q` | Quit | Quits the application from the main screen, after the question **Really want to quit Mousiki?** (`y` or `ENTER` on *Yes* quits, `q` again too; `n`, `ESC` or any other key stays; the default is *No*). The question also says when a playlist export copy or a meta data fetch is still going on: both are **picked up again the next time Mousiki starts**. Only the lowercase `q` quits: `SHIFT+q` does nothing, so it cannot quit by accident when you aim for `SHIFT+w` (the help wizard). |
| `ESC` | Close / back / clear | Closes whatever is open (an overlay, a menu, a prompt; in Settings it discards the changes). On the **main screen** it returns to the *home view*: the full local library, with no search query and no folder filter, scrolled to the top. It does not change the sort mode. In some overlays it clears the filters applied to a library pane and clears the search query. |
| `ENTER` | Confirm / select | Confirms the highlighted choice or starts the highlighted item. What it does depends on where you are (play a track, queue a playlist, commit a search and so on). |
| `ARROW KEYS` | Navigate | Move up and down through lists, left and right to seek or move a text caret. What they do depends on the current screen. `Page Up` and `Page down` as well as `SHIFT+Up` and `SHIFT+Down` work as moving in pages in those panes or overlay screens that are scrollable. |
| `Y` / `N` | Confirm or cancel a prompt | Answers Yes/No prompts such as "Want to clear queue?" or "Fetching metadata via AcoustID … Continue?". |

<img alt="The menu organigram (`&lt;`) with Fetch Cover selected" src="images/general_overlay_menu.jpg" width="510" />

<img alt="The menu organigram (`&lt;`): every menu and overlay as a box in a tree" src="images/organigram_menu.jpg" width="850" />

### The menu map

The `<` organigram is also the map of this guide and of the help wizard: every menu belongs to one category, and the categories are the same in all three places. The list shows the default keys of the music player.

- **Main**
  - **System**
    - **Settings** (`s`)
    - **Console / logs / status** (`t`)
    - **Help Wizard** (`SHIFT+w`)
    - **Cheat Sheet** (`?`)
  - **Sound**
    - **Equalizer** (`SHIFT+e`)
    - **Loudness Normalization** (`SHIFT+v`)
    - **Sleep Timer** (`SHIFT+z`)
    - **Audio Device** (`°`)
  - **Library**
    - **Big Folder Overlay** (`SHIFT+f`)
    - **Big List Overlay** (`SHIFT+l`)
    - **Big Queue Overlay** (`SHIFT+k`)
  - **Other Lists**
    - **Playlists** (`SHIFT+p`)
    - **Listening History** (`SHIFT+h`)
  - **Meta and Multi Media Data**
    - **Meta Data Menu** (`SHIFT+m`)
      - **Fetch and Convert**
        - **Fetch Cover** (`ALT+C`)
        - **Fetch Video** (`ALT+V`)
        - **File Conversion** (`SHIFT+c`)
      - **Cover and Video Look**
        - **Cover style overlay** (`SHIFT+s`)
  - **Visualizations**
    - **Spectrum Bars** (`SHIFT+b`)
    - **Spectrogram**
      - **Options** (`SHIFT+i`)
      - **Overlay** (`SHIFT+u`)
      - **Extra Window (Max. Screen Refresh Rate)** (`(`)
    - **Oscilloscope**
      - **Options** (`SHIFT+o`)
      - **Overlay** (`=`)
      - **Extra Window (Max. Screen Refresh Rate)** (`)`)
    - **Video**
      - **Options** (the VIDEO SETTINGS overlay, `&`)
      - **Overlay** (Full Screen Video, `v`)
    - **MilkDrop**
      - **Options** (the visuals overlay, `:`)
      - **Overlay** (the big video overlay on the MilkDrop visuals, `v`)
      - **Extra Window (Max. Screen Refresh Rate)** (`;`, US / UK keyboards `|`)
    - **Creator** (`^`)
  - **Lyrics**
    - **Refetch Lyrics** (`l`)
    - **Read and Translate Overlay** (`CTRL+L`)
    - **Karaoke Mode** (`k`)
    - **Lyrics Timing** (`ALT+L`)

In the **audio book** the map is smaller (no lyrics, playlists or creator):

- **Main**
  - **System**
    - **Settings** (`s`)
    - **Console / logs / status** (`t`)
    - **Help Wizard** (`SHIFT+w`)
    - **Cheat Sheet** (`?`)
    - **File Conversion** (`SHIFT+c`)
  - **Library and Meta Data**
    - **Library Overlay** (`SHIFT+s`)
    - **Tag Editor** (`SHIFT+m`)
    - **Reading History** (`SHIFT+h`)
    - **Chapter Marks** (`ALT+L`)
  - **Bookmarks and Notes**
    - **Bookmark List** (`SHIFT+k`)
    - **New Note** (`SHIFT+n`)
    - **Set Bookmark** (`SHIFT+b`)
    - **Notes Overlay** (`SHIFT+l`)
  - **Sound**
    - **Equalizer** (`SHIFT+e`)
    - **Loudness Normalization** (`SHIFT+v`)
    - **Sleep Timer** (`SHIFT+z`)
    - **Audio Device** (`°`)
  - **Visualizations**
    - **Spectrum Bars** (`SHIFT+y`)
    - **Spectrogram**
      - **Options** (`SHIFT+i`)
      - **Overlay** (`SHIFT+u`)
    - **Oscilloscope**
      - **Options** (`SHIFT+o`)
      - **Overlay** (`=`)

In the **radio** it has System, Sound, Stations and Presets and Visualizations (the keys are the ones of the radio's own Reference tab):

- **Main**
  - **System**
    - **Settings** (`s`)
    - **Help Wizard** (`SHIFT+w`)
    - **Cheat Sheet** (`?`)
  - **Sound**
    - **Equalizer** (`SHIFT+e`)
    - **Loudness Normalization** (`SHIFT+v`)
    - **Sleep Timer** (`SHIFT+z`)
    - **Record** (`y`)
  - **Stations and Presets**
    - **Presets Menu** (`SHIFT+p`)
    - **Station Lists** (`SHIFT+k`)
    - **Radio Browser** (`SHIFT+s`)
    - **Big Stations Overlay** (`SHIFT+l`)
    - **Listening History** (`h`)
  - **Visualizations**
    - **Spectrum Bars** (`SHIFT+b`)
    - **Spectrogram**
      - **Options** (`SHIFT+i`)
      - **Overlay** (`SHIFT+u`)
      - **Extra Window (Max. Screen Refresh Rate)** (`(`)
    - **Oscilloscope**
      - **Options** (`SHIFT+o`)
      - **Overlay** (`=`)
      - **Extra Window (Max. Screen Refresh Rate)** (`)`)
    - **MilkDrop**
      - **Options** (the visuals overlay, `:`)
      - **Overlay** (the big video overlay on the MilkDrop visuals, `v`)
      - **Extra Window** (`;`, US / UK keyboards `|`)

### The menu map as a grid

The same map with every category as a box (the keys are the defaults):

<!-- MENU GRID BEGIN -->
**Music player** - `Main`:

```text
┌─ System ────────────────────┐ ┌─ Sound ──────────────────────────┐ ┌─ Library ────────────────────┐ ┌─ Other Lists ───────────────┐
│ Settings [s]                │ │ Equalizer [SHIFT+e]              │ │ Big Folder Overlay [SHIFT+f] │ │ Playlists [SHIFT+p]         │
│ Console / logs / status [t] │ │ Loudness Normalization [SHIFT+v] │ │ Big List Overlay [SHIFT+l]   │ │ Listening History [SHIFT+h] │
│ Help Wizard [SHIFT+w]       │ │ Sleep Timer [SHIFT+z]            │ │ Big Queue Overlay [SHIFT+k]  │ └─────────────────────────────┘
│ Cheat Sheet [?]             │ │ Audio Device [°]                 │ └──────────────────────────────┘
└─────────────────────────────┘ └──────────────────────────────────┘
┌─ Meta and Multi Media Data ───────────────┐ ┌─ Visualizations ────────┐ ┌─ Lyrics ────────────────────────────┐
│ Meta Data Menu [SHIFT+m]                  │ │ Spectrum Bars [SHIFT+b] │ │ Refetch Lyrics [l]                  │
│  ├ Fetch and Convert                      │ │ Spectrogram             │ │ Read and Translate Overlay [CTRL+L] │
│  │ ├ Fetch Cover [ALT+C]                  │ │  ├ Options [SHIFT+i]    │ │ Karaoke Mode [k]                    │
│  │ ├ Fetch Video [ALT+V]                  │ │  ├ Overlay [SHIFT+u]    │ │ Lyrics Timing [ALT+L]               │
│  │ └ File Conversion [SHIFT+c]            │ │  └ Extra Window [(]     │ └─────────────────────────────────────┘
│  └ Cover and Video Look                   │ │ Oscilloscope            │
│    └ Cover style overlay [SHIFT+s]   │ │  ├ Options [SHIFT+o]    │
└───────────────────────────────────────────┘ │  ├ Overlay [=]          │
                                              │  └ Extra Window [)]     │
                                              │ Video                   │
                                              │  ├ Options [&]          │
                                              │  └ Overlay [v]          │
                                              │ MilkDrop                │
                                              │  ├ Options [:]          │
                                              │  ├ Overlay [v]          │
                                              │  └ Extra Window [;]     │
                                              │ Creator [^]             │
                                              └─────────────────────────┘
```

**Audio book player** - `Main`:

```text
┌─ System ────────────────────┐ ┌─ Library and Meta Data ───┐ ┌─ Bookmarks and Notes ───┐ ┌─ Sound ──────────────────────────┐
│ Settings [s]                │ │ Library Overlay [SHIFT+s] │ │ Bookmark List [SHIFT+k] │ │ Equalizer [SHIFT+e]              │
│ Console / logs / status [t] │ │ Tag Editor [SHIFT+m]      │ │ New Note [SHIFT+n]      │ │ Loudness Normalization [SHIFT+v] │
│ Help Wizard [SHIFT+w]       │ │ Reading History [SHIFT+h] │ │ Set Bookmark [SHIFT+b]  │ │ Sleep Timer [SHIFT+z]            │
│ Cheat Sheet [?]             │ │ Chapter Marks [ALT+L]     │ │ Notes Overlay [SHIFT+l] │ │ Audio Device [°]                 │
│ File Conversion [SHIFT+c]   │ └───────────────────────────┘ └─────────────────────────┘ └──────────────────────────────────┘
└─────────────────────────────┘
┌─ Visualizations ────────┐
│ Spectrum Bars [SHIFT+y] │
│ Spectrogram             │
│  ├ Options [SHIFT+i]    │
│  └ Overlay [SHIFT+u]    │
│ Oscilloscope            │
│  ├ Options [SHIFT+o]    │
│  └ Overlay [=]          │
└─────────────────────────┘
```

**Radio player** - `Main`:

```text
┌─ System ──────────────┐ ┌─ Sound ──────────────────────────┐ ┌─ Stations and Presets ─────────┐ ┌─ Visualizations ────────┐
│ Settings [s]          │ │ Equalizer [SHIFT+e]              │ │ Presets Menu [SHIFT+p]         │ │ Spectrum Bars [SHIFT+b] │
│ Help Wizard [SHIFT+w] │ │ Loudness Normalization [SHIFT+v] │ │ Station Lists [SHIFT+k]        │ │ Spectrogram             │
│ Cheat Sheet [?]       │ │ Sleep Timer [SHIFT+z]            │ │ Radio Browser [SHIFT+s]        │ │  ├ Options [SHIFT+i]    │
└───────────────────────┘ │ Record [y]                       │ │ Big Stations Overlay [SHIFT+l] │ │  ├ Overlay [SHIFT+u]    │
                          └──────────────────────────────────┘ │ Listening History [h]          │ │  └ Extra Window [(]     │
                                                               └────────────────────────────────┘ │ Oscilloscope            │
                                                                                                  │  ├ Options [SHIFT+o]    │
                                                                                                  │  ├ Overlay [=]          │
                                                                                                  │  └ Extra Window [)]     │
                                                                                                  │ MilkDrop                │
                                                                                                  │  ├ Options [:]          │
                                                                                                  │  └ Extra Window [;]     │
                                                                                                  └─────────────────────────┘
```
<!-- MENU GRID END -->


**Tips**

- Almost every overlay closes with `ESC`.
- Prompts swallow other keys while they are open, so nothing underneath can be triggered by accident.
**The cheat sheet (`?`)** is the screen this guide follows. The footer shows how far you have scrolled (`1/87`).

<img alt="The in-app cheat sheet" src="images/Cheat_sheet.jpg" width="510" />

*The cheat sheet, opened with `?`. Scroll with `↑`/`↓`; `Shift+s` opens the search function; `?` or `ESC` closes it.*


---

## 2. Playback (main UI)

The main screen while a track plays: the disk, the metadata panel, the visualizer and the lyrics area at the top, then the progress bar with its waveform, the volume bar, the search box, and the local file list and queue at the bottom. The box on the right of the search bar shows the play mode letter (here `S` for shuffle).

The metadata panel lists **Name, Artist, Album, Year**, sampling, type, format, file size and location. Name, Artist and Album always take exactly one row each; a value that is too long for the column scrolls as a marquee, so the visualizer below it is never moved or overwritten.

<img alt="Main screen with synchronized lyrics" src="images/Playback_Main_UI_lyrics.jpg" width="510" />

*Main screen with the lyrics engine on: the lyrics fill the right-hand area.*

<img alt="Main screen with the lyric ball" src="images/Playback_Main_UI_lyric_ball.jpg" width="510" />

*Main screen with no lyrics shown: the audio-reactive **lyric ball** (sphere; Settings → ANIMA/VIZ → Lyrics/Viz Default) fills the area instead.*

Below you find a list of the main functions related to the playback itself. Other overlays that can be opened in from this menu are explained elsewhere further below (see TOC at the top of this manual or search this document via CTRL+f in your browser / pdf viewer or IDE when using the .md version).

| Key | Action | What it does |
|---|---|---|
| `ENTER` | Play the selected track | Starts the highlighted track. Pressing it again on the same track reloads it. On a **playlist row** it does not play. It queues every track in that playlist instead. With the focus on the **queue** (`TAB`, small pane or big overlay) `ENTER` is **Reposition Queue State**: it plays the highlighted item **and moves the whole queue along to that point** -- the items in front of it go to the end of the queue in their order, as if they had been played. That holds for an **unlocked** queue too: there the items you jumped over were not played, so they are **not dropped** but wait at the end, exactly as in a locked queue (only the track that plays leaves an unlocked queue). **`SHIFT+ENTER`** in the queue is **Requeue Track and Play**: only the highlighted item is taken out and played -- back at the end of a locked queue, gone from an unlocked one -- and the others stay where they are (on terminals that report the Shift key with ENTER, e.g. Windows Terminal, Kitty). The big queue overlay's legend lists both under *Play*. |
| `p` / `SPACE` | Play / pause | Pauses or resumes the current track; `SPACE` is the same as `p` (the radio keeps `p` for mute and `SPACE` for its timeshift pause). `SPACE` works only while no other key is bound to it and no text field has the keyboard, so in the search box a space is still typed. |
| `n` | Next | Plays the next track. If the **queue** has items, the next queue item plays. Otherwise the next track in the list plays (relative to what is *playing*, not where your cursor is). |
| `r` | Restart track | Plays the track that plays right now from its beginning again (paused stays paused; the list and the queue stay as they are). Rebindable as *Restart Track*, key `HKeyRestartTrack`. Refresh UI used to be on `r`; an older `config.txt` that still has `HKeyRefreshUi="r"` is moved to `CTRL+R` when it is loaded. |
| `b` | Previous | Plays the previous track in the list. While the queue has titles and is **locked** (`!`) -- whichever pane has the focus -- it plays the previously played queue song but does not reorder the queue: only a locked queue keeps played tracks (they sit at its end). With the focus in the queue pane (`TAB`) an unlocked queue answers that it does not remember played tracks; with the focus elsewhere an unlocked queue leaves `b` as the previous track of the list. |
| `#` | Shuffle next | (US keyboard: `SHIFT+3`.) A one-off jump to a **random track from the current list**, independent of the shuffle play mode. **With a queue** it plays a random title of the queue instead. |
| `m` | Cycle play mode | Steps through the five play modes (see below); the new mode is spelled out for 2.5 s in the mode box. |
| `j` | Cycle play mode back | The same the other way round (`HKeyCyclePlayModeBack`, rebindable). In the audio book the three chapter modes, in the radio (`j` as well as `m`) it switches shuffle / list. |
| `→` | Seek forward | Jumps forward **5 seconds**. |
| `←` | Seek backward | Jumps back **5 seconds**. |
| `SHIFT+→` / `SHIFT+←` | Seek one minute | Jumps forward / back **60 seconds** (in the lyrics timing overlay these keys seek 5 s, since `←` / `→` shift the lyrics there). |
| `CTRL+a` | Listen | The visualisations follow another sound: see **Listen** below. |
| `+` | Volume up | (English keyboard: `SHIFT` and `=`.) Raises the in-app volume in steps of 5 (up to 100). Same key as in the radio and audio book mode. |
| `-` | Volume down | Lowers the in-app volume in steps of 5 (down to 0). Same key as in the radio and audio book mode.  |
| `x` | Mute | Sets the volume to 0 without pausing. Pressing it again restores the previous volume. |
| `h` | Previous video effect | The other direction of `g` (below). Rebindable as *Video Effect (Previous, This Track)*, key `HKeyVideoFxBack`. |
| `g` | Next video effect | With the video view in the field and a track that has a video: steps to the next effect **for this track** (the same one as *Video Effect* of the individual video settings; the status line names it). Rebindable as *Video Effect (Next, This Track)*, key `HKeyVideoFx`. |
| `v` | Big video overlay | Opens the **big video overlay** (see *Video mode*), which opens at any time and is independent of the Video mode (a track with a video shows it even with the Video mode off; for a track without one the clapperboard shows; only the audio book player has none). Loudness normalization has no key of its own any more: switch it in the `SHIFT+v` overlay (`SPACE`), in **Settings → GENERAL → Normalize Volume**, or bind a key to *Toggle Normalize* in the REFERENCE tab (`HKeyToggleNormalize`). When normalization is turned on, the status line shows the track's measured loudness and the correction applied. The target and maximum boost are set with the `SHIFT+v` overlay (see *Loudness normalization overlay* below) or in `config.txt`. |
| `E` (Shift+E) | Equalizer | Opens the **10-band equalizer** overlay with presets. The sound changes live while you adjust it. See *Equalizer overlay* below. |
| `SHIFT+b` (audio book: `SHIFT+y`) | Spectrum bars options | Opens the **spectrum bars overlay**. In the audio book mode `SHIFT+b` is the bookmark, so the overlay has `SHIFT+y` there (and the entry in the menus index `<` opens it). It is drawn **under the upper pane**, so the bars at the bottom of the meta data stay visible while you change values: Style (Classic / Hi-Fi), the Hi-Fi rows (Resolution, Channels, Channel gap, Height, Adapt height, **Frequency scale**, **Gain**, **Range**, Color) and the bar motion (Fluidity, Degradation, Viscosity). `UP`/`DOWN` select, `LEFT`/`RIGHT` change, `R` puts the values back to the defaults (not the style), `SHIFT+b` or `ESC` closes and saves. If the rows do not all fit under the upper pane (the room depends on the terminal height) the overlay **scrolls**: a scroll bar (`┃`) in its right border shows where you are, so the bars stay visible on the usual terminal sizes. The **radio** has the same overlay on `SHIFT+b`. In the **audio book mode** `SHIFT+b` is the bookmark key instead: the overlay opens (and closes) with `SHIFT+y` there. In the meta editor it fetches the missing tags. Rebindable in Settings → Keys (*Spectrum Bars Options*, *Set Bookmark (Audio Book)*, *Fetch Missing Tags (Meta Editor)*). |
| `:` | Visuals overlay (MilkDrop) | Opens the **visuals overlay**: the MilkDrop preset (previous / next / random / lock) and the MilkDrop options. See [MilkDrop visuals](#milkdrop-visuals). |
| `V` (Shift+V) | Normalization tuning | Opens a small overlay to switch loudness normalization on or off and to change its target level and maximum boost **live**. See *Loudness normalization overlay* in chapter 3. |
| `^` | Creator | Turns a text into sound: oscilloscope music for the XY scope or a spectrogram sound, with a looping preview. See *Creator overlay* in chapter 3. (German keyboard: `^` is a dead key, press it and then `SPACE`.) |
| `Z` (Shift+Z) | Sleep timer | Opens a small overlay to pause playback after 15, 30, 60, 90 or 120 minutes, or to stop after the current song. See *Sleep timer overlay* in chapter 2. |


### Listen: visuals for another sound (`CTRL+a`)

`CTRL+a` in the music player opens a list of sound sources. `ENTER` starts listening: the spectrum bars, sphere, oscilloscope, spectrogram, MilkDrop and Chladni figures follow that sound instead of a track. `.` / `,` change the visual. Your track is paused, its lyrics and video are off. `CTRL+a` and **OFF** returns to the track; starting a track, or `p`, ends listening too.

| Row | What it listens to | Where |
|---|---|---|
| All | Everything this computer plays | Windows; Linux with PulseAudio / PipeWire; macOS with a virtual device such as BlackHole |
| Window | The window's picture and its sound (every window has its own row) | Windows 10 version 2004 or newer (the program's sound; the picture needs FFmpeg 8.1 or newer); Linux with X11 and macOS 13 or newer (the picture, with the sound of everything the computer plays) |
| Input | A recording device: microphone, line in, virtual cable | everywhere |

**The picture of a window.** After choosing a **Window** row, the small field shows what that window shows, for example a video in a browser. `v` fills the whole screen with it (`ESC` or `v` goes back), and `.` / `,` move between the picture and the visuals. It is drawn like a video, so the **Video Effect** (the ASCII looks too) applies: `g` / `h` step to the next / previous one, and `↑` / `↓` do the same on the full screen. This changes the Video Effect of the settings.

- A browser shows one tab per window: drag the tab you want to watch into a window of its own.
- Do not minimise the window: its picture stops. Some programs also stop drawing a window that is completely covered.
- You still hear the sound from the program itself, so the picture in the terminal comes slightly after it.
- Protected streams (most paid video services) usually give a black picture.
- `CTRL+E` moves the picture into the extra video window (and back).
- The picture is not shown on the phone remote.
- **Linux:** windows of X11. Under Wayland only the windows of X11 programs (XWayland) are listed, and they may stay black. Some window managers without compositing show whatever covers the window.
- **macOS** (not tried on a Mac yet): allow **Screen Recording** for your terminal in System Settings → Privacy & Security, then start the terminal again. For the sound a virtual device such as BlackHole is needed; without one you get the picture only.

The key can be changed (Settings -> REFERENCE, `HKeyListen=`). In `tmux` or `screen`, `CTRL+a` is their own key: press it twice or choose another.

### Sound quality: sample rate and resampling

- **Every file plays at its own sample rate** (44.1, 48, 88.2, 96 kHz …): it is decoded at that rate and the audio device is opened with it, so nothing is converted on the way. Above 96 kHz the track is brought down to 96 kHz by default; **Settings → GENERAL → *Rate Cap at 96 kHz*** (`RateCap96=false`) switches that off, so such a file plays at its own rate (up to 768 kHz) - then the decoded audio needs correspondingly more RAM (see *Track Buffer*) and the audio device has to accept the rate. It applies from the next track that is loaded.  
- **Long and big files need little memory.** A short track is decoded completely into memory (32-bit float, 8 bytes per stereo sample pair). A track that would take more than the **Track Buffer** (64 MB by default) that way (stereo; roughly: longer than 3.2 minutes at 44.1 kHz, 2.9 minutes at 48 kHz, 3 minutes at 96 kHz -- a track has to be longer than 3 minutes anyway; a mono track twice as long; an hour-long mix would take well over a gigabyte) is held as a **2-minute window** around the playing position instead: the decoder stays up to 90 s ahead of playback and keeps the last 30 s, so a short step back is instant. A seek outside the window decodes from the new position (WAV and FLAC directly, MP3 through a seek table, other formats through FFmpeg's fast seek) - results in a fraction of a second of silence at most.

    Loudness normalization and the waveform come from a separate pass over the file that keeps only the figures. The audio is exactly the same (same rate, same 32-bit samples); a 200 MB file takes about 50 MB instead of gigabytes of RAM. With the window, the next track can be prepared while one plays without holding two whole tracks: that is what **Gapless Playback** (GENERAL → AUDIO, off by default) does -- the next track is loaded in the last 15 seconds and the sound goes on into it at the very sample where the first one ends. A 4-minute track takes about 66–70 MB of RAM for the whole program with the window, about 105–113 MB held whole (measured here).
- **The tags of the library are kept between runs.** The first start reads the tags (title, artist, album, year, length) of every file in the background; after that they are kept in a small file, `~/.cache/mousiki/tag_cache.txt` (`tag_cache_books.txt` for the audio book library). At the next start every file whose **size and modification time** did not change gets its tags from there **at once**, so search, sort and the artist / album filters work right away even in a big library; only new and changed files are read again (a file whose tags you edit counts as changed). The file is written anew when the background reading is done. Deleting it costs nothing but one slower start. The tags and the length of MP3, FLAC, Ogg / Opus, M4A / MP4 / AAC and **WAV** files (a LIST / INFO chunk) are read by Mousiki itself, in a few reads of the file's header; only other formats (and files with an unusual tag layout) start an `ffprobe` process each.
- Where a conversion is unavoidable (a file above 96 kHz while *Rate Cap at 96 kHz* is on, and so on) it uses a long, sharp filter: FFmpeg's `aresample` with a 64-tap filter for files and for the radio (internet streams are brought to 48 kHz), and the steepest setting of the audio library when the sound device itself cannot take the rate (on Windows the system's own converter does that part).
- The **equalizer**, **normalization** and its **limiter** only work while they are on; with both off the samples reach the device unchanged apart from the volume. The scopes can get the signal before all of them when *Osci music mode* is turned in the `SHIFT+o` overlay.

### Equalizer overlay (`SHIFT+e`)

Opens a window in the middle of the screen with a **10-band graphic equalizer**. Each band is a vertical slider from **−12 dB** to **+12 dB**, with the center line at 0 dB. The bands sit at **31, 62, 125, 250, 500 Hz, 1, 2, 4, 8 and 16 kHz**. The selected band is highlighted, and its gain and name are shown underneath. The top line of the window shows the current **preset**, whether the **EQ is ON or OFF**, and the **preamp** (see below). The key legend at the bottom of the window is drawn in the same color as the window's border.

The equalizer works on everything the player plays and changes the sound **while the music plays**, so you can adjust it by ear. Playback keeps running while the overlay is open, but its keys are the only ones that react until you close it. The overlay opens on every main screen.

| Key | Action |
|---|---|
| `←` / `→` | Select the previous / next band (wraps around) |
| `↑` / `↓` | Raise / lower the selected band by 1 dB |
| `,` or `<` | Previous preset |
| `.` or `>` or `TAB` | Next preset (the built-in presets first, then your custom presets) |
| `0` | Set the selected band to 0 dB |
| `SPACE` | Switch the equalizer on / off. The gains stay as they are. |
| `R` | Reset all bands to **Flat**. The on / off state is not changed. |
| `S` | **Save** the current curve as a **custom preset**. A *Save as:* prompt opens under the sliders (see *Custom presets* below). |
| `DEL` or `X` | **Delete** the selected custom preset. Press it twice to confirm. |
| `ESC` or `SHIFT+e` | Close the overlay. The settings are **saved to `config.txt`** when it closes. |

**Switching on.** Moving a band or choosing a preset also turns the equalizer on, so what you change is always what you hear. Use `SPACE` to compare against the original sound.

**Presets.** The preset keys cycle through the list below in this order, and then through your own custom presets (see below), in the order you saved them. If the gains do not match any preset exactly (for example after you moved a band), the top line shows **Custom**. Stepping to the next or previous preset then continues from the last preset you used.

| Preset | Gains in dB, 31 Hz → 16 kHz |
|---|---|
| Flat | `0, 0, 0, 0, 0, 0, 0, 0, 0, 0` |
| Bass Boost | `+6, +5, +4, +2, +1, 0, 0, 0, 0, 0` |
| Treble Boost | `0, 0, 0, 0, 0, +1, +2, +4, +5, +6` |
| Vocal | `-2, -3, -3, +1, +3, +4, +3, +2, 0, -1` |
| Rock | `+4, +3, +2, -1, -2, -1, +1, +3, +4, +4` |
| Pop | `-1, +1, +3, +4, +3, 0, -1, -1, -1, -1` |
| Jazz | `+3, +2, +1, +2, -2, -2, 0, +1, +2, +3` |
| Classical | `+4, +3, +3, +2, -1, -1, 0, +2, +3, +3` |
| Electronic | `+5, +4, +1, 0, -2, +2, +1, +1, +4, +5` |
| Hip-Hop | `+5, +4, +2, +3, -1, -1, +2, 0, +2, +3` |
| Acoustic | `+4, +4, +3, +1, +2, +2, +3, +3, +3, +2` |
| Loudness | `+6, +4, +1, 0, -1, -1, 0, +1, +4, +5` |

**Custom presets.** Shape the sliders the way you like, then press `S` to keep the curve as a preset of your own.

- A **Save as:** prompt replaces the line under the sliders and the legend changes to the prompt's keys. Type a name (up to **16 characters**) and press `ENTER` to save it, or `ESC` to cancel. Only the prompt closes on `ESC`; the equalizer stays open. The usual text keys work in the prompt: `←` / `→`, `HOME` / `END`, `SHIFT+←` / `SHIFT+→` to mark, and `CTRL+C` / `CTRL+X` / `CTRL+V`.
- The new preset is added **after the built-in presets** and appears on the top line under its name whenever the sliders match it. It is written to `config.txt` **immediately**, not only when the overlay closes.
- If you moved a band away from one of your custom presets, the prompt starts with that preset's name, so `ENTER` alone **updates** it. A name that already belongs to a custom preset (capital letters don't matter) **replaces** that preset.
- The names of the built-in presets and the word *Custom* cannot be used. The characters `=`, `{` and `}` are replaced by `-`, because the configuration file uses them. You can keep up to **24** custom presets.
- To **delete** one, select it with `,` / `.` so that the top line shows its name, press `DEL` (or `X`), and press it again within the overlay to confirm. Any other key cancels the deletion. The built-in presets cannot be deleted. The sliders keep their current values after a deletion and show **Custom**.
- Short messages such as *Saved "My Mix"*, *Updated "My Mix"* or *Deleted "My Mix"* appear on the line under the sliders and disappear with the next key press.

**Preamp.** Boosting bands makes the whole signal louder and can push it into distortion. The player therefore lowers the level automatically by the height of the loudest point of your curve. The **Preamp** value on the top line shows this (for example `-7.1 dB` for Bass Boost). The sound will be slightly quieter with a strong boost than without the equalizer, and that is intended, as mentioned, to avoid distortion. Raise the volume if you need it louder. The equalizer is bypassed completely when it is off or all bands are 0 dB.

**Good to know.**
- On a track with a low sample rate (22.05 kHz, for example) the top band is too close to the limit of the signal and is skipped.
- **Loudness normalization** (`SHIFT+v`) measures the track *before* the equalizer. With a strong boost or cut a track can therefore end up a little louder or quieter than the normalization target.
- The window is 21 rows high (15 on a terminal with fewer than 24 rows, see the next point), so it still fits on a 24-row terminal.
- On a terminal with fewer than 24 rows the sliders are drawn in steps of 4 dB instead of 2 dB, so the window fits. The gains themselves still change in steps of 1 dB.

<img alt="Equalizer overlay, main playback UI" src="images/Playback_Main_UI_EQUALIZER.jpg" width="510" />

**In radio mode** the same overlay opens on the same key (`SHIFT+e`) with the same keys and presets. The radio keeps its own curve and settings,its own custom presets in `radio_config.txt`, independent of the player's (see [What the radio shares with the player](#what-the-radio-shares-with-the-player)). This could be done different and may changes in the future such that at least custom presets are shared. However, you can also open Mousiki again in another terminal tab to peek what values another mode uses or you just copy custom presets from one config to the other (config files are found in the user/.config folder...).

### Loudness normalization overlay (`SHIFT+v`)

Opens a small window in the middle of the screen where loudness normalization can be switched on and off and tuned **while the music plays**. What you change is what you hear: the level glides to the new value within about a second, so there is no click. (The plain `v` key still toggles normalization on and off without opening anything.)

| Key | Action |
|---|---|
| `↑` / `↓` | Select a row (wraps around) |
| `←` / `→` | On the **Normalize** row: switch off / on. On the other two rows: decrease / increase the value by 1. |
| `SPACE` (or the key bound to *Toggle Normalize*) | Switch normalization on / off from any row |
| `R` | Reset **Target level** and **Max boost** to their defaults. The on / off state is not changed. |
| `ESC` or `SHIFT+v` | Close the overlay. The values are **saved to `config.txt`** when it closes. |

Playback keeps running while the overlay is open, but its keys are the only ones that react until you close it. The overlay opens on every main screen.

| Row | Range | Step | Default | What it does |
|---|---|---|---|---|
| Normalize | off / on | | on | Loudness normalization on or off. Same switch as **Settings → GENERAL → Normalize Volume** (and the key bound to *Toggle Normalize*, none by default). |
| Target level | -40 – 0 LUFS | 1 | -16 | The loudness every track is measured against and played at. `-16` leaves more headroom, `-14` matches YouTube and Spotify. A lower number is quieter overall. |
| Max boost | 0 – 24 dB | 1 | 9 | The most a quiet track may be raised. Loud or heavily compressed tracks are lowered regardless. |

**Live line.** Below the three rows a grey line shows what is happening with the track that is playing right now: its measured loudness and the gain that is applied to it (`+` = raised, `-` = lowered). If a quiet track would need more than **Max boost**, the applied gain stops at that limit, so this line is the quickest way to see whether the boost limit is holding a track back. For the first seconds of a track it shows *measuring loudness* until enough audio has been analysed.

**ReplayGain tags.** A local MP3 (ID3 `REPLAYGAIN_TRACK_GAIN`), FLAC or Ogg Vorbis file that carries a ReplayGain track gain is not measured at all for this: its loudness is taken from the tag (the gain brings a track to -18 LUFS, so the track is `-18 - gain` LUFS) and the live line shows it from the first second, also for a very long track that is only decoded in a window. The target level and Max boost apply as always. Without such a tag (or in a stereo track folded to mono) Mousiki measures the track itself. A tag that is not a number between -40 and +40 dB is ignored. The album gain is not used.

<img alt="Loudness normalization overlay" src="images/Playlist_menu_NORM_OVERLAY.jpg" width="510" />

**In radio mode** the overlay and its range are the same. A live stream has no end, so the loudness is measured **since you tuned in** (see [What the radio shares with the player](#what-the-radio-shares-with-the-player)).

### Sleep timer overlay (`SHIFT+z`)

A small overlay for falling asleep to music. Playback keeps running while it is open.

| Key | What it does |
| :--- | :--- |
| `↑` / `↓` | Pick an entry: **15 / 30 / 60 / 90 / 120 minutes**, **Stop after current song**, **Fade out** or **Off**. |
| `ENTER` | Set the picked entry and close the overlay. Picking the running minute entry again restarts its countdown. On the **Fade out** row it switches the fade on or off instead, and the overlay stays open. |
| `ESC` or `SHIFT+z` | Close the overlay without changing anything. |

- While a timer is armed the remaining time (or `after song`) is shown in the title of the search bar, e.g. `SEARCH LOCAL  [SLEEP 24:10]`.
- When a minute timer runs out, playback is **paused**, not stopped: the position is kept and `p` resumes it.
- **Fade out** (on by default, `SleepFade` in `config.txt`): over the last 10 % of the time (at least 30 seconds, at most 10 minutes) the volume glides down, so the music fades away instead of stopping abruptly. It multiplies your volume setting and is undone when the timer is cancelled.
- **Stop after current song** ends playback when the song that is playing ends, even if the queue still has tracks or the play mode is Repeat. It needs a playing song to attach to.
- The two kinds of timer exclude each other: setting one replaces the other. The timer is **not saved** and is gone after a restart.
- **Stop play mode:** the sleep timer never changes the play mode (`m`). *Stop after current song* is a one-shot on top of it, so with the Stop mode already on it is simply redundant, and your play mode is unchanged afterwards.

<img alt="Sleep timer overlay in action" src="images/Playlist_menu_SLEEP_TIMER.jpg" width="510" />

**In radio / aduio book mode** the timer works the same way with the minute entries and the fade-out. In the radio mode when it runs out the stream is **stopped**, since there is no *Stop after current song* entry, because a radio has no song to wait for (see [What the radio shares with the player](#what-the-radio-shares-with-the-player)).

### The play modes (`m`)

Each press moves to the next mode in this order: **list → repeat → shuffle → stop → queue then stop → list …** For 2.5 seconds after every change the mode box itself grows and spells the mode out (in the border colour), and the search bar is shorter meanwhile. It also does this when the box changes by itself because the queue filled, emptied or was locked / unlocked.

**With titles in the queue the queue is in charge**: *list* becomes **LQ**, *shuffle* becomes **SQ**, and the box says so. There is no mode that shuffles the library while the queue has titles.

| Mode | Box | Spelled out | Behavior when a track finishes |
|---|---|---|---|
| List | `L` | *Library List* | Plays the next track in the list. |
| List, queue filled, **locked** (default) | `LQ` | *Queue (locked) List* | Plays the queue in its order; a played title goes to the back, so the queue loops. |
| List, queue filled, **unlocked** | `Q` | *Queue List, Then Stop* | Plays the queue through once (played titles leave it), then **playback stops**: the same function as *queue then stop*, so the box calls it that. Playing a list track by hand and letting it end continues in the list as usual; the stop only follows a title that came from the queue. |
| Repeat | `R` | *Repeat Current* | Replays the same track again. The queue is not touched. |
| Shuffle | `S` | *Shuffle Library List* | Plays a random track of the list: **every track once before any comes twice** (a round, then a new one starts). `b` (previous) goes back to the track you heard before (a few presses go back along what played); more than 3 s into a track it starts the track again. |
| Shuffle, queue filled | `SQ` | *Shuffle Queue List* | The next title is a **random title of the queue**: every title once before any comes twice (a round, then a new one starts; with an unlocked queue every title leaves it once played anyway). When the queue is empty again it is *Shuffle* on the library list. |
| Stop | `O` | *Play Track, Then Stop* | Plays the track and then stops, with no automatic advance. The "No Track Loaded" screen with the cassette and the line "Hit [n] to proceed" (the key bound to *Play Next Song*) is shown (the audio book shows only "No Narrative Loaded": there is nothing to proceed to). |
| Queue then stop | `Q` | *Queue List, Then Stop* | Plays the queue **once**, then stops. It never falls through to the library: when the queue is used up, playback ends (like Stop mode), also when the queue was empty to begin with and a library track finishes. With the queue **locked** (default) each item goes to the back as it is played and the pass ends after the last unplayed item, so the queue is back in its original order afterwards. Tracks you add during the pass (`a`, `e`, bulk add) still play before it ends. Unlocked, played items leave the queue and it stops when it is empty. `n` always skips on, also after the pass is over (it starts a new pass). |

**The keys while there are titles in the queue.** The play mode only decides what happens when a track ends **by itself**. The keys always do the same, in every mode:
- `n` plays the **next title in order**: the top of the queue (or, with an empty queue, the next track of the list). It never picks at random, also not in SQ.
- `#` (shuffle next) plays a **random title of the queue** (with an empty queue: a random track of the list), in every mode. In SQ it counts as the next step of the round.
- `b` steps **back in the queue** (a locked queue remembers what was played; an unlocked one does not and says so). With an empty queue it plays the previous track of the list, or, in shuffle, the one you heard before. In SQ this is the previous title in queue order, not the one heard before.
- Playing a track from the list or the search results by hand (`ENTER`) is always possible; when it ends, the queue takes over again in the list and shuffle modes (*queue then stop* as well).
- Repeat and Stop ignore the queue when a track ends; `n` and `#` still use it.

---

## 3. Lyrics, Videos and Visualizations (main UI)

This chapter is about what you see and read while a track plays, and it is split into groups: **Navigation & view** (the lists and what they show), **Lyrics** (fetching, timing, reading, karaoke), **Video** (the video mode), **Oscilloscope**, **Spectrogram** and **Spectrum bar**. The cheat sheet lists the keys as NAVIGATION & VIEW, LYRICS & KARAOKE, VIDEO MODE, FETCH VIDEOS (chapter 4) and VISUALIZATIONS. The loudness normalization and sleep timer overlays (cheat sheet: **SOUND** and **SLEEP TIMER**) are described in chapter 2, after the equalizer. The file conversion overlay and the big list, queue and folder overlays are in chapters 4 and 5.

### Navigation & view

**Navigation & view** (cheat sheet: NAVIGATION & VIEW)

| Key | Action | What it does |
|---|---|---|
| `↑` | Explore list up | Moves the highlight up in the focused panel (list or queue). |
| `↓` | Explore list down | Moves the highlight down in the focused panel. |
| `TAB` | Switch between panels | Moves focus between the **list** and the **queue**. This decides which panel the up/down arrows, `d` (remove), `4`/`5` (move) and `a` (add / bulk add) act on. |
| `f` | Filter by folder | Narrows the local list to the **folder of the highlighted track**. It also switches the sort back to *folder order*. The pane title then shows `sort: folder order, folder: <name> [c] clear`. The filter stacks on top of an active search. |
| `c` | Clear filter | Removes the folder filter. It leaves the sort mode alone. |
| `T` (Shift+T) | Cycle local list sort mode | Cycles the sort of the local list through four modes: **folder order → title/file name A-Z → artist A-Z → recently added**; with the **Video mode** on (`&`, see below) a fifth step follows: **videos** (only the video files; the pane title says `sort: videos`). The current mode is shown in the pane title (see below). Using `SHIFT+n`either shows title or file name in the library pane / meta data - see next entry. **After these sorts `SHIFT+t` continues with your library filters** (see *Library filters*; the pane title says `filter: <name>`): |
| `N` (Shift+n) | Toggle metadata-only track list | Switches every list row between **filename** and **metadata title** (the embedded title tag). The first line of the metadata block follows it and is labelled **File** or **Title** accordingly. Files with no title tag, or whose tags have not been read yet, keep showing their filename. This also switches what "title A-Z" sorts by (see below). Also available in **Settings → GENERAL**. |
| `w` | Toggle waveform style | Switches the waveform in the progress bar between **raw** and **smooth**. |
| `CTRL+R` | Refresh UI | Forces a full redraw. Use it when a terminal resize or a switch of terminal sessions left the screen torn or stale. |

#### How the sort mode and `SHIFT+n` work together

The sort mode in the pane title always tells you what is being sorted on:

| Sort mode | Pane title shows | Sorted by |
|---|---|---|
| Folder order | `sort: folder order` | The order the files were found on disk |
| Title A-Z, `SHIFT+n` **off** | `sort: file name A-Z` | The file name |
| Title A-Z, `SHIFT+n` **on** | `sort: title A-Z` | The embedded title tag (falling back to the file name where there is none) |
| Artist A-Z | `sort: artist A-Z` | The artist tag (falling back to the artist guessed from the parent folder) |
| Recently added | `sort: recently added` | **Newest first**: when the file arrived in your library (the later of its modification time and its creation / change time, so a file you copied or downloaded into a music folder counts from then, even if it is an old recording). The times are read once and kept until the next rescan (`SHIFT+r`) or until you choose the mode again. With the Video mode on, the video of a song is not listed as a file of its own here (the song is); a video without a song is. The same holds for the library list of the playlist editor sorted by *Recently added* (the video-only view still lists every video). |

Toggling `SHIFT+n` re-sorts the list immediately and keeps your cursor on the same track.

A **search** always ranks by match quality, so while a query is active the sort mode is not used. It applies again once the query is cleared.

### Lyrics

**Lyrics & karaoke** (cheat sheet: LYRICS & KARAOKE)

| Key | Action | What it does |
|---|---|---|
| `.` / `,` | Cycle lyrics area forward / backward | Cycles the lyrics area through four views (five with the video mode on, see *Video mode*): **sphere → oscilloscope → spectrogram → lyrics → (video →) sphere …** by default (`,` walks the same order backwards); the order is set with **Viz Order 1..6** on Settings → ANIMA/VIZ, and views switched off there with **Use Lyrics / Use Oscilloscope / Use Spectrogram / Use Sphere / Use MilkDrop** are skipped. The sixth view, **MilkDrop**, comes last by default and only when projectM is installed (see [MilkDrop visuals](#milkdrop-visuals)). Basically the three visuals are the lyrics engine's *off* states: no lyrics are fetched from the network while one of them is shown, and the view stays until you change it again (the view Mousiki starts with is **Lyrics/Viz Default**). Coming back to the lyrics fetches them for the current track right away. With the **Video mode** on a fifth view, **video**, sits right after the lyrics (*sphere → oscilloscope → spectrogram → lyrics → video → sphere*). |
| `l` | LYRICS REFETCH AND VERSION CONTROL | Opens the lyrics form to fetch lyrics again and to switch between saved copies (see *Lyrics refetch and version control* below) |
| `ALT+l` (macOS: `SHIFT+j`) | Adjust lyrics | Opens a small overlay menu for live adjustment of the lyrics timing. |
| `k` | Karaoke overlay | Shows the lyrics of the playing track over the whole screen, karaoke style. It fetches the lyrics itself when the lyrics engine is off on the main screen (that setting is left alone). See *Karaoke overlay* below. |

#### Switching between big views

While a visual is open over the whole screen -- the **karaoke** lyrics, the **oscilloscope**, the **spectrogram**, the **Chladni** figures, the **video** or the **MilkDrop** visuals -- `.` / `,` open the big view of the **next / previous** visual, in the same order as the small field (**Viz Order**). Views that are switched off or cannot be shown here are skipped, and so is the **sphere**, which has no big view. The video is only in the round for a track that has a video; the audio book player has no big lyrics, video or MilkDrop view. While an options panel or a colour field is open over a big view, the keys belong to it. `ESC` closes the view that is open.

#### Lyrics refetch and version control (`l`)

Opens the lyrics overlay: an upper form that fetches lyrics again, and a lower list of the lyrics in use.

**The form (upper part)**
- Fetches lyrics again with a **manual title and artist**. Fields: **SONG TITLE**, **ARTIST NAME** and **FT ( opt )**, the optional featured artist(s) ("feat." / "ft."), which are added to the search as `ft. <name>`. A `feat.` part of the title is moved there when the form opens.
- `ENTER` (**Refetch**) keeps the lyrics in use as an older version (`lyrics/<name>.v<date>.<source>.lrc`, max 10), so timing you saved is never overwritten.
- The form works with the lyrics engine off too (the fetched lyrics are then kept for the karaoke mode and Read Lyrics).
- The same form opens with `l` **over Read Lyrics** (for the track that plays: start it with `p` first) and **over the karaoke screen**. `ESC` or the fetch returns there, and the reader shows the new lyrics as soon as they are loaded.

**LYRICS IN USE (lower part)**
- Lists the lyrics embedded in the file, the fetched copy and the older copies (three rows, scrolls with `↑`/`↓`; reach it with `↓` or `TAB` from the form).
- `SPACE` switches to the highlighted one. `d` deletes a saved copy after you confirm with `y` (lyrics embedded in the file cannot be deleted).
- Lyrics embedded in a file are used before anything is fetched.

**What a lyrics search sends.** Every lyrics search (the automatic one when a track starts with the lyrics engine on, the karaoke overlay, Read Lyrics and every refetch) sends the **title and artist** of the track to two web services: **LRCLIB** (`lrclib.net`) and **lyrics-api.boidu.dev** ("Better Lyrics", which has word-by-word timing; it is a small community-run service). Both also see your IP address, so together they can see what you play. Nothing else is sent. With `LyricsBetterSource=false` in `config.txt` only LRCLIB is asked (line-by-line timing instead of word-by-word). Lyrics already saved next to the track are read from disk and send nothing. The other services Mousiki can contact are the radio directory (radio mode), YouTube and the other sites yt-dlp reads (online tracks and videos), MusicBrainz / AcoustID / the Cover Art Archive (the tag fetch, cover fetch and the opt-in name lookup), and GitHub (the update check, which can be switched off).

**Lyrics Name Variants** (Settings → GENERAL → TRANSLITERATION, on by default)
- When the search with the title and artist as they are finds nothing, Mousiki tries other spellings one after the other: the Latin-letters spelling it shows, the title or artist without their Latin or without their Japanese part (`Lemon (レモン)` → `Lemon` / `レモン`), and the title alone. The status says which one worked.
- It applies to every network lyrics search, the refetch included, and costs time only when the first search finds nothing.

**Messy Library?** (Settings → GENERAL, the last category; two actions, no config key)
- **Library Report** (`ENTER`) checks every file Mousiki knows and shows what it found: duplicates (by kind), files with one name but clearly different lengths (an intro, a live version: *not* duplicates, only counted), and per-track data (plays, styles, video links) of files that went missing. `w` writes the full report as a `.txt` to `<download folder>/history/library_report_<date-time>.txt`. Nothing is changed.
- **Clean Up Duplicates** (`ENTER`) lists the duplicate groups. A file is **never** judged a duplicate by its name alone. Three kinds, strongest first: **identical copy** (same size and same bytes), **same download** (the same YouTube id in the file's `MOUSIKI_ID` tag, which Mousiki writes into files it downloads, so a converted or renamed file is still recognised) and **same song** (same artist + title, or the same file name when there are no tags, **and** the same length within 1.5 s). Copies lying in the **same folder** are marked as such (`song.mp3` and `song (1).mp3` is the typical accident).
- **Leave Out Deleted Files** (`LeaveOutDeletedFiles=`, default **true**). Mousiki remembers the size and length of every file that has data of its own (plays, track styles, video links), so it can find the file again after it was renamed or moved outside Mousiki. A file that is gone cannot be told apart from one that was moved out of the library, so Mousiki waits: when a file has been missing for **60 days** while its folder is still there, the memory of it is forgotten (the plays and styles stay under the old path). A drive or network share that is not connected is never counted as deleted. Off keeps the memory for ever (`file_prints.tsv` in the config folder).
- Keys: `↑`/`↓` move through files, `n`/`p` next / previous group, `SPACE` marks a file, `s` marks the identical copies in the same folder as the file that stays, `x` clears the marks, `m` sets the marked files aside (you must type `MOVE` and press `ENTER`), `r` **lets the group rest**, `t` shows / hides resting groups, `u` undoes the last set-aside, `w` writes the report, `c` checks again, `d` opens the duplicates from the report, `ESC` leaves.
- **Nothing is deleted.** Marked files are only moved into a folder `Mousiki - duplicates set aside` inside the library folder they came from (one sub-folder per time; the library scan skips it), with a manifest that remembers where each file came from; `u` puts them back. At least one file of every group always stays, and plays / styles of a set-aside track are carried over to the copy that stays. (Plays already counted are not moved back by *undo*.) You delete the folder yourself when you are sure.
- **Set aside (`m`) or let it rest (`r`)?** *Set aside* acts on the files you marked: they leave the library (into the set-aside folder) and can be put back with `u`. *Let it rest* touches no file at all: every file stays where it is, only the listing stops showing this group. Use *set aside* for copies you do not want, *let it rest* for duplicates you keep on purpose. The overlay explains both under the list. A path or title that is too long scrolls on the row under the cursor (Settings → Marquee Scrolling).
- **Let it rest** is for deliberate duplicates (an album version and a single that share tracks): the group is remembered in `lib_rested.txt` and no longer listed. If a further copy appears, the group comes back.
- **Renamed or moved files.** Mousiki also remembers the size and length of files it has played (`file_prints.tsv`). A file that is renamed outside Mousiki is found again when exactly one file has that size and length. If several do, nothing is guessed. Files downloaded before this version have no id tag; only their size/length print can help.

#### How the lyrics form (`l`) works

| Key in the form | Function |
|---|---|
| `TAB` / `↓` | Next field |
| `↑` | Previous field |
| `SPACE` | Tick or untick a checkbox (slowed, ultra-slowed, sped up, reverb, remix, other). Slowed, ultra-slowed and sped up are mutually exclusive. |
| Typing | Fills the text fields: `←` / `→` move the caret, `SHIFT+←` / `SHIFT+→` mark, `HOME` / `END`, `DEL`, `CTRL+c` / `CTRL+x` / `CTRL+v` work as in every text box. A capital `A` or `B` is typed like any letter; only the arrow keys change the field. |
| `ENTER` | Fetch lyrics with these settings (works from any field) |
| `ESC` | Cancel |

`l` also works with the lyrics engine off: the lyrics are fetched and kept for the karaoke mode and Read Lyrics overlay, and show in the lyrics field once the engine is switched on.

<img alt="Better lyric form" src="images/Playback_Main_UI_lyrics_better.jpg" width="510" />

#### Lyrics timing overlay (`ALT+L`)

For tracks whose synced lyrics run ahead of or behind the music. The overlay shifts **all** lines (and, for word-synced lyrics, all words) of the playing track by the same amount. The change is visible **live** while the music plays, in the lyrics area and in the three lines shown in the overlay itself (previous, current and next line, with the current one highlighted). `ALT+l` (macOS: `SHIFT+j`) opens only while synced lyrics are loaded for the track; otherwise the status line says so. It opens **from the main screen and from inside the karaoke overlay** (`k`); opened from there, the panel floats over the big lyrics and closing it goes back to karaoke.

| Key | What it does |
| :--- | :--- |
| `→` / `←` | Lyrics **later** / **earlier** by 0.1 s |
| `↑` / `↓` | Lyrics **later** / **earlier** by 0.5 s |
| `SHIFT+→` / `SHIFT+←` | **Seek** the running track forward / back by 5 s, to hear a passage again while re-timing it |
| `R` | Back to 0 (the timing as it is in the lyrics file) |
| `ENTER` or `S` | **Save** the offset into the track's lyrics file and close |
| `ESC` or `ALT+l` (macOS: `SHIFT+j`) | Cancel: the offset from before the overlay was opened comes back (back to karaoke when it was opened from there). Different timed versions can also be managed in the refetch overlay (`l`) and deleted from there. |

- A **positive** offset (`+0.3 s`) means the lyrics appear later than their timestamps say, so use it when the lyrics are **too early**. A negative offset makes them appear earlier. The range is ±120 s.
- Saving writes a standard `[offset:...]` tag at the top of the track's `.lrc` file (in the `lyrics` folder next to the track, in milliseconds, with the usual LRC sign convention: positive = earlier). The timestamps themselves are not changed. The offset is read back whenever the lyrics are loaded from that file, and other players that know the tag use it too. Saving `0` in the file removes the tag.
- The offset belongs to **one track's lyrics file**. Fetching the lyrics again with `l` (retry) only overwrites the file when the fetched text **and** offset are identical to it; if the text or the offset differs (for example because you re-timed the lyrics), your current copy is kept as an older version. If there is no lyrics file for the track, the offset still applies until the track changes, but saving reports that it could not be saved.
- While the overlay is open, `SHIFT+←` / `SHIFT+→` seek the running track, so you can re-time the lyrics against the music.

<img alt="Lyric offset editor overlay" src="images/Playlist_menu_LYRIC_OFFSET_EDITOR.jpg" width="510" />

#### Read Lyrics overlay (`CTRL+L`)

Reads the lyrics saved for the **playing** track (when nothing plays: the track hovered in the list) as plain text, and translates them on request. It is a full-screen overlay; playback keeps running but the lyrics won't change when a track change and lyrics can also be searched for, so it is an independent menu/overlay that just opens lyrics of the current track if lyrics are given when opened... 

NOTE/LIMITATION: Some tracks may show some words split into syllables. This is due how those files are structured. The other option would be that all words are bound together... The overlay does not allow for adjustments of that but I think it is something that one can live with. 

| Key | What it does |
| :--- | :--- |
| `TAB` | Move the keys between the two top panes, which sit **side by side**: **READ LYRICS** (the lyrics files, left) and **TRANSLATION** (the saved translations, right). The pane that has them carries a `◀` |
| `←` / `→` | Choose in the pane that has the keys: the previous / next lyrics file, or translation (the chosen translation is shown). With several entries it goes on round the ends |
| `SHIFT+c` | **Create an empty translation**: an empty translation file (a *Manual Translation*, into the *Translate To* language) for the chosen lyrics file; it is selected in the TRANSLATION pane and `SHIFT+e` writes it |
| `d` / `DEL` | In the TRANSLATION pane: **delete** the chosen translation (asks for `y`) |
| `↑` / `↓` | Scroll one row. `SHIFT+↑` / `SHIFT+↓` (or `SPACE` / `b`): one page up / down. `HOME` / `END`: top / bottom |
| `t` | Opens the **translate overlay**: service, language to translate into, language of the lyrics. `ENTER` there **fetches** the translation, `ESC` closes it. This is the only place that fetches and may take a bit to complete. |
| `SHIFT+t` | **Show / toggle / hide** the saved translations (a translation that exists is shown at once when a file is opened or finished). It never fetches: hidden → first translation → next translation … → hidden |
| `SHIFT+e` | **Edit / Add translation**: a full-window editor (see *Edit / Add translation* below) in which a translation is written or changed by hand. What is saved there is called **Manual Translation** in the TRANSLATION pane (**Manual Translation 2**, **3** … when there are more) |
| `e` | **Export** the lyrics to a text file in the `export` folder (a small overlay, see *Export* below) |
| `p` | **Play / pause** the track of the reader: it starts when it is not the loaded one (the reader stays open), otherwise it pauses / resumes |
| `SHIFT+←` / `SHIFT+→` | Seek 5 s back / forward (only while this track is the loaded one) |
| `f` | **Follow** the song on / off. Scrolling by hand turns it off |
| `l` (`HKeyRetryLyrics`) | The lyrics **re-fetch and version control** form, as on the main screen, for the track that plays (start it with `p` first). `ESC` or the fetch returns to the reader, which loads the new lyrics when they have arrived |
| `a` or `CTRL+n` | **Add manually**: assigns a `.lrc` / `.txt` file to a track by hand (a full-window overlay, see *Add manually* below) |
| `ALT+L` (macOS: `SHIFT+j`; `HKeyLyricsTiming`) | The **lyrics timing overlay**, as on the main screen: shifts all lines of the playing track earlier / later, live in the reader; `ENTER` saves into the lyrics file. Only for the track that plays and has synced lyrics loaded; otherwise the message goes to the status log (`t`) |
| `/` (`SHIFT+7` on a German keyboard; `HKeySearch`) | **Search the lyrics files** (see below): every lyrics file of the library by file name, as an alternative to the lyrics of the playing track |
| `ESC`, `q` or `CTRL+L` | Close |


##### Add manually (`a` or `CTRL+n`)

Assigns a `.lrc` / `.txt` file to a track by hand. The overlay fills the whole window, with a key legend underneath (laid out like the one of Read Lyrics; it shortens its labels on a narrow window).

**Layout**
- Top: two **search bars** side by side, left **LYRICS FILE**, right **TRACK**, each in a bordered pane.
- Below them: a result list for each, with a count line underneath (for example *383 of 383 files in 2 lyrics folders*).
- **LYRICS FILE** searches every `lyrics` folder of the library, subfolders included. A full path typed into the field works too.
- **TRACK** searches the library. Its first entry is always **Current track** (the track the reader shows).
- At the bottom: the two **LOCKED IN** panes and the button **Add chosen lyrics to chosen/current song**.

**Keys**
- `TAB` moves between the lyrics list, the track list and the button; `←→` / `↑↓` pick.
- `ENTER` in a list **locks** the highlighted lyrics file or track in (marked `»` in the header colour). The **Current track** is locked in by default. `ENTER` on the button adds.
- `PgUp` / `PgDn` and `SHIFT+↑↓` turn a page in the list that has the focus.
- `ESC` closes.
- **Current track:** the track the reader shows. When the reader shows a lyrics file you opened with the search (`/`), that file is locked in at once and the current track is the song named like it (preferably the one in the folder above its `lyrics` folder). If no track has that name, there is no current track (lock one from the list). Only when no lyrics file was opened from the search is the playing song the current track.

**Keys that also work while typing in a search field**
- `CTRL+t` switches the track list between *artist - title* and **file names**. The pane title says which is on (`TRACKS (file names)`) and the search follows the shown form.
- `CTRL+f` shows only the tracks **without saved lyrics** (`TRACKS (… , no lyrics)`). Lyrics embedded in the audio file do not count.
- `CTRL+o` switches the locked-in lyrics file between the **original name** (the file you picked) and the name of the **copy** in the lyrics folder.
- `CTRL+c` **clears the choice**: the lyrics file is unlocked and the current track is the locked track again.

**The locked-in panes**
- They show both choices, plus what lyrics the locked track already has.
- A lyrics file that was already added to the locked track by hand shows as locked in, with the note *Added manually; hit DEL to unassign*. Its pane title says *(original)* or *(copy)*, and below the name the path of the copy in the lyrics folder.
- By default the **original** file name is shown, as it was when you picked the file (the copy remembers it). Lyrics added with an older version show the name of the copy.

**What is saved**
- The lyrics in use so far are put aside as an older version (nothing is lost). The text becomes the copy in use, tagged `manual`, with the name of the picked file kept in a `[file:…]` line. For the track that plays it loads at once.
- **`DEL`** (twice, the second press confirms) **unassigns** the manually added lyrics of the locked-in track: the copy is taken out of use and the newest older copy comes back. The lyrics file itself is never touched or deleted.
- A **refetch** (`l`) never replaces lyrics you added by hand: the fetched lyrics are saved as an **older version** (the same `.lrc` as always, listed in LYRICS IN USE), your copy stays in use, and `SPACE` there switches to the fetched ones if you prefer them.

##### Edit / Add translation (`SHIFT+e`)

A full-window editor for a translation you write yourself: to correct a machine translation, to translate a song from scratch, or to make a second version next to another one. The original lyrics are on the left, your text on the right, **one line of translation for every line of the lyrics** (that is how a translation is stored, so the reader can show each line right below its original). The empty lines between the stanzas are skipped; they stay empty. A line that is too long for its column is **broken into several rows** (at a space where possible) in both columns, so a translation always stays right beside its original, however small the window is; nothing is cut off with "...".

**Whole lines:** copied lines go to the clipboard one per row, the gaps between stanzas as empty lines, so they line up again when pasted. `CTRL+v` with text of several lines in the clipboard (a whole translation copied from a web page, say) pastes it line by line from the line with the caret, even without marking; the gaps of the lyrics keep their place. **Pasting replaces what is marked** (marked text inside a line, or marked lines). Under Windows Terminal the terminal itself pastes (it types the text in); Mousiki treats that burst of characters as one paste when a text field is open. The question *"Are you sure you want to paste multiple lines?"* comes from Windows Terminal, not from Mousiki: switch it off in its settings (*Interaction → Warn when pasting text with multiple lines*).

<img alt="The translation editor: the original lyrics on the left, the translation on the right, one line marked" src="images/translation_editor.jpg" width="510" />

| Key | What it does |
|---|---|
| `↑` / `↓` / `ENTER` | The previous / next line. `PgUp` / `PgDn`: ten lines |
| typing, `←` `→`, `HOME` `END`, `CTRL+←` `CTRL+→`, `DEL`, `BACKSPACE` | Write and move in the line, like in every text field. `CTRL+c` / `CTRL+x` / `CTRL+v` copy, cut and paste |
| `CTRL+o` | Copies the **original line** into the translation (names, "oh oh oh", lines that need no translation) |
| `SHIFT+↑` / `SHIFT+↓` | **Marks whole lines** (from the line where you began to the one with the caret; both columns are lit). While lines are marked: `CTRL+c` copies them, `CTRL+x` cuts them, `CTRL+v` pastes lines over them, `DEL` / `BACKSPACE` clears them, `CTRL+o` puts the originals in. `ESC` or any other key ends the marking |
| `CTRL+z` / `CTRL+y` | **Undoes** the last change of the translation, up to 10 steps back (a run of typed characters in a line, a deletion, a cut, a paste, a clear, the original copied are one step each; both keys do the same, as `CTRL+z` sits on the Y key of a German keyboard) |
| `CTRL+r` (or `CTRL+SHIFT+z`) | **Redo**: brings an undone change back (until something new is changed) |
| `CTRL+t` (also `CTRL+2`, which many terminals and keyboard layouts do not send; on a German keyboard `SHIFT+2`, the `"` sign, works while the language is chosen) | **Latin letters on / off**: the original column shows Japanese / Korean / Chinese text in Latin letters, as everywhere else (your own text is not changed). In a line the `"` sign is just a character, so only `CTRL+t` / `CTRL+2` work there |
| `TAB` | The language of the translation (`←` `→` or a first letter choose it; `TAB` / `ENTER` go back to the lines) |
| `CTRL+n` | **Start from scratch**: empties all lines and makes the text a new Manual Translation (asks `y` first, because what is written here is dropped) |
| `CTRL+s` | **Saves** and returns to the reader, which shows the new translation |
| `ESC` | Closes; with unsaved changes it asks `y` / any other key |

<img alt="The same song with Latin letters on (`CTRL+t`): the original column shows the Latin spelling, the text of the translation is not changed" src="images/translation_editor_latin.jpg" width="510" />

What is saved: when a translation is shown in the TRANSLATION pane, the editor starts with its text. A **machine translation** (Google, MyMemory) is never changed: your version is saved as a **new Manual Translation**. A **Manual Translation** is changed in place. Without a translation the editor starts empty. The names are *Manual Translation*, *Manual Translation 2*, *Manual Translation 3* … (a number that became free after a delete is used again) and are listed after the machine translations; the file is `<name>.<language>.manual.txt` (`manual2` …) in the `translations` folder next to the lyrics. Like every translation it belongs to the lyrics file it was written for: it is ignored when the lyrics change, and `d` / `DEL` in the TRANSLATION pane deletes it (asks first).

##### Export (`e`)

A small overlay: `←` / `→` choose, `ENTER` writes, `ESC` closes. It names the folder and the file before you press `ENTER`.

**Choices**
- *Original only*
- *Original + translation* (the translation that is shown, when one is saved)
- *Original + transliteration* (the Latin spelling of kana, Hangul and Chinese characters, when the lyrics have any)
- *Original + transliteration + translation*

**The file**
- The text file goes into an **`export`** folder inside the lyrics folder (`<music folder>/lyrics/export/`), named after the track and what it holds (`Song (translation en).txt`).
- With extra lines, each original line is followed by its transliteration and translation and a blank line; the stanza breaks stay.
- An export with the same contents replaces the earlier one.

**Kanji**
- The Latin spelling of kanji comes from the kanji reader in the background (the lines are handed to it as soon as the lyrics open).
- If it has not finished when you press `ENTER`, the overlay says how many lines are left. A second `ENTER` exports anyway; the kanji then stay as they are in those lines.

**Lyrics by file name (the way it worked before *Add manually*).** Mousiki finds lyrics for a track by name: a file called exactly like the track, with the extension `.lrc`, in the `lyrics` folder next to the track (`Music/Artist/Song.mp3` → `Music/Artist/lyrics/Song.lrc`); an `.lrc` right next to the track (`Music/Artist/Song.lrc`) is read as well. So you could always add your own lyrics by copying and renaming a file by hand. *Add manually* does that for you: it needs no renaming (any name, also `.txt`), it can take a file from any `lyrics` folder (or a path you type) for any track of the library, it keeps the lyrics that were in use as an older version, and it can be undone with `DEL`.

**Search lyrics files (`/`, on a German keyboard `SHIFT+7`; the same key as the library search, so it follows `HKeySearch`).** Opens a small **SEARCH LYRICS FILES** panel over the reader. It lists every `.lrc` / `.txt` file in the `lyrics` folders of your library: the `lyrics` folder inside each folder that holds your tracks, inside each music folder from Settings → PATHS and inside the download cache. The list is read when the panel opens. Type to filter by **file name** (every word you type has to be in the name, in any order, upper / lower case does not matter), `↑` / `↓` pick (`HOME` / `END` jump), `ENTER` shows the file in the reader, `BACKSPACE` deletes a letter, `ESC` closes the panel. A row shows the file name and, in brackets, the folder it belongs to. The chosen file is read like a track's own lyrics: plain text, centred, and `t` translates it (the translation is saved in `translations/` of that file's own lyrics folder, and found there again). It stays until you close the reader with `ESC` or `CTRL+L`; opening the reader again shows the lyrics of the playing track.

- The **Read Lyrics pane** is one line with the lyrics files of the track: the lyrics embedded in the audio file, the fetched copy in use (marked `●`) and the older copies that a refetch put aside (see *How the lyrics form works*). The line scrolls sideways when the files do not fit; `◀` / `▶` show that there are more.
- The **TRANSLATION pane** is one line with the translations saved for the chosen file, e.g. `● English (Google Translate) | English (MyMemory) | French (MyMemory)`; `●` marks the one that is shown. A file keeps **one translation per language and per service**: translating into English with MyMemory does not touch the Google translation, and translating again with the same service replaces only that service's translation. Below the pane, the border says how many there are, or that one is being fetched.
- The text below is the plain lyrics: timestamps, word timings and tags such as `[ar:…]` are removed and runs of empty lines become one. The lyrics are **centered**, with two blank rows above and below them.
- **Playing along (`p`).** While the track of the reader is the loaded one, the lyrics are drawn the way the lyrics engine draws them: the active line in the active colour, the words already sung highlighted (and the animation of Settings → Lyrics, when one is set), the Latin letters when they are on; the view scrolls along (`f` switches that off; any scrolling does too) and the translation below the active line is lit with it. The border shows the position (`playing 1:12 / 3:40`). The timing is the one of the file shown (its `[offset:]` included); lyrics without time stamps are spread over the track like in the karaoke view. A lyrics file that was opened with the search has no track to play.
- **Translating (`t`).** Use `↑` / `↓` to pick a row of the overlay and `←` / `→` to change it (a letter jumps to the next language starting with it); `ENTER` fetches, `ESC` closes (the choice is saved in `config.txt`).
  - **Service** – *Google Translate* (default): the key-less web endpoint of Google Translate. It is unofficial and rate limited; the lyrics are sent in a few large requests and a `429` ("too many requests") is retried with growing pauses. If it still answers `429`, wait a minute or pick another service. *MyMemory*: free and key-less, about 5000 characters a day per address (set the environment variable `MOUSIKI_MYMEMORY_EMAIL` to raise that); it translates line by line and is slower. (LibreTranslate was dropped: it needs a paid API key.)
  - **Translate into** – the target language (about 60 are listed). Default: English.
  - **Lyrics are in** – *Auto-detect* (default; the service finds out the language) or a language of your choice. Set it by hand when the detection was wrong, for example for short lyrics or mixed languages.
  - Python 3 and an internet connection are required (the helper is `scripts/translate_lyrics.py`). Lyrics that are already in the target language are reported as such and nothing is saved.
- **A translation takes a while** and runs in the background: opening or closing the translate overlay, choosing another file or closing Read Lyrics does **not** stop it, and it is saved when it is done (the main screen tells when Read Lyrics is closed). While it runs, pressing `ENTER` for another one shows a **warning** instead of starting it. The translation is shown in `( )` **right below the original line**.
- Translations are saved in the lyrics folder, in an extra `translations` folder: `<folder of the track>/lyrics/translations/<name>.<language>.<service>.txt` (one file per lyrics file, target language and service, for example `.en.google.txt`, `.en.mymemory.txt` and `.fr.google.txt`; files from older versions without the service in the name are still read and are replaced by the next translation of the same service). Next time they are read from there, without a connection; delete one in the TRANSLATION pane. When the lyrics are fetched again, a saved translation no longer fits and is ignored.

<img alt="Read Lyrics with a translation" src="images/lyrics_read_translate.jpg" width="510" />

*Read Lyrics with a translation shown below the lines.*

#### Karaoke overlay (`k`)

Fills the whole screen with the lyrics of the track that is playing: the line being sung sits in the middle, the words already sung are drawn in the active-word colour (Settings → COLORS → LYRICS) and the word being sung is underlined (bold in the big sizes), the lines before and after it are dimmed. Lines are centred and separated by an empty row. The track's title and artist are on the top border, the position and length (`[ 1:23 / 3:45 ]`) on the bottom border.

The karaoke picture sits on **both sides**, with four empty columns between each picture and the lyrics, so the lyrics stay centred. It is drawn in the **disk colours** (Settings → COLORS → DISK, top → bottom colour) with a colour wave that runs across it from the left to the right edge, like the radio's ON AIR sign.

**Lyrics size.** The mode keys make the lyrics bigger / smaller (`SHIFT` and `+` / `SHIFT` and `-` on a German keyboard, `'` / `;` on an English one), in steps of 1 from **1 to 5**. Only the lyrics change, the pictures stay as they are. Size 1 is normal text. From size 2 on the letters are drawn with Mousiki's own pixel font in braille dots, each step one pixel bigger (a letter is 3 x 2 cells at size 2, 6 x 4 at size 3, up to 12 x 8 at size 5); long lines wrap between words. The built-in font covers the Latin letters, digits, punctuation, the German umlauts and ß and the common accented letters. **Japanese, Chinese, Korean (and Cyrillic, Greek)** lines are drawn big too: their glyphs are taken from a font installed on your computer and drawn in the same braille dots.

These characters need more dots to stay readable, so their steps are different: a letter is 16 / 24 / 32 / 40 dots high, that is **4 / 6 / 8 / 10 rows** for the sizes 2 / 3 / 4 / 5, and a full-width character is as wide as it is high (8 / 12 / 16 / 20 columns). A line with no spaces, like a Japanese line, wraps wherever the row is full, and a line that would be taller than the screen steps down a size by itself (down to normal text if even size 2 is too tall). With only about 50 columns between the two pictures, big letters of sizes 4 and 5 would hardly fit two or three to a row, so **at sizes 4 and 5 the two pictures are left out and the lyrics take the whole width** whenever the song's lyrics contain Japanese / Chinese / Korean text. Mixed lines (Latin and Japanese) are drawn with the system font as a whole.

Mousiki looks for the font itself: Windows (Yu Gothic, Meiryo, MS Gothic, Microsoft YaHei, Malgun), macOS (Hiragino, PingFang, Apple SD Gothic) and Linux (Noto Sans CJK, Source Han Sans, WenQuanYi, Droid Sans Fallback, IPA / Takao, Unifont in the font folders; install e.g. `fonts-noto-cjk` if there is none). Bold faces are preferred, thin strokes would vanish. To use a particular font, set the environment variable `MOUSIKI_CJK_FONT` to its file (`.ttf`, `.otf` or `.ttc`). Without any such font, and for emoji, a line is shown in normal text as before. The bottom border briefly shows `[ lyrics size n / 5 ]`, and the size is saved to `config.txt` (`KaraokeLyricsSize=`) when the overlay closes. The keys are the characters `*` and `_`: on a German keyboard `SHIFT` and `+` / `SHIFT` and `-`, on an English (US / UK) keyboard `SHIFT+8` / `SHIFT` and `-`; the legend names them for your keyboard.

**Resizing.** The layout is worked out again for every frame, so it follows the terminal size: the lyrics re-wrap to the width between the pictures, the pictures are cropped evenly at the top and bottom on a short terminal, and when the lyrics would get narrower than 30 columns the pictures are left out and the lyrics take the whole width.

| Key | What it does |
|---|---|
| `ESC` or `k` | Close the overlay |
| `*` / `_` (German `SHIFT` and `+` / `SHIFT` and `-`, English `'` / `;`) | Lyrics bigger / smaller (1 - 5) |
| `p`, `n` / `b`, `#`, `←` / `→`, `+` / `-`, `x`, `m` | Work as on the main screen (play/pause, next/previous, shuffle next, seek, volume, mute, play mode) |
| `l` (`HKeyRetryLyrics`) | Opens the lyrics **re-fetch and version control** form over the karaoke screen (wrong or missing lyrics: fix the title / artist, pick another saved version); closing it returns to karaoke. |
| `a` | **Add manually**: opens Read Lyrics for the playing track with the *Add manually* overlay open straight away (see Read Lyrics). Also `CTRL+n` inside the re-fetch form. |
| `ALT+L` (macOS: `SHIFT+j`) | Opens the [lyrics timing overlay](#lyrics-timing-overlay-altl) **over the karaoke screen**, which is the easiest place to judge an offset: the big lyrics move live while you adjust it. Closing it (save or cancel) returns to karaoke, not to the main screen. |

- The overlay always uses the lyrics engine, **also when it is off on the main screen** (`.`, Settings → ANIMA/VIZ → Use Lyrics Engine): it then fetches the lyrics of the playing track itself -- and again after a track change while it is open -- without changing that setting, so the main screen keeps its visual. While they are being fetched, or when none were found, the overlay says so.
- Synced lyrics follow the timing correction of the lyrics timing overlay, which `ALT+L` (macOS: `SHIFT+j`) opens **from here as well** (see the key table above). Lyrics without timestamps are scrolled along with the song.

<img alt="Karaoke mode" src="images/karaoke_mode.jpg" width="510" />

### Video

**Video mode** (cheat sheet: VIDEO MODE and FETCH VIDEOS)

| Key | Action | What it does |
|---|---|---|
| `&` (German `SHIFT+6`; other keyboards `SHIFT+y`) | VIDEO SETTINGS overlay | Opens the **VIDEO SETTINGS overlay** (see *Video mode* below): Video Mode on / off (`VideoMode=` in `config.txt`, the key is rebindable as *Video Overlay*), Include Lyrics, Auto Video, Disk/Cover/Thumbnail, Picture Size, Effect, `[ Full Screen Video ]`, `[ Manually Couple Local Files ]`, `[ Search YT ]` and `[ Fetch Videos ]` (`ALT+v`). With the Video mode on: video files (`mp4 m4v mkv mov avi webm wmv flv mpg mpeg ogv 3gp`) are listed in the library (they play as sound; ffmpeg decodes it), `SHIFT+t` gets its fifth step *videos*, and a **video view** joins the `.` cycle right after the lyrics. See *Video mode* below. |
| `ALT+v` (macOS: `SHIFT+d`) | FETCH VIDEOS overlay | Opens the full-screen overlay that finds videos on YouTube for the songs under the cursor (see *Video mode* below). Inside the VIDEO OPTION overlay the same key switches to it for the song. |
| `SHIFT+v` | Library kind | In the playlist editor, the meta editor and the folder overlay: the library lists *audio*, *video + audio* or *video*. |

#### Video mode (`&`)

`&` (German `SHIFT+6`; other keyboards `SHIFT+y`; rebindable) switches the **Video mode** (**on by default**; `VideoMode=false` in `config.txt` or `&` turns it off). It is meant for music videos and for sound files that have a video of the same name beside them. The parts of it are described one after the other: *Library, pairing and the video view*, *The VIDEO SETTINGS overlay*, *Big video overlay*, *VIDEO OPTION* (connect a song and a video by hand) and *SEARCH YT* (quick search and download); the overlay that finds videos for many songs at once, **FETCH VIDEOS**, has a section of its own in chapter 4 (*Fetch videos overlay*), like the cover fetch overlay.

<img alt="A track with a paired video: the picture in the field with the current lyric line under it; Format shows MP3, MP4" src="images/Video_Main_UI.jpg" width="510" />

##### Library, pairing and the video view

- **Library:** video files are part of the library whether the mode is on or off, and a video file plays like any sound file: the sound comes from its audio track (queue, playlists and the lists show them by their title). A video that is **paired** with a song (same name beside it, or a link made by hand) is not listed twice: the song stands for both. A video without a song of its name is a track of its own. With the mode on, the lists show the paired videos too, and `SHIFT+t` has a fifth step, **videos**, which shows only the video files. In the meta data the type reads *video + audio*.
- **The video view:** with *When No Video Shows* set to *none*, the `.` / `,` cycle skips the video view for a track that has no video. It joins the `.` / `,` cycle at the place given by **Viz Order 1..5** (by default right after the lyrics) (and is a choice of **Lyrics/Viz Default**: `video`). The field shows the **picture of the track's video** and, under it, the **current lyric line** (in the lyrics colours; the word highlight follows the song). **Two rows under the picture are always reserved**, so the picture keeps its size from line to line: the lyric line sits on the first, the second is for the rest of the line when it has to break (longer breaks are cut). Without lyrics the two rows stay empty. For a track without any video the view shows the lyrics, as the lyrics view does.

    The top border of the **big video overlay** shows the elapsed and the total time next to the track name (`[ 01:23 / 03:45 ]`). The picture of the big video overlay (and the oscilloscope / spectrogram beside it) keeps two empty columns to the left and right of it and is scaled to fit, never cropped; its commands are two centred command rows: the first on the bottom border line of the box, the second right below it (the picture's: effect, layout, lyrics, grid; then options, the panels and close), the same at every terminal size. In the big video overlay a track without a video shows an animated film clapperboard (in the colours of the frame gradient; its arm slowly closes and opens again while the board sways a little) instead of a text; under it stands the note "No video for this track. / Fetch video via [ALT+v] or pair local video via [SHIFT+m]" (the keys as bound); in a field too small for the picture (about 50 x 29 cells needed) only the note is shown.
- **Which video belongs to a sound file:** the file itself when it is a video; else a video file with the same name in the same folder; else a video file with the same name anywhere in the library (case does not matter). A video that was connected by hand (VIDEO OPTION, or a Search YT download) comes first. A picture glued into a sound file (a cover) is not a video.
- **How it is drawn:** in a terminal with **Kitty graphics or Sixel** (Windows Terminal 1.22+, Kitty, WezTerm ...) as a real picture, kept in the video's proportions (240 colours, ordered dithering; at most 640 pixels wide, 480 with Sixel); everywhere else in **braille dots** in the VIZ colours (dimmed by the brightness of the picture).
- **Sync:** the picture follows the **sound's clock**. A jump (seek, next track) restarts the picture at the new place, the pause stops it, the picture is decoded in the background by ffmpeg only while the video view is on.
- **Resizing / fullscreen:** the picture on screen is scaled to the new size at once and the decoder follows when the size has stayed the same for a moment (no "video starting" message). A seek forward or backward keeps the last picture until the new one is decoded.
- **Library tags of videos:** a video that is paired with a track (by hand, a download, or the same name beside it) shows that track's artist, title, album and year in the lists, as long as the video has no tags of its own; it follows the pairing when it changes.
- **Format** in the metadata shows the file types: `MP4` for a video file, `MP3, MP4` for a track with a paired video (Video mode on).
- A video that is **shorter** than its track starts again from the beginning for the spare time; a video that is **longer** is simply cut off when the track ends.
- **Limits:** the picture has no sound of its own (the sound is always the track's); a very big video is scaled down by ffmpeg while it is decoded, which costs processor time like any video decoding; the Video mode does not touch the radio or the audio books.

##### The VIDEO SETTINGS overlay (`&`)

The **VIDEO SETTINGS overlay** (`&`) opens from the main screen: `↑`/`↓` choose a row, `←`/`→`/`ENTER` change it, `ESC` closes it. Every change is written to `config.txt` at once.

- *Use Video in Lyrics Field* – on / off (the same switch as **Use Video** in Settings → ANIMA/VIZ, the former *Video Mode* row of this overlay): the video view joins the `.` / `,` cycle of the lyrics field and the video files are listed. The big video overlay does not depend on it.
- *Include Lyrics* – what shows under the picture (`VideoLyrics=`, `← →` change it; also **Include Lyrics** in Settings → ANIMA/VIZ and, for one track, the individual video settings): `none` (the picture gets the whole field), `lyrics` (the current lyric line on the two reserved rows), `lyrics+transl.` (the line with its saved translation under it) or `transl.` (the translation only; a line without one shows the lyric line). The translation is shown in `( )` in the inactive lyrics colour, without highlighting of its own (the sung words are lit on the lyric line only). It uses the last row under the picture first and then grows the block upwards, so the picture gets smaller (for the whole track at once, so it does not jump from line to line); in the *framed* size the extra rows are in the picture's black box above the frame row. The translation comes from the lyrics file that was edited last (of those that have one), the one for *Translate To* first. With lyrics on, the picture sits **one row lower** (an empty row above it).
- *Auto Video* – (`VideoAuto=`, on by default) when the Video mode is turned on while a track with a video plays, and whenever a track starts: a track **with a video** shows the video view; a track without one leaves the field on the view you chose with `.` / `,` -- only when the field was on the video view, the *Lyrics/Viz Default* decides: a view (sphere, oscilloscope, spectrogram, lyrics) is shown, *last used* goes back to the view the field had before the video, and *video* stays on the video view, where *When No Video Shows* decides what the field shows.
- *Video Size* – the picture in the small field (`VideoSize=`, default `full`, also **Video Size** in Settings → ANIMA/VIZ). `regular`: the whole picture. `cropped`: **two columns are cut off each side** of the picture (the picture itself is not scaled, only trimmed). `full`: the picture **fills the field** (the space of the oscilloscope) and is cropped on every side to fit; the current lyric line is then a **small box with a black background** over the bottom of the picture (in a picture terminal the box is cut out of the picture), and *Include Lyrics* decides whether it is there. `framed`: like `full`, but **one row and two columns smaller on every side**, so an empty frame of one cell is left round the picture (the picture is not cropped more than in `full`, only its field is smaller).
- *Effect Toggle* (`VideoEffectOn=`) – next to *Effect*: puts the effect on and off at once, the choice stays (like *Use Effect* of the MilkDrop settings); also in Settings → ANIMA/VIZ.
- *Effect* – a retro look for the picture (`VideoFx=`, also **Video Effect** in Settings → ANIMA/VIZ, with a live preview), in the small field and in the big video overlay; the looks are in the table below.

**Video Effect looks**

| Effect | Look |
|---|---|
| `off` | no effect |
| `scanlines` | Dark gaps between the lines of a tube, a glow around bright spots, a slow refresh bar |
| `crt` | A tube: the picture a little soft, a glow around bright parts, mildly curved glass, a faint colour convergence error towards the edges, dark corners, the tube's own gamma and the structure of the Base Layer |
| `vhs` | Made as the tape makes it: sharp brightness with a little ringing, the colour smeared and delayed to the right, the head-switching tear at the bottom, streaks of noise and now and then a drop-out; the picture is steady -- the lines only sway by a fraction of a pixel -- and **now and then the tracking slips** for one to three seconds (in about one stretch of eight seconds in three): then the lines wobble strongly; a **band of noise rolls up the picture often** (in about three stretches of six seconds in four, and whenever the tracking slips) -- only its own lines slip and crackle |
| `glitch` | Now and then slices of the picture slip sideways with split colours; in between small particles: jumping colour-split blocks, hairline slips and coloured specks |
| `quiet glitch` | Listed right below Glitch: the same with few big hits and many more small particles |
| `pixel` | Chunky pixels in a fixed 32-colour palette, ordered dither between the colours |
| `gradient` | A wave in the visualizer's gradient colours runs over the picture from the upper left to the lower right, but only through its light parts: the shade follows the brightness, dark parts stay dark |
| `phosphor green` / `phosphor amber` | A monochrome tube in the true colour of the phosphor -- P1 green, P3 amber -- with a black that glows faintly in that colour, a beam that is wider on bright lines, a short tail behind bright parts and a two-scale glow |
| `phosphor green glow` | Listed below Phosphor Green: a long-persistence tube: halation far around bright parts, a longer tail and a faint raster noise; the picture stays square, no curved glass |
| `cga` | The four colours of CGA palette 1: black, cyan, magenta, white; every colour is mixed from two of them in an ordered pattern, as the old games did, so skin, sky and shadows keep their brightness and the picture is neither all pink nor grey: it is made a little more colourful first, and a grey mixture loses against a colour where the picture has one; the typical cyan / magenta / white / black look |
| `c64` | The 16 colours of the Commodore 64 in wide pixels, ordered dither |
| `halftone` | Newsprint: black ink dots on a 45° grid whose size follows the darkness |
| `halftone cmyk` | Four-colour printing: cyan, magenta, yellow and black dots, each ink on a grid of its own angle -- 15°, 75°, 0° and 45° -- so the grids make rosettes, the inks multiply where they overlap, on warm paper |
| `halftone cmyk high-res` | The same print with a much finer screen, about 100 lines to the picture's height instead of 38: small dots, the picture's detail stays |
| `dither b/w` | A one-bit picture of ordered Bayer dots in plain black and white, with extra contrast so dark areas get darker; an old `VideoFx=dither` reads as this one |
| `dither gradient` | Black and the visualizer gradient's wave: the light dots take the wave's colour, the dark parts stay black |
| `game boy high-res` | Four greens in a fine grid; dark parts stay dark |
| `game boy high-res gradient` | The same, but the three light shades are the gradient wave's colours in three brightnesses, the darkest shade is black |
| `game boy low-res` | The same with big blocks, like the old handheld's screen |
| `game boy low-res gradient` | The big blocks in the gradient wave's colours, like the high-res gradient |
| `game boy high-res b/w` / `game boy low-res b/w` | The same two, in four greys: black, two greys and white |
| `ega 16` | The 16 colours of old PC graphics, ordered dither |
| `film` | Grain, a soft halation around bright parts, a gate that weaves and now and then jumps, a film tone curve, scratches that stay a few frames, dust and the odd hair |
| `silent film` | The same with a sepia tone, an iris vignette, soft focus and the uneven speed of a hand-cranked camera |
| `technicolor` | The three-strip look: clean saturated primaries, rich contrast, warm highlights over cool shadows, a soft glow and the faint colour fringe of three strips that do not register perfectly |
| `neon edge` | Only the outlines, in the picture's colours, glowing on a deep black; clean lines, not blown out |
| `neon edge gradient` | The picture in grey under outlines that glow in the visualizer's gradient wave, like the gradient look |
| `interlace` | Every picture is one field, the odd or the even lines, the other field is the one before and fading: where something moves, the lines comb |
| `laserdisc` | A clean analogue picture with the signature of the composite signal: a ringing halo at sharp edges, the colour a little softer than the brightness and the dot crawl, a rainbow checker that crawls along high-contrast edges |
| `thermal` | A thermal camera: the brightness is the temperature, shown in the ironbow palette -- black, violet, red, orange, yellow, white -- at the full resolution of the picture (every pixel is a sensor pixel, the palette is smooth, with a little noise); nothing is drawn over the picture: no crosshair, no temperature scale |
| `vector` | A vector monitor like Asteroids or the Vectrex: no raster, only the edges of the picture as thin bright white-green lines with a glow on black |
| `risograph` | A two-colour print: blue and fluorescent pink ink as grainy stochastic screens, the pink drum slightly out of register, on warm paper with fibres |
| `zx spectrum` | The ZX Spectrum's 8 colours in two brightnesses with its colour clash: only two colours, ink and paper, in every 8 x 8 cell, ordered dither inside the cell |
| `amstrad cpc` | The 27 colours of the Amstrad's hardware palette in wide pixels (mode 0, 160 across), ordered dither |
| `amiga ham` | Hold-and-modify as on the Amiga: a palette of 16 colours, every pixel either takes one of them or changes one colour gun of the pixel before it, so smooth pictures look nearly true-colour and sharp edges show the typical coloured smears to the right |
| `teletext` | 40 x 24 character cells of 2 x 3 mosaic blocks, two of the eight teletext colours in every cell; before the colours are chosen, the brightness of every block is set apart from the blocks around it, so a small dark detail -- an eye, a mouth -- is not swallowed by a bright face |
| `teletext high-res` | The same with 80 x 48 characters, four times the blocks: faces that fill only a part of the picture keep their features |
| `ascii` | The picture drawn with characters chosen by their **shape**: about **98 across** in a heavy font (plain ASCII, IBM Plex Mono SemiBold), on black. The picture is first made bold (blacks crushed, colours and edges stronger), and a character stays until another fits clearly better, so it does not flicker. A soft bloom surrounds the characters |
| `ascii high-res` | `ascii` in smaller characters (about 160 across): more detail. It costs more time per frame; take `ascii` on a slow machine or a very large picture |

- `halftone cmyk` and `halftone cmyk high-res` read **Video Effect Contrast** as the strength of the print: `full` = the print as it comes off the press, `reduced` (the default) = 70 % print over the picture, `low` = 50 % -- the dots become a texture on the picture instead of replacing it.
- The effects move with the video's time, so a paused video stands still; in braille dots they are kept mild. (An old `VideoFx=blueprint` reads as `off`.)

- *Video Base Layer* (`VideoBase=`; also in Settings → ANIMA/VIZ, the VIDEO SETTINGS overlay, VIDEO OPTIONS and, per track, the individual video settings) – the structure of the screen under the tube looks (*CRT*, *VHS*, *Glitch*, *Quiet Glitch*, the three *Phosphor* looks; *Scanlines* itself keeps its lines): `scanlines` (as it always was), `aperture grille` (a Trinitron: vertical RGB stripes), `shadow mask` (fine round RGB dots in a delta pattern), `slot mask` (stripes cut by staggered slots) and `clean` (no structure, only the look's own tone; **the default**). The masks are drawn fine, about one sub-pixel per picture pixel up to 1000 pixels width. (An older `VideoBase=lcd grid` is read as `clean`: that layer is gone.) A `config.txt` written before `clean` was the default (it kept `VideoBase=scanlines`, the default of those versions, as if it had been chosen) is read as `clean` once: Mousiki then writes the file again with the marker line `VideoBaseDefault=clean`, and from then on the layer you choose, or type into the file, stays.

    In the VIDEO SETTINGS overlay, VIDEO OPTIONS, and Settings the row stands right under *Video Effect*. The structure is drawn for pictures of at least 160 pixels width (a braille picture has none), and its brightness is evened out so the picture keeps its level.

- *Video Effect Contrast* (`VideoEffectContrast=`; also in Settings → ANIMA/VIZ, the VIDEO SETTINGS overlay, VIDEO OPTIONS and, per track, the individual video settings) – how hard the blacks and whites of the **photographic looks** are: `full`, `reduced` (**the default**) and `low`. For **Halftone CMYK** and **Halftone CMYK High-Res** it is the **strength of the print** instead: `full` = 100 % print (the hard look), `reduced` = 70 % print over the picture, `low` = 50 % (subtle: the dots are a texture on the picture). The looks that can be soft are *Scanlines*, *CRT*, *VHS*, *Glitch*, *Quiet Glitch*, *Pixel*, *Gradient*, *Film*, *Silent Film*, *Interlace*, *Technicolor* and *LaserDisc*; the palette, mask and line looks (*Game Boy*, *Dither*, *CGA*, *EGA 16*, *C64*, *ZX Spectrum*, *Amstrad CPC*, *Teletext* (and *High-Res*), *Amiga HAM*, *Halftone* (the black newsprint one), *Risograph*, *ASCII*, *Vector*, *Thermal*, *Neon Edge*, the *Phosphor* looks) need their hard blacks and are **never touched**, whatever you choose.

    `reduced` lifts the blacks a little (16 of 255 levels) and lowers the whites a little (6), so the dark parts keep their detail: *Gradient* keeps a dim tint of the wave in the shadows and its midtones are lighter, *Glitch* and *Quiet Glitch* have no black holes and no pure white, and their flashes of inverted colours are softer (the negative of a dark picture is a bright slab). `low` does the same more strongly (32 and 14 levels). `full` switches the softening off completely (the deepest blacks, hard *Gradient* and *Glitch* looks). A config file from a build that had an `auto` value reads as `reduced`. The row stands right under *Video Base Layer*; the picture is made again at once, and the effect list's preview follows it.
- **The effect list:** `ENTER` on a *Video Effect* row (Settings, the VIDEO SETTINGS overlay, the VIDEO OPTIONS panel) opens the list of every effect as **one panel in the middle of the window** (centred in rows and columns, a column and a row of the window left free around it where the window allows). The menu it came from is **not drawn while the list is open** (it is back when the list closes), so nothing of it shows beside or behind the list; in Settings the box of the Settings' own preview is not drawn either. On the left two columns of names, on the right a **large preview** in the shape of a 16:9 picture, as large as the window leaves room for: up to 72 columns of half blocks (about 20 rows) and, as a real picture, up to 100 columns (about 28 rows).

    The two columns of names take about 51 columns, so a small window gets a small preview (about 40 x 11 cells at 100 x 30, 20 x 6 at 80 x 24) and below 18 columns it is left out (the names are squeezed to fit; the panel stays inside the window down to 44 x 12). The preview shows the video of the track with the highlighted effect on it -- and where the track has **no video**, the **sample video of the Settings preview** (the cat, `scripts/preview_video.mp4`, playing round and round; the test picture of colour bars only while a video is still starting or when the sample is missing).

    In a terminal without a picture protocol it is made as coloured half blocks (it works everywhere; the pixels are few, so scanline gaps show as fine banding and the mask structures of the Base Layer not at all). **On a Kitty / Sixel terminal the preview is a real picture everywhere -- in Settings too**: the whole frame of the video in its own proportions, **at the same resolution as the video everywhere else** (*Video Resolution*: 640 / 1280 / 1920 pixels across on Kitty, 480 / 720 / 960 on Sixel, or the track's own), taken from the **screen's own decoder** for the playing track (it runs with the sound; another track's video, or the cat, has a decoder for the preview), so no second copy of the video is decoded: **the video behind the list stands still** on the frame it showed when the list opened -- it is not switched off (no black field) -- and it is drawn again with the **highlighted effect**, wherever choosing that effect would change it (the track's own effect for VIDEO OPTIONS; the effect of Settings / the VIDEO overlay for a track without an effect of its own); it plays on when the list closes, with the highlighted effect worked on it, so the structure of the effect (dots, masks, characters, scanlines) shows as it does on a small video.

    It takes the first free picture slot of the screen; where the screen behind already shows two pictures (the album cover and the video next to it, the big video with the oscilloscope beside it) it takes a **third picture of its own** (Kitty image 7203; on Sixel simply one more picture) instead of falling back to half blocks of text. It is deleted when the list closes; the picture behind the list (the video, the screen's picture) is cut open exactly where the panel lies and nowhere else. The arrow keys go through the list (`↑` `↓` one entry, `←` `→` the other column), `HOME` / `END` jump, `ENTER` chooses, `ESC` leaves the effect as it was; a dot marks the effect in use. In the two per-track menus the first entry is *as in Settings*. While the list is open the Settings preview pictures are not drawn (the list has its own preview).
- *Video Contrast*, *Video Brightness*, *Video Colors*, *Video Chromatic Aberration*, *Video Dither Pattern*, *Video Gradient Saturation*, *Video Gradient Vividness*, *Video Resolution*, *Frame Rate* (*Video Frame Rate*), *Video Rounded Corners*, *Show Clap Loading* and *Video Buffer* – the same values as in Settings → VIDEO, changed here directly (`←` / `→`).
- **How the pictures reach the screen.** *Video Frame Rate* (`VideoFrameRate=25|60`, Settings → VIDEO and the VIDEO SETTINGS overlay): `25` (the default) decodes every video at 25 pictures a second, as it always was -- light on the processor and the terminal, but a 30 fps video loses every sixth picture and a 50 / 60 fps one more than half; `60` decodes at **the video's own rate, up to 60** (a 29.97 fps video at exactly 29.97, a 50 fps one at 50, faster footage at 60). Motion is smoother; the decoding, the effect and the data for the terminal rise with the rate (up to 2.4 times at 60), and the *Video Buffer* holds fewer seconds. Changing it restarts the decoder at the picture on screen. Every picture is shown **at the moment it is due**: the program wakes up for it and times it against the sound's clock taken between the sound device's steps -- so a 25 fps video shows its pictures 40 ms apart, not 33 and 50 ms in turn as on a fixed 60 Hz rhythm.

    **A slow terminal** (Sixel above all: a picture of the big video is 200-600 KB of text) does not hold up the program: the pictures go to the terminal from a writer thread, the keys, the sound and the screen's text go on meanwhile, and a new picture is only made when the terminal has taken the one before -- so the video plays at whatever rate the terminal manages, always with the newest picture, in step with the sound. What shows on the screen after a key still comes after the picture the terminal is busy with (a terminal that reads 1.5 MB a second needs up to about 0.15 s for a Sixel picture of the big video).
- `[ Full Screen Video ]` – the same as the key `v` (see *Big video overlay* below).
- `[ Delete Current Video ]` (section *This track's video*) – deletes the **video file** the playing track shows, for good, after **two questions** in extra panels over the overlay (*Delete the video?* then *Are you really sure?*; both start on *No*, `←`/`→` choose, `ENTER` confirms, `ESC` cancels). Its connections go with it; a video that several songs share says so. A track that is a video file itself is deleted in FETCH VIDEOS → VIDEO FILES.
- `[ Refetch this Video ]` – searches the playing track's video again on YouTube and, after one question, opens the **same choice list as *Quick Search/Down. YT*** (the song's own search text, the video's results): you pick the hit and `ENTER` downloads it (`ESC` leaves everything as it was). The old video stays connected until the new one has arrived (a failed download changes nothing). If the old file was **downloaded by Mousiki / yt-dlp** (it lies in the `video_down` folder or in the download list), it is **deleted afterwards** -- unless another song still uses it; a video from **your own folders is never deleted**, it is only replaced for this song. (The `r` key in FETCH VIDEOS is different: it unassigns the old video and leaves its file on the disk, to be found as *video only* in the VIDEO FILES tab.)
- *Cover Gradient Saturation* – 0–100 % in steps of 5 (default 30 %, `CoverGradientSaturation=`, also in Settings → ANIMA/VIZ → DISK / COVER OPTIONS and, for one track, in the *Cover style overlay*): how vivid the disk's gradient is on the cover looks of the music player (0 = the plain blend of the two disk colours, which fades to grey in the middle). It stands under *Disk/Cover/Thumbnail*.
- *Cover Gradient Vividness* – *as disk* (default: the value of *Disk Gradient Vividness*) or 0–150 % in steps of 5 ( `CoverVividness=`, Settings → ANIMA/VIZ → DISK / COVER OPTIONS and, for one track, in the *Cover style overlay*): lifts the dots of the disk and of the cover behind it towards the **full colours of the disk gradient** and pushes the colours away from grey (that push is strongest around the middle of the range and fades towards 100 %, where only the brightness still rises, so the saturation stays under control), so the disk can be as bright and vivid as the video or MilkDrop with a neon edge effect. It acts on the disk's **gradient colours** and the brightness of the dots only (the cover's own colours are not touched) and does **not** apply the effect to the cover. Combine it with *Cover Brightness* and a low *Cover Colors*.
- *Disk/Cover/Thumbnail* – the default for all tracks (also in Settings → ANIMA/VIZ → VIDEO); **each track can have its own** in the meta editor (*Cover Options* / *Cover Style*), and a **picture chosen for a track in *Cover Options* weighs most**: choosing it makes that track show the cover at once (no thumbnail or disk over it, whatever this setting says); *Automatic* gives the decision back to this setting. `cover`: the disk shows the track's cover as always; `thumbnail`: a **frame of the track's video** (taken about a tenth into the video, at most 30 s; the same look as the Album Cover), and a track without a video uses its **cover**, then the **disk**; `disk`: a track **with a video** shows the plain **disk**, no cover and no thumbnail (tracks without a video keep their cover); `thumbnail fallback`: the **cover** first, and a frame of the video only for a track that has **no cover** (`VideoCover=cover|thumbnail|disk|fallback`). The thumbnail choices turn **Album Cover** on and need the Video mode.
- `[ Manually Couple Local Files ]` (this connects a song and a video file by hand: VIDEO OPTION below), `[ Quick Search/Down. YT ]` and `[ General Fetch Videos Menu ]` open **VIDEO OPTION** and **SEARCH YT** (both below) and the **FETCH VIDEOS** overlay (chapter 4, *Fetch videos overlay*). The on/off rows are drawn as `[x] true` / `[ ] false` switches, the cover choice as `< cover >`, and the three buttons sit under their own heading.

<img alt="The VIDEO SETTINGS overlay (&amp;)" src="images/Video_Overlay_Menu.jpg" width="510" />

##### Big video overlay (`v`)

**Big video overlay** (`v`, rebindable as *Full Screen Video*, key `HKeyVideoFull`; also the `[ Full Screen Video ]` button of the VIDEO SETTINGS overlay; **`f` = Video only** (**Viz. only** when MilkDrop is the source): the picture -- or the MilkDrop visuals -- alone over the **whole window**, no frame, legend, title or info; the lyric line stays over the picture (`TAB` or `"` switch it off); `f` or `ESC` brings them back, it is not kept when the overlay closes): the video over the **whole screen**, in a frame like the spectrogram's full screen. The picture fits the screen in the video's proportions and the current lyric line sits as a small black box over its bottom. `↑` / `↓` change the **effect**, `TAB` cycles the **lyric line**: off → lyrics → lyrics with the **translation** under it → the **translation only** → (with several saved translations, the next one: with it, then alone) → off (this is the track's own **Use Lyrics on Video** of its individual video settings, so the small lyrics field shows exactly the same; there are no separate `VideoFullLyrics=` / `VideoFullTranslation=` settings any more; the translations are the saved ones from READ LYRICS of the lyrics file that was edited last, the one in the translate language first; the legend names the one that is shown; when the lyrics have none, the status line says so and the lyric line shows).

**Video window** (`CTRL+E`, `HKeyVideoExtraWindow`; rebindable under Settings → REFERENCE → *Video Window*): the video of the playing track in **its own window**, drawn by the graphics card at the monitor's refresh rate: no terminal picture conversion, so it runs smoothly where the terminal (Sixel in particular) cannot keep up. It shows just the video with its look (effect, colours, contrast as set for the track or in the VIDEO settings), in the proportions of the video (bars where the window is another shape); the lyrics and the layouts of the big overlay are not part of it. The picture is decoded at the width of **Video Resolution** (standard: 960 px for the window) and the look is put over it on a thread of its own, so the screen and the keys never wait for it. The terminal shows a note in the place of the video meanwhile. `F` / `F11` / double-click fullscreen, `T` always on top (on from the start; `T` switches it off, and that is kept), `ESC` or `Q` close the window (the same window as MilkDrop's and the Chladni window; needs SDL2; size and position are kept in `~/.config/mousiki/video_window.txt`). **Video Hardware Decoding** and **Processing Threads** (Settings → VIDEO) help it on a busy machine.

The translation is shown in `( )` in the inactive lyrics colour, with no highlighting of its own, `SHIFT+↑` / `SHIFT+↓` change the **layout** (`VideoLayout=`): *Video*, *Video + Osci* (an oscilloscope, XY or YT, braille or image), *Video + Spectro* (a spectrogram or waterfall), *Video + Osci + Spectro* or *Quartet* (only when the MilkDrop visuals can run here, see below). The video fills the left two thirds of the screen; the oscilloscope / spectrogram sit in one column of the full height on its right: one of them alone, or both with the oscilloscope on top and the spectrogram below it. The **Quartet** splits the screen in four: the oscilloscope top left, the MilkDrop visuals top right, the video bottom left and the spectrogram bottom right. A screen that is too small shows fewer parts.

**MilkDrop in the big overlay.** When projectM is installed (see [MilkDrop visuals](#milkdrop-visuals)), the video key (`v`) and the *Full Screen Video* button always open the big overlay on the **video** -- also when it was left on MilkDrop and when the small field shows the video (only a field that shows the MilkDrop visuals carries them over; for a track without a video the clapperboard shows, also with `f` Video only; with *Milkdrop When No Video* in Settings -> ANIMA/VIZ -> BIG VIDEO OVERLAY the overlay opens on the visuals for such a track instead, unless the track's own MilkDrop is *never*; `m` always wins) -- and `m` switches the big overlay between the **video** and the **MilkDrop visuals** (`VideoFullSource=video|milkdrop`; the title then says *MILKDROP*; it works for a track without a video too). With the visuals, `SHIFT+↑` / `SHIFT+↓` go through their own layouts (`VideoFullMilkDropLayout=`, kept apart from the video layouts). While the visuals are on the screen `↑` / `↓` change **their** effect (this track's own, the legend says *Effect: ...*; the video's effect stays untouched) and `CTRL+←` / `CTRL+→` (or `ALT+←` / `ALT+→`, for macOS, which uses the CTRL ones itself) go to the previous / next preset (the legend: `[CTRL/ALT+←→] Preset`; `,` / `.` switch the big view, see [Switching between big views](#switching-between-big-views)). The legend lists the three list overlays as one entry, `[SHIFT+K/L/F] Queue/List/Folders`:

| Layout | What the screen shows |
|---|---|
| MilkDrop | the visuals over the whole screen |
| MilkDrop + Osci | the visuals in the left two thirds, the oscilloscope in the column on the right |
| MilkDrop + Osci + Spectro | the visuals on the left, the oscilloscope above the spectrogram on the right (as *Video + Osci + Spectro*) |
| Quartet | the oscilloscope top left, the visuals top right, the video bottom left, the spectrogram bottom right |
| Video + MilkDrop | the video in the left half, the visuals in the right half |

A layout with the video shows the track's video when it has one (else what the big overlay shows for a track without a video). `:` opens the visuals overlay over the big overlay (the preset, previous / next / random / lock and the MilkDrop options) and `ESC` there goes back to it; the legend shows `[m] MilkDrop` / `[m] Video` and `[:] Visuals` only when projectM is installed. Up to three pictures are on the screen at once (video, visuals, oscilloscope image): on Kitty they are three separate images, so nothing is drawn twice. With a layout, `SHIFT+o` and `SHIFT+i` (the keys of the oscilloscope and spectrogram options) open those options over the picture; their **Mode**, **Style** (and View) rows are the layout's own choice (`VideoLayoutOsciMode=`, `VideoLayoutOsciStyle=`, `VideoLayoutSpectroStyle=`, `VideoLayoutSpectroView=`; *default* = as in the normal options, `R` resets them to default), all other rows are the shared oscilloscope / spectrogram options.

`SHIFT+g` switches **grid and scales** of the oscilloscope and the spectrogram on / off (`VideoLayoutScales=`). the Video key (`&` = SHIFT+6 on a German keyboard, else `SHIFT+y`) opens **VIDEO OPTIONS over the whole screen** (in the big overlay it is this panel, not the VIDEO SETTINGS overlay; the same key closes it): the options on the left (Include Lyrics, Video Size, Rounded Corners, Effect, Base Layer, Effect Contrast, Contrast, Brightness, Colors, Chromatic Aberration, Dither Pattern, Gradient Saturation, Resolution, the individual settings management and, for a song paired with a video, Use mp4 audio; `↑` / `↓` choose a row, `←` / `→` change it, `ENTER` on Effect opens the effect list, `d` resets it, `S` / `ESC` back to the video; the same rows as the video block of the VIDEO SETTINGS overlay) and **the video of the track on the right, as big as the window allows**, at the resolution it has everywhere, so every change -- contrast, colours, the effect -- shows at once (a window narrower than about 90 columns keeps the small panel over the picture).

`ESC` or `>` closes the big video; playback keys (seek `←` / `→`, pause ...) keep working. It opens only while the Video mode is on and the playing track has a video. **Video settings, general and individual:** VIDEO OPTIONS (the Video key in the big video overlay) and the VIDEO SETTINGS overlay (the Video key in the main screen) (which **scrolls** with the selection when the terminal is low; `SHIFT+↑` / `SHIFT+↓` move a page at a time) are **two ways to the same settings** -- the same rows (VIDEO OPTIONS has all of them except *Full Screen Video*, plus *Use mp4 audio for this song* for a paired song), the same values, the same behaviour (VIDEO OPTIONS is the one you reach without leaving the big video). **Which rows are listed depends on the track:** with the Video mode on and a playing track **without a video**, only the category **Videos for songs** is listed (*Manually Couple Local Files*, *Quick Search/Down. YT*, *General Fetch Videos Menu*) -- none of the other rows make sense without a video.

A track **with** a video lists everything else (and *Delete Current Video* / *Refetch this Video* under **This track's video**) but not the Videos for songs category. With the Video mode off, or no track playing, all rows are listed. A **▲ ...** / **▼ ...** row at the top / bottom of a scrolling overlay says there is more. With the playing track having **no individual settings**, a row changes the general setting (saved as always). While it **has** individual settings (and *Use individual settings for this track* is on), the rows show the track's values where a value that is the default one is marked `(default)`, and are **not locked**: a change is only **temporary** -- it lasts until the track is loaded again, when the individual settings come back.

The category **INDIVIDUAL TRACK SETTINGS MANAGEMENT** has: *Set current values as individual settings* (only active after a temporary change; otherwise its `[ENTER]` is drawn in the legend colours), *Reset to last track settings* (same condition: drops the temporary changes), *Reset individual values to default settings* (only when the track has individual values: removes them), *Set individual settings as default settings* (only when a value of the track differs from the default: the track's values become the default settings, written to `config.txt`; *Undo change* takes it back), *Undo change* (one change at a time) and *Use individual settings for this track* (a track without individual settings gets a copy of the default values to change from -- the way to begin; then on / off: off keeps the values and the default settings apply).

Every *Reset* row (video and MilkDrop) takes effect at once, so the picture shows it, and asks **Keep changes?**: `y` keeps, `n` or `ESC` gives the old values back. The MilkDrop block of Settings → ANIMA/VIZ is grouped like the `:` overlay (GENERAL, PICTURE, SHUFFLE / TRANSITION, GRAPHICS / PERFORMANCE).

<img alt="The big video overlay (`v`) with its layout: the video, with the oscilloscope and the spectrogram" src="images/video_big_overlay_layout.jpg" width="850" />

##### VIDEO OPTION: connect a song and a video by hand

**VIDEO OPTION** (the `[ Video Option ]` button under the cover in the **meta editor** `SHIFT+m`, or the `[ Manually Couple Local Files ]` row in the VIDEO SETTINGS overlay): connects a song and a video file by hand, e.g. `track.mp3` and `clip.mp4` that are not named alike. It is built like *Add lyrics manually*: two searchable lists, **SEARCH LOCAL SONGS** and **SEARCH LOCAL VIDEOS** (the lists below them are titled SONGS and VIDEO FILES) (all folders of the library, also while the Video mode is off), a locked-in field under each and two buttons. The song you came from is locked in already, and the video it has **now** (connected by hand, downloaded, or found by file name) is shown in the locked-in video field with its origin; `ENTER` in the song list locks a song in, `ENTER` in the video list locks the video in and, with both locked, **connects** them (or `TAB` to `[ Connect song and video ]`).

The song list holds **audio files only** (the video files are on the right); `CTRL+f` switches it between **all audio files** and **no video yet** (audio files without a video), and the songs that **have a connected video are highlighted** (and marked `[+]`). The right LOCKED IN box shows a **preview of the video**: the locked-in one, else the one the locked-in song has now (a frame of it as a picture in Kitty / Sixel terminals, a note in others). The panel is bigger than before and uses the height of the terminal. `ALT+v` (the key of the Fetch Videos overlay) switches to **FETCH VIDEOS** with the cursor on the locked-in song (else on the song under the cursor), to search YouTube for its video instead of coupling a local file, `DEL` (or the button **`[ Delete Connection (Not the Video itself) ]`** at the bottom, `TAB` to it, `ENTER`) removes the **connection** of the locked-in song, asking once (press again to confirm): a connection **and** the automatic match by file name, the song is then marked "no video" and the video file stays on the disk (do it again to give the automatic pairing back); to delete the video file itself use `[ Delete COMPLETE VIDEO FILE connected to track ]`; `CTRL+c` clears the choice (it does not quit the program here), `ESC` closes.

Nothing is converted or changed in the files: the pair is only remembered. With the Video mode on, the track plays its own sound and the video view shows the connected picture; a connection goes before the automatic match by file name. The highlighted row of the two lists and the lines of the two LOCKED IN boxes (name, current pairing, folder) scroll as a marquee when they are too long for the panel (setting Marquee).

<img alt="VIDEO OPTION: connect a song and a video by hand" src="images/Video_Option_Overlay.jpg" width="510" />

**The pairs follow the files.** They are stored in `video_links.txt` next to `config.txt` (`track<TAB>video` per line). When the meta editor renames a file, both sides of every pair that names it are updated at once (like the saved playlists), and a **video or a song that was moved or renamed outside Mousiki** is found again after a library scan when exactly one video file / song of the library has the same file name (this also works while the Video mode is off; a song's *no video* mark follows too). Two files of the same name are never guessed, and a pair whose song already has another pair is left alone. A pair is never dropped just because a file is missing (a drive that is not plugged in keeps its pairs).

**Other data kept per file follows a moved file too.** A track's own settings (cover look, individual video and MilkDrop options) and its plays in the listening history belong to the file's path. When the meta editor renames a file they move along with it; a file that was moved or renamed outside Mousiki is found again after a library scan by the same rule as the pairs (exactly one file of the library has that name; two of the same name are never guessed, and a path that still exists is never touched). The plays of the old and the new path add up in the history, and a choice already made for the new path is kept. The console log says how many were found again.

**`SHIFT+v` in the libraries**: in the library pane of the EDIT tab of the meta editor (`SHIFT+m`), in the library of the playlist editor and in the folder overlay `SHIFT+v` steps through *audio*, *video + audio* and *video* (a video that is paired with a song is listed only in the last two); the search, folder view (`f`) and the missing-tag filters keep working. `a` / `SHIFT+f` / `B` put videos on the fetch list like any file; a video that is **connected to a track** (VIDEO OPTION) first takes that track's artist, title, album and year where its own are empty (queue it again to fetch its own). Without a connected track the video is fingerprinted by its **own sound**: the fetch script cuts the audio out of the video (ffmpeg) before Chromaprint (`fpcalc`) looks at it.

**Delete COMPLETE VIDEO FILE connected to track:** the same deletion for the song you are on in **VIDEO OPTION** (the `[ Delete COMPLETE VIDEO FILE connected to track ]` button under the two search panes, `TAB` to it, `ENTER`): **two questions in their own panels** ("Delete the video?", then "Are you really sure?"), both start on *No*. It deletes the video file the locked-in song shows now; a song that has none says so, and a video file itself is deleted in the VIDEO FILES tab.

##### SEARCH YT: quick search and download

**SEARCH YT** (the `[ Quick Search/Down. YT ]` button): searches YouTube (yt-dlp) for videos of the playing song. The search field starts as the **file name** of the song (without the track number) and can be edited (`CTRL+t` **toggles** between the file name and *artist title* of the song as the search text; the field is a regular text field: caret, `SHIFT+←/→` selection, `CTRL+c` / `CTRL+x` / `CTRL+v`, `CTRL+z` undo, `HOME` / `END`); `ENTER` searches, `TAB`/`↓` go to the list. Each result shows title, channel and length, in the **RESULTS** pane (its own box under the search field) with the **thumbnail as a preview** next to the list (a real picture in Kitty / Sixel terminals, braille dots only as the fallback); `o` opens the page in the browser.

`ENTER` on a result **downloads** it (picture up to `VideoDownHeight=` pixels, 720 by default, as mp4) into the folder **`video_down`** inside the download folder (Settings → PATHS → DOWNLOAD PATH; the cache folder by default), named like the song, and connects it to the song. **The mp3:** with `CTRL+o` (shown in the panel as *mp3 too: on / off*) the **sound of the video is saved as an mp3 song** too, made with ffmpeg from the downloaded video, named like the video and placed in the **regular download folder** (so it is a song of the library), while the video stays in `video_down` inside it; the two are connected by hand, so the song shows its video. It is **on by default when no song is the target** (nothing loaded) and the Settings row *yt-dlp mp3 from mp4* is `true` (Settings → ANIMA/VIZ → VIDEO, under *Video Buffer*; `VideoMp3=`; `false` turns the automatic mp3 off, `CTRL+o` and the VIDEO FILES command still make one on request) and off when the video is meant for the playing song (the song already has its sound; the video is connected to it).

A video that was downloaded before gets only its mp3 (no second download). If the mp3 fails (no ffmpeg), the video is still there and the status line says so. The overlay can be closed while it downloads (the status line reports the end); `CTRL+c` in the overlay cancels. It needs `yt-dlp` and `ffmpeg`. Please respect the terms of the site and the rights of the artists, as with the audio download.

### Oscilloscope

| Key | Action | What it does |
|---|---|---|
| `O` (Shift+O) | Oscilloscope tuning | Opens a small overlay to change the oscilloscope **live**: style (braille / image), frame rate, music mode, afterglow, line thickness, tail, glow, Z axis, rotation, colours and more - each style (braille or image) keeps its own values. See *The oscilloscope* below. |
| `=` (German `SHIFT+0`, English the `=` key) | Oscilloscope full screen | The oscilloscope over the whole screen: the **YT** trace on the left, the **XY** figure on the right, values in the border, optional grid. `ESC` or the same key closes it. See *Oscilloscope full screen* below. |
| `)` (German `SHIFT+9`, English `SHIFT+0`) | Scope window | Opens / closes the oscilloscope in **its own window**, drawn by the graphics card at the monitor's refresh rate. See *Scope window* below. (The key is the character `)`.) Works always, also while the oscilloscope is switched off on the GENERAL tab. |

#### The oscilloscope (lyric visual)

When there are no lyrics to show (lyrics engine off, nothing found, or the fetch is still running) the lyrics area is filled by a **lyric visual**. Messages such as *fetching lyrics ...* or *No synchronized lyrics found* appear for a moment as a **small box over the bottom of the visual**, which keeps its full size (it does not shrink by a row, so a spectrogram does not jump). With Settings → ANIMA/VIZ → **Lyrics/Viz Default** (or **When No Lyrics Show**, while the lyrics view has no lyrics) set to `osci` (or after pressing `,/.` to the oscilloscope view) that visual is an **XY/YT oscilloscope** instead of the sphere or spectrogram.

**What it can do, in short:**
- **XY oscilloscope** of the music (left channel = horizontal, right = vertical), with an automatic **phase portrait** for mono tracks, a **45° mid/side view** and an automatic or (in *osci music mode*) fixed scale -- the mode for **oscilloscope music**, which then gets the decoded signal before EQ, normalization and volume. What is an XY mode oscilloscope anyway? It models the amplitudes of each of the stereo channels and is usually used to detect phase changes. Assume to plain sine waves on each channel in sync then the XY mode oscilloscope will show a diagonal line (which is the case for mono channels, at least when the setting "Mono Phase Portrait" is set of in the oscilloscope settings). If they are out of synch by 90° magnitude it will show a circle... 
- A **YT mode** next to the XY figure: the classic time-domain scope (amplitude over time, triggered), alone, **on top of the XY figure** (*XY + YT (overlap)*), **below it in a row of its own** (*XY + YT (row)*) or **next to it in a column of its own** (*XY + YT (col)*, XY left, YT right) -- overlay row *Scope mode*. A full-screen view shows both side by side (`SHIFT+0`, below).
- Two **styles**: **braille** characters in any terminal, or an **image** -- a real pixel picture with a glowing beam -- in terminals with Kitty graphics or Sixel (Windows Terminal 1.22+, WezTerm, Kitty, foot …).
- A **phosphor** look: afterglow (Decay), a bright head and a fading tail, smooth anti-aliased lines between the samples (or only the sample dots), a **Z axis** that dims the beam by speed or brightens it by level, a trace length of 128 – 1024 samples.
- **Nine colour schemes**: the VIZ gradient of the settings, palettes that follow the beam speed (a rough "pitch" colour: temperature, aurora, magma, ice, neon, spectrum …), and **classic green**: one phosphor green for the whole picture, only the brightness of the beam varies, like an old scope.
- **30 – 165 frames per second**, and all values kept separately for each style. Higher values may lag, so you might just want to keep this between 30 and 90 and switch to the window mode for your screens refresh rate...
- A separate **scope window** (`)`, German `SHIFT+9`, English `SHIFT+0`) drawn by the graphics card at the monitor's refresh rate, which draws every sample. For this the brightness of the lines were adjusted, since they used to fade strongly when the window was set to full screen. 

**How it draws.** Like a real scope in X-Y mode, the **left channel moves the beam horizontally and the right channel moves it vertically**. A track with a wide stereo image fills the area with a cloud, a pure tone with a phase shift between the channels draws an ellipse, and out-of-phase material leans the other way. The picture is drawn into the largest centred square of the lyrics area, so circles stay circles. A quiet track is boosted automatically, so it still fills the area.

**Mono tracks.** In a true XY scope a mono signal (left = right) can only draw a diagonal line (no phase shift can be detected here, so to speak). When a track is (nearly) mono, the scope therefore fades over to a *phase portrait* of the signal instead (the signal against its own rate of change), which draws loops and circles whose shape follows the sound. The switch is smooth, so a track hovering near the limit does not flicker.

**Look.** The trace is drawn with smooth, anti-aliased lines. Like the phosphor of an old oscilloscope it leaves a short **afterglow** that fades out, and the newest part of the trace is brighter than the oldest. The colour is the **VIZ** gradient (Settings → Colors → VIZ) running left to right, dimmed where the beam is weaker, so the fading trail also fades in colour.

#### Oscilloscope tuning overlay (`SHIFT+o`)

Opens a window in the middle of the screen where the look of the oscilloscope can be changed **while the music plays**. It sits clear of the lyrics area, so you can watch the scope while you adjust it. The same overlay exists in the radio (on the same key).

<img alt="The oscillator parameter overlay menu next to the oscillator itself" src="images/Playback_Main_UI_OSCI_MENU_2.jpg" width="510" />

| Key | Action |
|---|---|
| `↑` / `↓` | Select a row (wraps around) |
| `←` / `→` | Decrease / increase the selected value, or step through its choices |
| `R` | Reset the rows of the style in use to their defaults |
| `ESC` or `SHIFT+o` | Close the overlay. The values are **saved to `config.txt`** when it closes. |
| `SHIFT+i` / `SHIFT+u` | Switch straight to the **spectrogram** options / full screen, without closing this overlay first (the values are saved). |

Playback keeps running while the overlay is open, but its keys are the only ones that react until you close it. The overlay opens on every main screen. The rows are:

| Row | Choices / range | What it does |
|---|---|---|
| Scope mode | XY / YT / XY + YT (overlap) / XY + YT (row) / XY + YT (col) | Which picture the scope draws (`OsciMode=` `xy`, `yt`, `overlap`, `row` or `col`; one setting for both styles). **XY**: the beam figure described above. **YT**: the classic time-domain scope -- the signal (left and right mixed) runs from left to right, amplitude up and down, and a **trigger** (a rising zero crossing, with a small noise guard) starts every picture at the same point of the wave, so a steady tone stands still instead of crawling. The **Trace Length** row sets how many samples fit across the width (fewer = zoomed in, a few periods of a bass note; more = a longer stretch). **XY + YT (overlap)** draws the YT trace *on top of* the XY figure in the same buffer, the trace a little dimmer, with one shared afterglow and palette. **XY + YT (row)** gives each its own half of the area: the XY figure in the top half, the YT trace in the bottom half.<br><br>**XY + YT (col)** does the same side by side: the XY figure in the left half, the YT trace in the right half.<br><br>Decay, Dot threshold, Line/Vec. Interpol., Color, Glow, the style (braille / image), the frame rate and Osci music mode (fixed scale instead of automatic size) apply to every picture; Tail, Z-Axis, Rotate 45 deg and Mono Phase Portrait only shape the XY figure. The scope window (`SHIFT+9`) follows the mode too (see *Scope window*). |
| Osci style | braille / image | **braille**: the scope is drawn with Braille characters. **image**: a real pixel picture with glow, drawn by the terminal itself (see *Image style* below). |
| Frame rate | 30 / 45 / 60 / 90 / 120 / 165 fps | Kept **per style**: the braille and the image scope each have their own frame rate (and all their other values), and the one of the style in use applies. How often the screen (and the scope) is redrawn. Only the lines that changed are sent, so 120 and 165 work in a fast terminal (Windows Terminal, WezTerm, Kitty, Alacritty …) on a monitor with that refresh rate; a terminal never shows more frames than its monitor does. At 165 fps the radio's screen is about 2.3 MB/s of output and about a quarter of one CPU core; if the terminal lags behind, step down. The image style sends at most 60 pictures per second whatever the frame rate (see below). |
| Osci music mode | on / off | Kept per style (braille and image each have their own). For tracks composed so that the scope draws pictures (see *Oscilloscope music mode* below) |
| Beam | CRT / classic | Kept per style (`OsciCrtBeam=` / `OsciImageCrtBeam=`), with and without Osci music mode. **CRT** (default of the image style): every sample is drawn once and adds light by the time the beam spends on a spot -- in music mode clean figures without jump lines, with ordinary music a glowing core where the beam lingers and faint fast strokes around it. **classic** (default of the braille style): the look from before -- the newest *Trace Length* samples with the *Tail* fade, max-blended, straight lines between the samples; busier, with the jumps between shapes drawn as lines. The scope window follows it. |
| Dwell brightness | on / off | Only shown with the CRT beam (with or without music mode), kept per style (`OsciDwellBrightness=`, on by default). **on**: the beam's light follows the time it spends on a spot -- slow strokes bright, the fast jumps between shapes nearly invisible. **off**: every stroke is equally bright, so the jump lines (often a frame around the edges of the picture) show again, while the rest of the CRT beam (every sample once, soft trails) stays. Also in the scope window. |
| Low-rate blanking | on / off | Only shown in Osci music mode with the CRT beam, kept per style (`OsciLowRateBlanking=`, on by default). For files below 96 kHz (44.1 / 48 kHz): moves faster than any stroke are faded out as jumps between shapes. Files at 96 kHz and above are never touched. Also in the scope window. |
| Rough mode | on / off | Only shown without Osci music mode, kept per style (`OsciRoughMode=` / `OsciImageRoughMode=`; on by default for braille, off for image). The automatic size follows the *previous* picture's loudest point only (the look of Mousiki 2.x): when a beat suddenly gets louder, the new picture is too big and the beam is clamped to the edges, so it runs along the border of the square for a moment -- the rougher, livelier look of the old scope (the overlay shows *on (edge clipping)*). Off, the picture's own loudest point counts at once and nothing is clipped. Best seen with the classic beam (the CRT beam dims the clipped stretches). |
| Image protocol | auto / kitty / sixel / off | Image style only: which terminal graphics protocol is used. |
| Image resolution | third / half / full | Image style only: the picture is drawn at a third, half or the full resolution of the screen area and enlarged on the way to the terminal. Lower = much less work and data per picture (half: about a quarter of the drawing work and half the Sixel data) and a smoother scope at high frame rates; the beam gets softer and a little wider. Default `half`. |
| Image detail | normal / high | Image style only (`OsciImageDetail=`): the widest picture that is drawn. **normal** = up to 560 pixels across (640 per picture in the big overlay), **high** = up to 1024 (1280): thinner, sharper lines and finer small figures, best together with *Image resolution* full. High means up to about three times the pixels per picture -- easy for Kitty, but with Sixel (Windows Terminal) lower the frame rate if the picture stutters. |
| Decay | 0.00 – 0.99 | The **afterglow**. Each frame the picture is dimmed by this factor, so higher values leave longer trails. `0.00` shows only the current trace. Values near `0.99` smear for a long time. |
| Dot threshold | 0.01 – 1.00 | Braille style only. How bright a point must be before it is drawn. **Lower** values give a thicker, softer line with a long fade. **Higher** values give a thin, sharp core, but fast parts of the trace can break into gaps. |
| Tail | 0.00 – 1.00 | The brightness of the **oldest** part of the trace compared with the newest (`1.00`). Low values give a comet with a bright head and a fading tail, `1.00` makes the trace uniformly bright. |
| Glow | 0.00 – 1.00 (step 0.05) | Image style only: how strongly the line glows. |
| Line/Vec. Interpol. | on / off | Connects the sample points with smooth lines. |
| Z-Axis (XYZ Mode) | on / off | Lets the beam brightness follow a third signal, like a real XYZ scope. |
| Z Depth | 0.00 – 1.00 (step 0.05) | How strongly the Z signal dims the beam. |
| Z Source | speed / level | `speed`: the faster the beam moves, the dimmer it gets (like a CRT). `level`: the further from the centre, the brighter. |
| Trace Length | 128 – 1024 samples (step 128), then 2048 / 4096 / 8192 | How much of the signal is drawn at once. In the YT picture it is the time span (1024 samples = 21 ms at 48 kHz, 8192 = 170 ms); in the XY picture, how much of the recent path is drawn. Longer traces take more time to draw. |
| Rotate 45 deg (M/S) | on / off | Rotates the picture by 45°, so mid/side (mono/stereo difference) lies on the axes. |
| Mono Phase Portrait | on / off | Fades a (nearly) mono signal over to a *phase portrait* (see *The oscilloscope*). Off draws the plain diagonal line. |
| Color | gradient, settings, temperature, aurora, magma, ice, neon, spectrum, classic green | `gradient` uses the VIZ colours of **Settings → COLORS**. The palettes in the middle follow the beam speed. **classic green** is a single phosphor green (`Palette=green` in the config files) with the brightness of the beam as the only variation -- the look of an old analog scope. |

##### Oscilloscope music mode

For **oscilloscope music**: tracks composed so that the scope draws pictures, e.g. Jerobeam Fenderson's. Kept per style (braille and image each have their own).

**What changes**
- The scopes get the **decoded signal itself**, before the equalizer, normalization, limiter, volume and the mono fold. What you hear does not change.
- The picture keeps a **fixed scale** (full level = the edge) instead of adjusting its size to the loudness. The mono phase portrait is off.
- The scope window (which follows the *image* style's setting) also smooths more between the samples and draws a finer beam (see *Scope window*).

**The CRT look (Beam: CRT)**
- **Every sample since the last picture** is drawn exactly once. A figure is never cut to Trace Length and broken into dots, and the curve between the samples is smoothed.
- The beam **adds its light** to the phosphor in proportion to the time it spends on a spot: slow strokes and corners are bright, the fast jumps between shapes nearly vanish (so Line/Vec. Interpol. adds no extra lines). Parts that stand still stay crisp; moving parts leave a soft trail.
- The afterglow fades per sample, not per frame. The picture is equally bright at any frame rate, and parts that stand still are equally bright at any Decay (Decay only sets how long a moving figure trails).
- Files **below 96 kHz** (44.1 / 48 kHz) round the jumps between shapes off over a few samples. With *Low-rate blanking* on (the default), moves faster than any stroke are faded out as jumps. The small wiggles a 48 kHz file has along sharp corners are part of the file and stay.
- Set **Beam** to **classic** for the look from before (the newest Trace Length samples, max-blended, with the occasional line around the edges). The braille style starts with *classic*.

**Tips**
- For the look of osci-render, set **Decay to about 0.10** in this mode, **Image resolution to full** and, if the terminal keeps up, **Image detail to high**.
- Play lossless files (FLAC / WAV) for the full effect: MP3, AAC, Opus and internet radio round off corners and blur lines.


**Each style keeps its own values.** The braille and the image style have separate sets of every row -- Frame rate, Osci music mode, Decay, Tail, Glow and all the others (Image protocol and Image resolution exist only for the image style) - so switching the style does not lose your tuning; `R` resets only the style in use (its frame rate stays). Decay, threshold and tail move in steps of 0.01 (tail 0.02).

Two starting points for the braille style: for a crisp, "real oscilloscope" look try Decay `0.65`, Dot threshold `0.35`, Tail `0.60`. For a glowing, dreamy look try `0.90`, `0.20`, `0.25`.

**Image style.** The terminal draws the picture itself, via the **Kitty graphics protocol** (Kitty, WezTerm, Ghostty, Konsole …) or **Sixel** (Windows Terminal 1.22+, foot, xterm …). Without either, the braille scope stays. `MOUSIKI_GFX=kitty|sixel|off` forces a protocol and `MOUSIKI_CELLPX=10x20` sets the cell size (otherwise it is asked from the terminal). In Windows Terminal a smaller Sixel picture is stretched vertically through the Sixel pixel aspect ratio (see below); `MOUSIKI_SIXEL_ASPECT=1` uses that in another terminal too (only useful where the terminal honours the aspect ratio). The scope sends at most as many pictures per second as the **Frame rate**, and never more than 60 with Kitty, 60 with Sixel at `half` / `third` resolution and 30 with Sixel at `full`. A picture is only sent when there is a new one: the text around it is drawn without touching the picture's cells. With Sixel, a smaller picture is enlarged by repeating its pixels (in Windows Terminal the rows through the Sixel pixel aspect ratio, so they are not sent twice); Kitty terminals scale the picture themselves. If the scope stutters, lower **Image resolution** or **Frame rate** first. 

**In radio mode** the overlay is the same, with the radio's own values in `radio_config.txt`, and the environment variables are the same `MOUSIKI_GFX` and `MOUSIKI_CELLPX` (the older names `MOUSIKI_RADIO_GFX` / `MOUSIKI_RADIO_CELLPX` still work; see [What the radio shares with the player](#what-the-radio-shares-with-the-player)).

<img alt="Oscillator overlay ASCII-Braille oscillator" src="images/Playback_Main_UI_OSCI_MENU.jpg" width="510" />

<img alt="Oscillator overlay image oscillator" src="images/Playback_Main_UI_OSCI_MENU_2.jpg" width="510" />

#### Oscilloscope full screen (`SHIFT+0`)

The oscilloscope over the whole screen, like the spectrogram's full screen (`SHIFT+u`), but with **both pictures at once**: the **YT** trace (amplitude over time) on the **left**, the **XY** figure (left channel horizontal, right channel vertical) on the **right**. Each has its own phosphor buffer, so both keep their own afterglow, but they show the same audio. The key is the character `=`: **`SHIFT+0` on a German keyboard** (on an English one the `=` key itself; `SHIFT+0` there types `)`, the scope window). It is a normal key binding (`HKeyScopeBig` in the player, `ScopeBig` in the radio), so it can be changed on the REFERENCE tab. 

- **Layout.** The two pictures are **boxes of the same size** that look square on screen (a character cell is about twice as high as wide, so a box has twice as many columns as rows): the horizontal grid lines of YT and XY are on the same screen rows. When the terminal is resized the boxes shrink or grow but keep their shape and stay in the middle; what is left over is empty margin. The title is the track (radio: station and song). The name of each picture is centred above its box, kept short so it never reaches into the other picture's field (*samp.*, *horiz.*, *vert.*; when the terminal is narrow the least important parts drop out first): the YT time span in the chosen unit, and what the XY axes are (left / right channel, or side / mid with *Rotate 45 deg*), plus the measurements picked in `SHIFT+p`. The key legend has two centred lines: the last row of the overlay (`LEFT` / `RIGHT` image ↔ braille, `UP` / `DOWN` oscilloscope music mode on / off, `SHIFT+a` grid, `SHIFT+v` values) and the bottom border (`SHIFT+o` options, `=` / `ESC` close, `SHIFT+c` color, `SHIFT+p` metrics); on a narrow terminal the lines get shorter. `LEFT` / `RIGHT` and `UP` / `DOWN` change the same **Style** and **Osci music mode** values as the `SHIFT+o` overlay.
- **Look.** The overlay follows the **Osci style** of the `SHIFT+o` overlay and uses that style's own values (braille: Decay, Dot threshold, Trace Length, Line/Vec. Interpol., Color, Osci music mode ...; image: the glow, palette ... of the image style). With **braille** both pictures are drawn in braille dots. With **image** on a terminal that speaks the **Kitty graphics protocol** or **Sixel** (see *Image style* above) both pictures are real **pixel images**: smooth beams with glow, the grid, frame and axes as thin pixel lines under the beam (so they are not made of dotted characters), the axis values and names as text around them. Image resolution, Image protocol and the frame rate rule apply as in the main screen (the two pictures count double for Sixel, so lower *Image resolution* first if it stutters). The small windows (`SHIFT+o`, `SHIFT+c`, `SHIFT+p`) cut a hole into the pictures where they cover them. Without Kitty / Sixel the overlay draws braille, whatever *Osci style* says. *Scope mode* does not matter here: the two pictures are always YT and XY.
- **`SHIFT+o`** opens the oscilloscope options on top of it, so the look can be tuned while watching both pictures. `ESC` closes the options first, the overlay with the next `ESC` (or the overlay key again).
- **`SHIFT+a`** turns the **axes / grid** on or off (`ScopeGrid=` in the config files; **on by default**). Both pictures are drawn as a **box with a solid frame** (straight lines on all four sides at +-100 %): YT gets a solid zero line, dotted lines at every amplitude division and every time division; XY gets the two axes through the centre and dotted lines at every division. The number of divisions is set in `SHIFT+p`. The grid only shows where the trace is not, so it never changes how the trace looks.
- **`SHIFT+v`** adds the **axis values** (`ScopeValues=`, **on by default**, works with or without the grid): a column on the left of each box with the vertical axis (`+100%` ... `0` ... `-100%`, one value per division), and a row below it with the horizontal axis -- **milliseconds** under YT (0 to the full time span), **percent** under XY (-100 to +100). The values are not an AM modulation depth: they are **percent of the picture's scale**. With the automatic size (the default) 100 % is the loudest part of the signal, with *Osci music mode* it is full scale (what the converter can output). Each picture says it in a line below its box. The boxes become a little smaller to make room for the values. They use the grid colour.
- **`SHIFT+c`** opens a **small window** for the **grid colour**: type a number from **0 to 255** (the 256-colour palette; the window shows a swatch of the colour), `ENTER` accepts, `ESC` cancels, an empty value goes back to the default, which is **the colour of inactive list elements** (the list text colour of your colour scheme). It is saved as `ScopeGridColor=`.
- **`SHIFT+p`** opens a **small window for the grid metrics**, separately for the YT and the XY picture (`UP/DOWN` select a row, `LEFT/RIGHT` change it, `R` resets everything, `SHIFT+p` or `ESC` close; every change is saved at once):

  | Picture | Row | Choices |
  |---|---|---|
  | YT | Time unit | **milliseconds** (default), **samples**, **divisions** (the name then shows *ms/div*) |
  | YT | Time divisions | 4, **8**, 10, 16 (vertical grid lines) |
  | YT | Value divisions | 2, **4**, 8, 10 (horizontal grid lines) |
  | YT | Info | off, **RMS level** (the average loudness), **peak hold** (the highest peak of the last two seconds), or **both** (default) -- in dB, shown in the picture's name |
  | XY | Divisions | 2, **4**, 8, 10 (grid lines per axis) |
  | XY | Info | off, **correlation** (`corr`, +1 = both channels identical / mono, 0 = unrelated, -1 = opposite phase), **balance** (`bal`, which channel is louder, e.g. `L+2 dB`), or **both** (default) |

  **The axis values are always percent** of the picture, and each picture says so in a line below its box: *100% = loudest part* (the picture is scaled automatically so the loudest part of the signal fills the box) or, with *Osci music mode*, *100% = full scale*. They never change while the music plays, only when the grid settings change. 

  **The readouts are made to be read, not to flicker:** The numbers would be hard to watch otherwise, so RMS level, correlation and balance are averages over about a second, the peak is held for two seconds, and what is shown is refreshed only twice a second and rounded (whole dB, correlation to 0.1). Levels are in dBFS: 0 dB is the loudest a file can be (a full-scale sine has an RMS of -3 dB), typical music sits at about -20 to -10 dB RMS with peaks around -3 dB; `-- dB` means silence. They do not depend on the automatic size of the picture. Correlation tells how mono the sound is (values near +1 mean the picture is a thin diagonal in XY; near 0 a wide cloud; negative values are a mono-compatibility warning), balance whether the sound is leaning to one side. Config: `ScopeYtTimeUnit`, `ScopeYtTimeDiv`, `ScopeYtValueDiv`, `ScopeYtInfo` (`off|rms|peak|both`), `ScopeXyDiv`, `ScopeXyInfo` (`off|corr|balance|both`).
- The usual playback keys keep working. `SHIFT+u` (the spectrogram's full screen) replaces this overlay, and the other way round.

<img alt="Big oscilloscope overlay" src="images/Playback_Main_UI_OSCI_BIG_OVERLAY.jpg" width="510" />

*The big oscilloscope overlay with YT and XY pictures.*

#### Scope window (`)`: German `SHIFT+9`, English `SHIFT+0`)

The key that types `)` opens the oscilloscope in **its own window** next to the terminal (again: closes it). It is drawn by the graphics card, like an analog scope: **every sample** that is played is drawn once as a soft beam, the phosphor keeps an afterglow, dense parts of the trace glow brighter and a bloom lies around the beam. It runs at the refresh rate of your monitor (60, 120, 144 Hz …), independent of the terminal and of **Frame rate**. Integrated graphics are plenty; a dedicated graphics card is not needed! Above limitations had to do with KiTTY and sixel, are not a nowadays common hardware limitation...

<img alt="Extra oscilloscope window for high FPS" src="images/Scope_window.jpg" width="510" />

| Key (in the window) | Action |
|---|---|
| `F`, `F11` or double-click | Fullscreen on / off |
| `T` | Always on top on / off |
| `ESC`, `Q` or the key of `)` (`9` on a German, `0` on an English keyboard, with or without `SHIFT`) | Close the window (the `)` key in the terminal does the same) |

- **The window follows the style of the `SHIFT+o` overlay.** With **Osci style = image** it is the smooth analog scope described above and uses the values of the *image* style: Decay (afterglow), Glow (bloom), Color palette, Z-Axis / Z Depth / Z Source, Rotate 45 deg, Mono Phase Portrait and Line/Vec. Interpol. (off = sample dots). Trace Length and Tail have no meaning there, because the window draws every sample exactly once. All scope modes (XY, YT, overlap, row, col) are drawn at the **full resolution of the window** as one smooth picture. They get their own brightness lift (`kImageBrightness` in `scope_window_app.cpp`, next to `kBeamAddLight`; higher = brighter), since otherwise lines used to fade away in full screen mode.
- **The scope mode follows too.** With *Scope mode* set to YT, *XY + YT (overlap)*, *XY + YT (row)* or *XY + YT (col)* in the `SHIFT+o` overlay the window draws that picture over its whole width (YT is a wide picture), in the dot style: in the *image* style the dots are simply finer and touch each other, because the smooth GPU beam only knows the XY figure -- so there the glow is missing in these four modes.
- **Braille style in the window.** With **Osci style = braille** the window shows the *braille* scope instead: the same dot grid as in the terminal (2 × 4 dots per cell, the same afterglow, brightness steps and colours), but every lit dot is a square on the screen -- so the braille look can be seen as large as the window, or the whole screen in fullscreen, goes. It uses the braille style's own values from the overlay: Decay, Dot threshold, Tail, Trace Length, Line/Vec. Interpol., Z-Axis, rotation, mono phase portrait, Color and Osci music mode. Changing the style in the overlay switches the open window at once. (The overlay itself is opened in the terminal; the window has no menu of its own.)
- **Smooth curves:** the window interpolates between the samples (Lanczos, to about 192 000 points per second, 384 000 in *Osci music mode*), like the output filter in front of a real scope, so fast strokes become curves and not small polygons. With **Line/Vec. Interpol.** off it draws only the real samples as dots.
- **Osci music mode** (`SHIFT+o`): the unprocessed signal, a fixed scale, no phase portrait, the finer beam and the stronger smoothing above, and - as in the terminal - the beam's light follows the time it spends on a spot, so the fast jumps between shapes nearly vanish and slow strokes stay bright: for oscilloscope music the figures come out as sharp as the file allows. Decay about 0.10 gives the look of osci-render.
- **Brightness** adjusts itself: a tone that retraces the same figure all the time would otherwise burn white, quiet sparse music would be faint.
- **Title**: the playing track (radio: station and song).
- The window remembers its position, size, fullscreen and always-on-top in `~/.config/mousiki/scope_window.txt` (on Windows `%USERPROFILE%\.config\mousiki\`). It stays open when you switch between player and radio and closes with Mousiki.
- **Needs SDL2** (2.0.18 or newer, zlib licence), which Mousiki loads when the window opens; nothing else in Mousiki needs it. The Windows installer and portable zip include `SDL2.dll`, and `setup.ps1` puts it next to `mousiki.exe` when you build yourself (or download `SDL2-<version>-win32-x64.zip` from [github.com/libsdl-org/SDL/releases](https://github.com/libsdl-org/SDL/releases) and copy `SDL2.dll` there). On Linux / macOS the system's SDL2 is used: the `.deb` recommends `libsdl2-2.0-0`, `setup.sh` installs it (`libsdl2-2.0-0`, `SDL2`, `sdl2`, `brew install sdl2`), and for the portable zips install it yourself (Ubuntu: `sudo apt install libsdl2-2.0-0`, macOS: `brew install sdl2`). Without it, the window keys (`)` / `(`) say what is missing.
- The window is a second copy of Mousiki (`mousiki --scope-window`) that gets the audio through a pipe. A graphics driver problem can therefore only close the window, never the player, and dragging the window never stalls the music or the terminal. If the window cannot start, the status line shows why (the reason is also in `~/.cache/mousiki/scope_window_error.txt`). See status/log overlay via `t` to look at status messages.

#### Creator overlay (`^`)

The creator has two modes, chosen in the first row (**Creator mode**): **Text to sound** and **Microphone**.

<img alt="Creator overlay" src="images/creator_overlay.jpg" width="510" />

##### Mode: Text to sound

The creator **makes music out of a text**. It renders a WAV file, saves it, plays it and shows it in a full-screen preview. Two kinds of sound are possible:

- **Oscilloscope (XY)** – *oscilloscope music*. The left channel is the horizontal and the right channel the vertical position of a beam; the outlines of your text are drawn again and again, 30 to 120 times a second (that is also the hum you hear). The preview shows it at once.
- **Spectrogram** – the text **is** the spectrogram: time runs from left to right, pitch from bottom to top and brightness is loudness. To make this always sound pleasant, only the notes of a **musical scale** are played (pentatonic minor by default, so every combination sounds harmonious), at most 12 notes sound at once, notes glide softly into each other and a light reverb joins them. *Exact* plays every pitch instead (more like the text, less like music).

| Row | What it does |
| :--- | :--- |
| **Text** | The field. Typing, caret, selection and clipboard work as everywhere. `\|` starts a new line. Text is drawn with Mousiki's pixel font (Latin letters) or an installed font (Japanese, Cyrillic …). `ENTER` moves on. The small braille picture under the rows shows what will be used. |
| **Sound** | Oscilloscope (XY) or Spectrogram. |
| **Length** | 5, 10, 20, 30 or 60 seconds. |
| **Invert** | **Auto**, **On** or **Off**. *On* makes the background loud instead of the letters. |
| Oscilloscope rows | **Frame rate** (30 / 60 / 90 / 120 per second), **Motion** (None, Spin, Tumble, Pulse – the text moves while it plays) and **Detail** (Low, Medium, High: how exactly the outline is followed). |
| Spectrogram rows | **Scale** (pentatonic minor / major, major, minor, whole tone, chromatic, exact), **Octaves** (3 to 6, from the low C2 upwards) and **Reverb** (Off, Light, Hall). |
| **Scope grid** | On / Off: the grid of the oscilloscope preview (only for *Oscilloscope*; `G` switches it in the preview too). |
| **Create, save and preview** | Renders and saves the WAV, plays it and opens the preview. |
| **Created files...** | Lists the files made so far (newest first). `ENTER` plays the picked file and opens its preview; `ESC` goes back. This is the only place where the created files can be played. |

Keys: `↑` / `↓` or `TAB` pick a row, `←` / `→` or `ENTER` change a value, `ENTER` on *Create* creates, `ESC` closes (`^` again closes it too, except while you type in the text field). **`SPACE` does nothing in this overlay** (it only types a space inside the text field), so a stray space, e.g. from a dead key on a German keyboard, can never create a file.

- **The preview:** after *Create* (or after opening a file from *Created files...*) a full-screen **preview** opens and the file plays in a loop. For *Oscilloscope* it shows the XY scope in oscilloscope-music mode (as a real picture on terminals with Kitty graphics / Sixel, else in braille); for *Spectrogram* it shows the spectrogram, with a line that sweeps across it. The preview has **its own settings**: it neither uses nor changes what you set with `SHIFT+o` and `SHIFT+i`. It loops until you stop it: `ESC` closes the preview and takes you back to the creator overlay (a second `ESC` closes that); the song that was playing before comes back (from its start; if nothing was playing, playback just stops), `SPACE` pauses.

<img alt="Creator preview: text as oscilloscope music on the XY scope" src="images/text_to_osci.jpg" width="510" />

<img alt="Creator preview: text as spectrogram sound" src="images/text_to_spectro.jpg" width="510" />

- The file is saved as `<your first music folder>/creator/<name>_scope.wav` or `…_spectrogram.wav` (`~/Music/creator` when no music folder is set; an existing name gets a number). The folder is marked with a small file (`.mousiki-creator`), so **its files are not part of your library**: they do not show up in the file list, the search or the queue, and you listen to them only through *Created files...* in this overlay (they are ordinary WAV files, so you can still copy or share them from the folder).
- **Tips for the scope:** short words, or several short lines with `|`, give big letters. Many small details make the beam slow, so the picture flickers; *Detail: Low* or a bigger frame rate helps.
- **Tips for the spectrogram:** the text becomes a melody-like pattern; short words are most readable in the preview.
- Rendering runs while the overlay waits and takes a moment for long clips (at most a few seconds).
- In the radio the creator is not available; the player plays the files like any other file (they are in your library).
- The key is `HKeyCreator` in `config.txt` (default `^`).

##### Mode: Microphone

Shows your **microphone live** in the big preview and records it on request (also the groundwork for a karaoke mode with singing scores).

| Row | What it does |
| :--- | :--- |
| **Live view** | **Spectrogram** (default), **Oscilloscope (XY)** (left against right channel) or **Oscilloscope (YT)** (the wave over time). |
| **Scope grid** | On / Off (both oscilloscope views). |
| **Start the microphone preview** | Opens the big preview. A song that is playing stops (the microphone would hear it) and comes back when you close the preview. |
| **Created files...** | As above; recordings are listed here, too. |

In the preview: `ENTER` starts a **recording** (the title shows `REC m:ss`) and stops and saves it (`mic_YYYYMMDD_HHMMSS.wav` in the creator folder, at most 5 minutes); `V` changes the view, `G` the grid, `ESC` closes the preview and returns to the overlay (a running recording is saved). Recordings are played from *Created files...* like everything else the creator makes. A microphone with one channel shows the same signal left and right, so *XY* draws a diagonal line; *YT* and the spectrogram are the useful views then. If no microphone can be opened (or the system refuses access), the overlay says so; on macOS and Windows you may have to allow microphone access for your terminal.

### MilkDrop visuals

**MilkDrop** is the visualizer of the old Winamp player; **projectM** is its open-source rebuild, and Mousiki draws its presets -- thousands of them, the original MilkDrop ones included -- in the visualization field of the music player and the audio book player, in the radio's scope block and in the big video overlay. The same key opens their overlay in all three modes: `:` (if you already used `:` for something else before the visuals came, the visuals overlay has no key: the legends then say *no key: Settings > REFERENCE*; give *HKeyVisualsMenu* one there). projectM is **not part of Mousiki** (it is LGPL-2.1): Mousiki looks for it when the visuals are first asked for and, without it, simply leaves the view out. **Linux, Windows and macOS** (Linux draws offscreen through EGL, Windows through the graphics driver's OpenGL on a hidden window, macOS through CGL, an offscreen OpenGL context of the system; the macOS drawing is new and has so far only been compiled, not run on a Mac).

**Windows.** The **installer** and the **portable zip** bring everything: projectM (`projectM-4.dll`, `projectM-4-playlist.dll` next to `mousiki.exe`) and, in the `milkdrop` folder next to it, the *Cream of the Crop* presets -- 9 795 presets curated and sorted by **ISOSCELES**, projectM's default preset pack -- and the MilkDrop texture pack (`milkdrop\README.txt` says where each comes from). **`setup.ps1`** does the same after building Mousiki: it builds projectM from its source with the same CMake and compiler (a few minutes, once; about 80 MB of downloads) and puts it and the presets next to `mousiki.exe`; a later run skips the step while it is up to date, `-SkipMilkDrop` leaves it out. projectM's build output goes to `build\milkdrop\build.log` and is shown only when something fails.

Both use `tools\milkdrop-windows.ps1`, which can also be run on its own (`pwsh -File tools\milkdrop-windows.ps1 -Dest <the folder of mousiki.exe>`). Every download is pinned to one commit of its repository and checked file by file (SHA-256); a mismatch stops before anything is built or installed. projectM is built from a commit of its main branch, because the 4.1 releases cannot draw offscreen the way Mousiki needs (that comes with 4.2). Mousiki looks for presets in `milkdrop\presets` next to `mousiki.exe`, then in `%LOCALAPPDATA%\projectM\presets` and `%APPDATA%\projectM\presets` (or the folder of `MilkDropPresets=` in `config.txt`), and for textures in a `textures` folder next to it. It needs a graphics driver with OpenGL 3.3 (any from the last ten years; not over some remote desktops).

**Linux and macOS -- the installers.** `setup.sh` builds projectM from its source (the same four pinned downloads, checked file by file with SHA-256, as on Windows; a few minutes, once) and installs it with the presets and textures under `~/.local` (`lib` and `share/projectM`); `--skip-milkdrop` leaves the step out. The step installs the OpenGL development files it needs through the package manager (Homebrew on macOS) unless `--skip-deps` is given. The same script can be run alone: `tools/milkdrop-unix.sh` (`--exe-dir <folder>` puts everything next to the program instead of under `~/.local`, `--force` builds again, `--archs "arm64 x86_64"` makes a macOS universal build). The **Linux packages** (`.deb`, the tarball) and the **macOS archives** bring projectM and the presets next to `mousiki` (`milkdrop/` and the libraries); Mousiki looks there first, then in `~/.local`, `/opt/homebrew` and `/usr/local`. The AUR package does not bundle them: run `tools/milkdrop-unix.sh` once.

**Linux -- what is needed** (once):

1. **projectM 4.2** with its playlist library. The 4.1 releases (most distribution packages today) lack the two functions Mousiki draws offscreen with (`projectm_create_with_opengl_load_proc`, `projectm_opengl_render_frame_fbo`; the overlay then says *this projectM is too old*), so until 4.2 is released build it from source:
   ```sh
   git clone --recurse-submodules https://github.com/projectM-visualizer/projectm.git
   cmake -S projectm -B projectm/build -DCMAKE_BUILD_TYPE=Release -DENABLE_PLAYLIST=ON
   cmake --build projectm/build -j && sudo cmake --install projectm/build && sudo ldconfig
   ```
   (It needs a C++ compiler, CMake and the OpenGL / EGL development files, e.g. `libgl-dev libegl-dev` on Debian / Ubuntu.)
2. **Presets** (`.milk` files), e.g. the *Cream of the Crop* pack (about 10 000 presets) and the texture pack:
   ```sh
   mkdir -p ~/.local/share/projectM
   git clone --depth 1 https://github.com/projectM-visualizer/presets-cream-of-the-crop.git ~/.local/share/projectM/presets
   git clone --depth 1 https://github.com/projectM-visualizer/presets-milkdrop-texture-pack.git ~/.local/share/projectM/textures
   ```
   Mousiki looks in `~/.local/share/projectM/presets`, `/usr/local/share/projectM/presets` and `/usr/share/projectM/presets` (or the folder of `MilkDropPresets=` in `config.txt`), and for textures in a `textures` folder next to it.

**Using it:** `.` / `,` reach the **MilkDrop view** (the last of the cycle by default, see *Viz Order*). It fills the field like the full-field video; the sound comes straight from Mousiki's audio output (no recording device), so the picture follows exactly what you hear, with or without a picture terminal (Kitty / Sixel draw it as a picture, other terminals as coloured braille dots). For a few seconds after a preset changed its name shows in a small box at the bottom (*Show Preset Name*). With *Auto Video* on, a track that has a video takes the field for the video and gives it back afterwards (*last used*). The visuals also fill the **big video overlay** (`v`, then `m`; five layouts of their own, see *Video mode*), and the individual settings of a track can switch them on or off for that track and pin a preset to it (see *Go to MilkDrop settings* in the Cover style overlay).

**The visuals overlay (`:`, SHIFT+. on a German keyboard):** the overlay fills the whole screen when the window is at least 88 columns wide: the **rows on the left, the current visuals on the right**, so every change shows at once (a narrower window gets the rows as a panel over the screen). The rows are in five categories -- **GENERAL** (Preset, Preset Overlay, Random Preset, Lock Preset, Show Preset Name, Use Effect, Effect, Auto MilkDrop), **INDIVIDUAL TRACK SETTINGS MANAGEMENT** (**Set current values as individual settings**, **Reset to last track settings**, **Reset individual values to default settings**, **Set individual settings as default settings**, **Undo change**, **Use individual settings for this track**), **PICTURE** (**Brightness**, **Saturation**, **Contrast**: 0-100 %, 50 / 100 / 0 = as drawn; **Dither Pattern**: the dots of the dithering effects, as *MilkDrop Dither Pattern* in Settings; all of them for all tracks), **SHUFFLE / TRANSITION** (Preset Duration, **Shuffle All Presets**, **Shuffle Folder**, **Shuffle &lt;folder&gt;** (named after the chosen folder, *Shuffle Favourites* by default), Hard Cuts, Hard Cut Sensitivity, Preset Transition, Hard Cut Interval, Duration Variance) and **GRAPHICS / PERFORMANCE** (Frame Rate, Resolution, GPU, Sixel Colours, Mesh Detail, Aspect Correction, Aspect Ratio, Clean Start); in a window too low for all of them the rows scroll with the cursor.

The overlay shows the value that is **in force**: the general setting, and where the playing track has individual settings, its own value (a value that is the default one is marked `(default)`). **How the rows behave.** With **no individual settings** for the playing track, a change here is a change of the general setting (the same values as Settings → ANIMA/VIZ; saved). While the playing track **has individual settings** (and *Use individual settings for this track* is on) the rows are **not locked**: a change is **temporary** -- it lasts while the track plays and is gone when the track is loaded again, when the individual settings reappear. The `:` overlay of the **big video overlay** is the same menu, so there is no separate "individual" version of it.

The management rows: *Set current values as individual settings* takes the temporary values as the track's individual settings (only active after a change; with nothing changed its `[ENTER]` is drawn in the legend colours); *Reset to last track settings* drops the temporary changes (same condition; asks **Keep changes?**); *Reset individual values to default settings* removes the track's individual values **including its own preset** (the general default preset, or one from the list, is shown again; only active when it has some; asks **Keep changes?**); *Set individual settings as default settings* makes the track's own values the default settings (only active when one of them differs from the default; *Undo change* takes it back); *Undo change* takes the changes back one at a time (a preset choice too); *Use individual settings for this track* (`on` / `off`; on a track without individual settings it gives it a copy of the default values -- the way to begin: use it, change what you want, then *Set current values as individual settings*) switches the individual settings off without losing them (off: the general settings apply).

The rows that are for the whole program (Frame Rate, Resolution, GPU, Sixel Colours, Mesh Detail, Aspect Correction, Clean Start ...) always change the general setting. The **VIDEO SETTINGS** overlay and **VIDEO OPTIONS** work the same way for the video look. Hotkeys inside the big video overlay (`↑` / `↓` effect, `TAB`) still store the choice with the track.

| Key | Action |
|---|---|
| `↑` / `↓` | Select a row. |
| `SHIFT+↑` / `SHIFT+↓`, `PgUp` / `PgDn` | Jump eight rows up / down (player, audio book player and radio). |
| `←` / `→` | On **Preset**: the previous / next preset. On the other rows: change the value (Preset Duration, Shuffle All Presets, **Shuffle Folder**, **Shuffle Favourites** (or the folder's name), Brightness, Saturation, Contrast, **Dither Pattern**, Hard Cut Sensitivity, Hard Cuts, Transition, Frame Rate, Resolution, GPU, **Use Effect**, **Effect**, **Sixel Colours**, Show Preset Name, **Hard Cut Interval, Duration Variance, Mesh Detail, Aspect Correction, Clean Start** (these five are for all tracks, not per track), **Auto MilkDrop**). A change is saved at once; a value the playing track has of its own (individual settings) wins over it and is marked *(this track has its own)*. |
| `ENTER` | A random preset; on **Preset Overlay** (the row under Preset): the preset overlay, see below (on the other rows: change it). |
| `n` / `b` | The next / previous preset, from any row. |
| `l` | **Lock** the preset: it stays (no timer, no hard cuts) until you unlock it. |
| `ESC` or `:` | Close (the values are saved). |

**Shuffle Folder** (`MilkDropShuffleFolder=`; default the Favourites): the preset folder that the next row shuffles -- the **Favourites**, the **Recommended** list or a **folder you made** in the preset overlay. **Shuffle Favourites** (`on` / `off`, `MilkDropShuffleFavourites=`, default off; the row is named after the folder: *Shuffle Chill* when the folder *Chill* is chosen): only the presets of that folder are played (in random order with *Shuffle All Presets* on, else in the order you added them); while the folder has no presets yet, all presets are (the row says *on (none yet: all)*).

**How the presets change.** A preset changes by itself in two ways: when its **Preset Duration** is over (*off* = never by time) and, with **Hard Cuts** on, on a strong beat. **Lock Preset** stops both: the preset stays until you change it yourself (`n` / `b`, `←` / `→` on Preset, Random, the preset overlay), whatever Shuffle says. **Shuffle Presets** only decides *which* preset comes next -- a random one (on) or the next in the list (off); it never changes a preset by itself. With Preset Duration *off* and Hard Cuts *off* the preset also stays, without the lock. (A track whose individual settings give it a preset locks it while it plays and then gives back the lock as you had set it; so does the preset overlay while it is open.) Switching *Shuffle Favourites* on or off, or adding or removing a favourite, keeps the preset shown -- only what comes next changes; a favourite comes at once only when the favourites are switched on, the preset shown is not one of them and it is not locked.

**Auto MilkDrop** (`MilkDropAuto=`, default off): the field shows the MilkDrop visuals for every track (a track's *MilkDrop for this track* = `off` still leaves them out). *Auto Video* would give the field to the video of a track that has one, so Auto MilkDrop switches it off meanwhile and back on when Auto MilkDrop goes off (if it was on; `MilkDropAutoVideoWas=` remembers that). Switching Auto Video on in the video settings switches Auto MilkDrop off. (The `.` key still changes the field's view by hand.)

**Resolution** is also the widest picture that goes to the terminal (no wider than the video resolution either): the big video overlay sends the most pixels, so on a Sixel terminal (Windows Terminal) a smaller Resolution (640 or 480) keeps it smooth. The overlay shows what each picture costs: its size, the colours, and the encoding for the terminal (*picture 960x540 px: colours 4 ms, to the terminal 5 ms*); the picture is read back from the graphics card without waiting for it (the CPU takes the picture before while the card draws the next).

**Effect** (`MilkDropEffect=`, default *Off*): one of the video effects (Scanlines, CRT, VHS, Pixel, Teletext, Game Boy ...) over the MilkDrop pictures -- their own, apart from the video's (a track's video keeps its effect). The dither pattern, base layer, effect contrast and gradient colours are the video's settings (Settings -> ANIMA/VIZ -> VIDEO); brightness, saturation and contrast are the **Picture** rows of the visuals overlay (also in Settings -> ANIMA/VIZ -> MILKDROP, for the player, the audio book player and the radio) and apply live.

**Sixel Colours** (`MilkDropSixelColors=`, default *adaptive*): a Sixel picture (and a Kitty picture at standard resolution) has at most 256 colours. *adaptive* takes up to 128 of them **from each picture itself** (median cut; 128 look the same as 240 on these soft pictures and make a Sixel picture about 16 % smaller), so the few hues of a preset get fine steps and its gradients stay smooth; *fixed* uses the fixed palette of the videos (a colour cube and a grey ramp, dithered), which looks grainy on dark, smooth presets. Measured here: a 960 x 540 picture costs about 4 ms adaptive and 11 ms fixed, and the adaptive colours are about 3 times closer to the picture. *fixed* sends the least data to the terminal (about half of an adaptive picture), which helps a terminal that parses Sixel slowly. While the terminal takes the pictures slower than MilkDrop draws them, MilkDrop does not draw the pictures nobody would see (at least every fourth is drawn), which saves processor time.

**The preset overlay** (`ENTER` on *Preset Overlay*) fills the screen: the preset folder on the left, browsed like the folder overlay, and **the visuals on the right as the preview** -- the highlighted preset plays at once (scrolling fast skips the presets in between), and the timer and hard cuts wait while the overlay is open. It opens in the folder of the preset shown, on it. On top of the preset folder sits the folder **★ Favourites** (with the number of favourites); a favourite is marked with ★ in its own folder too, and the preset that is playing has the playing colour.

| Key | Action |
|---|---|
| `↑` / `↓` | Select (the preset plays in the preview). `SHIFT+↑` / `SHIFT+↓` a page, `HOME` / `END` the first / last row. |
| `ENTER` | On a preset: **choose it** -- it stays and the overlay goes back to the visuals overlay. On a folder (or `..`): open it. |
| `→` / `←` | Open the folder / go up (`BACKSPACE` too). |
| `a` | Add the highlighted preset to the **favourites**. |
| `SHIFT+a` | A small overlay: **choose the folder** the highlighted preset is added to (the Favourites, your folders, or `+ New folder ...`). |
| `d` on a folder | A **warning** asks first (`ENTER` / `y` deletes the folder and its list -- the presets stay where they are; `ESC` / `n` keeps it). |
| `SHIFT+u` | **Undoes the last delete**: a folder with its presets, or a preset taken out of a folder / the Favourites (step by step back). |

| `n` | **Make a new folder** (in the list of the preset folders): type its name, `ENTER` makes it, `ESC` cancels. Your folders are listed after *Recommended* (`▤ name (count)`), one text file each in `milkdrop_folders/` of the config folder. |
| `d` | In the Favourites folder or one of your folders: take the preset out (also one whose file is gone, shown grey). |
| `e` | Turn the effect on the visuals on / off (the preview shows it; the title names the effect). |
| `g` / `h` | The next / previous effect for the visuals (the keys that change a video's effect in the main screen; with the MilkDrop visuals in the field they change the visuals' effect there too). |
| `/` | **Search** every preset under the preset folder (the name, then the folder; misspelt words still find it, like the library search): type, the results show at once, best first, with their folder in grey; `↑` / `↓` select (the preview plays), `ENTER` goes from the query to the list, `ESC` (or `←` in the list) clears the search and goes back to the folder. |
| `ESC` | Back to the visuals overlay; the preset from before comes back (unless one was chosen). |

The commands are listed in two rows in the colour of the bottom border: the first sits **on** the bottom border, the second **below** the box (the radio's overlay is the same).

The favourites are kept in `milkdrop_favourites.txt` in the config folder (one preset file per line, full paths; you can edit it).

Under the rows the overlay shows the preset's place (`preset 1124 of 9795`), how long one picture takes, what draws it (the graphics card, or *llvmpipe (software)*) and the preset folder; without projectM it says what is missing.

**What it costs.** projectM draws with OpenGL: with a graphics card that costs little. Without one (a server, a virtual machine, some laptops) Mesa's software renderer *llvmpipe* draws on the processor -- measured here (2 cores, no graphics card): **8 to 37 ms per picture at 640 x 360**, 3 to 20 ms at 320 x 180, depending on the preset; the whole program with the MilkDrop view at the defaults (480 px, 30 pictures a second, a 140 x 45 terminal): about **0.5 to 1.2 cores**, 30 pictures a second on Kitty and Sixel. Resolution 320 or a lower frame rate halves that; 60 pictures a second about doubles it. A preset change costs a pause of 0.1 to 0.3 s in the drawing (the preset's shaders are compiled) -- never in the keys or the sound. When nothing shows the visuals for 3 seconds, the drawing stops and gives its memory back.

#### MilkDrop window (`;`: German `SHIFT+,`, English `|`)

The key of `;` (on a German keyboard `SHIFT+,`, right beside `:`; on US / UK keyboards, where `;` is a size mode key, `|` = `SHIFT+\`) opens the **MilkDrop visuals in their own window** (again: closes it). `_` is not used: it is the *previous mode* key. The window shows the pictures at the monitor's refresh rate (60, 120, 165 Hz ...) without the detour of the terminal -- no conversion to a Kitty / Sixel / text picture, no encoding, nothing for the terminal to decode -- and it can be as big as the screen (`F`, `F11` or a double-click: full screen).

- **The engine stays in Mousiki.** The presets, the visuals overlay (`:`), the preset overlay, per-track presets (individual MilkDrop settings), Lock Preset, favourites and every MilkDrop option work as usual; the window is only where the finished pictures are shown. While it is open the field of the main screen says *MilkDrop is in its own window* instead of drawing them (that saves the work of the terminal pictures), and the key closes it again.
- **Size:** `MilkDropWindowResolution=` in `config.txt` (`radio_config.txt` for the radio), 320 .. 1920, default **1280** pixels across (16:9). The window scales the picture to its own size, keeping the proportions (black bars). It shows the **same video effect** as the terminal view (Use Effect / MilkDrop Effect; in the player the track's own effect first). The **Frame Rate** of the MilkDrop options is how many pictures a second are drawn; the window itself redraws at the monitor's rate. Raising the frame rate only helps if the graphics card can draw that many: the cost follows the **picture size**, not the frame rate.
- **What it saves, honestly:** the terminal's part (reading the picture into a terminal format, encoding it, the terminal decoding it). What it still does is read each finished picture back from the graphics card into memory and pass it to the window through a pipe, so the gain is biggest on slow terminals and big pictures, and smaller where the picture was already small and the terminal fast.
- Keys in the window: `F`, `F11` or double-click fullscreen, `T` always on top (on from the start; `T` switches it off, and that is kept), `ESC`, `Q` or the key of the window (`;` / `|`) close.
- It works whatever the field shows and also while *Use MilkDrop* is off on the ANIMA/VIZ tab; it needs the same things as the visuals themselves (projectM and presets, see above) and **SDL2** like the scope window. It can be open at the same time as the scope and spectrogram windows.
- Title: the playing track (radio: the station). Position, size, fullscreen and always-on-top are kept in `~/.config/mousiki/milkdrop_window.txt`; it stays open when you switch between player and radio and closes with Mousiki. It is a second copy of Mousiki (`mousiki --milkdrop-window`) that gets the pictures through a pipe; if it cannot start the status line says why (also in `~/.cache/mousiki/milkdrop_window_error.txt`).

### Chladni figures

**Sand on a vibrating plate, driven by the music.** A thin metal plate that vibrates in one of its standing-wave modes shakes the sand off the parts that move and leaves it on the lines that stand still. Those **nodal lines** are the figures Ernst Chladni showed in 1787, and each mode has its own: a low note gives a few wide curves, a high note a fine lattice. The Chladni view lets the music play the plate. It is one more view of the field next to the sphere, the oscilloscope, the spectrogram and MilkDrop, in the music player, the radio and the audio book player.

**How the sound becomes a figure.**

- The newest audio (the same signal the oscilloscope and the spectrogram see: before volume, equalizer and normalization) is analysed with a 4096-point FFT, and the strongest peaks (up to *Voices*, default 4) are found with their exact pitch.
- A plate of side 2 vibrating in the mode (m, n) has the displacement `z(x, y) = cos(mπx)·cos(nπy) − cos(nπx)·cos(mπy)`; its pitch grows with `m² + n²`. Every peak is mapped to a mode by its pitch (geometrically between *Min Frequency* and *Max Frequency*; *Complexity* is the highest mode number, i.e. how fine the finest figure is). A pitch **between** two modes is shared by both, so a gliding voice morphs the figure smoothly instead of jumping.
- The amplitude of each mode follows the music with an attack and a release (*Morph Speed*). In a silent moment the figure stays as it was; the loudness shakes the sand (*Agitation*).
- **Sand:** *Grains* grains run down the gradient of z² (they leave the antinodes) and hop about where the plate shakes, so they pile up along the nodal lines and jump when the music is loud. (Older versions also had *sand + lines*; it was too restless to watch and is gone. An old `ChladniFigure=` in `config.txt` is read and ignored.)
- The picture goes through the same pipeline as the video and the MilkDrop pictures, so the **video effects** (*Effect*, *Use Effect*, *Dither Pattern*) work over it as they do over those; the default colours are the **VIZ gradient** of the Colors tab laid over the picture from left to right, like the oscilloscope's (*Colors* picks one of the oscilloscope's palettes instead, by distance from the centre).

**Keys.**

| Key | What it does |
|---|---|
| `.` / `,` | The Chladni view is the 7th place of the cycle (*Viz Order 7* moves it; *Use Chladni* leaves it out). |
| `>` (`HKeyChladniMenu`; German keyboard `SHIFT+<`, English `SHIFT+.`) | The options overlay: the rows of the CHLADNI block of the ANIMA/VIZ tab, live. `↑` / `↓` pick a row, `←` / `→` change it, `R` puts the defaults back, `ESC` closes. |
| `CTRL+g` (`HKeyChladniFull`; `ALT+g` works too) | The full screen: a frame with the track and the modes that make the figure; `←` / `→` image / braille, `f` the picture alone over the whole window (no border, title or legend; `ESC` first brings them back), `>` opens the options over it, `ESC` closes. |
| `CTRL+w` (`HKeyChladniWindow`; `ALT+w` works too) | The figures in **their own window** at the monitor's refresh rate (the same window as MilkDrop's: `F` / `F11` / double-click fullscreen, `T` always on top (on from the start; `T` switches it off, and that is kept), `ESC` or `Q` close; needs SDL2; the terminal shows a note meanwhile; size 1024 x 768 pixels, position kept in `~/.config/mousiki/chladni_window.txt`). The two keys are `CTRL` combinations on purpose: on a Mac the Option key types a character (`©`, `∑`) unless the terminal is set to send it as Meta, while `CTRL+g` / `CTRL+w` need no setting. |

**Cost.** The sand is simulated on the processor: 60000 grains at 30 frames a second take a few percent of one core; 200000 grains at 165 fps are for a fast machine. *Frame Rate* is the refresh rate of the screen while the figures are shown. Nothing is calculated while the view is not on the screen (or in the window).

### Spectrogram

| Key | Action | What it does |
|---|---|---|
| `I` (Shift+I) | Spectrogram options | Opens the spectrogram overlay (style, motion, scale, frequencies, gain, range, window, colours …). See *Spectrogram* below. |
| `U` (Shift+U) | Spectrogram full screen | The Audacity style spectrogram over the whole screen, with frequency labels and a time ruler; `LEFT` / `RIGHT` image ↔ braille, `UP` / `DOWN` spectrogram ↔ waterfall. `ESC` or `SHIFT+u` closes it. |
| `;` (German `SHIFT+,`, English `\|`) | MilkDrop window | Opens / closes the MilkDrop visuals in **their own window**, at the monitor's refresh rate and without the terminal's picture conversion. See *MilkDrop window* above. Works always (needs projectM and SDL2). |
| `(` (German `SHIFT+8`, English `SHIFT+9`) | Spectrogram window | Opens / closes the spectrogram in **its own window**, scrolling smoothly at the monitor's refresh rate. See *Spectrogram window* below. Works always. |

#### Spectrogram (`SHIFT+i`, `SHIFT+u`)

The third visual for the lyrics area (and the radio's scope block): a **spectrogram** made the way **Audacity** makes its spectrogram view, with Audacity's default settings and colours - time runs from left to right, the frequency goes up, the colour shows how strong each frequency is. A stereo track is drawn as two channels above each other (left on top), like a stereo track in Audacity. For a perfectly smooth picture open it in its own window with `(` (German `SHIFT+8`, English `SHIFT+9`; see *Spectrogram window*). Switch to it with `,/.` (sphere → oscilloscope → spectrogram → lyrics) or with **Lyrics/Viz Default** = `spectro` (radio: **Osci/sphere** = `spectro`). The default visual is the oscilloscope; the spectrogram is drawn in the image style (the overlays no longer have a *Display* row: switching the visual is the `.` key's job).

<img alt="Spectrogram overlay with settings." src="images/Spec_overlay.jpg" width="510" />

**What it can do, in short:**
- **Audacity's spectrogram** with Audacity's defaults and colours (below), of the decoded signal, so volume, EQ and normalization never change the picture; stereo as two channels (or one mix).
- All of Audacity's **frequency scales** (linear, logarithmic, mel, bark, erb, period), a free **frequency range**, **gain**, **range**, **frequency gain**, **window size** and **zero padding** -- changed live, and the last minute is computed again at once, so a change shows immediately.
- Four **colour schemes**: Roseus (Audacity), classic, grayscale, and a gradient from your own VIZ / OSCI colours.
- **5 – 60 s** across the width, moving as **sweep** (page by page with a playhead) or **scroll** (the newest on the right).
- Three places to show it: the **lyrics area** (radio: the scope block), **full screen** with frequency labels and a time ruler (`SHIFT+u`), and its own **window** drawn by the graphics card, perfectly smooth at the monitor's refresh rate (`(`, German `SHIFT+8`, English `SHIFT+9`).
- Two **styles**: an **image** (Kitty graphics / Sixel), and **braille** for any terminal.
- Two **views**: the **spectrogram** (frequency over time) and the **waterfall** (see below), a special view of the same analysis.
- **Four looks, each with its own values:** the spectrogram and the waterfall, each as image and as braille, remember their own colours, scale, frequency range, gain, range, window, time span and (waterfall) graph settings. Switching *View* brings in the other view **with the style it was last shown in** (so braille chosen for the spectrogram does not show in the waterfall, and the other way round) and with its own values; a view you never opened starts as an image with the default values. Switching *Style* within a view brings in that look's values; a style you never used starts with a copy of the values you had. The last style of each view is saved as `SpectroLastStyle0` / `SpectroLastStyle1`. *Reset* (`R`) resets only the look in use. They are saved in the config file as `SpectroProfile0..3` blocks (n = 2 x view + style: view 0 spectrogram / 1 waterfall, style 0 braille / 1 image); the plain `Spectro...` keys are the look in use.

**Waterfall (overlay row *View*):** the same analysis drawn as a **stack of spectra**: every graph is the spectrum of one moment (frequency from left to right, loudness as height), the **newest one in front** and the older ones behind it, each shifted a little up and to the right, so the music seems to flow away into the distance. Every graph is **filled with the spectrogram's colours** (by height: low parts dark, loud peaks in the top colour of the scheme you chose) and has a **fine black outline**, so the graphs are told apart by their outline alone; no graph gets another colour for contrast. A graph hides what is behind it. (In a Sixel terminal that shows two screen rows per picture row, such as Windows Terminal, only every second pixel row can be sent: of every two rows the darker pixel is sent, so no horizontal outline is lost.) In a small picture (the lyrics area) fewer graphs are drawn, evenly spaced, when the set number would lie closer together than their outlines are thick; the time they cover stays the same.

The front graph follows the sound live; the others move back one place whenever a spacing is full. It shows in all the places of the spectrogram (lyrics area, full screen `SHIFT+u`, the settings preview), in the image style as a picture and in the braille style as **coloured lines of dots** (braille cannot draw black, so only the outlines are drawn, and a graph still hides the lines behind it). In full screen the frequencies of the front graph stand on the top ruler (`1k`, `5k`, `10k` ...). Scale, frequency range, gain, range, frequency gain, window size, zero padding and colours work as in the spectrogram. Rows that belong to one view only are shown only with it (the waterfall has no *Motion*, *Channels* or *Time span*; the spectrogram none of the waterfall's five).

The **spectrogram window** (`(`) shows the waterfall too when it is chosen, drawn by the graphics card at the monitor's refresh rate: there the graphs glide back continuously with the clock instead of moving a slot at a time, the frequencies stand under the picture, and the graphs are drawn as filled shapes with outlines directly at the window's pixel size, so the *Resolution* row does not apply there. The window follows the *Style* row: *image* draws the filled graphs with their black outline, *braille* the same picture as in the lyrics field and the full screen: only the outlines, as lines of dots in the colour of their height on black (the graphs still hide what is behind them). Only simple 2D triangles and lines are drawn, so an integrated graphics chip is enough.

<img alt="The waterfall in the image style: filled graphs in the colours of the scheme with a fine black outline, the newest one in front" src="images/waterfall_image.jpg" width="510" />

<img alt="The waterfall in the braille style: only the outlines, as coloured lines of dots" src="images/waterfall_braille.jpg" width="510" />

| Waterfall row | Choices | Default |
|---|---|---|
| Graphs | 8 … 100 (steps of 4): how many spectra are in the stack | 40 |
| Graph spacing | 20 … 500 ms between two graphs (so 40 graphs of 120 ms show the last 4.8 s) | 120 ms |
| Slant | 0 … 40 % of the width: how far the back graph is shifted to the right (0 = straight behind each other) | 25 % |
| Peak height | 10 … 60 % of the picture: the height of the loudest peak | 30 % |
| Resolution | normal / high: *high* draws the graphs at twice the resolution and scales them down, so a fine outline keeps its place and is shaded instead of being rounded to a whole pixel (finer lines in quiet parts; about four times the work per picture, and the fill has 40 colour steps instead of 52) | normal |

**Exactly like Audacity (defaults):** a 2048-sample **Hann** window scaled so that a full-scale sine reads 0 dB, **zero padding 2**, the power of every frequency bin in dB, the **Mel** frequency scale from **0 to 20 000 Hz**, **gain 20 dB** and **range 80 dB** (colour = (level + gain + range) / range: −20 dB and louder is the top colour, −100 dB and quieter the bottom one), frequency gain 0 dB per decade, every pixel row shows the strongest frequency bin it covers, and the colour map **Roseus** ("Color (Roseus)", Audacity's default). It analyses the decoded audio itself (before equalizer, normalization and volume), as Audacity analyses the file, so the volume does not change the picture.

**Two styles** (overlay row *Style*):
- **image**: a real picture drawn by the terminal (Kitty graphics or Sixel, like the oscilloscope's image style), pixel for pixel like Audacity. It works whatever style the oscilloscope uses and follows the oscilloscope overlay's **Image protocol** row (`auto` asks the terminal). Where the terminal speaks neither protocol, the braille version is shown and the *Style* row says `image (no Sixel/Kitty here)`.
- **braille**: in any terminal. Every text cell is 2 × 4 braille dots; the louder a spot, the more dots and the brighter the colour. Does not look to nice but is the fallback version when no image mode is available to a lack of KiTTY or sixel...

**Motion:** *sweep* (default) writes the newest column from left to right with a thin playhead line and a short dark gap ahead of it (so the new page and the rest of the old one never run into each other), a page at a time like Audacity follows playback. In the image style only the strip being written is sent - up to 30 times a second - which keeps it smooth and light even in full screen. *scroll* keeps the newest column on the right and moves everything. Every pixel column stays tied to one moment of the track, and the picture moves on an even clock (not in the audio's buffer-sized bursts). How the image style moves it depends on the terminal:
- **Sixel in Windows Terminal** (also from WSL): the terminal itself shifts the picture already on screen one cell to the left (DECCRA, "copy rectangular area", which Windows Terminal applies to Sixel pictures too), and only the newest cell column is sent - a few KB per step instead of the whole picture, so even full screen keeps up. It moves in steps of one cell (about 10 pixels): with the default time span of 30 s a full-screen picture of ~230 columns takes ~8 steps a second; a shorter **Time span** (10–15 s) makes it run faster and look more fluid. `MOUSIKI_SIXEL_SHIFT=0` switches this off; `=1` tries it in another terminal (only useful where copying a rectangle also moves the picture).
- **Other Sixel terminals:** the whole picture is sent again each time it moves, at most ~3 MB/s: a small picture moves on every pixel, a full-screen one in even steps of a few pixels -- and a terminal that draws Sixel slowly shows it in jumps.
- **Kitty graphics:** the whole picture, compressed, like other Sixel terminals.
For the smoothest picture anywhere use *sweep* (only the strip being written is sent), or *scroll* in the braille style.

While an overlay (`SHIFT+i`, `SHIFT+o` …) covers part of the picture, the rest - above, below and beside it, also the columns right next to its edges - keeps running; the covered part is drawn again when the overlay closes. When the picture goes away (another view, a menu, the settings) its cells are blanked, so nothing of it is left on the next screen.

**Full screen (`SHIFT+u`)**: the spectrogram over the whole screen, with the track (radio: station and song) as its title, **frequency labels** on the left like Audacity's ruler (both channels), a **time ruler** on top and the scale and range at the upper left of the frame. `LEFT` / `RIGHT` switch between **image** and **braille**, `UP` / `DOWN` between **spectrogram** and **waterfall** (the *Style* and *View* rows of the options). `SHIFT+i` opens the options on top of it, `ESC` or `SHIFT+u` closes it. Playback keys keep working.

**Options (`SHIFT+i`)** -- `↑`/`↓` select, `←`/`→` change, `R` puts everything back to Audacity's defaults (style, motion and view stay), `ESC` or `SHIFT+i` closes and saves. `SHIFT+o` / `SHIFT+0` switch straight to the **oscilloscope** options / full screen without closing this overlay first:

| Row | Choices | Default |
|---|---|---|
| View | spectrogram / waterfall | spectrogram |
| Style | braille / image | image |
| Motion | sweep / scroll (spectrogram view) | sweep |
| Scale | linear / logarithmic / mel / bark / erb / period (Audacity's scales) | mel |
| Min frequency | 0, 20, 50, 100, 200, 300, 500, 1000, 2000 Hz | 0 Hz |
| Max frequency | 1000 … 24000 Hz (never above half the sample rate) | 20000 Hz |
| Gain (dB) | −20 … 100 | 20 |
| Range (dB) | 10 … 200 (steps of 5) | 80 |
| Frequency gain | 0 … 60 dB per decade (brightens the highs; 0 dB at 1 kHz) | 0 |
| Window size | 256, 512, 1024, 2048, 4096, 8192 samples: how many samples one column analyses. **Bigger** = sharper, thinner frequency lines (good for tones and voices), but short sounds smear in time; **smaller** = crisp clicks and drum hits, but the frequencies get blurry. The picture is computed again at once from the last minute of audio, so you see the difference immediately. | 2048 |
| Zero padding | 1, 2, 4, 8: the window is padded with silence to a longer FFT, which draws the same information on a finer frequency grid (smoother, less blocky low end, especially with the Mel scale). It costs memory and time, not detail. Also recomputed at once. | 2 |
| Colors | roseus (Audacity's default), classic (Audacity's "Color (classic)" colours, but from black instead of light grey), grayscale (black to white), gradient (black, then the **VIZ** colours of **Settings → COLORS**, radio: the **OSCI** colours -- like the oscilloscope's *gradient*) | roseus |
| Channels | left + right (stacked, like Audacity) / mix (spectrogram view; the waterfall always uses the mix) | left + right |
| Time span | 5 … 60 s across the width, in steps of 5 s (also recomputed at once; spectrogram view) | 30 s |
| Frequency labels | on / off (full screen) | on |

The settings are stored as `Spectro<Name>=` lines in `config.txt` (radio: `radio_config.txt`). By default the analysis runs while a track is loaded, whether the picture is shown or not (also in a pause or behind an overlay), so the picture is complete when you open it; the spectrogram window (`(`) only knows what was played while it was open. **Memory:** the analysis keeps the last *Time span* of sound and the history of its columns, sized to one page of the picture (about **11 MB** at 44.1 kHz with the default 30 s, about 17 MB at 96 kHz, more with a longer span, a higher sample rate or the waterfall's two pages, less with a shorter one); nothing is allocated before a track plays, and everything is given back after ten seconds without a spectrogram on screen when no track is loaded. Settings → ANIMA/VIZ → OSCI/SPECTRO SETTINGS → **Keep Spectrogram History** (`SpectroHistory=`) switched **off** also gives it back while a track plays: the analysis then runs only while a spectrogram is shown and for ten seconds after, so a spectrogram opened later starts empty and fills as the music goes on.

#### Spectrogram window (`(`: German `SHIFT+8`, English `SHIFT+9`)

A spectrogram is a colorized/visualization of the short time (Fast) Fourier transform (ST(F)FT) of an audio signal, i.e. the visualizes the FFT of time points and shows the magnitude of different frequencies involved to form a signal at each time point. 

The key that types `(` opens the **spectrogram in its own window** (again: closes it), drawn by the graphics card like the scope window. This is the way to a **perfectly smooth** scrolling spectrogram: a terminal can only move a picture by whole pixels or cells, and only as often as it can take the data, while the window redraws at the monitor's refresh rate (60, 120, 165 Hz …) and moves the picture by fractions of a pixel.

- **The same spectrogram:** the analysis is the one of the terminal spectrogram (Audacity's way, the decoded signal before EQ, normalization and volume), with the options of the `SHIFT+i` overlay - scale, frequencies, gain, range, frequency gain, window size, zero padding, colours (also *gradient* using the theme color gradient used for the disk set in the settings), channels, time span, labels and motion (*scroll* = the newest column on the right, moving smoothly; *sweep* = a page at a time with a playhead; lags in the in-terminal overlay so better use the window version for this mode; for the small field version in main UI the lag does not really appear that intense). 
- **Frequency labels** on the left (Audacity's round numbers), when **Labels** is on.
- Keys in the window: `F`, `F11` or double-click fullscreen, `T` always on top (on from the start; `T` switches it off, and that is kept), `ESC`, `Q` or the key of `(` (`8` on a German, `9` on an English keyboard, with or without `SHIFT`) close.
- The window mode works whatever the lyrics area / scope block shows and also while the spectrogram is switched off on the ANIMA/VIZ tab (so does the full screen, `SHIFT+u`: the switch only concerns the field in the main screen). It can be open at the same time as the scope window.
- Title: the playing track (radio: station and song; audio book: book and chapter). Position, size, fullscreen and always-on-top are kept in `~/.config/mousiki/spectro_window.txt`; it stays open when you switch between player and radio and closes with Mousiki.
- Wndowed version needs SDL2, like the scope window. It is a second copy of Mousiki (`mousiki --spectro-window`) that gets the audio through a pipe; if it cannot start the status line says why (also in `~/.cache/mousiki/spectro_window_error.txt`).

<img alt="Spectrogram window." src="images/Spec_window.jpg" width="510" />

### Spectrum bar

The **spectrum bar** is the live frequency display under the meta data (and under the station info in the radio). It is not part of the `.` / `,` cycle of the field on the right; it is always there unless it is switched off.

| Key | Action | What it does |
|---|---|---|
| `B` (Shift+B) | Spectrum bars options | The overlay of the music player (style, Hi-Fi rows incl. frequency scale / gain / range, behavior, fluidity ...), drawn **under the upper pane** with a scroll bar if the terminal is low. `↑`/`↓` select, `←`/`→` change, `R` defaults, `B` / `ESC` close. Rebindable (*Spectrum Bars Options*); also in the menu index (`<`). |

#### Spectrum bars overlay (`SHIFT+b`)

`SHIFT+b` (in the audio book mode `SHIFT+y`) opens the **spectrum bars overlay** under the upper pane. The bars stay visible while you change the values, and the overlay scrolls when the terminal is low. The rows are the same as in Settings → ANIMA/VIZ → SPECTRUM BARS; the full table with every value and its `config.txt` name is in chapter 10 (*Tab 3: ANIMA/VIZ*).

<img alt="The spectrum bars overlay (SHIFT+b) opened under the upper pane" src="images/Spectrum_bars_overlay.jpg" width="510" />

#### Classic and Hi-Fi

- **Bars Style:** *Classic* is the mono display of two text rows, mirrored with the bass in the middle. *Hi-Fi* is a Winamp-like analyzer drawn in braille dots without gaps between the bars: a **stereo** spectrum with the left channel on the left, the right channel on the right and the bass in the middle.
- **Hi-Fi rows** (only shown with Hi-Fi): *Resolution* (fine / rough), *Channels* (stereo / mono), *Height* (full to very low) and *Adapt Height*, *Frequency Scale* (linear, logarithmic, mel, bark, erb), *Gain (dB)*, *Range (dB)*, *Channel Gap* and *Color* (gradient / the colours of the spectrogram).

<img alt="The Hi-Fi spectrum bars under the meta data (stereo braille analyzer, style Hi-Fi, height low)" src="images/Spectrum_bars_hifi.jpg" width="510" />

#### Motion

- **Bars Behavior** is a preset (*Lively*, *Default*, *Smooth*, *Slow*) for the three motion rows below it: **Bars Fluidity** (how the bars rise), **Bars Degradation** (how fast they fall) and **Bars Viscosity** (how strongly neighbouring bars are smoothed). Change one of the three and the preset becomes custom.
- The **On/Off** row (`Visualizer=`) hides the bars; the meta data then get the two rows.

## 4. Search (main UI)

The cheat sheet (`?`) lists these under two headings: **SEARCH LOCAL (MAIN UI)** (`/`, `/r:`, `/a:`, `/v:`, `/x:`, the playlist and folder searches) and **SEARCH ONLINE (MAIN UI)** (`/y:`, `/sc:`, `/b:`, `/yv:`).

| Key | Action | What it does |
|---|---|---|
| `/` | Search local folder | (German `SHIFT+7`.) Opens the search box. The list updates **live as you type**. Press `ENTER` to keep the result, or `ESC` to cancel and restore the previous view. |
| `/r:` + query | Search artists only | Local search limited to the **artist**: the artist tag, or the artist folder when a file has no tag. `/r:miles` lists only tracks by artists matching "miles", not tracks that merely have it in the title. The search bar is labelled **SEARCH ARTISTS**. |
| `/a:` + query | Search albums only | Local search limited to the **album** tag. The bar is labelled **SEARCH ALBUMS**. (Album tags are resolved in the background after a scan, so a freshly added folder may need a moment.) |
| `/v:` + query | Videos only | Lists only the video files, searched like normal text, e.g. `/v:live` (with the Video mode on or off). |
| `/x:` + query | Songs and videos | Lists the songs **and** all video files, e.g. `/x:live`. A normal search (`/`) lists the songs and the video files that have **no song of the same name** (a mere music video); a video that is paired with a song is left out, so a title does not show up twice. The library searches of the playlist editor, the meta editor, the folder overlay and the cover fetch follow the same rule (`v:` / `x:` in front of the query; `SHIFT+v` in the playlist editor, the meta editor and the folder overlay steps through *audio*, *video + audio* and *video* without a query). A video that is connected to a track shows that track's tags (artist, title, album, year) in all these lists. |
| `/y:` + query | Search online (YouTube) | Type `y:` followed by your query, then press `ENTER`. Online searches only run on `ENTER`, never per keystroke. |
| `/sc:` + query | Search SoundCloud | The same for **SoundCloud** (through yt-dlp). `ENTER` on a result plays it, the queue keys queue it, the download key saves it to the download folder. The audio is kept as SoundCloud sends it (no second conversion). Tracks SoundCloud only plays as a **30-second preview** (Go+ and some label releases) and tracks that cannot be played at all are **left out** of the results; to tell them apart each result is looked at in full, so a SoundCloud search takes a few seconds longer than a YouTube one. |
| `/b:` + query | Search Bandcamp | The same for **Bandcamp** tracks (the search is asked from Bandcamp by `scripts/bandcamp_search.py`, the download is done by yt-dlp). Bandcamp streams the free 128 kbit/s MP3; the full-quality files are for buyers on Bandcamp itself. |
| `/yv:` + query | Search videos on YouTube | `ENTER` opens **SEARCH YT** (see *Video mode*) with the query already searched, to download a video for the playing song. |
| `/c:` + command | **Command line (CLI)** | The search bar becomes a command line for Mousiki (the bar is labelled **COMMAND LINE**; the list underneath stays as it was). Type a command and press `ENTER`: it runs, the reply shows in the top border of the bar, the bar stays open for the next one. `↑` / `↓` recall earlier lines, `CTRL+RIGHT` completes a command or a title, `ESC` leaves, like clearing any other search. Full list: chapter 13, *The command line (CLI)*. The commands are those of `mousiki --cmd` (`play-pause`, `pause`, `stop`, `next`, `prev`, `shuffle`, `volume 60`, `volume +10`, `vol-up`, `mute`, `unmute`, `seek -30`, `playback-mode`, `switch-mode`, `playlist <n>`, `track <n>`, `book-open <n>`, `clear-queue`, `wizard`, `quit`), plus some that need text: `play <words>` (the first local title that matches), `queue <words>` (add the first match to the end of the queue; `queue` alone shows it, `queue clear`), `search <words>` (filter the local list; `search` alone clears), `playlists` (the numbers for `playlist <n>`), `status`, `clear`, `help`. Short forms: `vol`, `m`, `toggle`, `q`, `s`. |
| `/cs:` + words | **Search the CLI scripts** | Searches the command line's scripts (name **and** text, every word must match). The bar is labelled **SEARCH SCRIPTS** and the matches scroll in its border; `ENTER` opens the **script overlay** with that search applied and the first match loaded (see chapter 13). `ESC` leaves; the list is as before. |
| `↑` / `↓`, then `ENTER` | Play from the search | Moving through the results with `↑` / `↓` while typing and pressing `ENTER` **plays the highlighted entry right away** (the search stays as the list's filter and the list keeps the highlight). Without moving, `ENTER` only keeps the search, as before. |
| `/p:` + query | Search saved playlists | Type `p:` followed by part of a playlist name. The playlist list filters live. `ENTER` on a playlist row queues all of its tracks. |
| `/f:` + query | Search folders | Type `f:` followed by part of a folder name (or of `<parent folder> <folder>`, e.g. `beatles abbey`). The folder list filters live. `ENTER` on a folder row opens it in the LOCAL AUDIO FILES pane and lists all of its files, exactly like the `f` filter (`c` clears it again). |
| `L` (Shift+L) | Big list overlay | Floats a larger version of the list pane (LOCAL AUDIO FILES) over the main UI. See below. |
| `F` (Shift+F) | Big folder overlay | A folder tree of the library with a search bar, floated over the main UI. See below. |
| `C` (Shift+C) | File conversion overlay | Convert high resolution files to MP3 / AAC / Opus. See below. |


**In radio mode** the search works the same way (fuzzy, live, `ESC` clears; the station under the cursor is highlighted while you type, and `ENTER` tunes it); it searches stations, and `p:` the saved station lists (see [Searching: stations, station lists and `p:`](#searching-stations-station-lists-and-p)).

**Local search details**

- The search is **fuzzy**. For example "X Files" also finds "X-Files".
- More about the fuzzy search: accents, some special letters and umlauts are ignored (`arzte` finds *Die Ärzte*, `strasse` finds *Straße*); two swapped letters count as one slip (`the beatles`); a word typed only as far as it goes matches (`test cov` finds *test_song-cover3*, also with a number behind the word); and words typed **run together** find the words of a name in order, even with words in between skipped (`testcover` finds *test_song-cover3*, `bohrhap` finds *Bohemian Rhapsody*; the fewer words are skipped, the higher it ranks). An exact piece of the name always ranks first. In a big library (6,000 files and more) the search is shared between up to 4 threads, and what you type in one go (a paste, keys that piled up) is searched once, so the list keeps up with the typing.
- It matches the file name, the artist, the embedded title tag and the album tag. Files whose tags have not been read yet can still be found by file name.
- Results are ranked purely by match quality, best first.
- While the search box is open, `↑`/`↓` move through the live preview. `←`/`→` move the text caret, and `SHIFT+←/→` marks text.
- A folder filter (`f`) keeps applying to search results.

### Big list overlay (`SHIFT+l`)

Opens a large window, styled like the lyrics form (`l`), that shows the same list as the small pane (LOCAL AUDIO FILES, or the online / playlist results) with many more rows. It shares the cursor with the small pane, so both always point at the same track.

| Key | Action |
|---|---|
| `SHIFT+↓` / `SHIFT+↑` | Next / previous **page** (faster scrolling). At the end of the list the cursor jumps to the last / first entry. |
| `CTRL+↓` / `CTRL+↑` | Jump to the **last / first** entry |
| `↑` / `↓` | Move one row |
| `SHIFT+e` / `SHIFT+a` | **Add the album of the highlighted track to the queue** (end / next): the files of the track's folder with the same album tag (no album tag: the files without one). Tracks that are in the queue already are skipped. Like the folder overlay's keys; in this overlay they replace `SHIFT+a` = add to a playlist (on the main screen that key keeps its meaning). |
| `SHIFT+u` | **Undo add**: takes the last added album (or folder, from the folder overlay) back out of the queue. |
| `SHIFT+m` | **Meta data**: opens the tag editor for the library (ESC brings the overlay back). |
| `ESC` or `SHIFT+l` | Close the overlay |

Everything else keeps working from inside the overlay: `ENTER` plays, `T` cycles the sort mode, `f` / `c` set / clear the folder filter, `/` searches (the search bar is part of the overlay), `a` adds to the queue, `n` / `b` / `p` / seek / volume as usual, and `l` opens the lyrics form on top of it. The queue pane is hidden while the overlay is open, so its footer shows the current queue size (`queue: N`) together with a page counter. Full-screen menus (Settings, Playlists, ...) hide the overlay while they are open and it returns when they close.

<img alt="Big list overlay" src="images/Playback_Main_UI_TRACK_OVERLAY.jpg" width="510" />

*Big list overlay can be opened via `SHIFT+l` and closed via the same command or `ESC`. Fast scrolling (scroll per page) is possible via `SHIFT+↑/↓`, the first / last entry via `CTRL+↑/↓`.*

### Big folder overlay (`SHIFT+f`)

A large window with a search bar and the **LOCAL AUDIO FILES FOLDER** pane: a tree of all folders of your library (the folders of the PATHS tab and the download folder, with the number of tracks in each). `ENTER` opens a folder; its subfolders and files appear slightly indented below it, and `ENTER` closes it again.

| Key | Action |
|---|---|
| `↑` / `↓`, `SHIFT+↑` / `SHIFT+↓`, `CTRL+↑` / `CTRL+↓` | Move one row / one page / to the first or last row |
| `ENTER`, `→` / `←` | Open / close the folder (`←` on a closed folder or a file jumps to its parent folder) |
| `f` | On a **folder**: show that folder in the LOCAL AUDIO FILES pane, exactly like `f` on a track (folder order, `c` clears it again). On a **file**: the same for the file's folder, with the file highlighted. Both close the overlay. |
| `CTRL+p` | **Play** the highlighted file (the overlay stays open, so you can keep browsing); on a folder it only shows a hint |
| `/` or `TAB` | Type in the search bar: only folders and files whose name matches (all words) stay in the tree, with the way down to them opened. `ENTER`, `TAB` or `ESC` hand the keyboard back to the tree. |
| `SHIFT+n` | **Meta data instead of file names**: the files show their title, artist and album in columns (the same switch as `SHIFT+n` in the lists; the columns share the width of the window, so the artist and the album get more room on a wide screen) |
| `e` / `a` | **Add the folder to the queue**: `e` at the end, `a` as the next tracks. The folder is the highlighted folder, or the folder of the highlighted file; subfolders are included, tracks that are in the queue already are skipped. The status line says how many tracks were added. |
| `SHIFT+e` / `SHIFT+a` | **Add the album to the queue** (end / next): the files of that folder that carry the same album tag as the highlighted file (on a folder row: as its first file; files without an album tag form one group). |
| `SHIFT+u` | **Undo add**: takes the last added folder or album (up to 30 steps) back out of the queue. |
| `ESC` or `SHIFT+f` | Close the overlay |

Playback keys (pause, next / previous, seek, volume, mute, normalize) keep working. The key can be changed with `HKeyFolderOverlay` in `config.txt`. The overlay and the big list / queue overlays exclude each other.

<img alt="Folder overlay" src="images/Playback_Main_UI_FOLDER_OVERLAY.jpg" width="510" />

*The folder overlay (`SHIFT+f`).*

### File conversion overlay (`SHIFT+c`)

Turns high resolution files into lighter ones. A large window with a search bar and the list **FILES TO CONVERT**: every file of the library with its format, sample rate / bit depth, bitrate, size and the estimated size after the conversion. The first line inside the list holds the pre-filter and the target, the second shows the export folder, the progress of a running conversion or the result of the last one.

| Key | Action |
|---|---|
| `↑` / `↓`, `SHIFT+↑` / `SHIFT+↓` | Move one row / one page |
| `SPACE` | Mark / unmark the highlighted file (and move on) |
| `a` | Mark everything that is shown, or unmark it again when all of it is marked |
| `t` / `SHIFT+t` | Pre-filter **type**, forward / backward: all files, lossless (FLAC, WAV, ALAC), FLAC, WAV, M4A, OGG, OPUS, AAC, MP3 |
| `r` / `SHIFT+r` | Pre-filter **minimum bitrate**: any, 320, 500 or 1000 kbps |
| `h` | Pre-filter **hi-res only**: more than 16 bit or more than 48 kHz |
| `←` / `→` | The **target**: MP3 320 kbps, MP3 V0 (about 245 kbps, variable), MP3 192 kbps, AAC 256 kbps (`.m4a`), Opus 128 kbps |
| `/` or `TAB` | Type in the search bar (folder and file name, all words must match); `TAB` or `ESC` hand the keyboard back to the list, `ENTER` too (in a plain file search) |
| `f:` / `p:` in the search bar | Same as in the main search: typing `f:` turns the bar into `/f:` and the list into the **folders** that hold files (filtered by what you type after it), `p:` turns it into `/p:` and lists the saved **playlists**. `ENTER` on a folder or playlist narrows **FILES TO CONVERT** to just its files (a folder: the files directly in it, like `f` in the main list; the pre-filter still applies, the info line says how many match). The search then works inside that selection. Typing `/` in the bar goes back to the full search (and drops the selection); `BACKSPACE` on an empty `/f:` or `/p:` removes the prefix; `ESC` leaves the folder / playlist list, then the selection, then closes the overlay. |
| `ENTER` | Convert the marked files (the highlighted one when nothing is marked) |
| `c` | Cancel the running conversion |
| `CTRL+p` | Play the highlighted file (the overlay stays open) |
| `ESC` or `SHIFT+c` | Close the overlay. A running conversion goes on in the background and reports on the status line. |

The files are read with `ffprobe` in the background right after the overlay opens (the list says `reading 12/340` meanwhile); filters that need those details (hi-res, minimum bitrate, lossless M4A) show a file as soon as it has been read. The converted files go to the **CONVERSION EXPORT PATH** (Settings → PATHS; by default the `conversion-export` folder inside the download folder), in the same sub folders as the originals below your library folder, with the new extension. **The originals are never changed or deleted.** A file that already exists in the export folder is skipped (so converting the same song to a second MP3 preset needs the old file moved away first). Tags and the cover picture are copied (not to Opus); sample rates above 48 kHz become 44.1 or 48 kHz, more than two channels become stereo. The export folder is left out of the list. Needs `ffmpeg` with `libmp3lame` and `libopus`; the installers and `setup.sh` / `setup.ps1` provide it. The key can be changed with `HKeyConvertOverlay` in `config.txt`.

### Latin letters for Japanese, Korean and Chinese text

Press **`"`** (that is `SHIFT+'` on a US keyboard; on a German keyboard `SHIFT+2`) to show / transliterate Japanese, Korean and Chinese text in Latin letters, press it again to go back. It converts what is *shown*: the titles, artists, albums and file names in the lists, the queue, the metadata panel and the editors, the lyrics in the main screen, the karaoke overlay and the Read Lyrics overlay (translations as well). The files and tags themselves are never changed. The status line says `Latin letters: on` / `off`. On the main screen, with synced lyrics in the lyrics field that have a saved translation (Read Lyrics), the key goes round four stops: the lyrics, in Latin letters, the lyrics **+ the translation** (in `( )` after every line that has one), in Latin letters **+ the translation**, and back; the translation lasts for the session. In the **big video overlay** the key is a second way round the lyric line, like `TAB`: the lyrics, in Latin letters, (with a saved translation: the lyrics + the translation, in Latin letters + the translation,) and **no lyrics**, then the lyrics again. The switch is remembered (`LatinLetters=true/false` in `config.txt`; the key is `HKeyTranslit` in Settings → REFERENCE).

**In the radio mode** the same key switches the station names, the title that plays now, the station lists, the presets and the radio browser (the radio's cheat sheet lists it); the setting is the same one, so it carries over when you switch modes, and the radio writes `LatinLetters=` into `config.txt` for you.

| Script | Becomes | Example |
|---|---|---|
| Japanese kana (hiragana, katakana) | Hepburn romaji: `shi`, `tsu`, `kya`; the small *tsu* doubles the next consonant (`がっこう` → `gakkou`, `まっちゃ` → `matcha`); the long vowel mark gets a macron (`ラーメン` → `rāmen`); `ん` before a vowel gets an apostrophe (`しんあい` → `shin'ai`); `ファ`, `ティ`, `ウィ` ... as `fa`, `ti`, `wi` | `さくら` → `sakura` |
| Korean Hangul | Revised Romanization, sound by sound (`한국어` → `hangugeo`); a final consonant before a vowel moves on to it. Pronunciation changes between consonants (nasalisation ...) are not applied | `안녕하세요` → `annyeonghaseyo` |
| Chinese characters | Hanyu Pinyin with tone marks, one syllable per character; a character with several readings gets its most common one (`长` is always `cháng`, `行` always `xíng`; sung and spoken text will be wrong in places) | `周杰伦` → `zhōu jié lún` |

**Kanji and Chinese characters: Japanese or Chinese?** The same characters are read very differently (`東京` is *tōkyō* in Japanese and *dōng jīng* in Chinese; in Japanese the reading even depends on the word), and only a large dictionary could name the Japanese reading. So Mousiki only converts Chinese characters when it is **sure the text is Chinese**, and leaves them alone otherwise (a wrong reading is worse than none). A text counts as...
- **Japanese** when it has kana in it, or when any other tag of the same track has (`ありがとう` as the title makes the artist `周杰倫` Japanese for that track), or when it has a character only Japanese uses (`桜 楽 変 沢 畑 峠` ...). The characters stay: `愛してる` becomes `愛 shiteru`.
- **Chinese** when it has a character only Chinese uses (the simplified forms `们 这 乐 伦 爱 谢` ...), or when another tag of the track says so. They become pinyin.
- **Not known** when nothing says it (`東京`, `周杰倫`, `你好` are the same in every writing): unchanged. Once **one** track of an artist is recognised (a title with kana, a simplified-only character in any tag), the artist's name is remembered as Japanese / Chinese for all the other tracks, as soon as their tags are read.
- The switch `LatinHanziDefault` in `config.txt` decides what such unknown characters are: `leave` (default) leaves them alone, `chinese` reads them as Chinese (pinyin), if your library is mostly Chinese, and `japanese` treats them as Japanese, if your library is mostly Japanese (**Settings → GENERAL → TRANSLITERATION → Translit. Kanji** does the same: `Leave` / `Chin.` / `Jap.`): they stay as they are unless the optional kanji reader (below) is installed, which then reads them in the background like any other kanji of Japanese text.

**Names written both ways.** A name stored as `Kenshi Yonezu (米津玄師)`, `米津玄師 - Kenshi Yonezu` or `Kenshi Yonezu / 米津玄師` (a Latin part and a part in Chinese characters or kana, separated by `(` `)`, `[` `]`, ` - ` or ` / `) is shown as just its **Latin part** when the switch is on, and the pair is learned: the same characters on their own in another tag (`米津玄師` as the artist of another track) are then shown as `Kenshi Yonezu` too.

**Learned from your own library.** Many libraries name the files in Latin letters while the tags use the original script (`Music/Eason Chan/...` with the artist tag `陈奕迅`). When at least three tracks of an artist written in Chinese characters or kana sit in folders (artist or album folder) or in files (`Artist - Title`) that name the same Latin spelling - and no other spelling is as frequent - Mousiki learns the pair and shows the Latin name from then on. Learned pairs, and pairs from `Name (名前)`-style tags, are kept in `kanji_readings_learned.txt` next to `config.txt` (you can edit or delete lines; your own `kanji_readings.txt` always wins).

**Spelling of Japanese (Settings → GENERAL → TRANSLITERATION).** By default Japanese is written the way English and German readers find easiest: long vowels spelled out (`kienuyou`, `koohii`) and the particle を as `o` (`koe o kikasete`). A small っ doubles the next consonant (`ittemo`); a full-size つ before て / た after another kana, as many lyrics sites write it (`いつて` for `いって`), is read the same way (`itte`, not `itsute`; `かつて` stays `katsute`). The particle は is written `wa` when it stands alone (`は いけない` = `wa ikenai`), after で / に / と / へ / から at the end of a phrase or before ない (`kokodewa ikenai`), and after a kanji (`僕は` = `boku wa`); inside words it stays `ha` (`nihatori`). **Latin Macrons** (on) writes long vowels with a macron instead (`kienuyō`, `kōhī`, `ōkii`); **Latin Wo** (on) writes を as `wo`. Both are off by default and take effect at once. **Translit. Kanji** (same category: `Leave` / `Chin.` / `Jap.`, default `Leave`) decides what characters that could be Japanese or Chinese (`東京`) are read as, see the switch `LatinHanziDefault` above: it is the same setting, so it also changes `config.txt`. Spaces are only where the text has them: the conversion does not split a run of kana into words.

**Latin Name Lookup (opt-in, Settings → GENERAL → TRANSLITERATION).** For artists written in *Chinese characters* whose Latin name is still unknown, Mousiki can ask MusicBrainz in the background, one name at a time (about every 1.5 seconds, longer pauses when MusicBrainz is busy or you are offline). The answer is kept in `kanji_readings_learned.txt`, so every name is asked for only once; names MusicBrainz does not know are remembered as well (`none: <name>`). It needs Python 3, like the cover fetch. **Privacy:** switching it on sends the artist *names* from your library - and, as with any web request, your IP address - to musicbrainz.org. Nothing else (no titles, files, paths or play history) is sent. That is why it is **off by default** (`LatinNameLookup=false`); with it off nothing leaves your computer.

**Kanji readings with pykakasi (optional).** Kanji in Japanese text stay as they are, because their reading depends on the word. If you install the small Python package **pykakasi** (`pip install pykakasi`; about 10 MB), Mousiki uses it while the Latin letters are on: titles, artists and albums of Japanese tracks whose kanji stayed are read in the background in batches (`scripts/kanji_reading.py`), and then show up in Latin letters (`夜に駆ける` → `yoru ni kakeru`). The readings are kept in `kanji_readings_cache.txt` next to `config.txt` (each text is read once; delete the file to read everything again). It all happens on your computer, nothing is sent anywhere, and without pykakasi everything works as usual (the status line says once that it is not installed).

Your own `kanji_readings.txt` wins over it. pykakasi is **not** part of Mousiki and is not downloaded by the build: it is licensed GPL-3.0-or-later, so it is a separate program that you install if you want it; Mousiki only calls it. Texts that could be Chinese as well as Japanese (`東京` alone, without kana or other hints) are never sent to it. **Word spacing (janome, optional).** Japanese is written without spaces, so kana alone (`わたしはあなたがすきです`) come out as one long word (`watashihaanatagasukidesu`). With the small package **janome** (Apache-2.0, pure Python, about 20 MB with its dictionary; `pip install janome`) next to pykakasi, the reader cuts every Japanese line into words first: `watashi wa anata ga suki desu`, `raamen o tabe ni ikou` (particles stand alone and は / へ / を are read wa / e / o; endings stay with their verb).

Lines with five or more kana are sent to the reader as well, not only those with kanji. Korean already keeps the spaces of the text, and Chinese is written one syllable at a time (`wǒ ài nǐ`), so only Japanese needs this. Readings read before janome was installed stay as they were: delete `kanji_readings_cache.txt` to read everything again. **Installing it:** the Windows installer has an unticked option, *Download pykakasi so kanji are shown in Latin letters too*; it downloads pykakasi, janome and their small helper packages from pypi.org (five pure-Python files, the same on every platform; each is checked against the exact checksum pinned in `scripts/kanji_pins.json`, any other file is refused; `python release.py pin` refreshes the pins) into the `pylib` folder of the installation, using the Python that comes with Mousiki.

It needs internet during the installation; if the download fails, Mousiki just goes without. `setup.sh --with-kanji` / `setup.ps1 -WithKanji` run `pip install --user pykakasi janome` for a source build. A new installation of a newer version removes `pylib`; the option is remembered and downloads it again. **Common repairs on top of the two packages:** the na of a na-adjective, the endings *desho* / *darou*, and *kedo* / *keredo* are written as words of their own (`oshare na`, `nai desho`, `kamoshirenai kedo`); `donna ni` / `sonna ni`; `saretatte` (not `sareta tte`); a full-size つ before て / た is read as the small っ (`いつて` = `itte`); and a hiragana のむ right after a katakana word is the verb 飲む (`コーヒーのむのよ` = `koohii nomu no yo`); *kara* / *node* / *noni* / *shi* / *ga* after a verb are words of their own (`dekiru kara`, `wakaranai node`); `nandemo` is one word; numbers against Japanese text are read out (`1日` = `ichinichi`, `3周` = `sanshuu`, `2羽` = `niwa`, `15ぴょこ` = `juugo pyoko`; `F1` stays); loanword sounds are spelled as sung (`ティー` = `tii`, `ウィ` = `wi`); and a space in the lyrics always starts a new word; `は` before `ない` stays apart (`nikumitaku wa nai`), a noun after a verb ending too (`tsubureta bun`), the figures of a number belong together (`nijuuni seiki`), `一人` / `二人` are `hitori` / `futari`, the middle dot `・` and `( )`, `-`, `,` in Latin remarks are spaced as in writing (`parappa parappa (wow-oh)`), and a katakana `ヘ` after a katakana word is the particle `e`.

A line of a song with a Latin remark in brackets is not taken for a "name (Latin name)" pair. The reader marks long vowels, so they follow the **Latin letters: macrons** setting like the built-in conversion does (`kyou` / `kyō`, `koohii` / `kōhī`). The cache file remembers a fingerprint of `scripts/kanji_reading.py`: when the reader's rules change (an update, or your own edit of the script) the file is started again by itself and everything is read again with the new rules. Installing or upgrading pykakasi / janome themselves is not noticed; delete `kanji_readings_cache.txt` by hand after that.

**Name and spelling side by side.** A tag such as `Kaneko Ayano カネコアヤノ` or `HAKU ハク。 (Jap.)` (the Latin name followed by the same name in kana, without brackets) shows just the Latin part: when the kana really spell the Latin name (also with the words swapped, long vowels and small spelling differences ignored). Artist tags with kanji (`Anri 杏里`, `Ichiko Aoba 青葉市子`) are shown as the Latin part too, as soon as the track has been seen in a list; the characters alone elsewhere (`杏里`) then show the Latin name as well. Particles after a kanji get their own word (`日本 no shitipoppu`), and kana written with a separate voicing mark (ト+゛) are joined first.

**The reading dictionary.** Mousiki knows the readings of some fifty well-known Japanese artists whose names are written in kanji (`米津玄師` = Yonezu Kenshi, `椎名林檎` = Shiina Ringo, `坂本龍一` = Sakamoto Ryuichi ...). You can add your own words (or correct one) in the text file `kanji_readings.txt` in the folder of `config.txt` (`~/.config/mousiki/`, `%USERPROFILE%\.config\mousiki\` on Windows), one per line, UTF-8:

```
# a word (or a whole title) = its reading; the longest match wins, also inside longer texts
夜に駆ける = Yoru ni Kakeru
一青窈 = Hitoto Yo
# which language a text is (used for its characters when nothing else says it)
chinese: 周杰倫
japanese: 東京事変
```

The file is read when Mousiki starts. The dictionary wins over everything else, and the searches use it too.

**Searching** needs no switch: the library search (`/`), the meta editor, the playlist editor and the search of the queue overlay always also look at the Latin spelling of titles, artists and albums, so `sakura` finds `さくら`, `hanguk` finds `한국어 노래` and `zhou jielun` finds `周杰伦` (Chinese: only when the text is recognised as Chinese, see above; the typo tolerance, the accents and the run-together words of the fuzzy search work on that spelling too). The characters themselves are found as usual. The **radio's** station search (the main screen, the menus and the station lists) does the same with the Latin spelling of station names, genres and countries. The **Radio Browser** search (the online station search) is answered by the radio-browser.info server, which only matches the text as it is stored there, so the Latin spelling does not apply to it. The radio's station search (main screen, menus, station lists) does the same with station names, genres and countries. The **Radio Browser** search (`SHIFT+s`-style online search) is answered by the radio-browser.info server, which only matches the text as it is written there, so it cannot use the Latin spelling unfortunately.

### Cover fetch overlay (`ALT+c`)

*On macOS the default is `SHIFT+q` (see [`ALT` on macOS](#alt-on-macos-option)); rebind *Open Cover Fetch* under Settings → Reference if you like.*

Finds the **front cover** of albums on MusicBrainz / the Cover Art Archive and saves it next to your music. It is an overlay of its own (and not a tab of the meta editor) on purpose: MusicBrainz is sometimes wrong or unsure about album titles that come from loose files, so fetching those was not included in the meta data menu and should be a deliberate step on a list you have looked at, not something that runs along while tags are edited. Music player only (`HKeyCoverFetch` in `config.txt` changes the key; `SHIFT+c` stays the conversion overlay). Needs Python 3 (`scripts/fetch_cover.py`, only the standard library) and an internet connection.

Two tabs, switched with `←` / `→` or `ALT+←` / `ALT+→`:

**ALBUM LIBRARY** looks like the meta editor: a search bar on top, the **ALBUM LIBRARY** on the left, the **ALBUM ART** on the right.

- The search works like the meta editor's: `f:` lists matching folders (`f:abbey`), anything else searches the whole meta data of the tracks. The result is a list of **folders** (`ENTER` or `SPACE` opens one, the albums are indented below it); inside a folder only the **album names** (the album tag) are listed, each once, with the number of covers it has. Tracks without an album tag are not listed (the pane says how many).
- An album **without any cover** is drawn in the legend colour. "Cover" means a picture connected to the album: the one inside the first file, a fetched cover, a picture of the folder whose name is close to the album, `cover.jpg` / `folder.jpg` ... when the folder holds only this album, or a picture you chose for it.
- Filters: `x` albums with **no cover**, `o` with **one cover**, `s` with **several covers**, `p` albums with a **previous unsuccessful fetch**, `r` albums **recently fetched** (the last 14 days; the list shows just album and artist; check the covers in the picture pane), (the pane title shows it, `ESC` takes it off). Albums MusicBrainz or the Cover Art Archive had nothing for are **remembered** and are not listed any more, so they are not asked for again and again; only `p` shows them, and `a` on one tries it again. A temporary problem is not remembered but tried again: HTTP 500 (*internal server error*) and 503 (*service unavailable*) mean that the MusicBrainz / Cover Art Archive server is busy or hiccups, not that the album is unknown. Such albums are asked for again after the rest of the list, up to three more times, after pauses of 45, 90 and 135 seconds (the status line counts down; `SHIFT+c` stops). The title search first asks for the exact title and then uses MusicBrainz' fuzzy search, which tolerates typos and small differences (a close title is still required). While the covers are still being counted the footer says so.
- The ALBUM ART pane starts with the **album title and the artist**; the highlighted album's row and these two lines scroll as a marquee when they are too long (Settings → *Marquee Scrolling*).
- `SHIFT+d` **removes the album title** of the highlighted album (after a question): the album tag of all its tracks becomes an empty, *pending* edit of the meta data editor, so a wrong title can be taken away here and the album is tagged again there; nothing is written to the files until `CTRL+s` in the meta editor (`CTRL+SHIFT+x` discards). The album leaves this list as an untagged one. Pending album edits of the meta editor are also what this list shows.
- `a` puts the highlighted album (on a folder row: all its albums) on the fetch list, `SHIFT+f` puts everything the search shows (respecting the filter) on it.
- `t` switches the cover of the right pane between **ASCII** (braille dots) and **full resolution** (a real picture, with Kitty / Sixel terminals). Full resolution is the default; a terminal without Kitty / Sixel always shows ASCII. The switch is shared with the cover pane of the meta editor (`t` there, see below).
- `TAB` moves the focus search bar → library → **ALBUM ART**. The right pane shows the cover the album has now and, below it, the pictures that belong to it. In that list `↑` / `↓` preview a picture, `ENTER` makes it the **cover of this album name** (an album default), `n` shows no cover for the album, `c` clears the choice (Settings → Cover Search decides again), `DEL` / `d` deletes the picture from the disk after a question (not the one inside a file). A picture you chose for a **single track** in the meta editor goes before this album default.

**FETCH LIST** holds the albums to fetch. `ENTER` (after a question that says that the album name and the artist (the one most tracks of the album have) are sent to MusicBrainz, and song titles only as a fallback: the search asks for album + artist first, exact and then fuzzy; only when that finds nothing, up to three song titles of the album are added, which limits the search to releases that contain one of those songs, and a release found that way is marked `[songs confirmed]` in the `r` filter) fetches them one after the other, `SHIFT+c` stops, `DEL` removes one, `SHIFT+d` empties the list. Every album is asked for **once**, however many songs it has; only the **front** cover is taken, and where the archive offers several sizes the lightweight JPEG is preferred.

The cover is saved as `fetched_covers/<album>.jpg` **inside every folder that holds a track of the album** (copied when the album is spread over several folders, so there can be duplicates; that is fine with JPEGs). The folder is part of every Cover Search option except **Within File Only**, so a fetched cover is found by the player and the other overlays right away. Albums MusicBrainz does not know, or without a front cover in the archive, are marked in the legend colour with the reason. Closing the overlay does not stop a running fetch. `ALT+c` opens the overlay and closes it again (also from the search field); `SHIFT+r` rescans the music folders (new, moved or removed files) without leaving the overlay.

<img alt="Cover fetch menu." src="images/cover_fetch_menu.jpg" width="510" />

### Fetch videos overlay (`ALT+v`)

The video counterpart of the cover fetch overlay: it finds the videos of many songs at once. It is part of the Video mode (chapter 3, *Video mode*), but works while the mode is off as well. It opens with `ALT+v` (`SHIFT+d` on a Mac), from the `[ General Fetch Videos Menu ]` button of the VIDEO SETTINGS overlay and from VIDEO OPTION.

**FETCH VIDEOS** (`ALT+v`, `SHIFT+d` on a Mac; the `[ General Fetch Videos Menu ]` button of the VIDEO SETTINGS overlay; key `HKeyVideoFetch`): a **full-screen overlay** built like the cover fetch and meta data menus. **Left: SONGS** – the songs that have no video yet (no connection and no video of the same name beside them; also while the Video mode is off) and the playing song, on which the cursor starts; the filter field on top narrows the list. **Right: VIDEOS** – the videos found on YouTube (yt-dlp) for the song under the cursor, with the **preview** (thumbnail as a real picture in Kitty / Sixel terminals, braille dots otherwise) of the video under the cursor. The search starts **by itself** when the cursor has rested on a song for a moment; it searches with the **file name and the tags** (artist + title) and merges the hits (`CTRL+t`: file name + tags / file name / tags).

A song is marked `[ ]` not searched, `[~]` searching, `[?]` several videos – **a choice is needed**, `[x]` chosen, `[-]` nothing found. `ENTER` on a song goes into its videos, `↑`/`↓` look at them (the preview follows; `≈` marks the one whose length is closest to the song's; `o` opens its page), `ENTER` / `SPACE` **chooses** the highlighted one (the cursor stays on that song), `c` clears the choice. A single hit is the choice already; several hits are **never picked automatically**. `s` searches the song again, `SHIFT+s` searches every shown song one after the other. `/` (`SHIFT+7` on a German keyboard) jumps to the filter field; `CTRL+f` changes **which songs are listed**: missing video only (default; plus the playing song) → all songs → songs that have a video (marked `[v]`, re-fetch with `r`) → **chosen** (only the songs with a chosen video, e.g. to look over what is going to be downloaded).

A song that **has a video already** (the playing one) is marked `[v]`, is **not searched by itself** and shows its video in the VIDEOS pane instead; `r` offers a **re-fetch**: after a warning that the former video is unassigned from the song (the file stays on the disk) it is searched like the others, and a downloaded choice replaces the pairing. `SHIFT+a` **downloads only the chosen video of the song under the cursor** (the legend: *Download only current selected*), the other choices stay. `SHIFT+f` (*Download all chosen (N)*, N = how many songs have a choice) **downloads only the chosen videos** (picture up to `VideoDownHeight=` pixels, mp4) into `video_down` in the download folder, named like the song, and pairs each with its song; songs without an active choice are left alone (the status line says how many still need a choice).

**Nothing is lost when you leave the overlay without downloading:** the videos found for the songs and your choices are saved at every change (`video_fetch_state.json`, next to `config.txt`) and are there again the next time the overlay opens, until the video is downloaded (a song that has its video now, or whose file is gone, is dropped from it). `CTRL+c` cancels a running download; `ESC` goes back / closes (a running download goes on and the end is reported in the status line). It needs `yt-dlp` and `ffmpeg`; please respect the terms of the site and the rights of the artists.

<img alt="FETCH VIDEOS: the songs without a video, the videos found for the song under the cursor and a preview" src="images/Video_Fetch_Videos.jpg" width="510" />

#### The VIDEO FILES tab

**FETCH VIDEOS, the second tab VIDEO FILES** (`ALT+←` / `ALT+→`, or `←` / `→` outside a text field, switch between the two tabs): the place to **overlook and delete videos**. **Left:** every video file of the library (also while the Video mode is off) and every video a song is connected to, even outside the library folders; the ones that are **coupled with a song are highlighted** and marked `[c]`, the others (`[ ]`) are *video only*. **Right:** the video under the cursor with its folder and size, the **song or songs that show it** (a connection by hand or a download, or the same file name beside it; a song that was set to *no video* does not count) and a **frame of the video** as a picture (Kitty / Sixel; no picture in other terminals). For a **video only** file the detail pane offers `[CTRL+3 / m]` **makes an mp3 song from this video** (ffmpeg, in the background): the sound is saved in the regular download folder, named like the video, and connected to it (the song then shows the video).

The row sits above the note about the deletion; the picture has an empty row above and below it. `CTRL+3` is reported only by terminals that send modified keys (kitty, xterm with modifyOtherKeys); a classic terminal sends `ESC` for it, so `m` does the same everywhere. A video without a sound track says so. `CTRL+f` steps through the filters **all videos / coupled / video only / newest first** (all videos, the ones added or downloaded last on top, by the time the file was last changed), `/` jumps to the filter field (it matches the file name, the folder and the names of the coupled songs). `DEL` **deletes the video file** after a question (`DEL` or `ENTER` again confirms, anything else cancels); `u` **undoes the last deletion**, one after the other, and brings the file back to its folder together with its connections.

A deleted video is only moved to a holding folder (`video_trash` next to `config.txt`) and is removed for good when Mousiki closes, so an undo works until then (the replaced file of a *Refetch this Video* is deleted at once and cannot be brought back); its connections go with it and the songs that used it have no video afterwards (a coupled video asks with the number of songs). Only the chosen file is deleted, never a song.

#### Videos nobody uses and no double downloads

**Videos that nobody uses:** FETCH VIDEOS only downloads the videos you **choose** (`SHIFT+f`), once per video (the same file is connected again instead of fetched twice, see *No double downloads*). Nothing is fetched that no song asked for. What can be left over is a video that a **re-fetch** (`r`) replaced: the former video is unassigned but its file stays on the disk -- it shows as *video only* in the VIDEO FILES tab, where `DEL` removes it.

**No double downloads:** every video Mousiki downloads (SEARCH YT, FETCH VIDEOS) is written to `history/downloaded_videos.txt` in the download folder (yt-dlp's archive format, `youtube <id>`) and to `history/downloaded_videos_files.txt` (which file it became). When the same video is chosen again and its file is still there, Mousiki **connects that file** to the song instead of fetching it again; a deleted file can be downloaded again. Videos have a list of their own because the same YouTube id can also be a song (`downloaded_history.txt`). The same two files are used by a shell function that downloads videos from a terminal (for PowerShell, `down_vid "url"` saves `<title> [<id>].mp4` into `video_down`), so a video fetched there or here is never fetched twice.


## 5. Queue (main UI)

The queue is a list of tracks that play **before** the normal list continues. The bottom border of the pane shows how many titles are below the visible rows (`( 5 more )`), like the list pane. Press `TAB` to move focus into the queue panel when you want the arrow keys or `d`, `4`, `5`, `SHIFT+4`, `SHIFT+5` to work on it.

| Key | Action | What it does |
|---|---|---|
| `a` | Add hovering track as **next** | With the **list** focused, puts the highlighted track at the **front** of the queue, so it plays next. Pressing `a` on several tracks in a row keeps their order: A, B, C play as A, B, C. On a playlist row it queues all of the playlist's tracks at the end instead. With the **queue** focused, `a` does nothing (the **bulk-add** panel is `SHIFT+g`, see below). |
| `e` | Add hovering track to the **end** | With the **list** focused, adds the highlighted track to the end of the queue. On a playlist row it queues the whole playlist at the end. With the queue focused it only reminds you to focus the list first. |
| `d` | Remove hovering track from queue | Removes the highlighted queue item. Focus the queue with `TAB` first. |
| `4` | Move hovering queue item up | Moves the highlighted queue item one place up. Focus the queue first. |
| `5` | Move hovering queue item down | Moves the highlighted queue item one place down. Focus the queue first. |
| `$` (Shift+4) | Move to top | Moves the highlighted queue item to the very top of the queue. |
| `%` (Shift+5) | Move to bottom | Moves the highlighted queue item to the very bottom of the queue. |
| `!` | Lock / unlock the queue | The queue is **locked by default**: a played track moves to the end of the queue. Unlocked, it leaves the queue. See *Locked queue* below. |
| `X` (Shift+X) | Clear the whole queue | Asks "Want to clear queue?" first. See below. |
| `CTRL+SHIFT+z` | Undo the last queue clear | Brings back the queue that `SHIFT+x` cleared. See *Undo clear* below. |
| `CTRL+SHIFT+u` | Queue to playlist | Saves the queue's local tracks as a playlist. See *Queue to playlist* below. |
| `SHIFT+a` | Add the highlighted library track to a playlist | Opens a small overlay (new / existing playlist) and saves the track into it at once. See *Add a track straight to a playlist* in the Playlists chapter. |
| `SHIFT+g` | Bulk add | Opens the bulk-add panel (paste a YouTube playlist link) from any pane, not only with the queue focused. See *Bulk add* below. Rebindable (Settings → REFERENCE: *Bulk Add*). |
| `K` (Shift+K) | Big queue overlay | Floats a larger version of the QUEUE pane over the main UI. See below. |


### Big queue overlay (`SHIFT+k`)

The same idea as the big list overlay, for the queue: a large window that shows the QUEUE pane with many more rows. Each row also shows the track's length (`mm:ss`) in a column at the right, when it is known (the small queue pane does not have this column). It is on `SHIFT+k` (and not on `q`) so that you cannot quit the app by accident. It shares the cursor with the small queue pane, and the queue is automatically focused while it is open, so the arrow keys move through the queue. The artist column has twice the room it has in the small pane (32 characters instead of 16, in a window wide enough for it).

| Key | Action |
|---|---|
| `SHIFT+ARROW_DOWN` / `SHIFT+ARROW_UP` | Next / previous **page**. At the end the cursor jumps to the last / first entry. |
| `ARROW_UP` / `ARROW_DOWN` | Move one row |
| `4` / `5` (default) | Move the hovered track up / down in the queue |
| `SHIFT+4` / `SHIFT+5` (default) | Move the hovered track to the top / bottom of the queue |
| `!` (default) | Lock / unlock the queue |
| `SHIFT+s` | **Shuffle order**: puts the queue in a random order (on a locked queue the track that plays now stays at the end). Only inside the big queue overlay; on the main screen `SHIFT+s` is still the Cover style overlay |
| `SHIFT+u` | **Undo shuffle**: the order from before the last shuffle comes back (one level). Tracks added since stay behind the others, tracks removed or played since are simply gone from it; on a locked queue the track that plays now stays at the end. `X` (clear all) forgets the backup. Only inside the big queue overlay; on the main screen `SHIFT+u` is still the full-screen spectrogram |
| `d` | Remove the hovered track from the queue |
| `a` | Does nothing while the queue is focused: it only adds a track from the library pane. Use `SHIFT+g` (rebindable: **Bulk Add**) to open the bulk-add panel from any pane |
| `SHIFT+x` | Clear the whole queue (asks first) |
| `CTRL+SHIFT+z` | Undo the last queue clear |
| `CTRL+SHIFT+u` | Save the queue as a playlist (opens the playlist editor) |
| `ESC` or `SHIFT+k` | Close the overlay (the previous focus is restored) |

Only one of the big overlays can be open at a time: `SHIFT+k` while the list overlay is open switches to the queue overlay, and vice versa. The same goes for the **folder overlay** (`SHIFT+f`): from the list or the queue overlay `SHIFT+f` switches to it, and inside it `SHIFT+l` / `SHIFT+k` switch back, without closing the overlay first. Pressing `/` in the queue overlay opens its own **search bar at the bottom** (under the queue box, so it cannot be mistaken for the search of the list overlay): the entries of the queue that match (typo tolerant like the library search; it looks in the title, artist, album, year, file and folder names and in **every tag of the file**, also the ones no screen shows, such as genre, composer, album artist or comment: the tags of the queued files are read in the background when you start typing, so a match on a hidden tag can take a moment to appear) are marked in the header colour (as the text colour: a match under the cursor keeps the cursor's background, and a match that is playing keeps the playing row's background, so the marking is never lost) and the cursor jumps to the first one; `↑` / `↓` go to the previous / next match, `ENTER` leaves the bar (the matches stay marked), `ESC` clears the search (and the next `ESC` closes the overlay).

The queue keeps its order, nothing is hidden. The bar shows the number of matches. Playback keys (`n`, `b`, `p`, seek, volume) keep working. The bottom border of the frame shows the page counter and the number of tracks. All commands of the overlay are listed in a gray **legend below the frame** (`[d] delete`, `[SHIFT+x] clear all`, `[4/5] move up/down`, `[SHIFT+4/5] move to top/bottom`, `[!] lock` / `[!] unlock`, `[CTRL+SHIFT+u] queue to playlist`, `[CTRL+SHIFT+z] undo clear`, `[SHIFT+UP/DOWN] page`, `[ESC] close`).

<img alt="Big queue overlay" src="images/Playback_Main_UI_QUEUE_OVERLAY.jpg" width="510" />

*Big queue overlay can be opened via `SHIFT+k` and closed via the same command or `ESC`. Fast scrolling (scroll per page) is possible via `SHIFT+↑/↓`.*

### Locked queue (`!`)

The queue is **locked by default**. A locked queue keeps all its tracks: when a track is played (by auto-advance or by `n`) it **moves to the end of the queue**, so the queue loops instead of draining, and the next track is always the one at the top, also in shuffle mode (only SQ, the box's name for shuffle with titles in the queue, picks at random when a track ends): `n` and the end of a track take the next title of the queue, `#` picks a random one (it is sent to the end the same way). `d` and `SHIFT+x` still remove tracks, locking only stops tracks from disappearing by themselves. The panel title shows `QUEUE (locked)`.

Press `!` to **unlock**: a track then **leaves the queue** once it is played, and the queue runs empty. Press `!` again to lock it. The lock state is part of the saved session, so a session saved by an older version keeps the state it was saved with (press `!` once if it comes back unlocked). The play modes do not change this, with one exception: in `Q` (queue then stop) a locked queue is played through once and playback then stops instead of looping.

### Undo clear (`CTRL+SHIFT+z`)

Brings back the queue that was cleared last with `SHIFT+x`. The restored tracks go in **front of** anything that was queued after the clear. There is **one** level of undo: after it is used (or before anything was cleared) the status line says that there is nothing to undo.

### Queue to playlist (`CTRL+SHIFT+u`)

A small overlay asks first: **New playlist** or **Existing playlist** (`←` / `→` or `TAB` to choose, `ENTER` confirms, or press `n` / `e` directly; `ESC` closes it). With **Existing playlist** the overlay shows a search field and a list of the saved playlists (all of them while the search is empty); `↑` / `↓` choose, `ENTER` adds the queue's tracks to that playlist (ones it already holds are skipped), `ESC` goes back. Either way the playlist editor then opens on the Create/Edit tab and **the change still has to be saved with `CTRL+s`**.

With **New playlist** the editor opens with the queue's tracks already in the new playlist and the **name field focused**: type a name and press `CTRL+s` to save (the editor stays open, `ESC` leaves the name field, a second `ESC` leaves the editor). Playlists hold local files only, so **online (streamed) queue items are left out** and counted in the status line; duplicate files are added once. With an empty queue, or a queue with online tracks only, nothing opens and the status line says so.

### Clear queue prompt (`SHIFT+x`)

The prompt starts on **No**, so an accidental `ENTER` never wipes the queue.

| Key | Result |
|---|---|
| `←` | Highlight Yes |
| `→` | Highlight No |
| `TAB` | Toggle between Yes and No |
| `ENTER` | Take the highlighted answer |
| `y` | Yes: clear the queue |
| `n`, `ESC` or any other key | No: cancel |

If the queue is already empty, the status line just says so. A cleared queue can be brought back with `CTRL+SHIFT+z` (see above).

### Bulk add (`SHIFT+g`)

Paste a YouTube playlist link to queue tracks from it. Bulk add only puts the titles into the queue: **nothing is downloaded when adding**; each track is fetched when it is played.

1. **Type or paste the link** and press `ENTER` to fetch it (`ESC` cancels). The link field is a normal text box: `←` / `→` move the caret, `SHIFT+←` / `SHIFT+→` mark, `HOME` / `END`, `DEL`, `CTRL+c` / `CTRL+x` / `CTRL+v`.
2. Once the results appear: `↑`/`↓` move, `SPACE` stars or unstars a row, `a` queues **all** of them, and `ENTER` queues **only the starred** ones.
3. `ESC` throws everything away.

**Songs you already have.** Mousiki reads the download history (`history/downloaded_history.txt` in the download folder, the same archive `yt-dlp --download-archive` uses). A result marked `+` has a file at hand (in the download folder, or anywhere in your library, e.g. after you moved it): when it plays, that file is used and nothing is downloaded. A result marked `~` was downloaded before but its file is not in the library any more (moved out of Mousiki's view, or deleted): it is fetched again when played. The same marks are in the ONLINE RESULTS list of a YouTube search. A library file found this way is never deleted by *play only* and is never copied again when you add the track to a playlist. A file is recognised by the video id in its tag (files downloaded from this version on), by its name (`<title>` or `<title> [<video id>]`) or, when both fail, by the size and length Mousiki remembered.

Two options sit in the bottom row of the panel (both work in either step, are remembered and are settings of their own: `BulkAddSave=`, `BulkAddVideo=` in `config.txt`):

| Key | Option | Meaning |
|---|---|---|
| `CTRL+s` | **Save** ON / OFF | **ON** (default): a track is fetched when it plays and its file stays in the download folder, as every streamed track does. **OFF** = *play only*: a file that was **not** in the download folder before is deleted again after the track, as soon as the next one has started and at the latest when you quit; a file that was already there is never touched. A track you save yourself with the *Download Stream* key while it plays is kept. |
| `CTRL+o` | **Video** ON / OFF | The video of each added track is downloaded when the track plays (one video at a time, into `video_down`) and connected to it, like a video from SEARCH YT. It needs **Video mode** (the video overlay) to be shown. With **Save OFF** the video is deleted with the track, unless it was downloaded before or other songs use it. |

The options apply to what you add **next**; tracks already in the queue keep what they were added with (this is not stored in the saved session: after a restart they are normal queue entries). Bulk add works with YouTube links; the video option does not apply to SoundCloud / Bandcamp tracks.

<img alt="Bulk add: link entered and results listed" src="images/Queue_Add_Bulk.jpg" width="510" />

*Bulk add with the fetched results.*

---

## 6. Playlists

`P` (Shift+P) opens the **playlist editor**, a full-screen overlay for building playlists from your local (or downloaded) tracks. It has two tabs: **Create/Edit** and **Saved Playlists**. Playlists are used from the main screen with `/p:` (see [Search](#4-search-main-ui)). The editor uses the same tab strip as the settings: the title and, on the Create/Edit tab, the **name field** (25 characters) sit on its top line, the tab names on the right.

The LIBRARY and PLAYLIST TRACKS panes of the Create/Edit tab share four columns: **Filename** (a narrow one), **Title**, **Artist** and **Album** (the album tag, `-` when there is none). On the row under the cursor every column that is too long for its width scrolls as a marquee (Settings → GENERAL → *Marquee Scrolling*; off: cut with `...`).

Playlists are stored in **one** folder, set under **Settings → PATHS → PLAYLIST PATH**. Without it, the first local path plus `/playlists` is used. Changing the playlist path **copies** the existing playlists to the new folder; nothing is moved or deleted.

When the meta editor **renames** a file, every saved playlist that contains it is updated, so the track does not turn up as `[missing]`. A track whose file is no longer at the stored path (moved to another folder, or a folder renamed) is looked up by file name in your library, i.e. in the folders added under **Settings → PATHS**, and is used from its new place; the playlist file is rewritten when you save the playlist and also whenever the library is rescanned (the rescan updates all saved playlists and the titles already in the queue, and re-reads their tags). Only a file moved outside those folders stays `[missing]`. In the playlist editor such a row is drawn in the top border colour, and with the cursor on it the status line says "missing file" in the header colour. The title and artist columns of the Create/Edit tab are read from the files' tags in the background, also for files outside your library (for example a download folder); until a file has been read the columns show `-` and the folder name.

<img alt="Playlist editor, Create / Edit tab" src="images/Playlist_menu_CREATE_EDIT_TAB.jpg" width="510" />

***Create / Edit** tab: the name field, the library picker with its search (`/`), and the tracks of the playlist being built.*

**The name field:** while it has the focus (and likewise the library search before anything is typed) `←` / `→` switch the tab. `ENTER` opens its **edit mode** with the whole name marked (typing replaces it, an arrow key keeps it for editing; a name has 25 characters at most, the status line says so); typing a letter opens the edit mode too: the field is drawn in the **CHANGE** colours of the Colors tab (*CHANGE TEXT* / *CHANGE BG*, the same as every other input), `←` / `→` move the caret, `ENTER` confirms and goes on to the library, `ESC` leaves the edit mode. **Renaming:** when a playlist that was loaded from the SAVED PLAYLISTS tab gets another name and is saved (`CTRL+s`), it is *renamed*: the file of the old name is replaced, no copy stays. A name that another playlist already has is refused.

<img alt="Playlist editor, Saved Playlists tab" src="images/Playlist_menu_SAVED_PLAYLISTS.jpg" width="510" />

***Saved Playlists** tab: the search field and the list of saved playlists with their track counts.*


| Key | What it does |
|---|---|
| `P` | Open Playlists (create / manage) |
| `←` / `→` | Switch between the Create/Edit tab and the Saved Playlists tab. In the name field or a search box they move the caret instead **once you have typed something there**; `ESC` leaves the box and gives them back to the tab switch (see [Menus with tabs and text boxes](#menus-with-tabs-and-text-boxes)). |
| `ALT+←` / `ALT+→` | Switch the tab from every pane, also while typing. |
| `TAB` | Cycle focus. On Create/Edit: name field → library picker → track list. On Saved Playlists: search box ↔ list. |
| `↑` / `↓` | Move through the focused list or picker |
| `ENTER` | Depends on focus. See the table below. |
| `4` / `5` | Move the highlighted track up or down in the playlist you are building |
| `SHIFT+t` | Library picker: cycle the **sort** of the library list (and of a search result): folder order → *Filenames A-Z* → *Title A-Z* → *Artist A-Z* → *Album A-Z* → *Recently added* (newest first, by when the file arrived in the library) and then **your library filters** (see *Library filters*; the LIBRARY title says `filter: <name>`, and the filter also applies to a search result). The current sort is shown in the LIBRARY title. Works as long as nothing was typed in the search box yet (a capital `T` typed into the box is a letter; press `ESC` to leave the box, or start with a small `t`). The key is the main list's *cycle sort* hotkey (`HKeyCycleSortMode`). |
| `SHIFT+r` | Library picker: **rescans the library** (new files copied in while the editor is open show up at once; the status line says how many tracks there are now). Like `SHIFT+t` it works as long as nothing was typed in the search box yet (`ESC` leaves the box). |
| `/f:` in the search | Search **folders**: the hits are shown as **folder rows** (`▸ parent / folder (n)`), like the folder overlay of the main list. `ENTER` on a folder row **opens / closes** it (its files hang indented below); `ENTER` on a file adds that file. |
| `SHIFT+a` | Library picker: adds the **whole folder** (the hovered folder row, or the folder of the hovered file) to the playlist; files that are in it already are skipped. Same rule as `SHIFT+t`: not while the box has been typed into. |
| `SHIFT+u` | Library picker: **undoes the last add** (one file, or a whole folder from `SHIFT+a`), step by step back. |
| `/f:` | In the search box: search **folders**. `/f:abbey` lists every track whose folder (or its parent folder) contains `abbey`; several words must all match. Combines with the sort. |
| `D` / `DEL` / `BACKSPACE` | Remove the highlighted track (track list focused). On the Saved Playlists tab, `DEL` deletes the selected playlist after a Yes/No confirmation. |
| `e` | On the Saved Playlists tab (list focused): **export** the selected playlist (or, with the scope *Currently (filtered) list*, every playlist the (filtered) list shows) as **M3U8** (default) or **M3U** files. See *Exporting a playlist* below. |
| `c` / `g` | On the Saved Playlists tab (list focused): **filter** the list: `c` shows only the playlists **created** in the program (the playlist folder itself), `g` shows **all given** playlists: the playlist folder and `imported_lists` together (the `export` and `import` folders are never listed); the same key again goes back (the title says `[CREATED]` / `[ALL GIVEN]`; in the combined list the imported ones carry a `↓`). |
| `i` | On the Saved Playlists tab (list focused): **import** `.m3u` / `.m3u8` / `.pls` files from a folder (UTF-8, UTF-16 and old Windows-1252 / Latin-1 files are read; a line that is not valid UTF-8 is taken as Windows-1252) (default: the `import` folder inside the playlist folder, or the PLAYLIST IMPORT PATH if one is set). `SPACE` marks a file, `a` marks all, `TAB` goes folder field -> list -> scope row (*Marked / hovered* or *Whole folder*: every file of the folder), `ENTER` imports, `ESC` cancels. The files in the import folder are **never removed or changed**: the import makes a **copy** in the `imported_lists` folder inside the playlist folder, so the playlist folder itself holds only the playlists you created (the filter keys `c` / `g` tell them apart: created only / everything). A track whose file does not exist on this computer (a list from someone else) is **looked up in your library**, see *Importing a list from another computer* below; what is not found stays in the list as missing, and stream URLs are skipped. The status line counts the matches, the missing files and the URLs. |
| `CTRL+s` | Save the playlist (from every pane of the Create/Edit tab, also while typing) |
| `SHIFT+←` / `SHIFT+→`, `HOME` / `END` | Mark text / jump to the start or end in the name and search fields |
| `CTRL+C` / `CTRL+X` / `CTRL+V` | Copy, cut and paste text in those fields |

### Add a track straight to a playlist (`SHIFT+a`)

In the **main player UI**, with the **library / search result pane** focused (not the library picker inside the playlist menu), `SHIFT+a` (rebindable: **Add Track To Playlist**) adds the highlighted track to a playlist without opening the playlist editor. It uses the same small overlay as *Queue to playlist*: **New playlist** or **Existing playlist** (`←` / `→` or `TAB`, `ENTER`, or `n` / `e`). With **Existing playlist** you search and pick from the saved playlists; with **New playlist** you type a name. `ENTER` adds the track and **saves the playlist at once**; the status line reports it. A track that is already in the playlist is not added twice.

Only tracks can be added, not playlist rows or folder rows (the status line says so). A track from **YouTube, SoundCloud or Bandcamp** is **downloaded automatically** into the download folder first (in the background, the status line says `downloading ...`) and is then added as the local file it has become, so it also shows up in your library. With the queue pane focused the key only reminds you to focus the library pane.

### What `ENTER` does in the playlist editor

| Where | Result |
|---|---|
| Name field | Confirms the name and jumps to the library picker |
| Library picker | Adds the highlighted track to the playlist. (Typing in this pane filters the library live.) |
| Saved Playlists, search box | Moves focus to the list |
| Saved Playlists, list | Loads the selected playlist into the editor |

### Importing a list from another computer

The paths in a playlist made elsewhere (`D:\Music\...`, another user name, another drive) rarely exist here. For every track whose file is not found, the import looks into your **library** (the folders of LOCAL PATH) in two steps, in this order:

1. **File name.** The name without folder and extension: `Queen\01 - Bohemian Rhapsody.flac` finds `Bohemian Rhapsody.mp3`. Case, accents, spaces, punctuation, bracketed parts such as `(Remastered)` and a leading track number do not count. With several files of that name the one in a folder of the same name wins. A file of the same name is **not** taken when both sides name an artist (the `#EXTINF` line of the list and the tag of the file) and the two are clearly different (a second `Intro`).
2. **Title and artist, fuzzy.** Both must be **at least 75 % alike** (similarity = 1 - edit distance / length of the longer text, so `Wonderwal` finds `Wonderwall`). The list side comes from the `#EXTINF` line (`Artist - Title`), from the file name (`Artist - Title.mp3`) and the folder name; the library side from the tags (as far as they have been read - the library reads them in the background after a scan) and from the file names and folders. The order of the words in a name does not matter (`Yonezu Kenshi` = `Kenshi Yonezu`). A track with **no artist anywhere** is taken only on a title that is at least 90 % alike, and only when exactly one library track fits - otherwise it would be a guess.

**Japanese, Korean and Chinese** text is compared twice, as written and by its Latin spelling (the same spelling as the *Latin letters* switch, `SHIFT+'`): a list with `米津玄師 - Lemon` finds `Kenshi Yonezu - Lemon`, `さくら` finds `Sakura`, `사랑` finds `Sarang`, and the other way round. Chinese characters whose language cannot be told (Japanese or Chinese?) stay as written unless LatinHanziDefault or the reading file (`kanji_readings.txt`) says otherwise, so those compare only when both lists use the same characters.

A found track is stored with the **path of your library file**, so it plays and works like any other track of the list; tracks that are not found keep their original path and are skipped when the list is queued. The import never changes the files of the library. The match is made once, when the list is imported: after adding the missing music to your library, import the list again (the copy in `imported_lists` gets the name with ` (2)`).

### Exporting a playlist (M3U8 / M3U)

On the **Saved Playlists** tab, select a playlist in the list and press `e`. A small overlay opens:

| Row | What it is |
|---|---|
| Folder | Where the file goes. It starts as **Settings → PATHS → PLAYLIST EXPORT PATH** (or, while that is empty, the `export` folder inside the playlist folder, created when needed; the lists ignore that folder, so exported files never show up as playlists) and can be changed right here for this one export. The usual text keys work (`←`/`→`, `SHIFT+←/→`, `HOME`/`END`, `CTRL+C/X/V`); `~` is your home folder. A folder that does not exist yet is created. |
| Export | **This playlist** or **Currently (filtered) list**: every playlist the (filtered) list shows right now (the created / given filter `c` / `g` and the search apply, so `c` and then `e` exports only the created ones). `←`/`→` or `SPACE` switch. One file per playlist. |
| Format | **M3U8** (the default, UTF-8) or **M3U**. `←`/`→` or `SPACE` switch while the row is selected. |
| Files | **Playlist file only** (the default) or **With the audio files**: then a **folder named like the playlist** is made inside the export folder, and the playlist file *and a copy of every track* go into it. The list names the copies by their file names (no folder), so the whole folder can be moved, zipped or put on a stick as it is. Two tracks with the same file name get ` (2)`, ` (3)` …; a track that is in the playlist twice is copied once. The copying runs **in the background**: the playlist files are written at once, the progress (`copying the audio files of "Road Trip": 12/40 (30 %)`) shows in the status line of the playlist menu, and the result when it is done. When Mousiki is closed before that, the unfinished job is kept (in `~/.cache/mousiki/export_jobs/jobs.json`) and **goes on at the next start**: files that are complete are not copied again, a file that was cut off is copied anew (copies are written as `.part` and renamed when complete). `←`/`→` or `SPACE` switch. |
| Convert | Only with **With the audio files**. **Off** (the default) copies every file as it is. **MP3 320 kbps**, **MP3 V0** or **MP3 192 kbps** turns the **lossless** files (FLAC, WAV, AIFF, APE, WavPack, DSD) into MP3 while they are copied, for a smaller folder (a stick, a phone); MP3, AAC, Opus and other lossy files are copied unchanged. The list names the new `.mp3` files. Hi-res files are brought down to 44.1/48 kHz and stereo, like in the conversion menu (`SHIFT+c`). Runs in the background with the copying and is picked up again after a restart. Without `ffmpeg` nothing is converted (the status line says so). `←`/`→` or `SPACE` switch. |
| File | What will be written: the playlist name plus `.m3u8` / `.m3u` (with the audio files: `<name>/<name>.m3u8` plus the copies). An existing file of that name is replaced. |

`TAB` or `↑`/`↓` move between Folder, Format, Export and Files, `ENTER` (or `CTRL+s`) exports, `ESC` cancels. The file is an *extended M3U*: `#EXTM3U`, the playlist name, and per track an `#EXTINF` line (`Artist - Title`, length unknown = `-1`) followed by the track's absolute path. Both formats are written as UTF-8, which current players expect for `.m3u` too. Tracks whose file no longer exists are left out; the status line says how many were exported and how many were missing.

### Leaving

In a text box you typed into, the first `ESC` only leaves the box (the text stays). The next `ESC` closes the editor. If there are unsaved changes on the Create/Edit tab (a typed name counts), it asks `Save changes to "…" before exiting?`: `y` saves, `n` discards and leaves, `ESC` cancels the question and keeps editing.

---

## 7. Meta editor

`M` (Shift+M) opens the **meta/tag editor** for changing a file's **file name**, **artist**, **title**, **album** and **year**, and for looking up missing tags with AcoustID (an audio-fingerprint service) and, for album and year, MusicBrainz. Saving changes only what you edited: in an MP3 the ID3 tag is edited in place, so embedded lyrics, ratings, play counts, pictures and the tag version stay exactly as they were; an old ID3v1 tag at the end of the file, if there is one, gets the new title, artist, album and year too (cut to 30 characters, Latin-1 letters only; its comment and genre stay) so that players that still read it show the same (other formats are rewritten by ffmpeg, which refuses the result if it is shorter than the original). It took quite a while to make this editor and its legends understandable but it is a rather complex menu that may need some time to understand. Alternative software you could use are Metatogger, but this menu, together with the cover fetch menu,  serves the same purpose. If you have ideas to make it even more accessible, feel free to discuss on the github repo of Mousiki Plus! 

**Important safety rules**

- Editing never touches your files directly. All changes go into a **pending edit session**, which is autosaved after every keystroke to `~/.cache/mousiki/meta_session/`. Closing the editor, quitting, or even a crash keeps the session.
- **The main screen follows the editor live.** The first line (`Title` / `File`) and the `Artist` / `Album` / `Year` / `Genre` lines of the metadata block (and the track title in the oscilloscope / spectrogram windows) show the pending edits of the track that is playing right away, typed by hand or fetched in the editor with `SHIFT+n` / `SHIFT+b`, before anything is saved. The first line is labelled **Title** or **File** and follows `SHIFT+n` like the list rows do: **Title** is the title tag (the file name if the file has none), **File** is the file name (a pending FILE rename shows there). Edits left over from an earlier run appear as soon as the track starts. `CTRL+s` writes them, and the screen keeps showing the saved values. Sampling, Type, Format, File size and Location are read from the file and are not affected.
- Touched fields and the matching library rows are drawn in the **header colour**, so you can see what will be written.
- Only `CTRL+s` writes to the files, and it asks first.

<img alt="Meta editor, Edit tab" src="images/Meta_Data_Editor_EDIT_TAB.jpg" width="510" />

***Edit** tab (the search field sits on the second line of the tab strip, left of the tab names): the search field, the library on the left, and the five fields (FILE, ARTIST, TITLE, ALBUM, YEAR) of the highlighted file on the right. The footer lists every key as a small tree table: one row per group (Move, Fetch, View, Session), the group name on the left, its keys on the right.*

<img alt="Meta editor, Fetch List tab" src="images/Meta_Data_Editor_FETCH_LIST_TAB.jpg" width="510" />

***Fetch List** tab: the titles queued for an AcoustID lookup. The status line below the footer confirms what was added.*


| Key | What it does |
|---|---|
| `M` | Open the meta editor |
| `←` / `→` | Switch between the **Edit** tab and the **Fetch List** tab. In the **search field** they move the caret instead once you have typed something there (`ESC` gives them back to the tab switch); in the **field editor** they always move the caret. |
| `ALT+←` / `ALT+→` | Switch the tab from everywhere, also while typing. |
| `TAB` | Cycle panels on the Edit tab: search field → library → field editor |
| `↑` / `↓` | Move through the focused list, or between the five fields in the field editor |
| `ENTER` | Depends on focus (see below). On the **Fetch List** tab it fetches the full list (with the ticked options). On a field with several fetched options it opens the choice overlay. |
| `SHIFT+←` / `SHIFT+→` | Mark text in the search field and the field editor |
| `CTRL+C` / `CTRL+X` / `CTRL+V` | Copy, cut, paste in the search field and the field editor |
| `a` | Add the highlighted file to the **fetch list** (library focused). Add a single title and tick the boxes on the Fetch List tab to fetch just some tags of it |
| `SHIFT+f` | **Add full (searched/filtered) list**: adds every title the library pane shows right now to the fetch list (library focused). The search and the missing-tag filter (`x`, `SHIFT+t/a/l/y/g`) are applied, titles already on the list are skipped, the status line says how many were added. Typical use: filter for `SHIFT+l` (missing album), press `SHIFT+f`, switch to the Fetch List tab and press `ENTER` |
| `f` | **Folder view** (library focused) | Groups the FILE LIBRARY by folder (the title shows `[FOLDERS]`): every folder is a header row (`▾ Album folder  (5)`) and its files are listed under it, numbered from 1 again in each folder (1-5 in the first folder, 1-7 in the second ...). `↑`/`↓` move over the headers too. On a **folder header**, `a` adds all titles of that folder (as far as the search and the filters show them) to the fetch list, and `ENTER` closes / opens the folder (`▸` / `▾`). `f` again returns to the plain list. |
| `r` | Toggle **edited files on top** of the library pane. If **no titles appear** (or fewer than you expect), a missing-tag filter (`x`, `SHIFT+t/a/l/y/g`) may still be active: it hides every file that is not missing that tag. The status line then ends with `NOTE: [MISSING TITLE] filter active, hit [ESC] to clear filter` (the name of the active filter); `ESC` in the library pane clears the filter (a second `ESC` then switches the `r` / `n` order off). The same note appears after `n`. |
| `n` | Toggle **recently added first** in the library pane (newest arrived files on top; with `r` on, the edited files stay above them). What is active is shown in the pane title, joined with a plus: `FILE LIBRARY [EDITED FIRST + ADDED FIRST + MISSING TITLE]`. `ESC` in the library pane takes things off step by step: the first `ESC` clears the missing-tag filter, the next one switches `r` and `n` off, the one after that moves up to the search bar (`r` and `n` can also be switched off by pressing them again). |
| `x` | Filter the library to files missing **any** metadata (library pane focused; press again to clear) |
| `SHIFT+t` | Filter the library to files missing a **title** (press again to clear) |
| `SHIFT+a` | Filter the library to files missing an **artist** (press again to clear) |
| `SHIFT+l` | Filter the library to files missing an **album** (press again to clear) |
| `SHIFT+y` | Filter the library to files missing a **year** (press again to clear) |
| `SHIFT+p` | **Play** the hovering track (library pane and fetch list) |
| `f`, `r`, `x`, `SHIFT+t`, `SHIFT+a`, `SHIFT+l`, `SHIFT+y` | The folder view, the re-sort and the missing-tag filters: after each of them the **view moves to the top** of the list. |
| `SHIFT+b` | **Fetch missing tag**: look up the highlighted title via AcoustID and fill in only its empty tags (asks first). Only while the library list has the focus (in the search box and the field editor a capital B is typed). Rebindable (*Fetch Missing Tags (Meta Editor)*). |
| `SHIFT+c` | **Jump to the song that plays now** (EDIT tab, library list): it is hovered in the list, whatever was typed or filtered: the search text and the missing-tag filter are removed. |
| `SHIFT+n` | **(Re-)fetch all**: the same, but all tags are fetched and overwrite the existing ones (library pane or fetch list focused; asks first) |
| `SHIFT+c` | **Cancel the running fetch** (Fetch List tab). The lookup stops at once. What had already arrived stays as pending edits; the titles that were not fetched yet (and the failed ones) stay on the fetch list, so you can start them again later |
| `DEL` / `d` | Remove the highlighted title from the **fetch list**. It only takes a title off that list: it never deletes the file and does not touch pending edits. If the title is not on the fetch list, the status line says `not on the fetch list`. |
| `CTRL+s` | Apply all pending edits to the files (asks first). Every file is rewritten through ffmpeg (the audio is copied, not re-encoded), so hundreds of edits take a while. The program stays alive: the status line counts `saving 37 / 412 ...`, and when it lasts longer than about a second a **Please wait, this may take a few seconds** panel with a progress bar appears. `ESC` stops after the current file; what is not saved yet stays pending, and so does a file that failed |
| `SHIFT+d` / `SHIFT+DEL` | **Empty the whole fetch list** (fetch list tab; asks first). Only the list: pending edits -- the tags already fetched included -- stay until `CTRL+s` saves or `CTRL+SHIFT+x` discards them. Not while a fetch runs (`SHIFT+c` stops it). |
| `CTRL+SHIFT+x` | Discard all pending edits, fetched tags included, **and** empty the fetch list (asks first) |
| `SHIFT+r` | Rescan the library (library pane or fetch list focused), e.g. after new files arrived |
| `SHIFT+↑` / `SHIFT+↓` | Library pane, fetch list and fields: move one **page** up / down |
| `CTRL+↑` / `CTRL+↓` | The same lists: jump to the **first / last** row (some desktops use `CTRL+↑↓` themselves, e.g. macOS Mission Control; then use `SHIFT+↑↓`) |
| `ESC` | In the field editor: back to the library. In the library pane with a missing-tag filter (`x` / `SHIFT+t` / `a` / `y` / `l`) on: the **first `ESC` only removes the filter**, the next one moves to the search field. In the search field: the first `ESC` **clears the query**, the next one closes the editor (the session is kept). Otherwise: close the editor. |
| `/f:` | In the search field: search **folders**, e.g. `/f:abbey` lists every track whose folder (or its parent folder) contains `abbey` (several words must all match). Same as in the playlist editor. |

### What `ENTER` does in the meta editor

| Where | Result |
|---|---|
| Search field | Keeps the filter and moves to the library list |
| Library list | Starts editing the highlighted file's fields |
| Field editor | Finishes editing this field and goes back to the library (`ESC` does the same). On a field with several fetched options: opens the choice overlay. |
| Fetch List tab | **Fetch full list**: every title in the list, only the ticked tags (asks first) |

### The cover in the meta editor: Cover Options

On the EDIT tab the cover of the highlighted track is shown under the five fields (centred in the free space). It shows what the disk shows of the track: its cover, a **frame of its video** when the track is set to the video thumbnail (and has a video), or the plain disk when it is set to that or has no cover. It is a real picture on Kitty / Sixel terminals (the default) and braille dots otherwise; `t` switches between **ASCII** and **full resolution** (the same switch as in the cover fetch menu; shown in the Filter row of the legend). While a floating panel (Cover Options, a tag choice, saving) is open the cover is drawn as dots. Below the fields sits the button **Cover Options** (move to it with `↓`, `ENTER` opens it). The overlay lists what the track can use, with a preview of the highlighted one on the right.

The list has two groups under their own headings. **The disk shows** (always in view) is what the disk shows of this track, one of five, drawn as `(o)` / `( )`: *As in the settings (default)*, *The cover*, *The video thumbnail, else the cover* (a frame of **this track's video**; a track without a video uses its cover), *The plain disk* and *The cover, else the video thumbnail* (the thumbnail only when the track has no cover). With one of the two thumbnail choices highlighted, the preview on the right shows **a real frame of the video** (a picture on Kitty / Sixel, dots otherwise). It is a setting of its own and the same choice is the row *Use Disk/Cover/Thumbnail* of *Cover Options*; choosing a picture below sets it to *The cover* by itself (the picture chosen for the track weighs most), *Automatic* sets it back to *As in the settings*.

**A video that is paired with a song** (by a link, a Search YT download / mp3 conversion, or the same file name) uses the song's cover world: the cover chosen for the song (the video's own choice goes first), the pictures in the song's folder, its `fetched_covers` and the picture inside the song, in the automatic search and in this list. The pairing is only a link, so when one of the two files is gone the other keeps everything it had: the choices made for a deleted song stay in use for its video, and a deleted video leaves the song's own choices untouched. A video in the download folder's `video_down` folder also sees the covers in the download folder's `fetched_covers` folder (the covers fetched for the downloaded songs), in the list and in the automatic search.

**Any file outside the library folders** (a video in `video_down`, a file in the cache or anywhere else with no `fetched_covers` folder of its own) also finds the covers fetched into the `fetched_covers` folders **inside your library folders**, by the album name (the file name of the cover is the album). The library is looked through in the background (once a minute at most, and after the library folders change), so right after the start the first answer can be "none" and the covers appear a moment later. If the track has no picture near it, the overlay says so; press `/` and **type or paste the full path of a picture file** (for example `C:\Pictures\cover.jpg`): the file is listed and `ENTER` picks it for this track, wherever it lives. Under **Picture of this track** (scrolls) are:

- **Automatic**: Settings → Cover Search decides (removes your picture choice for the track),
- the picture **inside the file**, the pictures in the track's **folder** and in its **`fetched_covers`** folder, and the covers of the track's album (the one in use, marked `[x]`, is listed first, right under Automatic),
- a **search by file name** (`/`): filters that list and also looks into the folders around the track.

`TAB` stops at the three places in turn: the *disk* options (the cursor lands on the one in use), the pictures (on the one in use) and the search field. `ENTER` uses the highlighted picture for **this track**; `DEL` / `d` on a picture in the folder or in `fetched_covers` deletes it from the disk after a question; `DEL` on **Automatic** or on the picture **inside the file** (which cannot be deleted) gives the track **no cover at all**: the disk is shown, also where the folder holds a picture that Automatic would take. The choice then appears as `(o) No cover: the disk is shown` in the list; **Automatic** (or any picture) brings a cover back. `ESC` closes. A choice made here goes **before** the album's default (cover fetch overlay) and before the Cover Search setting, with one exception: **Within File Only** always uses the picture inside the file. Choices are kept in `~/.cache/mousiki/covers/choices.txt`.

### The cover style of a track: Cover style overlay

Next to the button **Cover Options** sits **Cover Style** (`→` / `←` switch between the two buttons, `ENTER` opens the **Cover style overlay**). Its small overlay is only about the **cover** of **this track**: it tunes how the cover looks, row by row (`↑↓` select, `←→` change, `DEL` or `d` puts a row back to the default). A value that is the default one -- nothing of its own, or the same value as in Settings (for instance after *Set individual cover settings as default settings*) -- shows `(default)` behind it. On a terminal at least 100 columns wide the overlay grows a **preview** on its right: the cover of the track with the look, contrast, brightness, colors and vividness you have chosen so far (the plain disk when the look is *Disk* or the track has no cover): in a **Kitty / Sixel terminal as a real picture** (the default) and in braille dots otherwise; `t` switches between picture and braille, as in the cover options. The *Cover ASCII* looks are braille dots anyway. As with the preview, the main screen behind the overlay stands still while it is open (that keeps the Sixel pictures free of flicker).

<img alt="The Cover style overlay of a track" src="images/style_menu.jpg" width="510" />

The rows are grouped under category lines: **Cover** (look, contrast, brightness, colors, gradient saturation, vividness, chromatic aberration), **INDIVIDUAL TRACK SETTINGS MANAGEMENT** and **Album** (the last row). The four buttons of the management act on the cover settings of this track (`ENTER` or `→`): *Set all values to 0%* sets contrast, brightness, colors, chromatic aberration, gradient saturation and vividness of the track to 0 (the look stays; *Undo change* takes it back), *Reset cover to default settings* removes every cover value the track has of its own (its `[ENTER]` is drawn in the legend colours while there is nothing to remove), and *Set individual cover settings as default settings* makes the track's own cover values the **default values** (Settings → ANIMA/VIZ → DISK / COVER OPTIONS; written to `config.txt`): what the track has set becomes the setting for all tracks (its `[ENTER]` is in the legend colours while no value of the track differs from the default). *Undo change* takes the last change of this overlay back, one step at a time (a value, the album look, or one of the two buttons above; the steps are forgotten when the overlay is closed). The **video of a track** is not set here: its look is in the **VIDEO SETTINGS** overlay and in **VIDEO OPTIONS** (the Video key in the big video overlay) -- see *Video settings, general and individual* above. *Use Disk/Cover/Thumbnail* for one track is in *Cover Options* (*The disk shows*).

**MilkDrop settings of a track** are not in this overlay: they are in the visuals menu (`:`) -- in the main screen, or in the big video overlay for the track that plays -- with the track's individual values (see *The visuals overlay*). A track's own choice wins over *Auto Video*; the choices are kept per track.

**Use mp4 audio for this track** (`false` by default / `true`) is a row of **VIDEO SETTINGS** (the overlay of the main screen) and of **VIDEO OPTIONS** (big video), and of the Style Option overlay, for a song that is paired with a video. It is saved for that track at once (no *Set current values as individual settings* needed; `d` / `r` takes it back to *false*): with `true` the song plays the audio of its video file instead of its own audio file (tags, lyrics and the listing stay the song's). When the song plays right now, its audio is loaded again at once and goes on at the same time (the pause stays; no new play in the listening history); for another song it applies when that song starts.

**From the main screen:** `SHIFT+s` opens this overlay for the **track that plays**, on its own (no meta editor behind it); `ESC` closes it. Opened this way it also has `m`, which leads on to the **meta data of that very song** (the meta editor, with that track picked). The key can be changed in Settings → REFERENCE (*Open Cover Style*, `HKeyStyleOptions` in `config.txt`). Music player only; the track has to be in your library.

- **Look** (a category with this one row): **Look of this track**: *as in Settings*, *Disk (no cover)*, *Just Cover*, *Cover with Gradient*, *Cover behind Disk*, *v2*, *Full Anima*, *Cover ASCII*, *Cover ASCII with Gradient*,
- **Cover Behind Disk Settings** (their own category; none of them touches anything but the cover behind the disk): **Cover Contrast** (0–200 %), **Cover Brightness**, **Cover Colors**, **Cover Gradient Saturation** (0–100 %), all in steps of 5, the same settings as in Settings → Disk → Cover, but only for this track,
- **Look of the whole album**: the same list, for every track with the same album tag (a track without one: for its folder).

What a track has of its own wins over the album's look, and that over Settings → *Album Cover* / *Cover Mode*. While the track plays, `CTRL+T` / `CTRL+Z` change its look (the track's own, else the album's). Everything is saved at once in `~/.cache/mousiki/covers/choices.txt`.

### Using the AcoustID lookup

- `SHIFT+b` (**Fetch missing tag of a single track**, EDIT tab) looks up one title and fills in only its empty tags. It works **only in the meta editor** (on the main screen `SHIFT+b` opens the spectrum bars overlay). The meta editor **opens on the song that plays now**, with the filters and the search text cleared, so the list always starts where you are listening. `SHIFT+n` (**Fetch all tags**, meta editor) overwrites all its tags. Neither uses the fetch-option boxes; for other combinations add the title to the fetch list and tick the boxes there.
- `a` collects titles into the fetch list (`SHIFT+f` adds the whole filtered library pane at once), and `ENTER` on the Fetch List tab runs them as a batch.
- A running batch is **not** stopped by leaving the meta editor: it continues in the background, the progress (`AcoustID: 3/12 ...`) shows in the status line of the main screen, and the results arrive as pending edits (open the editor again to review them). `SHIFT+c` on the Fetch List tab stops it. Quitting Mousiki (or switching to the radio) stops a running batch and keeps what had arrived; the titles that are left stay on the fetch list, and **the batch goes on by itself at the next start** (the status line says so).
- Before anything is fetched you get a disclaimer that the result is not always accurate and that only `all` or ticked tags overwrite existing tags. Answer with `y`, `n` or `ESC`.
- Results only land in the **edit session**, never directly in the files. Low-confidence matches are reported as "no match" rather than written as wrong tags.
- Applying (`CTRL+s`) writes the tags without re-encoding the audio. A file name edit becomes a plain rename.

### Choosing what is fetched: the fetch options

The header of the **Fetch List** tab has an option line with one checkbox per option:

`Fetch: [x] missing only [ ] all [ ] artist [ ] title [ ] album [ ] year [ ] genre`

| Key | What it does |
|---|---|
| `TAB` | move the focus between the list and the option line (`◀` marks the focus) |
| `←` / `→` | move the cursor over the boxes (on the option line) |
| `SPACE` or `ENTER` | tick or untick the box under the cursor |
| `ENTER` | fetch **every track in the list**, only the ticked tags |

| Option | Fetches |
|---|---|
| `missing only` (default) | only the tags that are **empty**; anything that already has a value, typed or in the file, stays as it is |
| `all` | artist, title, album, year and genre, **overwriting** what is there |
| `artist` / `title` / `album` / `year` / `genre` | the ticked tags only, overwriting them; these five combine freely |

`missing only` and `all` exclude each other and the five tag boxes: ticking one of them unticks the others, and ticking a tag box unticks `missing only` / `all`. At least one box always stays ticked. The choice is saved with the session and applies to the fetch list (`ENTER`); `SHIFT+b` / `SHIFT+n` do not use it. A title with nothing to fetch is skipped with the message *nothing to fetch*. The lookup itself uses the audio fingerprint only; tags that are already there are not part of the search.

### Genre

The **GENRE** row of the field editor shows and edits the genre tag of a track (not of an album): type it like any other tag (`ENTER` arms the caret). It is written like the other tags (ID3 `TCON` in an MP3, `genre` in the other formats; tracker modules and chiptunes keep it in their side file). A genre is not part of the track lists, it is read from the file when the track is hovered.

**Fetching the genre** uses the **artist and the song title** (what the file or your pending edit says, not a fingerprint): MusicBrainz is searched for that song and its most voted genres are offered (the first goes into the field, `ENTER` on the field opens the choice overlay for the others); a song without a genre there falls back to the genres of its artist (the message says so). A fetch that asks only for the genre does not fingerprint the file at all, so it is quick, but it needs both an artist and a title (*the genre is looked up by artist and title*). `missing only` does **not** include the genre (it costs two more MusicBrainz requests per song): tick `genre` or `all`.

### Album and year: MusicBrainz and the choice overlay

Album and year belong to one specific release, so a song often has several answers (the album, its remaster, ...). The data comes from MusicBrainz (one request per second) and is due to several mentions (simetimes also compilations) not accurate (I'd say 90-95% it is,but don't just save changes). The first answer is put into the field; the colour shows what is left to do, what has coices etc.:

| Colour | Meaning |
|---|---|
| Header colour | like any edit: typed by you, fetched with only one candidate, or a choice you made |
| **Legend colour** | several candidates: a choice is waiting. The matching **file row in the LIBRARY pane** uses the same colour |

`ENTER` on a field with several candidates opens the **choice overlay**: `↑`/`↓` select, `ENTER` takes the highlighted one, `DEL` or `d` discards the fetched value together with all options (the field goes back to what the file has), `ESC` closes it. Choosing an album also sets the year of that release while the year is still a fetched suggestion. Open choices are part of the autosaved session. `CTRL+s` mentions them in its question; if some are still open, the first candidate is what gets saved.

---

## 8. History

`H` (Shift+H) opens the **listening history** overlay, with four tabs. Browse through your top tracks and playlists, or even add a top list to the queue. 

| Key | What it does |
|---|---|
| `H` | Open the history (and close it again). `ESC` and `q` also close it. |
| `←` / `→` | Switch the tab (not while the ADD SMART HISTORY TO QUEUE pane has the focus, see below) |
| `1` – `4` | Jump to the tab: **1 History**, **2 Top Tracks**, **3 Top Playlists**, **4 Habits** |
| `↑` / `↓` | Move the cursor in History and Top Tracks. On Top Playlists and Habits they scroll. |
| `r` | On **Top Tracks**: flip between *most played first* and *least played first* |
| `TAB` | On **Top Tracks**: switch between the track list and the **ADD SMART HISTORY TO QUEUE** pane. `TAB` never switches tabs. |
| `ENTER` | On a track in **History** or **Top Tracks**: **play it right away** (the overlay stays open and the footer says `playing: …`). A local file that no longer exists is reported instead. In the ADD SMART HISTORY TO QUEUE pane: queue the highlighted list. |
| `ESC` | In the ADD SMART HISTORY TO QUEUE pane: give the focus back to the track list. Otherwise: close the history. |

### The four tabs

- **History**: the last 100 plays. `ENTER` plays the hovered one.
- **Top Tracks**: one row per title with its artist (separated from the title by ` | `, as in the playlist editor), its length and play count, sorted by play count. `ENTER` plays the hovered title.
- **Top Playlists**: the five most played saved playlists of the **week**, **month**, **quarter**, **year** and **overall**, all in one pane (two columns on a wide terminal), with the number of plays and the time listened, plus a small summary (playlists played, plays from playlists, share of all plays). A play counts for a playlist when the track was queued from it (`ENTER` or `a` on a playlist row in the main list, or a queue restored from the last session). Tracks you picked one by one count for no playlist, and plays from before this tab existed carry no playlist, so the lists fill up from now on. Week, month, quarter and year are the last 7, 30, 91 and 365 days, like the smart lists below.
- **Habits**: listening statistics, including average session length, listening time per day, tracks per session, skips, replays and completion rates. *Listening by weekday* shows, per weekday, the **AVERAGE** time (every such weekday since your first play counts, days without music as 0; the bar follows this value) and the **CUMULATIVE** lifetime total.

<img alt="Top Playlists tab" src="images/Listening_history_TOP_PLAYLISTS_TAB.jpg" width="510" />

*TOP PLAYLISTS tab.*

<img alt="History tab" src="images/Listening_history_HISTORY_TAB.jpg" width="510" />

***History** tab: when each track was played, its title and artist (in separate columns, laid out like on the Top Tracks tab), its length and its state (`PLAY` = playing now, `done` = played to the end, `skip` = skipped).*

<img alt="Top Tracks tab" src="images/Listening_history_TOP_TRACKS_TAB.jpg" width="510" />

***Top Tracks** tab: titles by play count, with the queue pane underneath (now called **ADD SMART HISTORY TO QUEUE**, see below; the screenshot shows the older version).*

<img alt="Habits tab" src="images/Listening_history_HABITS_TAB.jpg" width="510" />

***Habits** tab: sessions, time played per day, and play behaviour.*


The list cursor behaves like the one of the local file list: the column header stays in place and the window only scrolls when the cursor leaves it.

The history is stored in `history.json`. A `history.json` that cannot be read is not written over: it is set aside as `history.json.corrupt` (the old data stays in it) and a new history starts. The folder is set under **Settings → PATHS → HISTORY PATH** (one folder). If the new folder already holds a `history.json` it is used, otherwise the current one is copied there.

**In radio mode** the radio has its own history of channels, see [Listening history](#listening-history-shifth).

### ADD SMART HISTORY TO QUEUE

The pane under the Top Tracks list holds **sixteen ready-made lists** in four columns, separated by `|` in the border colour:

| TOP TRACKS | TOP OF THE ... | TIME OF DAY | REDISCOVER |
|---|---|---|---|
| Top 10 tracks | Top 25 of the week | Morning (7-11 a.m.) | Last 25 newly added |
| Top 25 tracks | Top 25 of the month | Day (11 a.m.-6 p.m.) | Least 25 played |
| Top 50 tracks | Top 25 of the quarter | Evening (6-10 p.m.) | Least played: month |
| Top 100 tracks | Top 25 of the year | Night (10 p.m.-7 a.m.) | Least played: year |

1. Press `2` (or `→`) for Top Tracks.
2. Press `TAB` to move into the pane (a `◀` appears behind its title).
3. Pick a list with the arrow keys. **While the pane has the focus, `←` / `→` move between its columns and do not switch tabs.**
4. Press `ENTER` to add the list to the end of the queue. `ESC` (or `TAB`) takes you back to the track list.

What the lists contain:

- **Top 10 / 25 / 50 / 100:** the most-played titles of all time. "Top N" always means the N most-played titles, even if you flipped the list above with `r`. While fewer titles have been played, the number in brackets shows how many there are.
- **Top 25 of the week / month / quarter / year:** the 25 titles played most in the last 7 / 30 / 91 / 365 days.
- **Morning / Day / Evening / Night:** the 25 titles you play most at that time of day (by the time a play started): morning 7-11 a.m., day 11 a.m.-6 p.m., evening 6-10 p.m., night 10 p.m.-7 a.m.
- **Last 25 newly added:** the 25 files that arrived in your music folders most recently (by the time the file was created / copied there, or its modification time if that is newer). Taken from the local library, played or not.
- **Least 25 played:** 25 tracks of your local library with the fewest plays; tracks never played count as 0. Tracks with the same count come in a random order every time, so this is a good way to rediscover forgotten music.
- **Least played: month / year:** among the titles played in the last 30 / 365 days, the 25 played least often.

Files that have been moved or deleted since they were played are skipped, and the status line reports how many tracks were queued (and how many were missing, or that fewer were available). Online tracks are queued as online tracks.

The history keeps the newest 1000 plays one by one and folds older ones into lifetime totals per title. From v3.1.0 on those totals also remember the day and the time of day of every play, so the period and time-of-day lists stay exact over years. Plays folded by an older version only count for the all-time lists.

---

## 9. Downloads

| Key | Action | What it does |
|---|---|---|
| `y` | Save stream | Saves the **currently playing streamed track** -- from YouTube (`/y:`), SoundCloud (`/sc:`) or Bandcamp (`/b:`) -- into your download folder (**Settings → PATHS → DOWNLOAD PATH**, or `~/.cache/mousiki` if none is set). The file is named `Title - Artist.ext`, the cached copy is removed, and the library refreshes so the file appears as a local track. The file keeps the format the site delivered: Opus for YouTube, MP3 / Opus / AAC for SoundCloud, the 128 kbit/s MP3 stream for Bandcamp. |

Status messages:

- `saved to <path>`: success
- `already saved: <name>`: a file with that name is already in the folder
- `not a cached stream`: the current track is a regular local file, so there is nothing to download

---

## 10. Settings (individual tabs)

Press `s` on the main screen to open **Settings**. It has six tabs: **COLORS**, **GENERAL**, **ANIMA/VIZ**, **PATHS**, **REFERENCE** and **ABOUT APP**. Settings always open on the first tab. The footer shows `[SHIFT+←→/TAB] Switch tab  [/] Search  [ENTER] Edit  [s] Save settings  [ESC/q] Discard` (on the COLORS tab also `[e] Edit/Save current state  [SHIFT+e/i] Ex-/Import theme`), and the line below it reports what just changed. While there are changes that are not saved yet, that line shows a green ``Unsaved changes! Save with `s` or discard with `ESC`.`` note. While a field is being edited the footer changes to `[ENTER] Apply  [ESC] Cancel  [←→] Cursor  [SHIFT+←→] Mark  [HOME/END] Jump  [Ctrl+C/X/V] Copy/Cut/Paste`. On every tab that scrolls, `SHIFT+↑` / `SHIFT+↓` moves a whole **page** (`[SHIFT+↑↓] Page` in the legend), and `CTRL+↑` / `CTRL+↓` jumps to the first / last row of the tab. The bottom line shows the message of your last change (e.g. `lyrics name variants: off ...`) followed by *(unsaved)* while the settings differ from the saved ones.

### Moving around and editing (all tabs)

| Key | What it does |
|---|---|
| `/` (`SHIFT+7` on a German keyboard) | **Search** the options of every tab by name, value, description or key (the help-text search forgives typos and finds related words). The results appear while you type; the tab bar and the live preview / description box follow the highlighted result. `↑` / `↓` choose (`SHIFT+↑` / `SHIFT+↓` jump over five), `ENTER` goes to the tab and the row of the option (it is then hovered, as if you had walked there), `ESC` clears the query and then goes back to the place you came from. |
| `TAB` | Next tab (wraps from ABOUT APP back to COLORS). The cursor returns to the first row. Not while a field is being edited. |
| `↑` / `↓` | Previous or next row. On ABOUT APP they scroll the text. |
| `←` / `→` | On a row with a fixed list of values (switches, sliders, choices), steps through the values and applies the change **immediately**. On COLORS they move between the first and second cell of a row instead. |
| `ENTER` | On a **switch or a pick from words** (true / false, a look, a mode ...; GENERAL and ANIMA/VIZ): changes it, like `→`. On a row that takes a **number** (Terminal Size, percentages, seconds, ...), a colour or a path: edits the value in place as free text. Not available on ABOUT APP or on the read-only rows of REFERENCE. On PATHS it edits the selected path, or adds one on a `+ new path` row. |
| `s` | **Saves to `config.txt` and closes** Settings. |
| `ESC` / `q` | **Discards** every change made since Settings were opened (they are put back as they were) and closes Settings. |

**Good to know**

- Every change is **live**. It takes effect as soon as you make it, so you can see and hear it while you are still in Settings.
- Only `s` writes the changes to `config.txt`. If you leave with `ESC` or `q` instead, everything you changed on the screen, including paths, is put back as it was when you opened Settings. The radio's settings work the same way (see [Radio settings](#radio-settings)).
- **Text editing** (after `ENTER`, in every field: colours, paths, values, keys): `←`/`→` move the caret, `SHIFT+←/→` mark text, `HOME`/`END` jump, `DEL`/`BACKSPACE` delete, `CTRL+C/X/V` copy, cut and paste. `TAB` and the arrows never leave the field: only `ENTER` (confirms) or `ESC` (cancels and discards the edit) do. Ordinary fields hold up to 18 characters, folder paths up to 240.

### Tab 1: COLORS

<img alt="Settings, Colors tab" src="images/Settings_COLORS_TAB.jpg" width="510" />

*The COLORS tab with the live preview on the right.*

In a window too short for all rows (the tab is 25 lines high) the list **scrolls with the chosen row**; a `▲` / `▼` at the right edge shows that rows are hidden above / below.

#### Border gradient (SMOOTHNESS)

The row under BORDER_COLOR switches the frame gradient between **smooth** (default: the border lines fade row by row from the TOP colour to the BOTTOM colour) and **rough** (only the bottom border line of each pane takes the BOTTOM colour). `←→` or `ENTER` toggle it; config key `BorderGradient=smooth|rough` (music player and radio each have their own). The smooth gradient also colours the frames of the floating overlays (big list, queue, folder, conversion and the other panels), not only the main screen.

#### Colour themes

The first row of the COLORS tab (music player **and** radio) is **THEME**. `ENTER` on the theme name opens a list of ready-made colour schemes with swatches; `ENTER` applies one (the field shows `(custom)` when the colors match none). **Colors that match no theme are not lost:** when you pick another theme while they are in use, they are saved first as the theme **Last custom** (replaced each time), so you can come back to them from the list. Two themes carry the standard Mousiki look: `SeriousMeowerShell(Default)` (the default of the music player; the colors of the default config.txt) and `MeowerShell`. The default of the radio is `Dracula` and `Soft Pastel` for the audio book player. Thirty more ship with it: Soft Pastel, Cyberpunk, Greyscale, Nord, Dracula, Solarized Dark, Gruvbox, Monokai, Ocean, Forest, Sunset, Matrix, Amber Terminal, Sakura, Midnight, three colour-blind-friendly schemes (Deuteranopia, Protanopia, Tritanopia), High Contrast, Coffee, Catppuccin Mocha, Tokyo Night, Rose Pine, Everforest, Kanagawa, Vaporwave, Outrun, Ember, Glacier and Lavender Haze.

Themes you made yourself are listed after the built-in ones, with their names in the header colour. The list scrolls with `↑` `↓` (`SHIFT+↑` / `SHIFT+↓` a page at a time) and `HOME` `END` when there are more themes than fit on the screen; a scrollbar on the right shows where you are. The template picker of CREATE THEME works the same way. A theme only changes the Colors tab, and like any change it is kept when you save with `s` and dropped with `ESC`.

<img alt="CHOOSE THEME: the built-in themes and your own" src="images/Settings_THEME_PICKER.jpg" width="510" />

*CHOOSE THEME: every theme with its colours; `SHIFT+p` shows the main screen in the highlighted one.*

`→` to **CREATE THEME** and `ENTER` opens a full-size editor: type a name on top (27 characters at most), optionally press `ENTER` on **CHOOSE THEME AS TEMPLATE** to start from an existing theme, then edit any color cell like on the tab (with the live preview). `s` stores the theme and applies it; `ESC` throws it away -- but with anything changed it **asks first** (*Unsaved theme!* `s` save it, `d` discard it, `ESC` keep editing), so a theme is not lost by forgetting `s`. If the name is already a theme of your own, `s` asks **"Do you want to overwrite theme ...?"** (`y` overwrites, anything else goes back); a built-in theme can never be overwritten, its name is refused.

<img alt="CREATE THEME" src="images/Settings_CREATE_THEME.jpg" width="510" />

*CREATE THEME: name, template and every colour cell with its live preview.*

**Preview (`SHIFT+p`).** In the CHOOSE THEME list (player and radio) `SHIFT+p` shows a **still copy of the main screen** drawn with the highlighted theme. **UP / DOWN** show the previous / next theme at once while it is open (player and radio; no status line is drawn); any other key goes back to the list (nothing is applied). The list's scrollbar is drawn in the colour of the border gradient at its row.

**Colours that look the same everywhere.** Colour numbers 16-255 are fixed colours: every terminal shows them the same way. 1-15 are the terminal's 16 base colours and follow its colour scheme -- 10 is green in CMD's default scheme but may be yellow in yours -- and an empty text colour means the terminal's own text colour. The built-in themes therefore only use 16-255 (since v4.2.0; a config that still held the old SeriousMeowerShell / MeowerShell values is moved to the new ones once). With **Black Background** on, text that has no colour of its own takes the theme's LIST INACTIVE colour (the terminal's default text colour is set while Mousiki runs and given back on exit), so plain text looks the same in CMD, PowerShell, Windows Terminal or any other terminal.

**Colour-blind friendly themes.** *Colorblind Deuteranopia* and *Colorblind Protanopia* (red-green) build on blue / orange / yellow contrasts instead of red against green, *Colorblind Tritanopia* (blue-yellow) on red / cyan; *High Contrast* helps on dim screens. Each can be the template of a theme of your own.

<img alt="Theme Colorblind Deuteranopia" src="images/Theme_Colorblind_Deuteranopia.jpg" width="510" />

**Delete a theme (`SHIFT+d`).** In the CHOOSE THEME list `SHIFT+d` deletes the highlighted theme of your own, after the question *Do you want to delete theme "..."?* (`y` deletes, anything else keeps it). Built-in themes cannot be deleted. If the deleted theme is the one in use, its colors stay set until you pick another.

**Edit the theme in use (`e`).** On the Colors tab `e` opens the same editor on the colors currently set. If they are a theme of your own, its name is already in the NAME field: change the colors and press `s` to overwrite it (after the question above), or change the name to save a copy. For a built-in theme (or colors that match no saved theme) the name is empty: give it a new name. Theme names are at most 27 characters, as wide as the highlight in CHOOSE THEME.

**Leaving the settings.** `ESC` / `q` leave without saving -- but if anything was changed, a line at the bottom asks *Unsaved changes!* `s` save and leave, `d` discard and leave, `ESC` keep editing (player and radio).

**Export / import:** `SHIFT+e` on the Colors tab opens **EXPORT THEME**: name (27 characters at most) and folder (default `~/.config/mousiki`), `s` writes the colors now set as `<name>.theme` (player and radio colors in one file). `SHIFT+i` opens **IMPORT THEMES**: pick a folder, `ENTER` imports the highlighted `.theme` / `.txt` file (it may hold several `[Name]` themes), `a` imports every file listed. An imported theme whose name exists gets ` (2)`, ` (3)` ... added; it then shows up in the THEME row.

Note: every colour number is a palette number, in every field -- text, background and the ends of a colour fade (`104` is palette colour 104 wherever you type it). Older `config.txt`, `radio_config.txt` and `themes.txt` files, which still used `30`–`37`, `90`–`97` (text) and `40`–`47`, `100`–`107` (background) as plain 16-colour codes, are converted once when they are loaded, so your colours look the same; the files then carry `ColorCodes=palette` (themes: `# format: 7`). Black is `16`, because `0` means "no colour".

All themes live in `themes.txt` next to `config.txt` (`~/.config/mousiki/`); player and radio share the file. Each theme is a `[Name]` line followed by `ColorXxx=value` lines using the keys of the config files (keys starting with `Radio.` are the radio's own values: `Radio.ColorHeader`, `Radio.ColorLegend`, `Radio.ColorFocus` in the built-in themes, and *every* colour of a theme made or saved in the radio). Built-in themes can be edited there.

**Player and radio can look different.** Each program keeps its own colours (`config.txt` / `radio_config.txt`) and picks its own theme: choosing a theme in one mode never changes the other. A theme made in the radio stores its colours as `Radio.` keys, so the player's look of that theme is not touched; a theme made in the player has no radio values of its own, so the radio shows the same colours for it (except the radio's header, legend and focus colours).


Sets the colours of the interface. Each row has a name (drawn in the **header colour**), one or two value cells, a colour swatch next to each value and a **live preview** on the right.

**Values** are numbers from the 256-colour terminal palette (`1`–`255`); any number works in any field. `0` or an empty field means "no colour", so the terminal's own default is used (black is `16`; `8` is the usual dim grey); so does anything that is not a whole number from 1 to 255.

**`NO_COLOR`.** With the environment variable [`NO_COLOR`](https://no-color.org) set (to anything but an empty text), Mousiki writes no colours: text takes the terminal's own colour, a coloured background (the selected and the playing row) is shown in reverse video, and the black background setting is ignored. Pictures drawn as character cells keep their colours, as do image pictures and the extra windows.

| Row | First cell | Second cell | What it colours |
|---|---|---|---|
| BORDER_COLOR | TOP | BOTTOM | The frame lines, fading from top to bottom. |
| DISK | TOP | BOTTOM | The spinning disk (gradient). |
| METADATA | KEY | VAL | The labels and the values in the metadata panel. |
| VIZ | LEFT | RIGHT | The visualizer bars (gradient). |
| PROGRESS_BAR | PLAYED | PENDING | The played and the remaining part of the progress bar. |
| LIST | INACTIVE FG | BG | Ordinary rows of the track list (text / background). |
| | PLAYING FG | BG | The row of the track that is playing. |
| | CURSOR FG | BG | The highlighted (hovering) row. |
| QUEUE | INACTIVE FG | BG | Ordinary rows of the queue. |
| | PLAYING FG | BG | The queue row that is playing. |
| | CURSOR FG | BG | The highlighted queue row. |
| LYRICS | INACTIVE FG | BG | Lyric lines that are not active. |
| | ACTIVE L FG | BG | The active line. |
| | ACTIVE W FG | BG | The active word. |
| HEADER | TEXT | none | The section titles in Paths and Reference. Text colour only, no background. |
| LEGEND | KEY-CMD | COMMAND | The key command legends: the hint lines such as `[ESC] close` at the bottom of the Settings, the big list and queue overlays (`SHIFT+l` / `SHIFT+k`), the playlist editor, the meta editor and the listening history, plus the small `< ↔ >` and note hints inside the Settings. **KEY-CMD** colours the keys in `[square brackets]` (default `199`), **COMMAND** the descriptions behind them (in both MeowerShell themes the TOP border colour, the list text colour in the others; KEY-CMD there is the BOTTOM border colour, "just the other way round"); the row labels of the tree-table legends (`Move`, `Fetch` ...) keep the HEADER colour, while the tree lines left of them fade from the HEADER colour in the first row to the KEY-CMD colour in the last. One-line legends use the same two colours.<br><br>A legend of several lines under a big overlay (`SHIFT+l`, `SHIFT+f`, `SHIFT+k`, `SHIFT+c`) is centred on the main screen's bottom border line (with three rows the second one lies on it); the tree lines of those follow the border colour as a smooth gradient.<br><br>The option overlays (oscilloscope `SHIFT+o`, spectrogram `SHIFT+i`, loudness `SHIFT+v`, equalizer `SHIFT+e`; in the radio too) draw their legend in the bottom border colour and centred on the panel's bottom border line the same way (two rows: one inside, one on the line; three rows: the second one on the line, the third below the panel). Text colours only, no background; `0` = the terminal's own text colour. Also available as `ColorLegend=` and `ColorLegendCommand=` in `config.txt` (the radio keeps its own values in `radio_config.txt`). |
| SEARCH | FG | BG | The text the user typed into a search bar (the `/` box, the meta editor's, the playlist editor's SEARCH LIBRARY and `Search:` rows). Only highlighted behind the length of the query, and only once something was typed. Empty = same as LIST INACTIVE. Also `ColorSearchFg=` / `ColorSearchBg=` in `config.txt`. |
| | INACTIVE FG | BG | The rest of the search bar (prefix, placeholder, empty field). Empty FG = same as LIST INACTIVE; empty BG = no background, so only the query is highlighted. Also `ColorSearchInactiveFg=` / `ColorSearchInactiveBg=`. |
| TAB_NAMES | CURRENT | OTHER | The tab names of Settings and of the playlist, meta and history menus: the current tab (drawn as `[NAME]`) and the others. Text colour only. Also `ColorTabCurrent=` / `ColorTabOther=` in `config.txt`. |
| FOCUS | TEXT | — | The pane focus indicator **◀** after the title of the pane that has the keys (main screen: search box, list or queue; also the meta and playlist editors). Defaults to the header colour; every theme sets it to its header colour. |
| INFO | TEXT | — | The info row at the bottom of the main screen (the highlighted track's information, the legend of the big menus, the hints of the search box and of the queue lock). Every theme sets a colour for it (its dim legend colour); default `244`. (`ColorInfo=`) |

`FG` is the text colour, `BG` the background. Use `←`/`→` to pick the cell, then `ENTER` to type a new number.

### Tab 2: GENERAL

<img alt="Settings, GENERAL tab" src="images/Settings_ON_OFF_TAB.jpg" width="510" />

*The GENERAL tab: its categories (MAIN UI INFO BAR, MAIN UI PANE STYLE, MODES, MODES ON/OFF AND ORDER, AUDIO, TERMINAL, CLI / REMOTE / UPDATES, TEXT AND TRANSLITERATION (JAP./KOR./CHIN.)). (The folder settings are on the PATHS tab; the screenshot is from before the categories.)*


The tab has several categories (in the header colour); change a row with `←`/`→`:

**MAIN UI INFO BAR**

| Setting | Values | What it does |
|---|---|---|
| Bottom Row | info row, status bar, off | What **the last row of the terminal** shows. **info row**: hover over a track of the library list and it shows, for 2.5 seconds, `Title · Artist · Year · Genre · Format · Time` (what the track does not have is left out). When a track **starts**, the row shows for 5 seconds `Lyrics [+]` / `[-]`, `Transl. [+]` / `[-]` (a saved translation of the lyrics) and `Plays: 210` (how often the track was played, this play included). In the queue pane, and for 8 seconds after the lock key, it explains the lock: *Queue Locked. Use [!] to unlock = a played track moves to the end of the queue* / *Queue Unlocked. Use [!] to lock = a played track is removed from the queue*. The search box shows its prefixes (`/ Local`, `/y: YouTube`, `/sc: SoundCloud`, `/b: Bandcamp`, `/p: Playlists`, `/f: Folders`, `/c: Command`, `[ESC] Cancel/Clear`) while it is open. A text that is too wide for the terminal scrolls as a marquee (*Marquee Scrolling*) and stays until it has passed by twice. The colour is the INFO row of the Colors tab (`ColorInfo=`). **status bar**: the same, and each status message (*queued …*, *SAVED*, *searching online …*) takes the row for 5 seconds (a long one until it has scrolled through once) before the row goes back to the highlighted track. **off**: no row; the library and queue panes use the last line. Not in the audio book player. (`InfoBar=info` / `status` / `off`, default **info**; the `true` / `false` of older versions are still read.) |
| Info Legend | on (temp.), on (perm.), off | The legend of the basic commands: `[<] Menu Index · [SHIFT+w] Wizard · [?] Cheat Sheet · [s] Settings · [SHIFT+l/k/f] Lib./Queue/Folder · [,/.] Viz.` (with your own keys). **on (temp.)** (default): it shows for 5 seconds after the other texts. **on (perm.)**: it is always there when the row has nothing else to show; it steps aside for the other texts and comes back when they are gone. **off**: no legend. (`InfoLegend=` `1`, `2`, `0`.) |

**MAIN UI PANE STYLE**

| Setting | Values | What it does |
|---|---|---|
| Top Pane Style | one box, three panes I, three panes II, three panes III, two panes, gap, three panes T | The frame of the upper pane of the main screen (disk \| meta data \| lyrics / viz field). Default **one box**: one rounded box round all three. **three panes I**: three boxes that share their walls -- a wall is the right edge of the pane before it and turns right at the bottom into the bottom line of the next pane, with a blank after the corner on top and before it at the bottom. **three panes II**: the middle pane is a box on top; at the bottom the first wall turns left and the second turns right, the middle pane's bottom line floats between them. **three panes III**: steps -- every wall runs from the top corner of the next pane down to the bottom corner of the pane before it; where the outer lines do not meet (top left, bottom right) the vertical line has one more row. **two panes**: like I, with one wall: the disk is a box of its own, the meta data and the lyrics / viz field share the second one. **gap**: one box with four gaps in its lines where the walls would be. **three panes T**: one box with the two walls running through it, joined to the top line with a `┬` and to the bottom line with a `┴` (in the weight of the box lines: `┳` `┻` for thick, `╦` `╩` for double). The preview shows the shape (`TopPaneStyle=0`-`6`; also in the audio book player). The three-pane shapes take two columns of the lyrics / viz field for the second wall. |
| Top Pane Ratio | 1:2, 1:1, 3:2, 2:1, (Keep top pane row size) | Music player and audio books. How the rows of the main screen are shared between the **top pane** (disk, meta data, viz field) and the list / queue below it, top : bottom, counting the two boxes with their borders. **1:1** is the default; **(Keep top pane row size)**: the top pane is as tall as the disk, as it always was. **1:2**, **1:1**, **3:2**, **2:1**: the top pane gets that share of the rows, so a tall screen gives the viz field and the meta data more room. The pane is never smaller than the disk (the rows the meta data and the spectrum bar need), so a normal window looks as before, and the list below it keeps at least four rows; the disk, the cover (or the book's picture) keep their size and stand in the middle of the taller pane. Multi-Viz keeps working in a taller pane. **This does not apply to small terminal sizes such as the default 120x34**: there are no spare rows beyond the disk, the meta data and the four list rows, so the top pane stays as tall as the disk whatever the ratio is -- it only takes effect on a taller window (full screen on a big monitor, say). (`TopPaneRatio=`: 0 keep the row size, 1 = 1:2, 2 = 1:1, 3 = 3:2, 4 = 2:1) |
| Main UI Pane Style (radio) | one box, three panes I, three panes II, three panes III, two panes, gap, three panes T | The same seven frames for the top pane of the radio (sign \| station info \| scope block); ANIMA/VIZ tab, TOP PANE (`TopPaneStyle=0`-`6` in `radio_config.txt`). The scope block gives two columns to the second wall. |
| Media Keys (radio) | on, off | The system's media controls and media keys (the media pop-up, the lock screen, `playerctl`) -- the same switch as in the music player (`MediaKeys=` in its `config.txt`, one value for all modes, read at the start of the program). GENERAL tab, CLI / REMOTE / UPDATES. |
| Use Terminal Settings, Terminal Size, Full Screen, Reduce Motion When Paused, Update Notice (radio) | on, off | The same rows as in the music player (GENERAL tab); one value for all modes, kept in the player's `config.txt`. Terminal Size is the player's row: `columns x rows`, `←/→` switch the number that is lit, ENTER types it (0 = leave the terminal as it is; `TerminalCols=`, `TerminalRows=`), the terminal is asked at once unless Full Screen or Use Terminal Settings is on; Full Screen asks the terminal at once; Reduce Motion When Paused (the redraw rate while nothing plays) works at once; Use Terminal Settings and Update Notice are read at the next start. |
| Preview box (radio) | - | On the **GENERAL** and **ANIMA/VIZ** tabs the radio shows the music player's **preview box** right of the rows: a live example of the row the cursor is on, or (box title **DESCRIPTION**) a few lines that say what it does. **Main UI Pane Style**: the frame of the upper pane with its walls (sign, station info, scope / viz); **Dummy buttons**: the three buttons (MUTE / TUNE alternating, `<<<` / `>>>` flashing); **Volume indicator**: the bar at 85 % in its look and gradient; **the spectrum bars rows** (On/Off, Bars Style, all Hi-Fi rows, Bars Behavior, Fluidity, Degradation, Viscosity): the bars (classic or Hi-Fi, as set) on a lively test sound; **Use oscilloscope / Osci style**: the oscilloscope; **Use spectrogram**: the spectrogram (braille, plain default look); **Osci/sphere**: what its value shows (scope, sphere, spectrogram, or MilkDrop); **Use Effect, MilkDrop Effect, Sixel Colours, Show Preset Name**: a live MilkDrop preset (the sample preset *amandio c - secret garden 4*; the preset that played before comes back when you leave the row or the settings); **Latin Macrons, Latin Wo, Translit. Kanji**: the transliteration examples with the value in use lit; **Marquee**: a scrolling or cut station name; **Playback**: the S / L box and what each mode does.<br><br>The **DESCRIPTION** texts: Start Mode, the ON AIR sign rows, Stereo, Normalize, Tuning noise, Timeshift, Modes Share Settings, Use Terminal Settings, Media Keys, Reduce Motion When Paused and the MilkDrop rows without a picture (GPU, Mesh Detail, Aspect ..., Hard Cuts ...). The signals are made inside Mousiki (the **TEST Stereo Chords** sound, and a spectrogram that reads "Mousiki Plus"): no stream is needed and what plays is not touched. The radio's spectrogram preview is drawn in braille dots, not as a picture. |
| Latin Macrons, Latin Wo, Translit. Kanji (radio) | on / off, Leave / Chin. / Jap. | The spelling of Japanese (and of Chinese characters of unknown language) in Latin letters, as in the player (`LatinMacrons=`, `LatinWo=`, `LatinHanziDefault=`); station names and titles change at once. |
| Focus Highlight | on, off | (**PANE FOCUS**, `FocusHighlight=`) Default **off**: only the title and the focus mark of the pane that has the keys take the focus colour. **on**: its whole frame does too, in the main screen and on the radio. The colour is **FOCUS** in the Colors tab. |
| Sharp Corners | true, false | Default **false**: true draws the frames with sharp corners (`┌ ┐ └ ┘`) instead of round ones everywhere -- except in the Settings screen, which is sharp by itself and gets round corners (`╭ ╮ ╰ ╯`) then. (`SharpCorners=`; the radio has its own in `radio_config.txt`) Each mode keeps its own value: the music player, the audio book mode and the radio. |
| Thick Borders | off, thick | Default **off**. **thick** draws all frame lines thick, with thick round corners (Sharp Corners: thick sharp ones), in every screen, overlay and preview, and sets the **title of every pane in bold** (only the title itself: what follows it, such as the information in `( )` or `[ ]`, a song title, and the text in the bottom border stay as they are). Unicode has no thick round corners, and a terminal's own box lines never join well with a font's corners, so the whole frame is drawn with a tiny font of Mousiki's own, **Mousiki Corners** (17 glyphs, 2 KB, carried by the program): Mousiki puts the font file in your fonts folder (no administrator rights) the first time, and Windows Terminal's profile "Mousiki" lists it after Cascadia Mono. In any other profile add it to the font list yourself, e.g. `"face": "CaskaydiaMono Nerd Font Mono, Mousiki Corners"` (then quit Windows Terminal completely and start it again). Without the font the lines are heavy (`━ ┃ ┏ ┓ ┗ ┛`) but the round corners stay thin. (`ThickBorders=0/1`, an older 2 counts as 1; the radio has its own in `radio_config.txt`) Each mode keeps its own value. |
| Classic Disk Border | true, false | The `:  :` column between the disk (or the cover / the book picture) and the meta data. Default **false**: the column is left out and the disk sits in the middle of the space between the left border and the meta data, which stay where they were. With **true** the `:  :` column is drawn (`ElimentDiskBorder=`; also in the audio book player). |

The seven **Top Pane Style** frames, shown with **Thick Borders** on (the same shapes are used for the radio's top pane):

<table>
<tr><td align="center"><img alt="Top Pane Style: one box" src="images/Pane_style_one_box.jpg" width="380" /><br/><sub>one box (default)</sub></td><td align="center"><img alt="Top Pane Style: three panes I" src="images/Pane_style_three_panes_I.jpg" width="380" /><br/><sub>three panes I</sub></td></tr>
<tr><td align="center"><img alt="Top Pane Style: three panes II" src="images/Pane_style_three_panes_II.jpg" width="380" /><br/><sub>three panes II</sub></td><td align="center"><img alt="Top Pane Style: three panes III" src="images/Pane_style_three_panes_III.jpg" width="380" /><br/><sub>three panes III</sub></td></tr>
<tr><td align="center"><img alt="Top Pane Style: two panes" src="images/Pane_style_two_panes.jpg" width="380" /><br/><sub>two panes</sub></td><td align="center"><img alt="Top Pane Style: gap" src="images/Pane_style_gap.jpg" width="380" /><br/><sub>gap</sub></td></tr>
<tr><td align="center"><img alt="Top Pane Style: three panes T" src="images/Pane_style_three_panes_T.jpg" width="380" /><br/><sub>three panes T</sub></td><td></td></tr>
</table>

With the default thin borders, **three panes I** looks like this:

<img alt="Top Pane Style three panes I with the default thin borders" src="images/Pane_style_three_panes_I_thin.jpg" width="380" />


**MODES**

| Setting | Values | What it does |
|---|---|---|
| Start Mode | music player, radio, audiobook | Which mode Mousiki **opens with**. Picked in any mode's Settings; it is one value, stored as `StartMode=` in the player's `config.txt`, so it is the same whichever mode you set it in. Only the modes that are switched on can be picked. `Start Mode` only decides the start: you can still switch at any time with `*` / `_`. (`StartMode=`) |
| Playback | list, loop, shuffle, stop, queue then stop | The play mode. Same as the `m` key (`loop` is the mode shown as *repeat*). With titles in the queue, *list* is **LQ** (the queue in its order; it loops while locked; unlocked it is played once, then playback stops, shown as `Q`) and *shuffle* is **SQ** (a random title of the queue, every title once per round); see *The play modes*. (`PlaybackMode=`) |
| Show Outwritten Mode | true, false | Default **true**. (`ShowModeText=`) For 2.5 seconds after the play mode changed (`m`, or the queue filled, emptied or was locked), the small mode box grows and spells the mode out, e.g. *Shuffle Library List*. Off: the box keeps showing only its letter (`L`, `LQ`, `R`, `S`, `SQ`, `O`, `Q`). |
| Display queue | Shows or hides the Queue panel. (Not in the audio book mode: the chapter list is always there.) |

**MODES ON/OFF AND ORDER**

| Setting | Values | What it does |
|---|---|---|
| Use Music Player, Use Radio, Use Audio Books | true, false | Whether the mode is part of the `SHIFT` and `+` / `SHIFT` and `-` cycle. **One mode always stays on**: the last one cannot be switched off. A start mode that is switched off moves to the first mode that is on. (`UseModePlayer=`, `UseModeRadio=`, `UseModeAudiobook=`) |
| Mode Order 1, 2, 3 | player, radio, audiobook | The order of the cycle, set like *Viz Order 1..5* on the ANIMA/VIZ tab: giving a place a mode swaps it with the place that held that mode, so the order always has all three. `SHIFT` and `-` walks the same order backwards. (`ModeOrder=player,radio,audiobook`) |

**AUDIO** -- switches, most of them true/false. (The folder settings are on the PATHS tab; the **Lyrics/Viz Default**, **No-Lyric** and **Viz Order** rows are on ANIMA/VIZ.)

| Setting | What it does |
|---|---|
| Choose Audio Device | Shows the sound output in use (**System Default** unless you picked one). `ENTER` opens the **CHOOSE AUDIO DEVICE** overlay (also from the main screen with `°`, see below): every sound output of this computer (speakers, headphones, HDMI, USB and Bluetooth devices ...), the first row being **System Default** with the name of the device the system uses now. `↑`/`↓` choose, `ENTER` switches **at once** (a track that plays goes on at the same place on the new device, a paused one stays paused), `r` reads the list again (a headset that was just plugged in), `ESC` closes. The choice is **one value for the music player, the radio and the audio books** and is written to `config.txt` at once (`AudioDevice=`, the name as the system gives it; empty = the system default), so `s` / `ESC` of the settings screen neither save nor undo it. A chosen device that is not there (unplugged) plays on the default one until it is back; the overlay lists it as *(not found)*. |
| Playback Speed | **Audio book mode only.** `0.5x` - `3.0x` in steps of 0.05, default **1.0x**; `←`/`→` (or typing a number) change it. The voice keeps its pitch. The same value as `CTRL+←` / `CTRL+→` on the audio book's main screen ([Books, chapters and the keys](#books-chapters-and-the-keys)). Config: `BookSpeed=`. |
| Stereo Sound | On plays in stereo (about twice the memory per loaded track), off folds left and right into mono. Turning it **off** is immediate. Turning it **on** applies from the next track. |
| Normalize Volume | Loudness normalization on or off. Same as the `SHIFT+v` overlay's switch (the radio keeps `v`). Target and boost are set in that overlay. |
| Track Buffer (MB) | A number from `8` up to a **quarter of the computer's RAM**, at most `16384` (five digits; a bigger number is set to that limit and the status line says so -- with gapless playback two tracks can be held at once, so a buffer near the RAM could make the computer swap or stop Mousiki; `[ENTER]` types it, `→` then `ENTER` on *Back to default* restores 24). Default **24** (a stereo track up to about 70 seconds at 44.1 kHz is held whole, a longer one in the window -- it saves 40 MB and more per track; set 256 for instant seeking in tracks up to about 12 minutes). In the **RESOURCES** category of GENERAL. A track is decoded into RAM as 32-bit float (stereo takes about 21 MB per minute at 44.1 kHz, 23 MB at 48 kHz, 46 MB at 96 kHz and 92 MB at 192 kHz; mono half of that). While the decoded audio is not bigger than this number the **whole track is held in RAM**: seeking anywhere is instant, which helps most when you adjust lyrics timing.<br><br>A bigger track is held in a moving **window** around the playing position instead, as long as the buffer holds (at least 20 seconds, at most 2 minutes; so a very long file or mix does not need gigabytes). A jump inside the window is instant (the decoder keeps 3/4 of it ahead and 1/4 behind); one outside it takes a moment while the decoder moves there.<br><br>`ENTER` types a number; `→` moves to the button **[ Back to default ]**, and `ENTER` on it restores 24. The change applies to the next track that is loaded. Config: `TrackBufferMB`. Only the audio counts: the extra 25 % that is reserved on top (the length comes from the file header and can be a little off, and the buffer must not move while it plays) is address space that is only used as far as the decoder fills it. |
| Rate Cap at 96 kHz | true, false | Default **true**: a track above 96 kHz (176.4 / 192 kHz ...) is brought down to 96 kHz, which is far beyond hearing and beyond what the scopes need. **false** plays it at its own rate (up to 768 kHz): the decoded audio then needs more RAM (it grows with the rate; see *Track Buffer (MB)*, a long file is held as a 2-minute window anyway), and the audio device has to accept the rate. The next track that is loaded uses the change. Config: `RateCap96`. |
| Fade In, Fade Out, Crossfade (AUDIO FADE OPTIONS) | true, false | Default **false**. Music player only (not the audio book player or the radio). **Fade In** brings a track up from silence at its start, **Fade Out** takes it down at its end, **Crossfade** lets the end of a track and the start of the next one overlap (equal power, so the middle does not dip; the next track is loaded early, so Gapless Playback works as *full* while it is on). A track shorter than twice the length gets a shorter fade; the sound of a crossfade is limited softly so two loud tracks cannot clip. (`FadeIn=`, `FadeOut=`, `Crossfade=`) |
| Length (AUDIO FADE OPTIONS) | 1 - 20 s | Default **4 s**. How long a fade or a crossfade lasts. (`FadeLength=` in milliseconds, 500 - 20000) |
| Curve (AUDIO FADE OPTIONS) | linear, exponential, logarithmic, logistic | Default **linear**. How the volume moves: exponential is slow at first and fast at the end of a fade in, logarithmic the other way round, logistic is an S-curve (soft at both ends). (`FadeCurve=0-3`) |
| Cut Silence, Silence Below (AUDIO FADE OPTIONS) | true, false; -40 ... -80 dB | Default **false**, **-60 dB**. Some tracks start or end with a little empty time: it is not played (at most 15 s at each end; a long track, one that the **Track Buffer** cannot hold whole (with the default 64 MB about 3 minutes or longer), is cut too: its start while it begins, its end once the whole file has been read -- the analysis pass that draws the progress waveform keeps the loudest sample of every 256 frames, and the end is read from those, so it is known a few seconds after the track started; fades and the crossfade work for every length, and a fade in / out of a track shorter than two fades gets half of it each). Each track is measured once, at its two ends, from the samples that are in memory anyway (a long one: from the start of its window and the peaks). Cost: no copy, a few thousand to a few hundred thousand comparisons per track (milliseconds); the fade itself is one table lookup per sample inside the fade only (about 16 KB of tables). (`TrimSilence=`, `TrimThreshold=`) |
| Auto Video, Milkdrop When No Video | true, false | *Auto Video* (VIDEO) is the same switch as in the video menu. *Milkdrop When No Video* (BIG VIDEO OVERLAY, default **false**): the big video overlay opens on the MilkDrop visuals for a track that has no video, whatever the Viz/Lyrics field shows; a track with its own MilkDrop setting *never* keeps the video view, and the overlay's `m` key still switches for that track. (`VideoAuto=`, `BigVideoMilkdropNoVideo=`) |
| Pause Fade | true, false | Default **true**. Pausing and resuming fade the sound over about **8 ms** instead of cutting it off from one sample to the next (a hard cut can click, mostly with bass-heavy music or good headphones). Applies at once; `false` is the old hard cut. Music player, audio book player and radio (the radio's timeshift pause; the same value everywhere). (`PauseFade=`) |
| Auto-Play | true, false | Default **false**: when the music player starts, the track it opens with (the restored session, or the first track of the library) is **loaded and stands paused at its place**; the play / pause key (`p`) starts it. **true**: it starts playing at once, as soon as the program starts. Read at the next start. Music player only (the audio book player keeps its own place and the radio its own start). (`AutoPlay=`) |
| Gapless Playback | off, album, full | Default **off**: between two tracks the sound device is closed and opened again for the next one -- a short gap (measured here with the silent test device: about 110–150 ms of silence; on real hardware it can be longer). **album**: the next track follows **without a gap** -- not one missing or silent sample -- when it belongs to the **same album** (the album tag, and the same artist or the same folder; files without an album tag: the same folder) and has the **same sample rate and channel count** as the one that plays, so nothing is resampled: albums made to run into each other (live albums, classical, DJ mixes, concept albums) play as one. A change to another album, rate or channel count stays an ordinary one. **full**: every **automatic** change to the next local track goes on without a gap, of any album; a track with another sample rate is resampled to the rate that plays (with FFmpeg's resampler, as for the 96 kHz cap).<br><br>How it works: in the last 15 seconds of a track the one that will follow is worked out exactly as the end of the track picks it (the queue first, then the play mode: list, shuffle -- the random pick is made then and kept --, repeat plays the same track on), loaded ahead and handed to the audio output, which goes on into it at the sample where the first one ends; the device stays open.<br><br>Whatever changes what follows in those seconds (a track queued, another play mode, a jump in the list) takes the prepared track back and prepares the new one. Not covered: manual changes (`n`, ENTER on a track -- they start at once, as always), online tracks, the radio and audio books; at a playback speed other than 1.0. Cost: the next track is decoded up to 15 s early (a short burst of CPU near the end of a track, and its RAM for those seconds). Loudness normalization glides into the new track's level over about a second instead of jumping. (`Gapless=off|album|full`) |

**TERMINAL**

| Setting | Values | What it does |
|---|---|---|
| Black Background | true, false | Default **true**: while Mousiki runs, the terminal's background is **black** and text without a colour of its own takes the theme's LIST INACTIVE colour (Mousiki sets the terminal's default background with the standard OSC 11 sequence). On exit -- quitting, `Ctrl+C`, closing by a signal -- the terminal gets its own background back: Mousiki asks the terminal for its colour the first time  and resets it (OSC 111). One value for the player and the radio (`BlackBackground=` in the player's `config.txt`; the radio's row writes that line). Most terminals support it (Kitty, WezTerm, foot, Alacritty, xterm, GNOME Terminal, iTerm2, Windows Terminal); one that does not simply keeps its colour. `false` leaves the terminal's background alone. |
| Use Terminal Settings | true, false | Default **false**. **true**: Mousiki leaves the terminal exactly as it is: **Terminal Size and Full Screen are ignored** (they keep their values and apply again when you switch this back). Config: `UseTerminalSettings=`. |
| Terminal Size | two numbers: columns × rows | Default **120 × 32** (it shows four rows in the list and queue panes). When Mousiki starts, and when you change the numbers, it **asks the terminal to resize itself** to this size. `←` / `→` choose a field or the **[ Back to default ]** button, `ENTER` types the number (or sets the size back to 120 × 32); `0` in either field means *leave the terminal as it is*. The smallest size is **100 × 28**, the largest what fits on the screen (the terminal is asked for its screen size; a terminal that does not tell gets a rough estimate). Config: `TerminalCols=`, `TerminalRows=`. **Terminals decide for themselves** whether they obey: xterm, GNOME Terminal, iTerm2, Terminal.app and recent versions of Windows Terminal usually do; Konsole, kitty, Alacritty, tmux and tiling window managers ignore the request, and then the size stays as it is. |
| Full Screen | true, false | Default **false**. **true**: the terminal is asked for full screen at every start (and now) and **Terminal Size is ignored**. xterm-style terminals get the full-screen sequence; under Windows Terminal Mousiki presses the window's `F11` for you (only while that window is in front, and only if it is not already full screen). Config: `FullScreen=`. |
| Low Resource Mode | true, false | Default **false**. For an idle or weak computer (a Raspberry Pi, a laptop on battery, a session over SSH): the track buffer is **8 MB** whatever *Track Buffer (MB)* says, the spectrogram keeps **no history** (about 11 MB less), *Reduce Motion When Unfocused* is on, the screen is never drawn faster than **15 times a second** and *Reduce Motion When Paused* is on. The stored values are not changed, so they come back when the mode is switched off. Applies to the next track. (`LowResourceMode=`) |
| Reduce Motion When Paused | true, false | Default **true**. Paused (or with nothing playing), with the main screen showing and no key pressed for the *Reduce Motion Delay*, the screen is redrawn about 10 times a second instead of at the frame rate: the disk turns slower (a **turning sphere keeps the full rate**: at 10 frames a second it stuttered -- set *Pause Sphere* in ANIMA/VIZ → SPHERE to let it stop instead), but the CPU use and the traffic to the terminal (useful over SSH and on laptops) drop a lot (a screen that has not changed for 2 seconds is looked at only 4 times a second). **MilkDrop** is drawn at 10 pictures a second then. Any key brings the full rate back at once. The radio follows the same setting (read from the player's config.txt when the radio starts): with no station tuned, or the stream paused, and no key for 3 seconds it draws 10 times a second instead of at its frame rate. (`ReduceMotionWhenPaused=`) |
| Reduce Motion When Unfocused | true, false | Default **false**. The terminal window has lost the keyboard focus (you work in another window) and no key was pressed for the *Reduce Motion Delay*: the screen is redrawn about 10 times a second (4 when nothing moves) **also while a track plays**; MilkDrop at 10 pictures a second. A playing video and a turning sphere keep their full rate. It needs a terminal that **reports the focus** (Windows Terminal, iTerm2, kitty, WezTerm, GNOME Terminal, Konsole, xterm; in tmux `set -g focus-events on`); in one that does not, the window counts as focused and nothing changes. The focus coming back brings the full rate at once. *Low Resource Mode* turns it on. The radio follows it. (`ReduceMotionUnfocused=`) |
| Reduce Motion Delay | 1 s ... 600 s | Default **3 s**. How long no key is pressed before *Reduce Motion When Paused* / *Reduce Motion When Unfocused* calm the screen. The radio follows it. (`ReduceMotionDelay=`) |

**CLI / REMOTE / UPDATES**

| Setting | Values | What it does |
|---|---|---|
| CLI Scripts | `[ENTER] open` | Opens the **script overlay** of the command line (library of the scripts on the left, editor on the right; [The command line (CLI)](#the-command-line-cli)). `ESC` comes back to the settings. Same as `open scripts` or `/cs:` in the main screen. |
| Remote App | `[ENTER] settings` | Opens the **REMOTE APP** overlay ([The remote app](#the-remote-app-android--phone-browser)): on / off (default **off**), port, PIN, the address and a QR code for the phone. One value for the player and the radio (`RemoteApp=`, `RemoteAppPort=`, `RemoteAppPin=` in the player's `config.txt`). |
| Update Notice | true, false | Default **true**. At start-up Mousiki looks, in the background and at most **once a day**, whether a newer release exists on the project's GitHub page and shows a small **New version** window (player and radio) with the new version and the address of the release -- **once per version**. `ESC` closes it, `o` opens the release page in your browser. Nothing is installed or downloaded, nothing about you or your music is sent (only the public releases page is asked, by the small script `scripts/check_update.py`, which needs Python 3 like the lyrics). Without Python or a network nothing happens. The same switch covers **yt-dlp**: at start Mousiki compares the installed yt-dlp with the newest release (one line in the console log) and, when the installed one is **two weeks or more behind**, shows a small **Old yt-dlp** window once per newest release (`ESC` closes it, `u` updates, `o` opens its releases page); see *Old yt-dlp* in chapter 14. Read at the next start. (`UpdateCheck=`) |
| Check Update | action row | Not a switch: press `ENTER` on the row to ask GitHub for the newest release **now**. The answer is written on the settings screen in one line: *Mousiki 4.7.1 is the newest release (checked just now)*, or *a newer release is out: Mousiki ... (you have ...): <address>*, or the reason the check failed (no Python, no network, no release listed). It works even when **Update Notice** is off; if a newer version is found, the same window as at start-up opens as soon as you leave Settings (`[ESC]` closes it, `[o]` opens the release page); it installs nothing. While the check runs the row reads *checking ...*. |
| Media Keys | true, false | Default **true**. **Windows:** the media pop-up of the volume flyout / lock screen and the media keys. **Linux:** Mousiki appears in the desktop's media widgets (MPRIS: the volume pop-up, a panel applet, the lock screen, `playerctl`) and its media keys, headphone buttons and sliders control it. **macOS:** Now Playing and the media keys. See [System media controls](#system-media-controls-media-keys-and-now-playing-windows-linux-macos). Read at the next start; player and radio. (`MediaKeys=`) |


**YT-DLP** (music player only)

YouTube changes, every few weeks, what it hands out to each kind of client (audio only through its new SABR streaming, a demand to sign in to prove you are no bot, or nothing but storyboard pictures), and the same command can work on one computer and fail on another. These rows let you take an argument out of the yt-dlp commands Mousiki starts, or add one. The defaults are what Mousiki always did and work for most people. A failed download shows its yt-dlp error in the status line and the console log (`t`).

| Setting | Values | What it does |
|---|---|---|
| Android Client | true, false | Default **true**: YouTube audio downloads and searches ask yt-dlp for the *android* client (`--extractor-args youtube:player_client=android;player_skip=webpage,configs,js`): fast, and it needs no JavaScript runtime. **false**: yt-dlp chooses its clients itself. Try *false* when a download fails with *Requested format is not available*. (`YtDlpAndroidClient=`) |
| Force IPv4 | true, false | Default **true**: yt-dlp is started with `-4` (searches, audio and video downloads), because some IPv6 routes are slow or blocked. **false**: it may use IPv6. (`YtDlpForceIpv4=`) |
| Force Audio Format | true, false | Default **true**: audio downloads ask for `-f bestaudio/best` (saved as Opus). **false**: yt-dlp picks the format itself and only takes the audio out of it, like a plain `yt-dlp -x <link>`. (`YtDlpForceFormat=`) |
| Retry With Defaults | true, false | Default **true**: a download that failed is tried again, up to twice: the 2nd try with yt-dlp's own clients (no `-4`, no android client), the 3rd also without the forced format. The first that works wins; the console log shows every try. **false**: one try. (`YtDlpRetry=`) |
| Cookies From Browser | off, firefox, chrome, chromium, edge, brave, safari | Default **off**. A browser: yt-dlp reads that browser's YouTube cookies (`--cookies-from-browser`), which helps against *Sign in to confirm you're not a bot*. Mousiki never reads the cookies itself, yt-dlp does, from the browser's files; log in to YouTube in that browser first. The browser may ask for permission (macOS: Keychain), Safari needs full disk access for the terminal, a running Chrome / Edge can lock its cookies on Windows. Cookies do not fix the SABR problem. (`YtDlpCookies=`: 0 = off, 1 firefox, 2 chrome, 3 chromium, 4 edge, 5 brave, 6 safari) |
| Set All Back To Default | `[ENTER] reset` | Puts the five switches above and *Nightly Builds* back to their defaults. Its description in Settings explains the matter: the exact command Mousiki starts by default, how the retry works, and why YouTube downloads break. |
| Update yt-dlp | `[ENTER] update` | Updates yt-dlp now, like the command line's `update yt-dlp`: a copy that was downloaded as a program file updates itself (`yt-dlp -U`), a pip copy is updated with pip. A copy that belongs to a package manager (Homebrew, apt, winget, scoop ...) is never touched: the answer names the command to use. Nothing runs as administrator. The result shows in the status line and the console log. While it runs the row reads *updating ...*. |
| Nightly Builds | true, false | Default **false**: *Update yt-dlp* installs the stable release. **true**: it installs the nightly build (`yt-dlp --update-to nightly`, with pip `--pre`), which gets fixes for YouTube changes days or weeks before the stable release; nightlies are less tested. (`YtDlpNightly=`) |


**SCROBBLING** (music player only)

| Setting | Values | What it does |
|---|---|---|
| Last.fm | `[ENTER] connect` / `on (name)` | Opens the **SCROBBLING** overlay on its Last.fm row ([Scrobbling](#scrobbling-to-lastfm-and-listenbrainz)): connect the account in the browser (no password is typed into Mousiki), switch scrobbling on / off, disconnect. Off until you connect. Kept in `scrobble.json`, not in `config.txt`; changes apply at once (`s` is not needed). |
| ListenBrainz | `[ENTER] connect` / `on (name)` | The same overlay on its ListenBrainz row: paste your user token, switch on / off, disconnect. |


**TEXT AND TRANSLITERATION (JAP./KOR./CHIN.)** (its category at the bottom of the GENERAL tab; *Font* is its first row)

| Setting | Values | What it does |
|---|---|---|
| Terminal Default Font | **false** (default) = Mousiki's window uses **Mousiki Mono** (Windows Terminal: the profile *Mousiki*; macOS Terminal, iTerm2 and the old Windows console: Mousiki's window), **true** = Mousiki leaves the terminal's own font alone. Applied and saved at once (`TerminalDefaultFont=`), one value for all modes. Another font than Mousiki Mono: `TerminalFont=<font name>` in `config.txt` (no row in the settings). |
| Replace Emoji | *All* (default): every emoji in a title is drawn as a single `?`, so the frame borders stay aligned. *Safe*: plain one-codepoint emoji (note, radio, book) are kept; only the ones terminals and fonts draw differently (joined sequences such as the black cat, flags, skin tones, heart-style forms with a variation selector, keycaps) become `?`. *Off* draws every real emoji. Independent of this setting, a letter in a title keeps at most **two combining marks** ("Zalgo" text piles dozens on one letter, and a terminal draws them over the rows next to it, which breaks the frame); a normal accent is never touched. (`ReplaceEmoji=true` / `safe` / `false` in `config.txt`.) |
| Marquee Scrolling | On (default): a name that is too long for its column scrolls -- the hovered book folder and chapter in the audio book mode, the row under the cursor in the lists, Name / Artist / Album of the metadata block, the playlist editor's lists. Off: nothing scrolls anywhere and a too long text is cut off with `...`. (`MarqueeScrolling=` in `config.txt`.) |
| Latin Macrons | true, false | Default **false**. (`LatinMacrons=`) Japanese long vowels with a macron (`kōhī`) instead of spelled out (`koohii`, `ou`). |
| Latin Wo | true, false | Default **false**. (`LatinWo=`) The particle を as `wo` instead of `o`. |
| LatinHanziDefault | leave, chinese, japanese | Default **leave**. Characters that could be Japanese or Chinese (`東京`): leave them, read them as Chinese (pinyin) or as Japanese. Settings → GENERAL → TRANSLITERATION → **Translit. Kanji** (`Leave` / `Chin.` / `Jap.`). |
| Latin Name Lookup | true, false | Default **false**. Asks MusicBrainz in the background for the Latin name of artists written in Chinese characters (one name at a time; needs Python 3). **Sends the artist names, and so your IP address, to musicbrainz.org** - nothing else; answers are kept in `kanji_readings_learned.txt`. See *Latin letters for Japanese, Korean and Chinese text*. (`LatinNameLookup=`) |
| Lyrics Name Variants | true, false | Default **true**. (`LyricsNameVariants=`) A lyrics search that finds nothing also tries the Latin spelling, the title / artist without their Latin or Japanese part, and the title alone. |

**The album cover (music player).** With **Album Cover** on, the disk's place shows the cover of the track that is playing, taken from the file or from its folder. **Cover Mode** chooses how it is shown, in seven ways:

1. **Just Cover** -- the cover in its own colours, fitted into the field with a little room around it.
2. **Cover with Gradient** -- a grey version of the cover with the gradient of the disk put over it (disk colour to disk colour end, set under COLORS). The gradient is a slow **moving wave** that runs diagonally over the picture, from the upper left to the lower right, like the colour wave of the audio book cover.
3. **Cover behind Disk** (default) -- the grey cover in **full resolution** fills the field **behind the turning disk**, and the disk's braille dots act as a kind of **pinhole pattern**: the background stays **black**, and the cover only comes through the dots of the disk, at full brightness (in the gradient colours). The dots stay on their fixed grid (blocks of horizontal lines) and only the **pattern of the disk turns** through them, at the speed of *Disk Speed* (ANIMA/VIZ); no dot comes or goes. Think of the terminal background as a sheet of paper in front of the cover and the dots as holes in it: outside the dots you see the background (black with *Black Background*, else the terminal's own colour). A cover with a **removed background** (transparent parts, such as the audio book's standard picture) does not cut the disk down to its silhouette: the dots over the transparent parts show a plain grey, so the whole disk stays visible.
4. **Cover behind Disk v2** -- like 3, but the **dots themselves turn** around the centre, smoothly (they do not stay on the grid).
5. **Cover behind Disk (Full Anima)** -- like 3, but the pinholes follow the **exact braille animation of the disk**: its dots are turned and rounded to the dot grid, so some of them **come and go** as the disk turns (the same effect as the *disk* look of the *Volume Indicator*).
6. **Cover ASCII** -- the cover as **braille dots** in its own colours (dithered), also where the terminal could show a real picture. A look of its own for terminals with Kitty / Sixel: the oscilloscope's image style and the picture slot stay free.
7. **Cover ASCII with Gradient** -- the same dots under the disk's moving gradient.

**Dark covers behind the disk:** in the *Cover behind Disk* looks (and the dots of the looks that use the disk's dots) a dark part of a cover would make the disk's silhouette disappear. Where the cover is dark, the dots are therefore lifted a little towards white (up to about a quarter of the way) and given some extra local contrast, so the lifted features do not turn grey. The lift follows the *local* brightness, smoothly: bright parts, also a bright part at the edge of an otherwise dark cover, are left exactly as they are, and a cover that is bright anyway is not touched.

With the pixel looks 1 to 5 the oscilloscope can be an image (its *Style* in `SHIFT+o`) in the main screen at the same time: the cover and the oscilloscope are two pictures side by side.

| |
|:---:|
| <img width="450" alt="Album cover, Just Cover" src="images/cover.jpg" /><br>**Just Cover** |
| <img width="450" alt="Album cover, Cover with Gradient" src="images/cover_gradient.jpg" /><br>**Cover with Gradient** |
| <img width="450" alt="Album cover, Cover behind Disk" src="images/cover_behind_disk.jpg" /><br>**Cover behind Disk** |

With **Kitty graphics or Sixel** (Windows Terminal 1.22+, Kitty, WezTerm, Ghostty, foot ...) the cover is a real picture at the terminal's full resolution (at most 640 x 640 pixels, whatever *Image Resolution* says: *Just Cover* and *Cover with Gradient* are only sent when the cover changes). Sixel draws 240 colours (*Just Cover*) or 16 gradient steps of 15 brightnesses (the other two), Kitty all of them. While a cover is a picture, the oscilloscope next to it is drawn in braille, like beside the audio book picture. Without Kitty and Sixel the same looks are drawn with **braille dots**: the cover dithered (*Just Cover*, *Cover with Gradient*), or the turning disk with every cell lit by the part of the cover under it (the *Cover behind Disk* looks); the status line says so when the row is changed.

**Where the cover comes from.** Per track, the cover is looked for in two places:

- **Inside the file:** the picture attached to the audio file (mp3's ID3 picture, FLAC / Ogg / Opus pictures, the cover of an m4a ...), read by ffmpeg in the background.
- **In the folder of the file** (not the folders below it): the picture whose name is **close to the title of the track or to its album tag** (the title falls back to the file name). "Close" means a **fuzzy match**: upper and lower case, punctuation and track numbers do not matter, a word more or less or a typo does not either (`Abbey_Road - front.jpg` and `abbey road.png` both belong to the album *Abbey Road*). That makes it possible to keep the covers of **tracks from different albums in one folder**: each track gets the picture named like its album (or like itself). If no picture is close enough, a picture named `cover`, `folder`, `front`, `albumart` or `album` is taken. If **nothing** of this gives a picture, the **first picture of the folder by name (alphabetically)** is taken as the last resort -- in every Cover Search value except *Within File Only*, which never looks at the folder.

**Picture formats.** Pictures in the folder can be jpg / jpeg / jpe / jfif, png / apng, webp, bmp / dib, gif, tif / tiff, avif, heic / heif, jxl, jp2, ico, tga, ppm / pgm / pnm, pcx -- every regular picture format, read by ffmpeg (avif, heic and jxl only if your ffmpeg build can decode them). Camera RAW files and other very large formats are not looked at. The **audio book mode** uses the same list for the cover of a book. The name only has to be close: `test-song-cover.jpg` belongs to `test_song-cover3.mp3`, and an abbreviation such as `cov` counts for `cover`. The console log (`t`) names the closest picture and its match in percent when none was close enough.

**Cover Search** decides the order of the two places:

| Value | What is looked at |
|---|---|
| Default | First the picture **inside the file**. If it has none, the folder: the closest-named picture, then `cover.jpg` and its like. |
| Folder First | First the **folder** (the closest-named picture, then `cover.jpg` and its like), and only then the picture inside the file. |
| Within File First | First the picture **inside the file**; if there is none, only a **closely named** picture of the folder (no `cover.jpg` fallback -- a folder of mixed albums does not give every track the same picture). |
| Image in Folder Only | **Only the folder** (closest-named picture, then `cover.jpg` and its like); the pictures inside the files are never looked at. |
| Within File Only | **Only the picture inside the file**; the folder is never looked at. |

A track that has no cover keeps the disk (the console log, `t`, says what was tried: `album cover: none for ... (no picture inside the file; no closely named picture in the folder; ...)` and which file was used: `album cover: using ...`). While the next track of the same album is read, the cover on screen stays.

**How these switches work together.** No combination is left contradicting itself: choosing a view that is switched off (in Lyrics/Viz Default or When No Lyrics Show) **turns its Use switch on**; switching a Use switch off **takes its dependents with it** instead of being undone -- Use Lyrics Engine off stops the field showing the lyrics, Use Oscilloscope / Spectrogram / Sphere / Lyrics Engine off moves Lyrics/Viz Default and When No Lyrics Show to the next view that is on (When No Lyrics Show to `none`, an empty field, when none is left). The status line says what moved.

**Preview of the highlighted option (GENERAL and ANIMA/VIZ).** On a terminal at least 107 columns wide, the empty space right of the rows holds a **preview box that shows only the option you are on** (never several at once), live and in the colours and settings you have at that moment:

- *Lyrics Alignment, Lyrics Animation, Use Lyrics Engine*: four sample lines that are sung in a loop, drawn by the real lyrics renderer;
- *Eliment Disk / Cover, Disk Speed*: the disk, turning at the chosen speed (nothing when *Eliment Disk / Cover* is *Remove Field*, and then no cover either); *Album Cover, Cover Mode, Cover Contrast, Cover Brightness, Cover Colors, Cover Search*: the colour version of the audio book picture as the sample cover, in the chosen look: a real image in a Kitty / Sixel terminal (unless *Full Res.* is off or the mode is one of the ASCII ones), braille dots otherwise;
- *Dummy Buttons*: the three buttons (on or off); *Volume Indicator*: the volume bar at **85 %**;
- *Spectrum Bars* rows: the bars below the metadata with the fluidity, degradation and viscosity you set; *Progress Waveform* rows: a sample waveform (raw or smooth) with the played part moving along, or the plain bar when it is off;
- *Use Oscilloscope, Use Spectrogram, Use Sphere* (*Modes Share Settings* and *Keep Spectrogram History* have no preview) (and the *Lyrics/Viz Default* / *When No Lyrics Show* rows, which show the visual they are set to): the visual with a test signal. The oscilloscope and the sphere use the signal of the radio station **TEST Stereo Chords** (**not a file, no internet**: the radio makes it with ffmpeg (`lavfi:chords`), the preview makes the very same two-tone signal inside Mousiki, so not even ffmpeg is needed); the spectrogram **and the spectrum bars** use a spectrogram made by the Creator from the text **"Mousiki Plus"** (a lively, moving sound, stereo, with a pause between two rounds), so you see the letters scroll by and the bars have something to move to. The spectrogram preview always shows the **plain default look** (the regular spectrogram as an image, mel scale, Roseus colours) and is **not connected to the SHIFT+i values** (colours, scale, view, style ...), so it shows what a spectrogram is, not your current settings. The spectrogram preview scrolls over a short stretch of time and is drawn as a **picture** in every Kitty / Sixel terminal, whatever the spectrogram style is set to, and in braille dots only where the terminal has neither;
- **DESCRIPTION** (instead of a preview): a short text about what the row does, for *Playback* (with the small play-mode box, whose letter changes with the value, and the modes), *Normalize Volume, Rate Cap at 96 kHz, Gapless Playback, Use Terminal Settings, Reduce Motion When Paused, Media Keys* (GENERAL) and *yt-dlp mp3 from mp4, Default Preset, Auto MilkDrop, MilkDrop GPU* (with the notes for Windows and macOS), *Mesh Detail, Aspect Correction, Aspect Ratio, Lock Preset, Preset Duration, Duration Variance, Shuffle Presets, Shuffle Favourites, Hard Cuts, Hard Cut Sensitivity, Hard Cut Interval, Clean Start, Preset Transition, Modes Share Settings, Keep Spectrogram History* (ANIMA/VIZ). The **[ Back to default ]** buttons of Track Buffer and Terminal Size moved left to make room for the box.

    *Default Preset* (once one is chosen), *Use Effect, MilkDrop Effect, Show Preset Name* and *Sixel Colours* (MILKDROP) preview the Default Preset (the preset *amandio c - secret garden 4* while none is chosen) live with the setting applied (the effect over it, the name box as it shows, the Sixel colours). The three LYRICS/VIZ FIELD rows preview *video* (the sample video) and *milkdrop* (a live picture of the Default Preset, or of *amandio c - secret garden 4* while none is chosen; the preset that was playing comes back afterwards). The boxes sit one row above the middle of the option rows.
- on GENERAL: *Latin Macrons, Latin Wo, Translit. Kanji, Latin Name Lookup*: the transliteration examples of this manual (さくら, がっこう, しんあい, ラーメン, コーヒー, きえぬよう, こえをきかせて, 안녕하세요, 周杰伦, 東京, 愛してる, Kenshi Yonezu) shown for the option you are on, with the result for each of its values side by side and the one in use lit -- every result is what Mousiki itself makes of the example with that value, nothing is written in by hand. *Latin Macrons*: ラーメン, コーヒー, とうきょう (`raamen | rāmen` ...); *Latin Wo*: あいをこめて, こえをきかせて (`aiwokomete | aiokomete`: kana have no spaces, the words run together unless the kanji reader cuts them); *Translit. Kanji*: 東京 as it is / `dōng jīng` / as the kanji reader reads it, and a short poem of kanji only (春眠不觉晓 / 花落知多少), then a poem mixed with kana, phrase by phrase (草の名も / 寂しうなりけり / 春の雨), to show that Japanese text (kana in it) is not changed by this row: its kanji are read by the optional kanji reader (with pykakasi and janome: *kusa no na mo / sabishiunarikeri / haru no ame*), then a short poem of kanji only (春眠不觉晓 / 花落知多少) whose reading changes with the value (as it is / pinyin / the kanji reader's Japanese reading), and below it the haiku mixed with kana, which always stays the same; the preview says whether the reader is installed and running; *Latin Name Lookup*: what it does (an artist name in kanji without a reading is looked up at MusicBrainz), 柳井 愛子 as it is shown now and as MusicBrainz would spell it (e.g. *Aiko Yanai*), why the two parts of a name swap (Japanese writes the family name first -- 柳井 Yanai is the family name, 愛子 Aiko the given name; the Latin spelling mostly puts the given name first), and two names that are never looked up: HAKU ハク。 (the tag already has the Latin name) and カネコアヤノ (kana only).

    A row that is too wide for the box is split instead (the source on one row, each result on a row of its own, named by its value) and long explanations wrap, so nothing scrolls; *Replace Emoji*: note, radio, alien, book, heart and thumbs up with skin tone for each of All / Safe / Off; *Marquee Scrolling*: a long (cat-themed) title that scrolls or is cut; *Lyrics* options use meow lines as the sample text; *Dummy Buttons* shows the real framed `<<<` / PLAY-PAUSE / `>>>` buttons (only the play button on a narrow box).

On narrower terminals the preview is left out.

### Tab 3: ANIMA/VIZ

<img alt="Settings, Animation tab" src="images/Settings_ANIMATION_TAB.jpg" width="510" />

*The ANIMA/VIZ tab (the screenshot shows its predecessor, the ANIMATION tab). The `< ↔ >` hint shows that `←`/`→` cycle the value.*

The tab collects everything about the **animations and the visualizations**, in these categories (in the header colour, with a blank line before each). All rows are cycled with `←`/`→` (or typed after `ENTER`). If the terminal is too short, the tab **scrolls with the cursor (a scrollbar like the help wizard's marks where you are)** (▲ / ▼ show that there is more) while the note at the bottom stays in place.

**LYRICS/VIZ FIELD**

| Setting | What it does |
|---|---|
| Lyrics/Viz Default | The view the field **starts with when Mousiki opens**: `sphere` (the audio-reactive ball), `osci` (the XY oscilloscope, see *The oscilloscope* above), `spectro` (the spectrogram, see *Spectrogram*) `lyrics`, `video` (the video view, see *Video mode*; without the Video mode it shows the lyrics), or **`last used`**. The `.` key changes the view while Mousiki runs, but that is not remembered: the next start begins with the chosen view again (picking a value here also shows it at once). With `last used` it is remembered after all: Mousiki opens with the view it was closed on. Default `osci`. With the lyrics view on and no lyrics found, **When No Lyrics Show** below decides what is shown. The sphere and the oscilloscope's *gradient* palette use the **VIZ** colors (Settings → Colors → VIZ); the spectrogram has its own colour schemes. The oscilloscope's look is tuned with `SHIFT+o`. (`VizDefault=sphere\|osci\|spectro\|lyrics\|video\|last` in `config.txt`) |
| When No Video Shows | What the field shows on the **video view while the track has no video** (no video file with the same name next to it, none linked): `lyrics` (default: the lyrics as usual), `sphere`, `osci`, `spectro` or `none` (an empty field). Like *When No Lyrics Show*, a visual that is switched off in **Use Sphere** / **Use Oscilloscope** / **Use Spectrogram** is turned on when you pick it. (`NoVideoViz=`) |
| When No Lyrics Show | What the lyrics area shows while the **lyrics view is on but there are no lyrics** (nothing found, still fetching, track without lyrics): `sphere`, `osci` (default), `spectro` or `none` (an empty field). Before this row existed the area showed whatever view `.` had been on before the lyrics. If the visual you pick is switched off in **Use Sphere** / **Use Oscilloscope** / **Use Spectrogram**, picking it turns that switch **on**; switching the switch off later moves this pick on to the next visual that is on. (`NoLyricsViz=`) |

**VIZ/LYRICS ORDER**

| Setting | What it does |
|---|---|
| Viz Order 1 … 7 | The order of the seven views (`sphere`, `osci`, `spectro`, `lyrics`, `video`, `milkdrop`, `chladni`) when you press `.` / `,`. Each row says which view comes at that place; `←` / `→` puts another view there, and the view that was there takes the place it left, so every view stays in the list. Exactly two rows change at a time. The status line shows the whole order and which row took the view you moved away, e.g. `"." cycle: osci > lyrics > spectro > sphere > video   (Viz Order 2 took lyrics in return)`. The `video` view is only visited while **Use Video** is on, and not for a track without a video when *When No Video Shows* is *none*. The `milkdrop` view is only visited when projectM and presets are installed and **Use MilkDrop** is on; an older list gets it at the end. The `chladni` view is only visited while **Use Chladni** is on. (`VizOrder=osci,lyrics,spectro,sphere,video,milkdrop,chladni`) |

**TOGGLE LYRICS/VIZ** (the field right of the meta data; before: *MAIN UI VIZ/LYRICS FIELD*, and earlier *VIZ/LYRICS FIELD*; it stands under LYRICS/VIZ FIELD and VIZ/LYRICS ORDER)

| Setting | What it does |
|---|---|
| Viz/Lyrics Field | The master switch of the **field right of the meta data** (lyrics, sphere, oscilloscope, spectrogram). `false`: the field is gone, the meta data and the spectrum bars take its width, no lyrics are fetched for it and `.` says so. The big overlays and the windows still work. Default `true`. (`VizLyricsField=`) |
| Use Lyrics Engine | `false` switches the lyrics off **entirely**: they are never fetched and `.` skips them (the field then only shows the visuals). `true` lets the field show the lyrics (fetched from the net when it does; turning it on while a track plays fetches them at once); whether the field starts with them is set by **Lyrics/Viz Default**, and `.` switches the view while Mousiki runs. Default `true`. (`UseLyrics=`; this replaces the former *Lyrics Engine* row, which did the same) |
| Use Video | The **Video mode** as a setting (the same switch as the `&` key, see *Video mode*): `true` lists the video files and puts the video view into the `.` cycle at its place of **Viz Order 1..5**; `false` hides the videos again and leaves the view out. The **preview** on the right plays a short sample video (a loop made from the Mousiki GIF, `scripts/preview_video.mp4`): a real picture in Kitty / Sixel terminals, braille dots otherwise; without the file or without ffmpeg it shows the lyrics as before. (`VideoMode=`) |
| Use Oscilloscope | `false` leaves the oscilloscope out: `.` and the **Lyrics/Viz Default** row skip it, and the picks that pointed at it (Lyrics/Viz Default, When No Lyrics Show) move on to the next visual that is on. The scope window (`)`) still works. (`UseOscilloscope=`) |
| Use Spectrogram | `false` leaves the spectrogram out of the lyrics area: `.` skips it. Full screen (`SHIFT+u`) and the spectrogram window (`(`) still work. (`UseSpectrogram=`) For example: Use Oscilloscope and Use Spectrogram `false` = `.` only switches between the lyrics and the sphere. |
| Use Sphere | `false` leaves the sphere out of the `.` cycle (it used to be always there). Picks that pointed at it move on to the next visual that is on; picking it in **Lyrics/Viz Default** or **When No Lyrics Show** turns it on again. (`UseSphere=`) |
| Use Chladni | `false` leaves the Chladni figures out of the `.` / `,` cycle (the options overlay, the full screen and the window still work). Default **true**. (`UseChladni=`) |
| Use MilkDrop | `false` leaves the MilkDrop visuals out of the `.` / `,` cycle (as long as projectM 4 and presets are installed they are in it; without them the view is simply left out). Default **true**. (`UseMilkDrop=`; it was in the MILKDROP block before: it is the last row of this block now, with the other *Use ...* switches.) |

**WIDE SCREEN OPTIONS** (called MULTI-VIZ before; right below TOGGLE LYRICS/VIZ): on a very wide window -- a big 16:9 monitor with the terminal in full screen -- the field right of the meta data is wide enough for several visuals side by side. Mousiki fills the whole width of such a window (it was cut at 200 columns before; the limit is 1000 now) and, with **Multi-Viz** on, splits the field into up to three panes of at least 40 columns, with a blank column between two panes. On a narrower window only as many panes as fit are shown (the 3rd goes first, then the 2nd); with one pane everything is as before. A visual is shown once: when a pane's pick is already shown by another pane (or cannot be drawn: no video for the track, MilkDrop not installed), the pane shows the next visual that can be drawn as text (oscilloscope, spectrogram, sphere). Pictures (the video, MilkDrop, the image style of the oscilloscope) need a free picture slot of the terminal: there are two besides the cover/book picture, and a pane that finds none shows text instead. The panes follow the Lyrics/Viz settings of the first pane, the options of each visual are the usual ones (OSCI/SPECTRO SETTINGS, SPHERE, MILKDROP, the video menu). Idle (no track) the field shows one pane.

| Setting | Values | What it does |
|---|---|---|
| Multi-Viz | true, false | Default **false**. Splits the field into panes when the window is wide enough. (`MultiViz=`) |
| Main Viz | as field, sphere, osci, spectro, video, milkdrop, chladni | What the **first** pane shows. **as field** (default) = what *Lyrics/Viz Default* and the `.` key say (lyrics, a visual, the video view ...); the others fix a visual there (one that cannot be drawn gives the usual view). (`MultiVizMain=`: 0 as field, 1 sphere, 2 osci, 3 spectro, 4 video, 5 milkdrop, 6 chladni) |
| 2nd Viz | off, sphere, osci, spectro, video, milkdrop, chladni | What the **second** pane shows; default **spectro**. A pick of a visual that is switched off turns its *Use ...* switch on. (`MultiViz2=`, the same numbers, 0 = off) |
| 3rd Viz | off, sphere, osci, spectro, video, milkdrop, chladni | The **third** pane; default **off**. (`MultiViz3=`) |
| Multi-Viz Ratio Override | off, 1:2, 1:1, 3:2, 2:1 | Music player and audio books. A ratio used instead of *Top Pane Ratio* while two or more Multi-Viz panes fit the screen width: a big screen can have a taller pane for several visuals and the normal ratio for a single view. **off** (default): *Top Pane Ratio* is always used. (`MultiVizRatio=`) |
| Wide Spectrum Bar | on / off | Music player and audio books. On a wide screen the meta data column with its spectrum bar is normally at most 42 columns wide and the viz field takes the rest. **on**: the two are as wide as each other (1:1). (`TopPaneWideSpectrum=`) |

**LYRICS**

| Setting | Values | What it does |
|---|---|---|
| Lyrics Alignment | left, center, right | Where lyric lines sit in their area. |
| Lyrics Animation | full, word by word, line by line, letter by letter, active line only, active word only | How lyrics are revealed and highlighted as the song plays. |

**VIDEO**

The rows of the video (shown in the small field, in the big video overlay and per track in the individual video settings); they need no Video mode of their own to be set.

| Setting | What it does |
|---|---|
| Video Size | How big the video's picture is in the small field: `regular`, `cropped` (two columns cut off each side), `full` (default; fills the field, cropped to fit, the lyric line a small black box over it) or `framed` (like `full`, one row and two columns smaller on every side). The same as *Video Size* of the VIDEO SETTINGS overlay (`VideoSize=`; default `full`); the preview shows the sample video. |
| Video Effect | A retro look for the video's picture: `off`, `scanlines`, `crt`, `vhs`, `glitch`, `quiet glitch`, `pixel` or `gradient` and the newer ones (`VideoFx=`; the list shows them as Off, Scanlines, CRT, VHS, Glitch, Quiet Glitch, Pixel, Gradient, ...); the preview shows the sample video with the effect. |
| Video Effect Toggle | `true`, `false` (`VideoEffectOn=`) | Default **true**. `false` takes the effect off the video at once without losing the choice under *Video Effect*; `true` puts it back (with *Video Effect* on `off` the first effect comes on). The same switch is the **Effect Toggle** row of the VIDEO SETTINGS overlay and of VIDEO OPTIONS in the big video overlay, where a track with individual video settings toggles its own effect (none <-> the general effect). A track's own effect is not touched by the general switch. |
| Video Contrast | 0% (default) to 100% in steps of 5%: more contrast for the video's picture (`VideoContrast=`), the same measure as Cover Contrast. |
| Video Brightness | 0% to 100% in steps of 5%, default 50%: the brightness of the video's picture (`VideoBrightness=`). 50% leaves the picture as it is, lower is darker, higher is brighter; black and white stay (a gamma curve, nothing is burnt out). A track can have its own value in the VIDEO SETTINGS overlay and in the VIDEO OPTIONS panel of the big video overlay (the Video key). |
| Video Colors | 0% to 100% in steps of 5%, default 100%: the video's colours (`VideoColors=`). 0% is greyscale. |
| Video Chromatic Aberration | `off`, `subtle` (default), `medium`, `strong` (`VideoChroma=`): red and blue are pushed apart, more and more towards the corners, like a lens that does not focus every colour alike. It works together with every effect (the grade — contrast, colours, chromatic aberration — is applied first, then the effect). |
| Video Base Layer | `scanlines`, `aperture grille`, `shadow mask`, `slot mask`, `clean` (default) (`VideoBase=`) | the structure under the tube looks; a track can have its own (individual video settings) |
| Video Effect Contrast | `full`, `reduced` (default), `low` (`VideoEffectContrast=`) | how hard the blacks and whites of the photographic looks are (`full` = no softening, `low` = the most); for the two Halftone CMYK looks the strength of the print (100 / 70 / 50 %); the palette looks are never touched; a track can have its own (individual video settings) |
| Video Dither Pattern | `interleaved noise` (default), `auto`, `blue noise`, `bayer 2x2`, `bayer 4x4`, `bayer 8x8`, `golden ratio` (`VideoDither=`; also in the VIDEO SETTINGS overlay, VIDEO OPTIONS and, per track, the individual video settings): the pattern of the dots wherever the picture is dithered — the looks *Game Boy* (all six), *EGA 16*, *Dither B/W*, *Dither Gradient*, *Pixel*, *ZX Spectrum*, *Amstrad CPC* and *C64*, and the reduction to the 256 colours of a terminal's picture protocol (**sixel**, and Kitty below high resolution; Kitty in true colour at high / full resolution has no such step). *interleaved noise* (Jimenez' interleaved gradient noise) is a fine organic grain that keeps edges and fine detail crisp without any visible raster; *blue noise* is the calmest and most even; *golden ratio* (the R2 low-discrepancy sequence) is as even with a faint diagonal weave; *bayer 2x2* is the coarsest ordered raster (only five tones in every 2x2 block: a strong, graphic look), *bayer 4x4* and *bayer 8x8* the classic regular rasters.<br><br>`auto` picks what suits each look: blue noise for the Game Boy looks and the 256 colours, Bayer 8x8 for EGA 16 and the Dither looks. The patterns depend on the position only, so a still picture stays still (no shimmer) and the frames stay easy to encode for sixel. The *clustered dot* and *line screen* patterns of the first drafts are gone (a saved one reads as interleaved noise). |
| Video Gradient Saturation | `0` .. `100` % in steps of 5, default `85` % (`VideoGradientSaturation=`; also in the VIDEO SETTINGS overlay (*Gradient Saturation*), VIDEO OPTIONS and, per track, the individual video settings): how saturated the colours of the **gradient looks** (*Gradient*, *Dither Gradient*, *Neon Edge Gradient* and the *Game Boy* gradient looks) are. `100` is the colours as you set them (the viz gradient), lower is paler, `0` is grey of the same brightness (the wave then only changes the brightness of the picture). The change shows at once, also in the settings preview. |
| Video Gradient Vividness | `0` .. `100` % in steps of 5, default `0` % (`VideoGradientVividness=`; also in the VIDEO SETTINGS overlay (*Gradient Vividness*), VIDEO OPTIONS and, per track, the individual video settings): makes the colours of the **gradient looks** (the same four as above) fuller and brighter, the way the neon edge looks are strongest. The push away from grey is strongest around `50` % and fades towards `100` %, where only the brightness still rises. `0` leaves the colours as they are. It works together with *Video Gradient Saturation*, which is applied first. |
| Video Rounded Corners | `false` / `true` (default) (`VideoRound=`): the corners of the video's picture are cut round, like the corners of the UI; also in the big video overlay. Also **Rounded Corners** in the VIDEO SETTINGS overlay and a row of the individual video settings (and S in the big video overlay) for a single track. |
| Video Resolution | How sharp the video's picture is (`VideoResolution=`): `standard` (up to 640 px wide, Sixel 480: the soft look, light on the terminal), `high` (1280 px, Sixel 720) or `full` (1920 px, Sixel 960). On Kitty `high` and `full` send the picture in true colour (no 240-colour palette, no dither) and scale it with a sharper filter; on Sixel only the width grows (Sixel has at most 256 colours). A picture is never decoded wider than the video itself. Wide pictures need more of the terminal and the processor: if the picture stutters, go back one step. Braille dots are not affected. A heavy look is made by a worker thread of its own, so keys and the rest of the screen do not wait for it; a machine that cannot keep up shows fewer pictures a second (the newest frame wins) instead of pictures that get later and later. Environment variables: `MOUSIKI_VIDEO_THREAD=0` keeps the looks on the main thread, `MOUSIKI_FX_THREADS=n` sets how many threads share the work of a look (default: half of the cores, at most 4; 1 = none). |
| Disk/Cover/Thumbnail | What the disk shows for all tracks: `cover` (default), `thumbnail` (a frame of the track's video, the cover when there is no video), `disk` (a track with a video shows the plain disk) or `thumbnail fallback` (the cover; a frame of the video only when the track has no cover) (`VideoCover=cover|thumbnail|disk|fallback`). A single track's own choice (meta editor → Cover Options / Cover Style) goes before it, and a picture chosen there for the track weighs most. Needs the Video mode; the thumbnail choices turn *Album Cover* on. Also in the VIDEO SETTINGS overlay. |
| Show Clap Loading | What shows while a video loads (after a track change, a seek or a new picture size): `text note` (the text "video: starting ..."), `clap` (a small open clapperboard in the colours of the border gradient, a transparent picture in a Kitty / Sixel terminal, braille dots elsewhere) or `none` (default; `VideoClap=`; `true` / `false` of earlier versions read as clap / text note). In the small field and in the big video overlay; the Settings preview shows the choice. Also in the VIDEO SETTINGS overlay. |
| Video Frame Rate | Pictures a second the video is decoded at (`VideoFrameRate=`): `25` (default; every video at 25, as it always was) or `60` (the video's own rate, up to 60: smoother for 30, 50 and 60 fps videos; up to 2.4 times the decoding, effect and terminal work; the buffer holds fewer seconds). Also in the VIDEO SETTINGS overlay. See *How the pictures reach the screen* under Video mode. |
| Video Hardware Decoding | `true`, `false` (`VideoHardwareDecoding=`, default **false**) | The graphics card decodes the video where the system and the video allow it (ffmpeg `-hwaccel auto`; where there is no support ffmpeg uses the processor by itself). It takes effect with the next video or seek. It helps most with large H.264 / HEVC videos and a busy processor; if a video shows garbage or green pictures, set it back to false. The console log (`t`) says for every started video whether the processor or the graphics card decoded it (and MilkDrop logs its renderer). |
| Extra Window Bar | `always`, `auto`, `never` (`ExtraWindowBar=`, default **always**) | The title bar of the extra windows (oscilloscope, spectrogram, MilkDrop, Chladni figures, video; it is the same in the radio). **always**: the system's bar, as before. **auto**: no bar; it comes when the mouse touches the **top edge** of a window and goes again when the mouse leaves it. **never**: no bar at all (ESC or `Q` close the window, `F` is the full screen). Wherever the bar is hidden, **a click on the picture and a drag moves the window** (a double click is still the full screen). Takes effect with the next window you open. |
| Processing Threads | `auto`, `1` … `16` (`ProcessingThreads=`, default **auto**) | How many threads share the work on the video: the looks and effects of the picture, the Sixel encoding and the ffmpeg decoder. **auto** is half of the processor's cores, at most 4; on a machine with many cores a higher number (6, 8) smooths a video with effects, a Sixel picture or a busy machine. The sound is never held back by it. (`MOUSIKI_FX_THREADS=` in the environment overrides the setting.) |
| Video Buffer | Megabytes of decoded video frames that are kept ahead of the picture (`VideoBuffer=`: `8`, `16`, `32`, `64`, `128` or `256`). A wider picture holds fewer seconds in the same buffer (the status line tells how many for a 16:9 picture); at least six frames are always kept. A bigger buffer rides out a slow moment of the decoder, a smaller one uses less memory. |
| yt-dlp mp3 from mp4 | `true` / `false` (`VideoMp3=`, default `true`). SEARCH YT also saves the sound of a downloaded video as an mp3 song in the download folder, connected to the video, when no song is the target. `false` turns this automatic mp3 off (`CTRL+o` in SEARCH YT asks for one per download; `CTRL+3` / `m` in FETCH VIDEOS → VIDEO FILES makes one from a file). |

**DISK**

| Setting | Values | What it does |
|---|---|---|
| Eliment Disk / Cover | Show Disk / Cover, Remove Field. Default **Show Disk / Cover**. | **Show Disk / Cover** shows the **disk field** in the player area: the spinning disk or, with *Album Cover* on, the cover of the playing track. **Remove Field** takes it away (the meta data move left; the preview on the right shows nothing then). (`ElimentDisk=true` / `false`; before: *Eliment Disk*) |
| Disk Speed | 0.01, 0.05, 0.10, 0.17, 0.25, 0.50, 0.75, 1.00 | How fast the disk spins. Default `0.10`. |

**DISK / COVER OPTIONS**

| Setting | Values | What it does |
|---|---|---|
| Album Cover | true, false. Default **false**. **true**: the **album cover of the playing track** is shown in the disk's place (see *The album cover* below). A track without a cover (and every stream) keeps the disk. Needs *Eliment Disk / Cover* to be true. Music player only. (`AlbumCover=`) |
| Cover Mode | *Just Cover*, *Cover with Gradient*, *Cover behind Disk* (default), *Cover behind Disk v2*, *Cover behind Disk (Full Anima)*, *Cover ASCII*, *Cover ASCII with Gradient*. How the cover is shown, see below. (`CoverMode=` `cover` / `gradient` / `disk` / `disk2` / `full` / `ascii` / `ascii2`) |
| Cover Contrast | 0% (default) to 200% in steps of 5% (100% = 2.5 times the distance of every brightness from the middle grey, 200% = 4 times): adds contrast to the cover, but only where the cover is shown through the gradient or the disk: *Cover with Gradient*, *Cover ASCII with Gradient* and the *Cover behind Disk* looks (music player), and the book cover with the *Book Gradient Wave* on (audio book mode). *Just Cover*, *Cover ASCII*, a book cover in its own colours and every preview (meta editor, cover fetch) always show the picture as it is. (0% = the cover as it is; 100% = the brightnesses move 2.5 times as far from the middle grey). (`CoverContrast=`) |
| Cover Brightness | 0% to 100% in steps of 5%, default **50%**. *Cover behind Disk* looks (music player): the brightnesses of the cover are spread over the whole range, so the dots shine as brightly as the plain disk's, and dark parts of the cover are lifted to at least this share of full brightness (0% = dark parts may go black, 100% = even black parts are clearly lit); these looks also show more detail (the cover is sharpened inside the dots). **Audio books** (BOOK COVER on the ANIMA/VIZ tab, the cover with *Book Gradient Wave* on): a brightness curve, 50% = the cover as it is, more = brighter (dark parts lifted), less = darker. The same value for both modes. (`CoverBrightness=`) |
| Cover Colors | 0% (default) to 100% in steps of 5%. How much of the cover's **own colours** shows through the gradient: in the *Cover behind Disk* looks (music player) and on the **book cover with the gradient wave** (audio books, BOOK COVER on the ANIMA/VIZ tab; also on the phone). 0% = the gradient colours only (the two disk colours of the Colors tab; between them the colour stays vivid instead of fading to a grey, the two ends are exactly the colours you chose; the music player's cover looks only), 50% = the gradient lies over the cover and its colours shine through, 100% = the cover in its own colours (the gradient is gone, the brightness, the dots and the wave's shape stay). With Sixel (Windows Terminal) these pictures use a fixed set of 240 colours with fine dithering. (`CoverColors=`) |
| Cover Gradient Saturation | 0% to 100% in steps of 5%, default **30%**. How vivid the **disk's gradient** is between its two colours (the Colors tab) in the cover looks of the music player (*Cover with Gradient*, the *Cover behind Disk* looks, *Cover ASCII with Gradient*). A plain blend of two colours fades to a grey in the middle (a purple to teal passes a dull blue-grey); this gives back the colour: 0% = the plain blend, 60% = most of it, 100% = as saturated as a straight line between the two colours. The two ends are always the colours you chose; only the colour of the dots changes, not the picture (its brightness, the pinholes, the contrast). Also a row in the VIDEO SETTINGS overlay and in the individual video settings (for one track). (`CoverGradientSaturation=`) |
| Cover Gradient Vividness | 0% (default) to 150% in steps of 5% (`CoverVividness=`, also for one track in the *Cover style overlay*). How vivid the dots of the disk and of the cover behind it are: the dots are lifted towards the full colours of the disk gradient (a flatter brightness curve) and the colours are pushed away from grey (most around 50%, not at all at 100%); from 100% to 150% the colours get a slight **glow** (a little lighter, not more saturated) and the dots behind a cover get brighter still, with an S curve so dark parts do not wash out. About 100% already gives the colours of the neon edge looks of the video and MilkDrop. 0% leaves the colours as they are. It makes the disk match the bright neon edge looks of the video and MilkDrop; the effect itself is not applied to the cover. |
| Disk Gradient Vividness | 0% (default) to 150% in steps of 5% (`DiskVividness=`, Settings → ANIMA/VIZ → DISK, under *Disk Speed*; its preview is the plain disk without a cover). The same as *Cover Gradient Vividness*, for the **plain disk** (the *Disk* look and a track without a cover): the colours of its gradient (the Colors tab) become fuller and brighter. 0% is the disk as before. |
| Osci Gradient Vivid. / Spectro. Gradient Vivid. / Bars Gradient Vividness / Vol. Bar Gradient Vivid. | `as disk` (default) or 0% to 150% in steps of 5% (`ScopeVividness=`, `SpectrogramVividness=`, `BarsVividness=`, `VolumeBarVividness=`; Settings → ANIMA/VIZ: OSCI/SPECTRO SETTINGS, SPECTRUM BARS, SEEK AND VOLUME). The same idea for the braille oscilloscope, the braille spectrogram, the spectrum bars and the volume bar (the picture versions are bright enough). *As disk* uses the value of *Disk Gradient Vividness*, so one setting changes them all; a value of its own makes just that element different. The idle cassette (no track loaded) follows *Disk Gradient Vividness*. The radio has *Sign gradient vividness* (`SignVividness=`, 0–150 %, default 0) for its ON / OFF AIR sign and *Bars Gradient Vividness* (`BarsVividness=`, 0–150 %, default 0) for its spectrum bars. |
| Waveform Vividness | 0% (default) to 150% in steps of 5% (`WaveformVividness=`; Settings → ANIMA/VIZ → PROGRESS WAVEFORM). How vivid the played and remaining colours of the progress waveform are; above 100% the colours also **glow**, and the waveform glows three times as much as the other gradients (at 150% its colours are almost halfway to white), so thin braille dots stand out. It is **separate** from the other vividness settings (the waveform has its own two colours, not the disk gradient), so it never follows *Disk Gradient Vividness*. |
| Cover Chromatic Aberration | `off` (default), `subtle`, `medium`, `strong` (`CoverChroma=`) | Red and blue of the cover are pushed apart towards the corners. It acts where the cover is shown in its own colours: Just Cover, Cover Colors above 0%, and the ASCII looks; the pure gradient looks have no colour channels to split. Per track in the individual video settings. |
| Cover Search | *Default*, *Folder First*, *Within File First*, *Image in Folder Only*, *Within File Only*. Where the cover is looked for, see below. (`CoverSearch=` `default` / `folder first` / `file first` / `folder only` / `file only`) |

**Switch the cover look with the keyboard:** on the main screen `CTRL+T` goes one look back and `CTRL+Z` one forward, in the order *plain disk* (Album Cover off) → *Just Cover* → *Cover with Gradient* → *Cover behind Disk* → *v2* → *Full Anima* → *Cover ASCII* → *Cover ASCII with Gradient* → back to the plain disk. In the audio book mode the same keys switch between the **default picture**, the **book cover with the gradient wave** and the **book cover in its own colours**. They only work while **Eliment Disk / Cover** is on; the choice is saved at once and the status line names it. Both keys can be changed in Settings → REFERENCE (*Cover Look Back* / *Cover Look Forward*). When the playing track or its album has **its own look** (meta editor → Cover Style, see above), the keys change that look and Settings stay as they are. On macOS and Linux `CTRL+Z` normally stops (suspends) a terminal program; Mousiki switches that off while it runs, so the key reaches it.

**MILKDROP** -- the MilkDrop visuals (see [MilkDrop visuals](#milkdrop-visuals)); the same values as the visuals overlay (`:`).

| Setting | Values | What it does |
|---|---|---|
| MilkDrop Frame Rate | 15, 20, 25, 30, 45, 60 | Default **30**: pictures a second. Every picture is drawn by the graphics card, or by the processor when there is none (see the costs below). At 45 / 60 the screen follows. (`MilkDropFrameRate=`) |
| MilkDrop Resolution | 320, 480, 640, 960, 1280 | Default **480**: the pictures are drawn at most this many pixels across (the height follows the place), then scaled to the place on the screen; also the widest picture sent to the terminal. More is sharper and costs more (on Sixel the big video overlay above all). (`MilkDropResolution=`) |
| MilkDrop Window Resolution | 320 .. 1920 | Default **1280**: the pixels across of the pictures the extra MilkDrop window shows (`;` / `\|`), 16:9. Set in `config.txt` (`MilkDropWindowResolution=`). |
| MilkDrop GPU | automatic, or a graphics card | Default **automatic**: what the system gives (on a laptop with two graphics cards usually the integrated one). **Linux:** every card with a render node is listed (e.g. *Intel (i915) renderD128*, *NVIDIA (nvidia) renderD129*); the visuals restart on the one you choose. The same row is in `:` from the main screen (not in the per-track menu). **Windows / macOS:** the system decides (Windows: Settings > System > Display > Graphics, give `mousiki.exe` *High performance* or *Power saving*); the row says so. (`MilkDropGpu=`, the render node such as `renderD129`; empty = automatic.) |
| Preset Duration | off, 10 … 300 s | Default **25 s**: how long a preset stays; *off*: no change by time (with Hard Cuts on a strong beat can still change it; Lock Preset stops both). (`MilkDropPresetDuration=`) |
| Auto MilkDrop | true, false | Default **false**: the field shows the visuals for every track; Auto Video is off meanwhile and comes back after. (`MilkDropAuto=`) |
| Shuffle All Presets | true, false | Default **true**: the next preset at random; false: in the order of the files. (`MilkDropShuffle=`) |
| Shuffle Folder | Favourites, Recommended, a folder of yours | Default **Favourites**: the folder that *Shuffle Favourites* (named after it) plays from. (`MilkDropShuffleFolder=`) |
| MilkDrop Brightness / Saturation / Contrast | 0 - 100 % | Defaults **50 / 100 / 0** (as drawn): the grade of the MilkDrop pictures, the same scale as the video's. (`MilkDropBrightness=`, `MilkDropSaturation=`, `MilkDropContrast=`) |
| MilkDrop Effect | off, a video effect | Default **off**: a video effect over the MilkDrop pictures, their own (the video's effect belongs to the track's video). (`MilkDropEffect=`) |
| Sixel Colours | adaptive, fixed | Default **adaptive**: the colours of a Sixel picture (and a Kitty picture at standard resolution) are taken from each picture (smooth gradients); fixed = the fixed palette of the videos. (`MilkDropSixelColors=`) |
| Shuffle Favourites | true, false | Default **false**: true plays only the favourite presets (added with `a` in the preset overlay of `:`, kept in `milkdrop_favourites.txt`); without favourites all presets. (`MilkDropShuffleFavourites=`) |
| Default Preset | a preset | Default **none** (the first preset the pack gives): the preset the visuals start with. ENTER (or `→`) opens the preset overlay to choose it, `d` clears it. A track's own preset (individual MilkDrop settings) wins. (`MilkDropDefaultPreset=`) |
| Preset Overlay | | ENTER opens the preset overlay, as in `:`; ENTER on a preset there makes it the Default Preset. |
| Random Preset | | ENTER (or LEFT / RIGHT) shows a random preset now, as in `:` (only while the visuals run). |
| Mesh Detail | low, normal, high, very high | Default **normal** (32 x 24): the grid the presets warp the picture with (low 16 x 12, high 64 x 48, very high 96 x 72). Finer = smoother warps, more work for the graphics card; low helps a weak card or battery mode. The visuals restart. (`MilkDropMeshDetail=` 0 … 3.) |
| Aspect Correction | true, false | Default **true**: the picture keeps the shape of **Aspect Ratio** and is never cropped; a place of another shape (a big terminal, the big video overlay) gets bars, so a preset is not cut off at the top and bottom (a preset's scene is scaled to the picture's width, so a very wide picture shows only a band of it). false: the picture fills the whole place (wide places cut the preset). Also tells projectM to keep round shapes round. (`MilkDropAspectCorrection=`) |
| Aspect Ratio | auto, 1:1, 5:4, 4:3, 3:2, 16:10, 16:9, 2:1, 21:9 | Default **auto**: the place's own shape, but no wider than 16:9 (a wider place gets bars at the sides). The others are exactly that shape, centred with bars where the place is wider or taller. Also the shape of the **extra MilkDrop window** (it takes the shape when it opens or the ratio changes; with Aspect Correction off it is 16:9). Needs Aspect Correction on; off fills the whole place. (`MilkDropAspectRatio=`) |
| Duration Variance | off, 2 … 30 s | Default **off**: how far the time of a preset (*Preset Duration*) may stray at random, so the changes do not come like clockwork. (`MilkDropDurationVariance=` 0 … 30.) |
| Hard Cut Interval | 3 … 120 s | Default **20 s**: the shortest time between two hard cuts (with *Hard Cuts* on); a lower value lets strong beats cut more often. (`MilkDropHardCutInterval=`) |
| Clean Start | true, false | Default **false**: a preset starts from a blank picture, not from what the one before left (looks sharper, loses the blend of the remains). (`MilkDropCleanStart=`) |
| Hard Cut Sensitivity | 0.5 … 6.0 | Default **2.0**: how strong a beat must be to cut to the next preset at once (lower = more cuts). Only matters with *Hard Cuts* on. (`MilkDropHardCutSensitivity=` 5 … 60 tenths.) *This replaces the old Beat Sensitivity, which projectM stores but never uses.* |
| MilkDrop Dither Pattern | auto and the patterns of Video Dither Pattern | Default **auto**. The dither of the MilkDrop pictures, **separate** from *Video Dither Pattern* (that one used to be taken over by MilkDrop). *Video Base Layer* and *Video Effect Contrast* still apply to MilkDrop. (`MilkDropDither=`) |
| Use Effect | true, false | Default **true**: false switches the effect over the MilkDrop pictures off without losing the choice under *MilkDrop Effect*. (`MilkDropEffectOn=`) |
| Hard Cuts | true, false | Default **true**: a strong beat may change the preset at once (not while the preset is locked). (`MilkDropHardCuts=`) |
| Preset Transition | cut, 1 … 10 s | Default **3 s**: the blend from one preset into the next. (`MilkDropTransition=`) |
| Show Preset Name | true, false | Default **true**: the preset's name in a small box over the picture for 3 seconds after it changed. (`MilkDropShowName=`) |

**CHLADNI** -- the Chladni figures (see [Chladni figures](#chladni-figures)); the same values as the options overlay (`>`). **The image and the braille style keep their own values** for *Grains*, *Line Width*, *Glow*, *Afterglow*, *Colors*, *Frame Rate*, *Dot Threshold*, *Use Effect*, *Effect* and *Dither Pattern*: the rows show the values of the style that is set in *Chladni Style*, and changing the style shows the other set (the dot grid of braille is coarse, so its defaults are fewer grains, thinner lines, less glow and a higher dot threshold: 25000 grains, 25 %, 10 %, 25 %, threshold 40 %). In `config.txt` the plain keys (`ChladniGrains=` ...) belong to the image style, the same keys with *Braille* in front (`ChladniBrailleGrains=`, `ChladniBrailleLineWidth=`, `ChladniBrailleGlow=`, `ChladniBrailleAfterglow=`, `ChladniBrailleColors=`, `ChladniBrailleFrameRate=`, `ChladniBrailleDotThreshold=`, `ChladniBrailleEffect=`, `ChladniBrailleEffectOn=`, `ChladniBrailleDither=`) to the braille style. In the braille style only the sand that has piled up lights its dots, the nodal lines are one dot thin and stay the brightest part, and the sand lies dimmer beside them.

| Setting | Values | What it does |
|---|---|---|
| Chladni Style | image, braille | Default **image** (Kitty graphics / Sixel; braille where the terminal has neither). (`ChladniStyle=`) |
| Chladni Shapes | classic, shifting | Default **shifting**: like a real plate, the figure changes its whole shape (crosses, diamonds, rings, stars, grids) as the music plays: the mix of each mode's two standing waves wanders with the loudness, and a glide of the pitch turns it. *classic* keeps the one pattern of the closed form, the cross-like figures. (`ChladniShapes=`) |
| Grains | 5000 … 200000 in steps of 5000 | Default **60000**: the number of sand grains (sand figures only). (`ChladniGrains=`) |
| Voices | 1 … 8 | Default **4**: how many of the music's strongest pitches drive the plate at once. More voices = the figure is a blend of more vibration modes (busier, richer music shows it most); 1 = one pure figure for the loudest pitch. (`ChladniVoices=`) |
| Morph Speed | 0 … 100 % | Default **50 %**: how quickly the figure follows the music and how fast the *shifting* shapes change (0 % = slow and calm, about 1/8 of the default speed; 100 % = about 8 times as fast). (`ChladniMorphSpeed=`) |
| Agitation | 0 … 100 % | Default **50 %**: how much the loudness shakes the sand (grains jump off the lines on loud parts; 0 % = they stay put) and thickens the lines. (`ChladniAgitation=`) |
| Line Width | 10 … 100 % | Default **40 %**: the width of the nodal lines / how tightly the sand lies on them. (`ChladniLineWidth=`) |
| Glow | 0 … 100 % | Default **60 %**: the bloom around the figure. (`ChladniGlow=`) |
| Afterglow | 0 … 95 % | Default **30 %**: a grain leaves a short trail. (`ChladniAfterglow=`) |
| Min Frequency / Max Frequency | 20 … 2000 Hz / 500 … 12000 Hz | Defaults **55 Hz / 3520 Hz**: the pitches that map to the simplest / the finest figure. (`ChladniMinFreq=`, `ChladniMaxFreq=`) |
| Complexity | 6 … 24 | Default **16**: the highest mode number, about the number of lines across the finest figure. Low values give a few wide curves. (`ChladniComplexity=`) |
| Layout | one plate, fill | Default **one plate** (a square plate in the middle); *fill*: the plate repeats, mirrored, over the whole picture. (`ChladniLayout=`) |
| Colors | gradient, the oscilloscope's palettes | Default **gradient**: the VIZ gradient laid over the picture from left to right. (`ChladniColors=`) |
| Frame Rate | 30, 45, 60, 90, 120, 165 | Default **30**: the screen refresh rate while the figures are shown. (`ChladniFrameRate=`) |
| Dot Threshold | 1 … 100 % | Default **28 %**: braille style, the brightness a dot needs to light. (`ChladniDotThreshold=`) |
| Use Effect / Effect | true, false / a video effect | Defaults **true / off**: a video effect over the figures (the effects of the video and MilkDrop). (`ChladniEffectOn=`, `ChladniEffect=`) |
| Chladni Dither Pattern | auto and the patterns of Video Dither Pattern | Default **auto** (each look's own). (`ChladniDither=`) |
| Chladni Window Resolution | 480, 640, 800, 1024, 1280 | Default **800** (800 x 600): the pixels across of the pictures of the extra Chladni window (`CTRL+W`), 4:3; the window scales them to its own size. The sand is soft, so less looks almost the same and costs much less: the pictures are drawn on a thread of their own (the screen and the keys never wait for them), and 640 needs about two thirds of the work of 1024. (`ChladniWindowResolution=`) |

The preset folders are set in **Settings → PATHS → MILKDROP PRESET PATH** (the last section): **Preset Path 1** is the regular folder (`MilkDropPresets=`; it shows the folder in effect, emptied = the usual places, see below), and **+ new path** adds as many further folders as you like (`MilkDropExtraPresets=`, one line per folder, like the local music paths; emptying a line removes it). The presets of all folders join one list of the visuals (the visuals restart when a path changes); the preset overlay shows every further folder at its top level, marked *(extra path)*, and its search covers them all. The radio and the audio book use the same folders.

**Lock Preset** is kept: switching it on in `:` (or Settings → MILKDROP → Lock Preset; `MilkDropLockPreset=`) stays on the next time Mousiki starts. The radio keeps its own (`radio_config.txt`).

**The Recommended folder.** At the top of the preset overlay, under *Favourites*, a **Recommended** folder lists a hand-picked set that ships with Mousiki. It is only a list: `recommended.txt` beside the preset folder (`milkdrop/recommended.txt` next to the program), one preset a line, either its path inside the collection (`Fractal/some preset.milk`) or just its file name (case and extension may be left out). Mousiki looks every line up in the presets that are installed (all preset folders), so it fits any copy of the collection; a line that fits nothing is skipped, and the folder is missing when nothing fits. Your own picks go into `milkdrop_recommended.txt` in the config folder, in the same format; both lists are shown together. For the maintainer: mark favourites with `a`, then `python3 tools/make_recommended.py --presets <preset folder>` writes `milkdrop_recommended.txt` from `milkdrop_favourites.txt` (Linux `~/.config/mousiki`, Windows `%APPDATA%\\mousiki`); commit it next to `README.md`, and the install scripts (`tools/milkdrop-unix.sh`, `tools/milkdrop-windows.ps1`, so also the installers and `setup`) put it beside the presets.

**Which rows change what.** In **Settings** and in `:` (from the main screen or from the big video overlay -- it is the same menu) the rows change the general values while the playing track has no individual settings; with individual settings they change **temporarily** (see the visuals overlay above) and mark a value that is the default one `(default)`. `d` or `DEL` on a row sets the temporary change back to the track's own value. The rows that are for the whole program (Frame Rate, Resolution, GPU, Sixel Colours, Hard Cut Interval, Duration Variance, Mesh Detail, Aspect Correction, Clean Start) are marked *(all tracks)* and always change the general setting. In the preset overlay `f` goes straight to the Favourites folder.

**SPHERE**

| Setting | Values | What it does |
|---|---|---|
| Pause Sphere | true, false | Default **false**: the sphere goes on turning while the track is paused, at the full frame rate (*Reduce Motion When Paused* leaves a turning sphere alone). **true**: the sphere **stops while the track is paused** and turns on with the music; the screen then stands still and *Reduce Motion When Paused* lowers the frame rate as for any still screen. Also in the audio book player (below *Book Cover*). (`PauseSphere=`) |

**SEEK AND VOLUME**

| Setting | Values | What it does |
|---|---|---|
| Dummy Buttons | Shows or hides the three decorative buttons next to the progress bar. (The Settings preview of the buttons fades from the top border colour to the bottom one like the frame on the main screen, with *Border Gradient* smooth.) |
| Volume Indicator | What the **VOLUME** bar is drawn with (`VOLUME:[#####---] 85%`; the braille looks have no brackets, so their bar is two cells longer; at 100 % only the number moves one column to the right): `#`, `⠶`, `⣿`, `⡾⣽` or the **disk** look (shown as two moving braille blocks). The first three repeat one character; `⡾⣽` is a fixed, not repeating row of braille characters, so 100% reads `[⣾⣳⢯⡿⣷⣟⡾⣽⢯⣟⡾⣟⡾⣽⢯⣟⡾⣽⣳⣻]`. The **disk** look follows the braille effect of the disk animation: the bar is a strip of solid dots that is turned around a centre two cells in from the left, so close to that centre all dots are there and further out (also towards the left end) dots come and go as the disk turns (it stands still while the disk does). Right of the look sits **gradient / no gradient**: with *gradient* the filled part takes the colours of the VIZ gradient from left to right, like the oscilloscope (`VolumeGradient=`). `←` / `→` switch between the two values of the row, `ENTER` changes the one that is lit. The Colors tab previews follow the look but never show the gradient; the empty rest of the bar (`-`) stays as it is. Default: the **disk** look, in all three modes. Also set in the radio (**Volume indicator** on its GENERAL tab). (`VolumeIndicator=`) |

**Seek indicator.** When you seek within a track with the arrow keys (5 seconds per press), the `<<<` or `>>>` label turns the colour of **BORDER_COLOR BOTTOM** (Settings → COLORS) for about 0.7 seconds, so you can see which way you went. Seeks from a phone or the remote app do not light it up. The same works in the audio book mode; the radio's `<<<` and `>>>` change stations, so they do not light up.

**SPECTRUM BARS** -- the bars under the meta data.

<img alt="The Hi-Fi spectrum bars under the meta data (stereo braille analyzer, style Hi-Fi, height low)" src="images/Spectrum_bars_hifi.jpg" width="510" />

`SHIFT+b` opens the **spectrum bars overlay** under the upper pane: the bars stay visible while you change the values, and the overlay scrolls (scroll bar in its right border) when the terminal is low.

<img alt="The spectrum bars overlay (SHIFT+b) opened under the upper pane" src="images/Spectrum_bars_overlay.jpg" width="510" />

| Setting | Values | What it does |
|---|---|---|
| On/Off | Shows or hides the **spectrum bars below the meta data** (the live frequency bars; before: *Visualizer*). With it off the meta data get the two rows. Their motion is set on ANIMA/VIZ → SPECTRUM BARS. (`Visualizer=`) |
| Bars Style | Classic / Hi-Fi | **Classic** is the bar display described above (mono, two text rows, mirrored with the bass in the middle). **Hi-Fi** is a Winamp-like analyzer drawn in braille dots without gaps between the bars: a **stereo** spectrum (left channel on the left, right on the right, bass in the middle, one empty dot column between the two channels), one column of dots per frequency step, 2–4 text rows high (it takes the room the window has), redrawn at the frame rate of the program (*Frame Rate* in the oscilloscope settings), so it moves much livelier. Fluidity, Degradation and Viscosity apply to it too. Default Hi-Fi. (`VisualizerStyle=`) |
| Hi-Fi Resolution | Fine / Rough | Only shown with *Bars Style* = Hi-Fi. **Fine**: every dot column is its own frequency step. **Rough**: two dot columns (one cell) share a step. Default Fine. (`HifiResolution=`) |
| Hi-Fi Channels | Stereo / Mono | Only shown with Hi-Fi. **Stereo**: left and right channel separately. **Mono**: both channels mixed (only for this display; the sound is not changed). Default Stereo. (`HifiChannels=`) |
| Hi-Fi Height | Full / Medium / Low / Very low | Only shown with Hi-Fi. How high the bars reach: **Full** is the plain level scale, **Medium**, **Low** and **Very low** bend the curve more and more, so that the middle levels stay low while the peaks still reach the top and everything stays visible. Default Low. (`HifiScale=`) |
| Hi-Fi Adapt Height | Off / On | Only shown with Hi-Fi. **On**: the height adapts to the song. The program watches the mean level over a few seconds; dense, heavily compressed music that fills the whole frequency range is bent down more (so the bars do not stand at the top everywhere), sparse music is left as it is. Works on top of *Hi-Fi Height*. Default On. (`HifiAdapt=`) |
| Hi-Fi Frequency Scale | Linear / Logarithmic / Mel / Bark / Erb | Only shown with Hi-Fi. How the frequencies are spread over the bars, with the same scales as the spectrogram options. Default Mel. (`HifiFrequencyScale=`) |
| Hi-Fi Gain (dB) | -20 … 20 | Only shown with Hi-Fi. Moves all levels up or down. Default -2. (`HifiGain=`) |
| Hi-Fi Range (dB) | 40 … 100 | Only shown with Hi-Fi. The range from the bottom to the top of the bars: a small range is steeper, a large one flatter. The top stays where it is. Default 68. (`HifiRange=`) |
| Hi-Fi Channel Gap | Add / Remove | Only shown with Hi-Fi and stereo. **Add**: one empty dot column between the left and the right channel. **Remove**: the channels touch. Default Add. (`HifiSplit=`) |
| Hi-Fi Color | Gradient / Corresponding | Only shown with Hi-Fi. **Gradient**: the bar colours from left to right as set in the colour options (default). **Corresponding**: the colours of the spectrogram waterfall (its colour scheme), by level: every cell takes the colour of the level at its highest lit dot (a step per dot line, as far as one braille cell can hold one colour), and the colours follow *Hi-Fi Height* -- a lower height does not leave the top colours unused, because the colour belongs to the level the dot stands for. Default Gradient. (`HifiColor=`) |
| Bars Behavior | Lively / Default / Smooth / Slow | A **preset** for the three motion rows below, so you do not have to tune them one by one. **Lively**: snappy rise, quick fall, bars independent of each other (fluidity 2, degradation 9, viscosity 1). **Default**: what the bars always did (10 / 8 / 3). **Smooth**: soft rise, slower fall, neighbours blended (10 / 4 / 6). **Slow**: floaty and wobbly (10 / 2 / 8). The row shows **custom** when the three values below match no preset (after you changed one of them); `LEFT`/`RIGHT` then pick the next preset. **Classic and Hi-Fi keep their own values**: the three motion rows (and with them this preset) always belong to the *Bars Style* in use, so each style can have its own look; switching the style brings its values back. (The `config.txt` keys of Classic are `VisualizerFluidity=`, `VisualizerDegradationSpeed=`, `VisualizerViscosity=`; Hi-Fi has `HifiFluidity=`, `HifiDegradationSpeed=`, `HifiViscosity=`.) |
| Bars Fluidity | 1–10 | How the spectrum bars **rise**. It affects only the rising motion. Default `10`. |
| Bars Degradation | 1–10 | How quickly bars **fall**. `1` is a slow, VU-meter-like fade, `10` a near-instant cutoff. Default `8`. |
| Bars Viscosity | 1–10 | How strongly the bar motion is damped and smoothed between neighbouring bars. Default `3`. |

**PROGRESS WAVEFORM** -- the braille waveform in the progress bar.

| Setting | Values | What it does |
|---|---|---|
| On/Off | Shows or hides the braille **waveform inside the progress bar** (the whole track as a wave). With it off, a plain `[####----]` bar is drawn instead. (`ElimentWaveForm=`) |
| Waveform Style | raw, smooth | Waveform drawing style of the progress bar. Same as the `w` key. |


**OSCI/SPECTRO SETTINGS**

| Setting | Values | What it does |
|---|---|---|
| Modes Share Settings | true, false | Default **false**. **true**: the radio uses the player's oscilloscope and spectrogram settings (the `SHIFT+i` / `SHIFT+o` screens) instead of its own, so both modes look the same. The radio's own values are **not lost**: they are kept as a backup in `radio_config.txt` (lines starting with `## own `) and come back unchanged when you turn the switch off. While it is on, the radio's visual settings are shown but changes there change the player's values. Stored as `ShareProfiles=` in the player's `config.txt`; the row exists in both modes' Settings. The colours and themes are **never** shared by this switch. |
| Keep Spectrogram History | true, false | Default **true** (`SpectroHistory=`; music player and audio book). **true**: while a track plays the spectrogram's analysis keeps running even when no spectrogram is on screen (a menu or another view over it, the lyrics instead of it, a pause), so the picture is complete the moment you open it. It costs memory: about **11 MB** at 44.1 kHz with the default 30 s *Time span* (about 17 MB at 96 kHz, 29 MB at 192 kHz, 16 MB with 60 s, 7 MB with 5 s), and it does a little work for every 1024th of a page of audio. **false**: the analysis runs only while a spectrogram is on screen and for **ten seconds** after (a short look at a menu leaves no gap); then it stops and its memory goes back to the system. A spectrogram opened later starts empty and fills as the music goes on (a sweep needs its time span to fill, a scroll shows the newest part at the right). The Settings preview of the spectrogram, the creator's preview and the radio give their memory back the same way ten seconds after they were last shown. Without a track nothing is analysed and nothing is kept in either case. |


#### Gradient vividness at a glance

*Vividness* makes the gradient colours fuller and brighter, like the neon edge looks of the video and MilkDrop. Up to 100 % the colours get fuller and brighter, strongest around 50 %; above 100 % only a little glow is added (up to 150 %). Where it applies depends on the element:

| Element | Setting (`config.txt`) | Values | Default | Where |
|---|---|---|---|---|
| Plain disk (no cover), idle cassette | *Disk Gradient Vividness* (`DiskVividness=`) | 0 – 150 % | 0 % | ANIMA/VIZ → DISK (under *Disk Speed*) |
| Disk and the cover behind it | *Cover Gradient Vividness* (`CoverVividness=`) | `as disk`, 0 – 150 % | `as disk` | ANIMA/VIZ → DISK / COVER OPTIONS; per track in the Cover style overlay |
| Braille oscilloscope | *Osci Gradient Vivid.* (`ScopeVividness=`) | `as disk`, 0 – 150 % | `as disk` | ANIMA/VIZ → OSCI/SPECTRO SETTINGS |
| Braille spectrogram | *Spectro. Gradient Vivid.* (`SpectrogramVividness=`) | `as disk`, 0 – 150 % | `as disk` | ANIMA/VIZ → OSCI/SPECTRO SETTINGS |
| Spectrum bars | *Bars Gradient Vividness* (`BarsVividness=`) | `as disk`, 0 – 150 % | `as disk` | ANIMA/VIZ → SPECTRUM BARS |
| Volume bar | *Vol. Bar Gradient Vivid.* (`VolumeBarVividness=`) | `as disk`, 0 – 150 % | `as disk` | ANIMA/VIZ → SEEK AND VOLUME |
| Progress waveform | *Waveform Vividness* (`WaveformVividness=`) | 0 – 150 % | 0 % | ANIMA/VIZ → PROGRESS WAVEFORM (its own value: it mixes other colours) |
| Video gradient looks | *Video Gradient Vividness* (`VideoGradientVividness=`) | 0 – 100 % | 0 % | ANIMA/VIZ → VIDEO; VIDEO SETTINGS overlay; per track |
| Radio ON / OFF AIR sign | *Sign gradient vividness* (`SignVividness=`) | 0 – 150 % | 0 % | the radio's ANIMA/VIZ → ON AIR SIGN |
| Radio spectrum bars | *Bars Gradient Vividness* (`BarsVividness=`) | 0 – 150 % | 0 % | the radio's ANIMA/VIZ → SPECTRUM BARS |
| Radio oscilloscope / spectrogram | *Osci Gradient Vivid.* (`ScopeVividness=`), *Spectro. Gradient Vivid.* (`SpectrogramVividness=`) | 0 – 150 % | 0 % | the radio's ANIMA/VIZ → OSCI/SPECTRO SETTINGS |

`as disk` follows *Disk Gradient Vividness*, so one value changes the disk, the cover, the oscilloscope, the spectrogram, the bars and the volume bar together; a value of its own makes just that element different. The picture versions of the oscilloscope and spectrogram are bright enough and are not changed. The radio has no disk, so its two values stand alone. MilkDrop has its own neon edge looks and no vividness setting.

### Tab 4: PATHS

<img alt="Settings, Paths tab" src="images/Settings_PATHS.jpg" width="510" />

*The PATHS tab: the folders Mousiki reads music from, downloads to, and keeps playlists and the history in.*

Seven sections, each under its header in the header colour. Move onto a row and press `ENTER` to edit it. The tab scrolls with the cursor (a scrollbar like the help wizard's marks where you are), so a short terminal is fine.

| Section | Rows | What it does |
|---|---|---|
| LOCAL PATH | `Local Path 1`, `2`, … plus `+ new path` | The folders scanned for music (one `LocalMusicPath=` line each in `config.txt`). `ENTER` edits one. `+ new path` (`ENTER`) adds an empty line and opens it for typing. Committing a change **rescans the library immediately**. |
| DOWNLOAD PATH | one row | Where `y` (Save stream) puts downloaded tracks. Until you set one it shows the default cache folder (`~/.cache/mousiki`). It is added to the scanned folders automatically, so you do not repeat it as a local path. The radio uses the same folder by default. |
| AUDIO BOOK PATH | one row | The **one** folder of the audio book mode (chapter 12): every folder in it that directly holds audio files is one book, a single long file works too. Under the path a note says that a `.cue` file beside each book records where you last stopped listening. Empty = no audio books. Changing it rescans the books, and the music player's library no longer lists the files in this folder, in no list, search or folder filter. **The book folder may lie inside a music folder** (e.g. `Music` as the local path and `Music/Books` as the audio book path): the books stay out of the player. **The very same folder is a conflict**: the settings refuse it with a message (in the PATHS tab of every mode, in either direction, also for the download folder); pick a folder around it or beside it. A music folder that lies inside the book folder keeps its own files. It is the **last row** of the PATHS tab. The row is on the PATHS tab of **every** mode (the radio's settings list it too and keep it in the player's `config.txt`). (`AudioBookPath=`) |
| PLAYLIST PATH | one row | The **one** folder playlists are loaded from, saved to and deleted in. If none is set, the first local path plus `/playlists` is used; if that local folder does not exist on this computer (a path copied from another machine, a drive that is not plugged in), the `playlists` folder inside the cache folder (`~/.cache/mousiki`) is used instead, so saving a playlist always works. As soon as the playlist folder is there again (or set), the playlists saved in the cache folder meanwhile are **copied** to it (only the ones missing there, nothing is overwritten or removed; the status line says how many). Under the path a note says that changing it copies the existing playlists to the new folder. |
| CONVERSION EXPORT PATH | one row | The **one** folder the file conversion overlay (`SHIFT+c`) writes its converted files to. Empty = the `conversion-export` folder inside the download folder (the row shows the folder in effect). Changing it only affects the next conversion. (`ConversionExportPath=`) |
| PLAYLIST EXPORT PATH | one row | The **one** folder `e` on the playlist editor's Saved Playlists tab exports M3U8 / M3U files to (see [Exporting a playlist](#exporting-a-playlist-m3u8--m3u)). Empty = the `export` folder inside the playlist folder (shown as the default). Nothing is copied or moved when it changes. |
| PLAYLIST IMPORT PATH | one row | The **one** folder `i` on the playlist editor's Saved Playlists tab reads M3U8 / M3U files from. Empty = the `import` folder inside the playlist folder (shown as the default, created when needed). The files there stay untouched: the lists are **copied** and land in the `imported_lists` folder of the playlist folder. Nothing is copied or moved when it changes. |
| HISTORY PATH | one row | The **one** folder that holds the listening history (`history.json`). Under the path a note says that an existing `history.json` in the new folder is used, otherwise the current one is copied there. |

**Shared download archive.** Every YouTube track Mousiki downloads is also written as `youtube <video id>` to `<download folder>/history/downloaded_history.txt`, the file format of yt-dlp's `--download-archive`. Use the same file for downloads you make in a terminal, e.g. `yt-dlp -x -P <download folder> --download-archive <download folder>/history/downloaded_history.txt <playlist-url>`: yt-dlp then skips what Mousiki already fetched and Mousiki's downloads are known to the next terminal run. Changing DOWNLOAD PATH copies this file to the new folder's `history/` (the old one stays; an existing one in the new folder is kept). Mousiki only appends to the file and never skips a download because of it. An existing `downloaded_history.txt` lying directly in the download folder is moved into `history/` the first time Mousiki records a download. Do not put `--download-archive` into yt-dlp's own config file: Mousiki's yt-dlp would then refuse to fetch a song whose file you deleted.

(In the audio book player the PATHS tab leaves out the three playlist folders.)

DOWNLOAD PATH, AUDIO BOOK PATH, PLAYLIST PATH, PLAYLIST EXPORT PATH, PLAYLIST IMPORT PATH, CONVERSION EXPORT PATH and HISTORY PATH are single paths and therefore have no `+ new path` line. MILKDROP PRESET PATH (the last section: the regular folder first, then any number of folders added with `+ new path`) is a list like LOCAL PATH. Paths accept `~` and `%USERPROFILE%` shortcuts, and both slash directions on Windows. Emptying a path line and pressing `ENTER` removes that path (for the single paths: resets it to the default). Changed folders only take effect for good when you save with `s`; with `ESC` or `q` they are put back.

### Tab 5: REFERENCE

<img alt="Settings, Reference tab" src="images/Settings_REFERENCE_TAB.jpg" width="510" />

*The REFERENCE tab: the rebindable hotkeys (scroll for the rest).*

The longest tab. It scrolls as one list and has two parts: the hotkeys, then the font map.

**Hotkeys** (editable). A note at the top says that keys not listed here are fixed and points to the cheat sheet (`?`), and the rebindable commands (including *Next Mode* / *Previous Mode* under SYSTEM and *Karaoke Lyrics Bigger / Smaller* under VIZ, LYRICS & KARAOKE) are listed under the headers PLAYBACK, NAVIGATION & VIEW, VIZ, LYRICS & KARAOKE (the cheat sheet calls this group LYRICS & KARAOKE), VISUALIZATIONS, SEARCH, QUEUE, PLAYLISTS, META EDITOR, HISTORY, EQUALIZER, DOWNLOADS, LIBRARY and SYSTEM. Each row shows a label and the key currently bound to it.

- Press `ENTER` on a row, type the new key, and press `ENTER` again.
- A key is written as the character itself (`n`, `T`, `#`, `+`; a capital letter means `SHIFT` + the letter) or as a name: `ENTER`, `TAB`, `SPACE`, `BACKSPACE`, `ARROW_KEY_UP`, `ARROW_KEY_DOWN`, `ARROW_KEY_LEFT`, `ARROW_KEY_RIGHT` (any case is accepted; `UP`, `DOWN`, `LEFT`, `RIGHT` work as well).
- A combination cannot be typed as a character. **Press it while the field is being edited** and its name is entered. These are the combinations that can be bound: `ALT+L`, `ALT+C`, `ALT+V`, `ALT+G`, `ALT+W` (`ALT` is `OPTION` on a Mac), `CTRL+A`, `CTRL+E`, `CTRL+G`, `CTRL+L`, `CTRL+T`, `CTRL+W`, `CTRL+Z`, `CTRL+SHIFT+U` and `CTRL+SHIFT+Z`, plus the `°` key. Other `CTRL` / `ALT` combinations cannot be bound. In `config.txt` they are written by name, e.g. `HKeyReadLyrics="CTRL+L"`. (On a Mac, `SHIFT+j` and `SHIFT+q` are the defaults for the two commands that use `ALT+L` and `ALT+C` elsewhere.)
- An empty field **unbinds** the command (it then shows `-` in the cheat sheet and legends). `DEL` on a row restores its default.
- Something that is not a key (`foo`) is refused with `NOT A KEY -- …`; `*` (switches to the radio) and `ESC` (back to the home view) are reserved and refused.
- If the key is **already used by another action**, the change is refused with `KEY "x" ALREADY USED BY "<command>" -- try another key`, and you can type another one.
- The help wizard's key (`SHIFT+w`) is listed under SYSTEM and can be rebound like the others.
- Since this version the tab also lists **Rescan Library** (`SHIFT+r`), **Spectrum Bars Options** (`SHIFT+b`), **Set Bookmark (Audio Book)** (`SHIFT+b` in the audio book mode), **Lyrics Timing Overlay**, **Read Lyrics Overlay**, **Undo Clear Queue** and **Save Queue As Playlist**. They used to be fixed keys.
- Only `/` (opens the search) is a key. The prefixes typed *inside* the search box (`y:` `sc:` `b:` `p:` `f:` `r:` `a:`) are fixed and are no longer listed here; the cheat sheet describes them.

**What stays fixed, and why.** These are not listed on the tab because rebinding them would break something. In general, making every key rebindable would atm mean to change a loooot of if statements etc., so I have not taken this into account so far. I am more interested on community feedback on what would be a key that makes sense to make it rebindable and what default bindings would make more sense than the current... Other key bindings that are reserved are just too conventional, such as CTRL+x to cut marked text, apart of meaning too much work to rewrite the current code...

| Fixed key | Reason |
|---|---|
| `ESC`, `ENTER`, `TAB`, the arrow keys in menus | They mean the same in every overlay; `ESC` is the way out of anything. (The main screen's *Play*, *Switch Cards*, *Navigate Up / Down* and *Seek* are rebindable.) |
| The mode keys and the karaoke size keys | Rebindable now (*Next Mode*, *Previous Mode*, *Karaoke Lyrics Bigger / Smaller* in the REFERENCE tab; default `*` / `_`, i.e. `SHIFT and +` / `SHIFT and -`, on a German keyboard; `'` / `;` on an English (US / UK) one, chosen when `config.txt` is first made - an older file keeps the keys it has). The radio reads the two mode keys from the same `config.txt`, so they are the same in all modes; a key you give them also works there, so pick one the radio does not use itself (it uses `[` `]` `{` `}`, for example). |
| `Y` / `N` in prompts, `CTRL+s`, `CTRL+SHIFT+x` | Confirmation keys must not collide with typed text or a rebound command. |
| Keys inside an overlay (playlist and meta editors, Read Lyrics `t` / `SHIFT+t` / `d` / `e`, conversion, history, equalizer, normalization, oscilloscope and spectrogram overlays, sleep timer, big folder / list / queue overlays, the windows' own `F` / `F11` / `T`) | They only exist while that overlay is open, are shown in its own legend, and share letters with the main screen on purpose. |
| Text editing: `SHIFT+←→`, `CTRL+C/X/V`, `HOME` / `END`, `DEL` | Terminal conventions for any text field. |
| `SHIFT+↑↓` (pages in the big overlays), `CTRL+p` (play in the folder / conversion overlay) | Modifier combinations that only mean something inside those overlays. |

**FONT / CHARACTER MAP** (read-only). Shows the `A = A, a` table from `config.txt`, which lets you re-font the interface with fancy Unicode letters without changing the terminal font. It cannot be edited here. Edit the `font_en={ … }` block in `config.txt` while the app is closed.

### Tab 6: ABOUT APP

The credits and versions of the original app and of this port, centred on the tab (each line, and the block in the vertical middle, two rows higher than the exact centre); `↑` / `↓` scroll it only when the window is too short to show all of it. The text is built into the program (not part of `config.txt`) and always shows the running version. An old `ClassTextAboutApp= { … };` block in an existing `config.txt` is ignored and disappears with the next save.

<img alt="ABOUT APP tab" src="images/Settings_ABOUT_APP_TAB.jpg" width="510" />

*The ABOUT APP tab.*

### Settings that exist (only) in `config.txt`

| Key in `config.txt` | What it does |
|---|---|
| `ConsoleVerbosity` | `basic` logs every command the app runs and its raw output. `verbose` adds internal and OS-level events. |
| `AutoSave` | Resumes the exact song, position, queue and play mode at the next launch. |
| `AutoSaveIndicator`, `AutoSaveChr`, `AutoSaveIndicatorType`, `AutoSaveC1`, `AutoSaveC2` | The small autosave indicator: whether it shows, its character, `blink` or `color` style, and the two pulse colours. |
| `SidPlayLength` | How many seconds of a C64 SID tune are rendered and played (10 – 1800, default 180). SID tunes have no end of their own. |
| `WizardSeen` | Whether the [help wizard](#the-help-wizard-shiftw) (`SHIFT+w`) has already opened itself once (default `false`, set to `true` the first time it is closed). `false` makes it greet you again on the next start. The radio has the same line in `radio_config.txt`. |
| `AutoSaveDelayInSec` | How often the session snapshot is saved (default 30 seconds). |
| `UpperLeftCorner`, `UpperRightCorner`, `BottomLeftCorner`, `LowerRightCorner`, `Vertical`, `Horizontal`, `Separator`, `ListSeparator` | The characters used to draw frames and the list column separator. |

---

## 11. Radio mode

Besides the music and audio book player, Mousiki contains an **online radio**. It is tuned like an old radio set: a frequency band with a needle, an **ON AIR** sign while a station is live, 16 quick-tune presets and a search for stations all over the world. The radio lives in the same program but has its **own audio path, its own settings (`radio_config.txt`) and its own files**; nothing is shared with the player's `config.txt`.

Chapters 1 to 10 describe the music (-video) player. **This chapter only describes what is different in the radio.** Everything the two modes have in common (equalizer, oscilloscope, loudness normalization, sleep timer, text fields, the settings screen and so on) is explained once in the chapters above, and the section [What the radio shares with the player](#what-the-radio-shares-with-the-player) lists the few places where the radio behaves differently.

Requirements: `ffmpeg` (decodes the streams, also needed by the player), `curl` for the Radio Browser search, and a terminal of at least **100 x 28** characters (the default window is 120 x 32).

### Switching between player and radio

Press the next-mode key to switch to the next mode (the previous-mode key: the previous one), in the player and in the radio; with the audio books switched off in the settings the two modes just switch between each other: `SHIFT` and `+` / `SHIFT` and `-` on a German keyboard (the characters `*` / `_`), `'` / `;` on an English (US / UK) one. The first line of the cheat sheet (`?`) of both modes shows the combination that fits **your keyboard layout** (detected automatically, `MOUSIKI_KEYBOARD=us|de|fr|…` overrides it). The keys can be rebound under Settings → Reference (the radio reads them from the same `config.txt`).

- **Player → radio:** the player is **paused and kept in memory** with its queue, position and screen exactly as they were.
- **Radio → the next mode:** the radio is **closed completely** (threads, audio device, buffers), so it only uses resources while you are in it. The player comes back instantly, without a loading screen.
- Files added to your music folders while you were in the radio are not known to the player yet: press `SHIFT+r` to rescan the library (see chapter 1).
- `q` (or `CTRL+c`) in the radio quits the program; both modes end.

### The radio screen

<img alt="The radio&#x27;s main screen" src="images_radio/radio_main_ui.jpg" width="510" />

*The radio's main screen with a test station tuned.*

From top to bottom:

- **Top pane.** The **ON AIR** sign (the **OFF AIR** sign while nothing is live) with a colour wave, the **station info** (station, title, artist, genre, bitrate, sampling rate, type, country, stream) and the **oscilloscope**, the audio-reactive **sphere** or the **spectrogram** on the right (`.` switches, see below). A spectrum analyser sits under the station info.
- **FREQUENCY BAND (MHz).** A tuning dial. The needle shows the tuned station, small dots mark the other stations of your list (each station may carry its own dial frequency). The line underneath shows the signal strength bars, `STEREO` or `MONO`, `LIVE` with the time since you tuned in (`‖ PAUSED -m:ss` while paused, `◑ TIMESHIFT -m:ss` while you listen behind live), and `REC mm:ss` while you record.
- **Volume bar** and the three decorative buttons next to the dial.
- **SEARCH STATIONS** with the **play mode letter** on its right (`S` shuffle or `L` list, `m` toggles; it only affects `b`).
- **STATIONS** (your station list) and **PRESETS** (the 16 slots of the active preset) side by side.

The frame is as tall as the terminal. A wider terminal widens the top pane and the search box, a taller one gives rows to STATIONS and PRESETS. With only four list rows the 16 presets switch to four columns.

### Keys on the main screen

All of them are also in the radio's own cheat sheet (`?`, categorized and scrollable). Keys that are not hard coded can be rebound under **Settings → REFERENCE** (see [Radio settings](#radio-settings)). Letters are **case sensitive** in the radio: `r` is a preset key, `R` reconnects.

| Key | Action |
|---|---|
| `↑` / `↓` | Move in the station list |
| `ENTER` | Tune the hovered station |
| `n` / `b` | Next / previous channel. `b` follows the mode letter: in `S` it goes back to the channel played before, in `L` to the one before it in the list. |
| `#` | A random channel (never the one already tuned) |
| `m` | Mode `S` shuffle ↔ `L` list (only affects `b`) |
| `1 2 3 4 5 6 7 8 9 0 e r t d f g` | Recall slot 1 to 16 of the active preset |
| `SHIFT+←` / `SHIFT+→` | Previous / next preset |
| `/` | Search (see [Searching: stations, station lists and `p:`](#searching-stations-station-lists-and-p)) |
| `p` | Mute / unmute. With no channel loaded it tunes the hovered station like `ENTER`. |
| `+` / `-` | Volume |
| `R` | Reconnect the tuned station |
| `x` | Stop |
| `SHIFT+t` | Sort stations: list order ↔ name A-Z |
| `SHIFT+i` / `SHIFT+u` | Spectrogram options / spectrogram full screen (see chapter 3, *Spectrogram*) |
| `SHIFT+0` (the `=` key) | Oscilloscope full screen: YT left, XY right; inside it `SHIFT+a` grid, `SHIFT+v` axis values, `SHIFT+c` grid colour, `SHIFT+p` grid metrics, `SHIFT+o` options (see chapter 3, *Oscilloscope full screen*) |
| `.` / `,` | Scope block: oscilloscope → sphere → spectrogram → **MilkDrop** (only when projectM is installed, see [MilkDrop visuals](#milkdrop-visuals)), skipping what **Use oscilloscope / Use spectrogram** switch off on the ANIMA/VIZ tab (OSCI/SPECTRO SETTINGS; the same key that cycles the lyrics area in the player; an old `HKeyScopeToggle=o` line in `radio_config.txt` is ignored and rewritten as `.`) |
| `g` / `h` | The next / previous effect of the MilkDrop visuals while they show in the scope block (otherwise `g` is the preset slot 16 as ever). `e` in the preset overlay turns the effect on / off. |
| `>` / `G` / `*` | The **Chladni figures** (sand on a vibrating plate driven by the sound, see [Chladni figures](#chladni-figures)): `>` the options overlay (`HKeyChladniMenu`, the rows of the CHLADNI block, `r` defaults), `G` (`SHIFT+g`, `HKeyChladniFull`) the full screen (`←` / `→` image / braille, `f` the picture alone, `ESC` closes) and `*` (`HKeyChladniWindow`) the figures in their own window. The view itself is the 6th place of the `.` / `,` cycle (`OsciSphere=chladni`). |
| `:` | The **visuals overlay** of MilkDrop: the preset (`←` / `→`, `ENTER` random, `n` / `b`, `l` lock) and the radio's MilkDrop options (the same rows as the player's `:`, with **Use Effect**, **MilkDrop Effect** and **Sixel Colours**; only the per-track options are not there -- a station has no track to pin them to), plus *Show in the Scope Block* (rebindable as *MilkDrop Visuals Overlay*, key action `VisualsMenu`) |
| `v` / `SHIFT+v` | Loudness normalization on/off / its overlay |
| `SHIFT+e` | Equalizer overlay |
| `SHIFT+o` | Oscilloscope tuning overlay |
| `)` / `(` | Scope window / spectrogram window: the oscilloscope / the spectrogram in their own windows (see chapter 3). German `SHIFT+9` / `SHIFT+8`, English `SHIFT+0` / `SHIFT+9` |
| `SHIFT+z` | Sleep timer |
| `SPACE` | Pause / resume the station; the stream keeps buffering (see [Timeshift and recording](#timeshift-and-recording-space-----y)) |
| `[` / `]` | Jump back / forward 30 seconds in the timeshift buffer (German keyboard: `ALT GR+8` / `ALT GR+9`) |
| `{` / `}` | Jump back 5 minutes / back to live (German keyboard: `ALT GR+7` / `ALT GR+0`; English: `SHIFT` and `[` / `]`) |
| `y` | Record: opens the RECORD overlay, or stops a running recording (see [Timeshift and recording](#timeshift-and-recording-space-----y)) |
| `SHIFT+p` / `SHIFT+s` / `SHIFT+k` | PRESETS menu / RADIO BROWSER / STATION LISTS |
| `SHIFT+l` | Big STATIONS overlay |
| `SHIFT+h` | Listening history |
| `s` | Settings |
| `SHIFT+w` | [Help wizard](#the-help-wizard-shiftw): the same wizard, with the radio chapters (3) at its end |
| `?` | Cheat sheet |
| `°` (German `SHIFT+^`; other keyboards `&`) | Choose audio device: the sound outputs of this computer, `ENTER` switches at once (one choice for all modes; rebindable as *Choose Audio Device*) |
| `<` (German; English `SHIFT+,`) | Menus index: every menu and overlay of the radio by category with its key (`↑↓←→` select, `ENTER` opens, `ESC` closes; rebindable as *Menus / Overlays Index*) |
| `*` (German `SHIFT` and `+`, English `'`) | Switch to the music player |
| `q` / `CTRL+c` | Quit |

### What the radio shares with the player

The following features exist in both modes, with the same keys and the same overlays. They are described in the chapters named in the table; only the differences are listed here.

| Feature | Where it is described | What is different in the radio |
|---|---|---|
| **Equalizer** (`SHIFT+e`) | Chapter 2, *Equalizer overlay* | Same overlay, same 12 presets and keys. It is applied to the stream before volume and normalization and is stored separately in `radio_config.txt` (`EqualizerEnabled`, `EqualizerBands`, `EqualizerPreset=`), so the radio and the player can use different curves and custom presets. There is no conflict with the preset key `e`: the radio tells `e` and `SHIFT+e` apart. |
| **Spectrogram** (`SHIFT+i`, `SHIFT+u`) | Chapter 3, *Spectrogram* | The same spectrogram in the scope block (`.` or **Osci/sphere** = `spectro`), the same overlay and full screen; the stream is analysed as it arrives. The overlay starts with the **View** row: `waterfall` shows the stack of spectra (see *Waterfall* in chapter 3) in the scope block, in the full screen (titled WATERFALL, frequencies on top) and in the spectrogram window, with its own rows (graphs, spacing, slant, peak height, resolution). Settings in `radio_config.txt`. |
| **MilkDrop visuals** (`.`, `:`) | Chapter 3, *MilkDrop visuals* | The visuals fill the **scope block** (`.` after the spectrogram, or **Osci/sphere** = `milkdrop`): a picture on Kitty (the picture's own colours) and Sixel (216 colours), half blocks on other terminals; the preset's name in a small box on its bottom row for 3 s after a change. They only run while a station plays (the satellite shows otherwise). The radio keeps its own options in `radio_config.txt` (`UseMilkDrop=`, `MilkDropFrameRate=` ... the same keys as the player); the preset folder (and the extra preset folders) is the player's (`MilkDropPresets=`, `MilkDropExtraPresets=` in `config.txt`). The `:` overlay has the player's rows -- Preset, **Preset Overlay**, Random, Lock, Duration, Shuffle, **Shuffle Favourites**, Hard Cut Sensitivity, Hard Cuts, Transition, Frame Rate, Resolution, GPU, **Hard Cut Interval, Duration Variance, Mesh Detail, Aspect Correction, Clean Start**, Show Preset Name, Show in the Scope Block (a small terminal scrolls them) -- and the **preset overlay** (`P`, or `ENTER` / `RIGHT` on *Preset Overlay*): the preset folder and the extra folders, **Favourites** (`milkdrop_favourites.txt`, the same file as the player's: `A` adds, `D` takes out, `F` opens them), **Recommended**, `/` searches every preset (every word must fit the name or the folder; the player's search is fuzzy); the preset under the cursor plays at once, `ENTER` chooses it, `ESC` puts the previous one back. Not in the radio: the video **Effect** rows and Sixel Colours, and the per-track presets of the player (a station has no track to pin them to). Settings: ANIMA/VIZ -> MILKDROP. |
| **MilkDrop window** (`;` / `\|`) | Chapter 3, *MilkDrop window* | The same window for the radio's MilkDrop view (the radio's own MilkDrop options, `MilkDropWindowResolution=` in `radio_config.txt`). |
| **Scope window** (`)`) and **spectrogram window** (`(`) | Chapter 3, *Scope window* / *Spectrogram window* | The same windows: they stay open when you switch modes and show the station and song as their title. |
| **Oscilloscope** (`SHIFT+o`) and the lyric visual | Chapter 3, *The oscilloscope* and *Oscilloscope tuning overlay* | Same scope, same overlay rows, braille and image style included. In the radio the scope sits right of the station info instead of in the lyrics area, and `.` switches between oscilloscope, sphere and spectrogram. The radio keeps its own values in `radio_config.txt` (`OsciStyle=`, `Osci<name>=`, `OsciImage<name>=`). The image-style environment variables `MOUSIKI_GFX` / `MOUSIKI_CELLPX` apply to both (the older `MOUSIKI_RADIO_GFX` / `MOUSIKI_RADIO_CELLPX` are still accepted). |
| **Loudness normalization** (`v`, `SHIFT+v`) | Chapter 2 and *Loudness normalization overlay* | Same overlay, range and gating. A live stream has no end, so the loudness is measured **since you tuned in** and the gain glides in over about a second. Settings: `radio_config.txt`. |
| **Sleep timer** (`SHIFT+z`) | Chapter 2, *Sleep timer overlay* | Same minute entries (15 / 30 / 60 / 90 / 120). When the time is up the stream is **stopped** (a radio has no song to wait for), and there is **no "Stop after current song"** entry. The fade-out works the same way. |
| **Search** | Chapter 4 | Fuzzy and typo tolerant like the player's. `-` `_` `.` `/` count as spaces. With a query the best match comes first; `SHIFT+t` (A-Z) overrides that order. The Radio Browser menu searches on the server and is neither fuzzy nor transliterated. |
| **Text fields** | *Before you start* and the editors' chapters | Same editing keys in every field: `←/→` caret, `SHIFT+←/→` mark, `HOME/END`, `DEL` / `BACKSPACE`, `CTRL+C/X/V`. While a text field has the keyboard `CTRL+c` copies instead of quitting and `SHIFT+←/→` marks text instead of switching the preset. |
| **Lists** | Chapter 3 | The window only moves when the cursor leaves it. A hovered row that is too long scrolls as a marquee. |
| **Playlist-style menus** | Chapter 6 | The STATION LISTS menu is built like the playlist editor, the PRESETS menu is laid out like it. |
| **Listening history** | Chapter 8 | The radio has its own history with channels instead of tracks (see [Listening history](#listening-history-shifth)). |
| **Settings** | Chapter 10 | Same frame and tab strip, but its own file, `radio_config.txt` (see [Radio settings](#radio-settings)). |
| **Cheat sheet, rebinding** | Chapter 1 and *Settings → REFERENCE* | Own list of keys, rebindable under the radio's Settings → REFERENCE. |

### Searching: stations, station lists and `p:`

`/` opens the search box under the frequency band. The list filters live as you type; `ENTER` tunes the hovered hit and `ESC` clears the search.

| Typed in the empty box | What it does |
|---|---|
| (a name, genre or country) | Filters the STATIONS pane |
| `s:` | Back to searching stations (the default) |
| `p:` | Searches the **saved station lists** (see [STATION LISTS menu](#station-lists-menu-shiftk)): the STATIONS pane turns into STATION LISTS and filters live. `ENTER` fills the STATIONS pane with that list's stations **and tunes its first station**. |

While a list is shown, the pane title reads `STATIONS (LIST: name - ESC: all)` and its rows are numbered by position in the list. **`n`, `b` and `#` surf only through the stations of that list**, in the list's order. `ESC` clears a search that is still in the box; the next `ESC` returns to all stations, and surfing covers every station again. The station list itself is not affected by the search.

### PRESETS menu (`SHIFT+p`)

A **preset** is a named set of 16 station slots on the keys `1 2 3 4 5 6 7 8 9 0 e r t d f g`. You can keep as many presets as you like. The active one is shown in the title of the PRESETS pane (`PRESETS (Morning)`), and `SHIFT+←/→` switches to the previous / next one from the main screen.

<img alt="The PRESETS menu" src="images_radio/radio_presets.jpg" width="510" />

*The PRESETS menu (`SHIFT+p`): stations on the left, the slots of the selected preset on the right.*

The full-screen menu is laid out like the player's playlist menu, from top to bottom: **SEARCH STATION / SEARCH PRESET** (`s:` filters stations, `p:` presets), **SELECT PRESET** (names in four columns) and **STATIONS** beside **PRESETS** (the 16 slots of the active preset). A small `◀` behind a pane's title shows which pane has the keyboard.

| Key | Where | What it does |
|---|---|---|
| `TAB` | anywhere | Next pane: SEARCH → SELECT PRESET → STATIONS |
| `↑` `↓` `←` `→` (or `j` `k` `h` `l`) | SELECT PRESET / STATIONS | Move |
| `ENTER` | STATIONS | Tune the hovered station |
| `ENTER` | SELECT PRESET | Open the hovered preset **and tune its first filled slot** |
| `ENTER` | search | Tune the hovered station / open the hovered preset, then jump to that pane |
| `SHIFT+n` / `SHIFT+c` | SELECT PRESET | New preset / rename the hovered one (a small name box: `ENTER` applies, `ESC` cancels) |
| `SHIFT+d` | SELECT PRESET | **Delete** the hovered preset. Press it twice, any other key cancels. The last remaining preset cannot be deleted. |
| `1`…`0`, `e r t d f g` | STATIONS | Set the hovered station as that slot of the active preset. The same key again clears it. A station sits in one slot only, so it moves. |
| `DEL` / `BACKSPACE` | STATIONS | Remove the hovered station from the active preset |
| `/` | STATIONS / SELECT PRESET | Back to the search box |
| `SHIFT+←/→` | outside the search box | Previous / next preset |
| `ESC` | search | Clear the search; if it is already empty, close the menu |
| `ESC` | STATIONS / SELECT PRESET | Close the menu |

Names have 1 to 24 characters and must be unique (capital letters don't matter). Presets are saved on every change to `presets.txt`.

### RADIO BROWSER menu (`SHIFT+s`)

Searches the public station directory [radio-browser.info](https://www.radio-browser.info/) and tunes or adds what it finds. Six input panes sit on top, **RESULTS** and **STATION INFO** (every detail of the hovered result) below.

<img alt="Radio Browser menu" src="images_radio/radio_station_browser.jpg" width="510" />

*The RADIO BROWSER with a search for "Soma". A dot in front of a result means it is already in your list.*

| Pane | What you type |
|---|---|
| NAME | Part of the station name |
| TAGS | Comma separated, **every** tag has to match (`rock, 80s`) |
| COUNTRY | A name (`Germany`) or a two-letter code (`DE`) |
| STATE / REGION | Part of the region name |
| LANGUAGE | As Radio Browser spells it (`german`) |
| BITRATE | In kbps: `128` = at least 128, `64-192` = range, `-192` = at most 192 |

| Key | What it does |
|---|---|
| `TAB` | NAME → TAGS → COUNTRY → STATE → LANGUAGE → BITRATE → RESULTS → NAME |
| `ENTER` | In a pane: search (focus jumps to RESULTS when the results arrive). In RESULTS: tune the hovered station. |
| `↑` / `↓` | In a pane: one pane row up / down (down from the last row: RESULTS). In RESULTS: move the cursor. |
| `a` | In RESULTS: **add the hovered station to your station list** (appended at the end, so presets keep their slots) |
| `/` | In RESULTS: back to NAME |
| `ESC` | In a pane: clear it. Empty pane or RESULTS: close the menu. |
| `?` / `CTRL+c` | Cheat sheet (RESULTS only) / quit (in a pane `CTRL+c` copies) |

Every search sends "hide broken streams" and sorts by clicks (most clicked first), with at most 200 results. Empty panes are left out. Results whose last check failed are dimmed and hidden by default. The line under the results shows what is tuned in right now, including the track title if the stream sends one. Tuning a station counts one click at Radio Browser, as their API asks. If `a` finds no `stations.txt` yet, it creates one from the built-in list plus the new station.

### STATION LISTS menu (`SHIFT+k`)

Named, ordered collections of stations (a "jazz" list, a "morning" list …), built and managed like the player's playlist editor. Use `p:` in the search box (see [Searching: stations, station lists and `p:`](#searching-stations-station-lists-and-p)) to open one on the main screen.

Two tabs, switched with `←` / `→` like the player's playlist editor (see [Menus with tabs and text boxes](#menus-with-tabs-and-text-boxes)): in the name field and the search boxes the arrows move the caret once you have typed something there, until `ESC`, `TAB` or `ENTER`. `ALT+←/→` (`Option` on macOS) switches from every pane, also while typing.

- **CREATE / EDIT.** The top pane holds the list's `Name:` field (25 characters, the field turns red while you type). Below it: SEARCH ALL STATIONS (name, genre, country), then STATIONS (all stations, or the search results) beside LIST CONTENTS (what you are building).
- **SAVED STATION LISTS.** The search field and the saved lists.

<img alt="Station lists, create / edit tab" src="images_radio/radio_station_lists_create_edit_tab.jpg" width="510" />

*CREATE / EDIT: name field, search, all stations on the left, the list being built on the right.*

<img alt="Station lists, saved lists tab" src="images_radio/radio_station_lists_saved_lists_tab.jpg" width="510" />

*SAVED STATION LISTS.*

| Key | Where | What it does |
|---|---|---|
| `←` / `→` | lists, and text boxes not typed in yet | Switch tab |
| `ALT+←/→` | anywhere | Switch tab |
| `TAB` | anywhere | Tab 1: name → search → STATIONS → LIST CONTENTS. Tab 2: search ↔ list. |
| `ENTER` | name | On to the search |
| `ENTER` | search, STATIONS | Add the hovered station to the end of the list (a station is in a list once) |
| `ENTER` | LIST CONTENTS | Tune the hovered station (to audition the list) |
| `SHIFT+t` | STATIONS | Sort: list order ↔ name A-Z (also sorts search results) |
| `4` / `5`, `DEL` / `BACKSPACE` / `d` | LIST CONTENTS | Move the hovered station up / down, remove it |
| `CTRL+s` | every pane of tab 1 | Save under the typed name and stay in the menu (the same name overwrites; an empty name: "enter a name first") |
| `ENTER` | tab 2 search / list | To the list / load the hovered list into tab 1 |
| `DEL` | tab 2 list | Delete the hovered list after a Yes/No question |
| `/` | STATIONS, LIST CONTENTS, tab 2 list | Back to the search box |
| `ESC` | a text box you typed in | Leave the box (the text stays; `←` / `→` switch tabs again) |
| `ESC` | search with text | Clear it |
| `ESC` | otherwise | Close. With unsaved changes on tab 1 it asks `Save changes to "x" before exiting? [Y]es [N]o [ESC] cancel`. |

`CTRL+s` saves from every pane, also while typing. As in the player, opening the menu starts a fresh list; an existing one comes back through tab 2 → `ENTER`. A dot behind a station in STATIONS means it is already in the list being built. Lists are stored in `stationlists.txt`; stations are matched by URL, then by name, and a station that has been removed from `stations.txt` is dropped when the list is read.

### Big STATIONS overlay (`SHIFT+l`)

The STATIONS pane with the whole screen for its rows and an extra **PRESET NAME** column; here the station list is also edited (add, edit, delete, undo). It shares the search box and the state of the main screen (`/`, `p:`, `s:`, `SHIFT+t`; `ESC` clears the search, leaves a list, then closes). `ENTER` tunes the hovered station and `n` `b` `#` `p` `x` `+` `-` work as on the main screen. Keys that would open another menu are ignored while it is open.

<img alt="Big stations overlay" src="images_radio/radio_big_station_list.jpg" width="510" />

*The big STATIONS overlay with the PRESET NAME column. Its key legend takes as many rows as it needs, so nothing is cut off on a narrow terminal.*

| Key | What it does |
|---|---|
| `a` | **Add a station by its stream URL.** `TAB` switches URL ↔ NAME, an empty NAME becomes the host name. The station is appended to the end (so the preset slots stay valid) and written to `stations.txt`. A stream that is already in the list is refused. |
| `SHIFT+c` | **Edit entry** of the hovered station: NAME, PRESET NAME (a shorter second name shown in the PRESETS pane instead of the station name; empty = the station's own name), URL, GENRE, COUNTRY, CODEC and KBPS. `TAB` / `↑` `↓` move between the fields, `ENTER` saves, `ESC` cancels. A name must not be empty, the URL has to be an `http(s)` address that no other station has, KBPS is a number. The change is written to `stations.txt` (the comment lines at its top stay) and `preset_names.txt`; presets and station lists follow the new name and URL. The search also looks at the preset name. |
| `DEL` | **Delete** the hovered station, after a warning (`Y` deletes, `N` / `ESC` keeps it). It leaves `stations.txt`, every preset slot and every station list; a stream that plays at that moment goes on. The last station of the list cannot be deleted. |
| `SHIFT+u` | **Undo** the last deletion or edit (up to 20 steps while the radio runs): the station comes back at its place, in its presets and station lists, and the files are written again. The legend shows how many steps are left. |
| `SHIFT+l` / `ESC` | Close |

### Timeshift and recording (`SPACE`, `[`, `]`, `{`, `}`, `y`)

**Timeshift.** From the moment a station is tuned, the radio keeps the last minutes of it in a rolling buffer on disk (**Timeshift buffer** on the GENERAL tab: 5, 15, 30, 45 or 60 minutes, default 30). That lets you treat live radio like a recording:

| Key | Action |
|---|---|
| `SPACE` | Pause. The station keeps arriving in the buffer; `SPACE` again resumes exactly where you stopped, now behind live. |
| `[` / `]` | Back / forward 30 seconds |
| `{` | Back 5 minutes |
| `}` | Back to live |

- Every jump is shown for 4 seconds at the bottom of the oscilloscope / sphere block, for example `-0:30 | 2:30 behind live`; the dial's footer shows `‖ PAUSED -m:ss` or `◑ TIMESHIFT -m:ss` while you are behind.
- You cannot go back further than the moment you tuned in (or further than the buffer size), and not ahead of live; at the edges the jump stops there. Catching up with `]` hands back to the live stream without a gap.
- If a pause is longer than the buffer, the oldest part is overwritten and playback continues from the oldest audio still there.
- Tuning another station, `x` or quitting clears the buffer. Internet radio streams (Icecast / Shoutcast) only deliver from "now", so the buffer can never reach back before you tuned in.
- The buffer is the file `radio_timeshift.pcm` in `~/.cache/mousiki/` (on Windows `%USERPROFILE%\.cache\mousiki\`), about 11.5 MB per minute (so about 345 MB for 30 minutes). It is written by the stream thread and is never touched by the screen loop, so the interface stays as fast as without it. It is deleted when the radio closes.

**Recording.** `y` opens the **RECORD** overlay and freezes the moment it was pressed, so no time is lost while you choose:

| Row | Starts the recording at |
|---|---|
| From now on (when this opened) | The moment you pressed `y` (what you heard then) |
| The last 1 / 5 / 10 / 15 / 30 minutes | That much before the moment you pressed `y`. If the buffer does not reach that far back, the row says *only m:ss* and the recording starts at the oldest buffered audio. |
| Everything buffered | The oldest audio in the buffer |

`↑` / `↓` choose, `ENTER` or `y` starts recording, `ESC` cancels. While it runs the dial's footer shows `REC mm:ss`; `y` again stops (at what you are hearing at that moment, so in timeshift it ends at your listening position). The recording is written from the buffer as a WAV file, which ffmpeg then converts in the background to `<YYYY-MM-DD_HH-MM-SS>.mp3`, named by the time the first recorded second was **on air** (the ID3 title is the current "artist - title", or the station name). The WAV is removed afterwards (it is kept if the conversion fails). Tuning another station or `x` ends the recording too, and recordings shorter than half a second are discarded. Recordings go to the radio's download folder (see [Radio settings](#radio-settings), PATHS), which by default is the player's one. The recording is taken before volume, mute and the mono fold.

<img alt="Radio RECORD overlay" src="images_radio/radio_record.jpg" width="510" />

*The RECORD overlay: where the recording starts.*

### Listening history (`SHIFT+h`)

The radio keeps its own listening history, shaped like the player's (chapter 8) but with **channels** instead of tracks. Three tabs (`1` `2` `3`, `←/→`, `TAB`), `↑/↓` move, `HOME/END` jump to the ends, `ESC`, `q` or `SHIFT+h` close. The bottom border shows the line count or the sort direction.

<img alt="Radio history tab with the YouTube search overlay" src="images_radio/radio_history_history_tab.jpg" width="510" />

*HISTORY tab with the "Find on YouTube + download" overlay open.*

- **HISTORY.** WHEN / CHANNEL / ARTIST / TITLE / HEARD. A new line starts whenever the channel, artist or title changes; lines heard for less than 3 seconds are dropped.
  Hover a line and press **`y`**: a small overlay searches YouTube for "artist title" (the player's own online search). `ENTER` downloads the hovered result (yt-dlp, opus) into the download folder; `[..]` means downloading, `[ok]` done, `[!!]` failed. `TAB` edits the search query, `ESC` closes the overlay.
- **TOP CHANNELS.** Channels by time listened; `r` flips most / least first.
- **HABITS.** Sessions (a gap of 30 minutes starts a new one), time per day, channels, and listening by hour of the day and by weekday (AVERAGE time per weekday plus the CUMULATIVE total).

<img alt="Radio top channels tab" src="images_radio/radio_history_top_channels_tab.jpg" width="510" />

*TOP CHANNELS.*

<img alt="Radio habits tab" src="images_radio/radio_history_habits_tab.jpg" width="510" />

*HABITS.*

Like the player's, the history is light-weight: the newest 10 000 lines are kept in memory and in `history_radio.txt`; beyond that the oldest line is folded into `archive_radio.txt` (totals per channel, per day, per hour and per weekday), so TOP CHANNELS and HABITS stay lifetime figures.

### Radio settings

`s` opens the radio's settings with the same frame, tab strip and editing keys as the player's (chapter 10): `TAB` or `SHIFT+→` next tab (`SHIFT+←` the previous one), `↑/↓` rows, `←/→` or `ENTER` change a switch, `ENTER` edits a colour, a folder or a key. **`s` saves and closes, `ESC` / `q` / `CTRL+c` discard** what was changed meanwhile and close. The settings always open on the first tab. They are stored in `radio_config.txt`; colours from the player's `config.txt` are not carried over. While a colour, folder or key is being edited (after `ENTER`), `←` / `→` move the caret (`SHIFT+←/→` marks, `HOME` / `END`, `CTRL+C/X/V` work as in every other field) and `TAB` stays in the field; only `ENTER` (apply) or `ESC` (cancel) leave it. Colour fields take digits only.

**Search (`/`, `SHIFT+7` on a German keyboard).** Searches the options of every tab (the colour cells, GENERAL, ANIMA/VIZ, the folders and the keys of REFERENCE) by name, value, description or key, like the player's settings search. The results appear while you type, with the tab and the category of each; the tab strip and the preview box follow the highlighted result (`↑` / `↓` choose, `SHIFT+↑` / `SHIFT+↓` jump over five). `ENTER` goes to the tab and the row of the option, `ESC` clears the query and then goes back to the place you came from. The footer of the tabs shows `[/] Search`.

<img alt="Radio settings, GENERAL tab" src="images_radio/radio_settings.jpg" width="510" />

*The radio's settings, GENERAL tab (Remote App opens its own overlay).*

**COLORS.** Cells hold palette numbers 0 to 255 (empty or 0 = the terminal's own colour). The rows that exist only in the radio:

| Row | Cells | What it colours |
|---|---|---|
| ON_AIR | UPPER_LEFT, BOTTOM_RIGHT | The ON AIR sign's diagonal gradient (also needle, lamp, LIVE text) |
| OSCI | LEFT, RIGHT | The oscilloscope |
| FREQUENCY_BAR | LINE, MHz | The dial's line and ticks / the numbers and the small dots |
| VOLUME | CURRENT, POSSIBLE | The `#` and `-` of the volume bar |
| PRESETS | INACTIVE FG/BG, KEY FG | Unassigned preset slots / the shortcut letters |

BORDER_COLOR, METADATA, VIZ, LIST, HEADER, LEGEND and TAB_NAMES work as in the player. **FOCUS** (`ColorFocus`) colours the pane focus indicator **◀** after the title of the pane that has the keys in the radio's menus; a `radio_config.txt` without it follows the radio's HEADER colour.

**GENERAL** has the categories **MODES**, **MODES ON/OFF AND ORDER**, **TERMINAL**, **REMOTE / UPDATES**, **AUDIO** and **TEXT**, as in the player (the rows the radio does not share with the player are left out):

**MODES**

| Row | What it does |
|---|---|
| Playback | `shuffle` or `list` for the station surf (same as `m`). Saved as `PlaybackMode=`. |
| Start Mode | `music player`, `radio` or `audiobook`: which mode Mousiki opens with (only modes that are on). The same value as in the player's Settings (`StartMode=` in the player's `config.txt`; the radio reads and writes that one line). |
| **MODES ON/OFF AND ORDER**: Use Music Player, Use Radio, Use Audio Books, Mode Order 1..3 | The same rows as in the player (`UseMode…=` and `ModeOrder=` in the player's `config.txt`): which modes the `*` / `_` keys switch between, and in which order. One mode always stays on; if the radio is the only one, the key says so. |
| **TERMINAL**: Black Background | `true` (default) / `false`: the terminal's background is black while Mousiki runs and is given back on exit. The same value as in the player's Settings (`BlackBackground=` in the player's `config.txt`). |

**REMOTE / UPDATES**

| Row | What it does |
|---|---|
| Remote App | Opens the REMOTE APP overlay (its own overlay, the same as in the player; one setting for both) |

**AUDIO**

| Row | What it does |
|---|---|
| Choose Audio Device | The sound output; `ENTER` opens the CHOOSE AUDIO DEVICE overlay (also `°` / `&` on the radio's main screen). One choice for all modes, written to the player's `config.txt` at once (`AudioDevice=`); the stream moves to the new device without stopping. |
| Stereo sound | Off folds left and right into mono (the dial's footer then says MONO) |
| Normalize volume | Loudness normalization, as `v` |
| Tuning noise | Off by default. On: static with crackle fades in while another station is tuned and stays until the new stream plays. It follows volume, mute and the sleep-timer fade and is not recorded. |
| Timeshift buffer | How many minutes of the tuned station are kept for pause / rewind and recording from the past: 5, 15, 30 (default), 45 or 60 min (see [Timeshift and recording](#timeshift-and-recording-space-----y)). Saved as `TimeshiftMinutes=`. |
| Pause Fade | `true` (default): the pause (`SPACE`, timeshift) and the resume fade the sound over about 8 ms instead of cutting it (no click). The same value as the player's *Pause Fade* (`PauseFade=` in the player's `config.txt`). |
| Auto-Play | `true`: the radio tunes the station it was left on as soon as it starts (`LastStation=` in `radio_config.txt` remembers it). `false` (default): it starts silent. The same value as the player's *Auto-Play* (`AutoPlay=`). |

**TEXT**

| Row | What it does |
|---|---|
| Marquee scrolling | On (default): a station name that is too long for its column scrolls while the row is hovered (and the tuned preset). Off: it is cut off with `...`. (`MarqueeScrolling=` in `radio_config.txt`.) |

**ANIMA/VIZ** has these categories and, like the player's, a note at the bottom about `SHIFT+o`, `SHIFT+i`, `SHIFT+u`, `)` and `(`:

| Category | Rows |
|---|---|
| ON AIR SIGN | **On air ascii** (the ON AIR sign and its colour wave), **Sign border** (the `: :` column between the ON AIR / OFF AIR sign and the station info; **off by default**: the sign then sits in the middle of that space and the station info stays where it is, like *Disk Border* in the player; `SignBorder=` in `radio_config.txt`), **Pulse wave** (the faint circle burst behind the sign), **Gradient wave speed** (cycles per second of the ON AIR sign's colour wave) and **Pulse wave speed** (loops per second of the circle burst) and **Sign gradient vividness** (0–150 %, default 0; `SignVividness=`: fuller, brighter colours of the sign) |
| SEEK AND VOLUME | **Dummy buttons** (the `<<< MUTE >>>` boxes next to the dial; the volume bar stays) and **Volume indicator** (what the volume bar is drawn with, as in the player's SEEK AND VOLUME) |
| OSCI/SPECTRO SETTINGS | *Modes Share Settings*, *Osci style*, **Keep Spectrogram History**, **Osci Gradient Vivid.** and **Spectro. Gradient Vivid.** (0–150 %, default 0), as in the player; the rows of the SHIFT+o / SHIFT+i overlays are the player's |
| SPECTRUM BARS | **On/Off** (the spectrum bars under the station info), **Bars Gradient Vividness** (0–150 %, default 0; `BarsVividness=`), Bars Behavior (preset), Bars Fluidity, Bars Degradation, Bars Viscosity and the **Bars Style** (Classic / Hi-Fi with its Resolution, Channels and Color rows), as in the player |
| OSCI/SPECTRO SETTINGS | **Modes Share Settings** (`ShareProfiles=`: the radio uses the player's oscilloscope and spectrogram settings instead of its own; the same row as in the player's ANIMA/VIZ tab) and **Osci style** (`braille` or `image`). |
| MILKDROP | **MilkDrop Frame Rate**, **MilkDrop Resolution**, **MilkDrop GPU** (automatic or a card, Linux), **Default Preset** (ENTER opens the preset overlay, `d` clears it), **Preset Overlay**, **Random Preset**, **Lock Preset**, **Preset Duration**, **Shuffle All Presets**, **Hard Cuts**, **Hard Cut Sensitivity**, **Preset Transition**, **Show Preset Name**, **Shuffle Folder**, **Shuffle Favourites**, **Hard Cut Interval**, **Duration Variance**, **Mesh Detail**, **Aspect Correction**, **Aspect Ratio**, **Clean Start**, **Use Effect**, **MilkDrop Effect**, **Sixel Colours**, **MilkDrop Brightness**, **MilkDrop Saturation**, **MilkDrop Contrast**, **MilkDrop Dither Pattern**: the same rows, defaults and keys as the player's MILKDROP block, but the radio's own values (`radio_config.txt`); the preview box shows the preset of the highlighted row live. The visuals overlay `:` changes the same values. |
| VIZ ORDER | **Viz Order 1 … 5**: the order of the `.` / `,` cycle of the scope block (`osci`, `sphere`, `spectro`, `milkdrop`, `chladni`); `←` / `→` puts another view at that place and the view that was there takes the place it left (`VizOrder=osci,sphere,spectro,milkdrop,chladni`). |
| VIZ TOGGLE | **Viz Field** (what the scope block shows now: oscilloscope, sphere, off, spectrogram, milkdrop, chladni), **Use Oscilloscope**, **Use Spectrogram**, **Use Sphere**, **Use MilkDrop**, **Use Chladni** (`false` leaves that view out of the cycle; if all are off the sphere stays; full screen `SHIFT+u` / `G` and the windows `)` / `(` / `*` still work; `UseOscilloscope=`, `UseSpectrogram=`, `UseSphere=`, `UseMilkDrop=`, `UseChladni=`). |
| CHLADNI | The same rows as the player's CHLADNI block (Style, Shapes, Grains, Voices, Morph Speed, Agitation, Line Width, Glow, Afterglow, Min / Max Frequency, Complexity, Layout, Colors, Frame Rate, Dot Threshold, Use Effect, Effect, Dither Pattern, Window Resolution; `Chladni*=` in `radio_config.txt`), with a live figure as the preview. |
| WIDE SCREEN OPTIONS | **Multi-Viz** (`MultiViz=`, default `false`), **Main Viz** (`MultiVizMain=`: `scope` = the scope block as *Viz Field* says, or `sphere`, `osci`, `spectro`, `milkdrop`, `chladni`), **2nd Viz** (`MultiViz2=`, default `spectro`) and **3rd Viz** (`MultiViz3=`, default `off`): on a wide window (the radio fills up to 1000 columns now) the scope block is split into up to three panes of at least 40 columns, as in the player (see *MULTI-VIZ* in the ANIMA/VIZ settings of the music player). The oscilloscope of a further pane is drawn in braille (the image style and MilkDrop's picture have one picture slot in the radio: the first pane has it, or the first further pane when the first needs none). With nothing tuned the sign and the satellite show as ever. |

The player's Waveform Style, Disk Speed, Lyrics Alignment and Lyrics Animation do not exist in the radio, so those categories are missing. The radio's Share Profiles row sits in OSCI/SPECTRO SETTINGS on this tab, not on the GENERAL tab.

**PATHS.** The radio's files live below these folders. The layout is the player's: the name of the setting in the header colour, its value in the list colour. Every path is a *base*; the radio creates its own sub-folders below it.

| Row | Result |
|---|---|
| STATION LISTS PATH | `<path>/stations/stations.txt` (the overall list) and `<path>/station_lists/stationlists.txt` |
| PRESETS PATH | `<path>/presets/presets.txt` |
| DOWNLOAD PATH | `<path>/radio_downloads/`: recordings (`y`) and YouTube downloads from the history. Below the path: *SAME PATH AS THE MUSIC PLAYER IS USED* while the next row is on. |
| Same folder as music player | On = use the player's download folder instead of DOWNLOAD PATH |
| HISTORY PATH | `<path>/radio_history/` (`history_radio.txt`, `archive_radio.txt`) |
| MILKDROP PRESETS PATH | The MilkDrop preset folder (`MilkDropPresets=` in the player's `config.txt`), the same for every mode; empty = the usual places. The audio book folder is set in the audio book player. |

An empty path shows the default folder in effect. When folder paths are changed, the respective files are **only copied, never moved, and no deletions are performed**; playback is stopped and everything is reloaded from the new place.

**REFERENCE.** The keys that are not hard coded, grouped like the player's. `ENTER` edits the hovered key: type one character (case matters) or `SPACE` / `TAB` / `BACKSPACE`; `DEL` restores the default. A key already in use is refused (the fixed keys count too: the preset slot keys and `j` / `k`). The first line, *Reset all keys to default*, sits under the cheat-sheet note; `CTRL+SHIFT+u` undoes the last five key changes. Keys are stored as `HKey<Action>=` lines. The cheat sheet always lists the default keys.

**ABOUT APP.** The same text as the player's.

### Where the files live (config and cache folder)

The **config folder** (`config.txt`, `radio_config.txt`, `stations.txt`, `themes.txt`, `cli/` ...) is `~/.config/mousiki` and the **cache folder** (logs, covers, history, downloads ...) is `~/.cache/mousiki` (Windows: `%USERPROFILE%\.config\mousiki`, `%USERPROFILE%\.cache\mousiki`; macOS the same as Linux). On **Linux** the variables `XDG_CONFIG_HOME` and `XDG_CACHE_HOME` are honoured when they hold an absolute path: the folders are then `$XDG_CONFIG_HOME/mousiki` and `$XDG_CACHE_HOME/mousiki`. **Nothing is lost by an update:** if such a folder does not exist yet while the old one (`~/.config/mousiki`, `~/.cache/mousiki`) does, the old one stays in use; move it to switch over. The variables are read at every start (and by the tests, which point them at a scratch folder).

### The radio's files

| File | What it holds | Default place |
|---|---|---|
| `radio_config.txt` | The radio's settings, colours, equalizer and oscilloscope values | The config folder (`~/.config/mousiki/`, on Windows `%USERPROFILE%\.config\mousiki\`) |
| `stations.txt` | Your station list | Config folder, or next to the executable |
| `presets.txt` | The presets and the active one | Config folder |
| `stationlists.txt` | The saved station lists | Config folder |
| `preset_names.txt` | The preset names (`url<TAB>name`) | Next to `stations.txt` |
| `radio_history/` | `history_radio.txt` and `archive_radio.txt` | Config folder |
| `radio_timeshift.pcm` | The timeshift buffer (raw audio, about 11.5 MB per minute; deleted when the radio closes) | `~/.cache/mousiki/` |
| Recordings and downloads | MP3 recordings, YouTube downloads | The player's download folder, otherwise `<path>/radio_downloads/` |

`stations.txt` has one station per line: `name | genre | country | codec | kbps | url | [*] | [dial MHz]`. A `*` fills the first preset slots of the preset "Default" until a `presets.txt` exists. The URL `lavfi:chords`, `lavfi:tone` or `lavfi:noise` is an offline test signal generated by ffmpeg.

`presets.txt` is plain text and can be edited by hand:

```
@keys 1234567890ertdfg
@active Morning
[Default]
1 | https://stream.radioparadise.com/aac-128 | Radio Paradise
[Morning]
1 | https://st01.sslstream.dlf.de/dlf/01/128/mp3/stream.mp3 | Deutschlandfunk
```

The `@keys` line names the letters of the slots the file was written with (slot 1 = first letter … slot 16 = last), so presets keep their slots if the key letters ever change.

### Keys in `radio_config.txt`

Most rows of the radio's settings have the same key names as the player's (the key is named in the row's description above). These keys are only in the file or have no row of their own:

| Key | Default | What it does |
|---|---|---|
| `ColorOnAirUpperLeft`, `ColorOnAirBottomRight` | `141`, `212` | The ON_AIR cells of the COLORS tab: the ends of the ON AIR sign's diagonal gradient |
| `ColorVizCenter` | empty | The VIZ cell between `ColorVizLeft` and `ColorVizRight` (empty = no middle colour) |
| `ColorOsciLeft`, `ColorOsciRight` | `141`, `212` | The OSCI cells: the oscilloscope's gradient |
| `ColorFrequencyLine`, `ColorFrequencyMHz` | `141`, `246` | The FREQUENCY_BAR cells: the dial's line and ticks / the numbers and small dots |
| `ColorVolumeCurrent`, `ColorVolumePossible` | `212`, `60` | The VOLUME cells: the `#` and `-` of the volume bar |
| `ColorPresetInactiveFg`, `ColorPresetInactiveBg`, `ColorPresetKeyFg` | `246`, empty, `253` | The PRESETS cells: unassigned slots and the shortcut letters |
| `OsciSphere` | `osci` | What the field right of the station info shows: `osci`, `sphere`, `off`, `spectro` or `milkdrop` (the **Viz Field** row) |
| `GradientWaveSpeed`, `PulseWaveSpeed` | `0.25`, `0.125` | 0.01 – 1.00: the ON AIR sign's colour wave (cycles per second) and the pulse wave behind it (loops per second) |
| `SignVividness`, `BarsVividness` | `0`, `0` | 0 – 150 %: vivid colours of the ON / OFF AIR sign and of the spectrum bars |
| `ScopeVividness`, `SpectrogramVividness` | `0`, `0` | 0 – 150 %: vivid colours of the oscilloscope's and the spectrogram's gradient |
| `SpectroHistory` | `true` | true: while a station is tuned the spectrogram keeps analysing, shown or not (see *Keep Spectrogram History*); false: only while one is on screen and ten seconds after |
| `TimeshiftMinutes` | `30` | The **Timeshift buffer** row: 5, 15, 30, 45 or 60 minutes |
| `StationListsPath`, `PresetsPath`, `HistoryPath`, `DownloadPath` | empty | The base folders of the PATHS tab (empty = the default folder) |
| `DownloadSameAsMusicPlayer` | `true` | **Same folder as music player**: use the player's download folder |
| `BoxUpperLeft`, `BoxUpperRight`, `BoxLowerLeft`, `BoxLowerRight`, `BoxVertical`, `BoxHorizontal` | `╭ ╮ ╰ ╯ │ ─` | The characters of the frames |
| `SpectroProfile1*` (`SpectroProfile1Style` … `SpectroProfile1WaterfallResolution`), `SpectroLastStyle0`, `SpectroLastStyle1` | | The radio's own spectrogram values, one set per view and style (`SpectroProfile<n>`, n = 2 × view + style; view 0 = spectrogram, 1 = waterfall; style 0 = braille, 1 = image) and the style each view was last shown in. The fields are those of the `Spectro…` keys above them (scale, frequency range, gain, range, window size, colours, channels, time span, labels, waterfall graphs, spacing, slant, height, resolution). Written by the radio when you leave the spectrogram menu; not meant to be edited by hand |

The keys of the radio as `HKey<Action>=` lines (the REFERENCE tab changes them; the cheat sheet `?` always lists these defaults):

| Key | Default | Action | Key | Default | Action |
|---|---|---|---|---|---|
| `HKeyNext` | `n` | next station | `HKeyPrevious` | `b` | previous station |
| `HKeyShuffle` | `#` | random station | `HKeyMode` | `m` | station surf: shuffle / list |
| `HKeyPause` | `SPACE` | pause / resume (timeshift) | `HKeyMute` | `p` | mute |
| `HKeyStop` | `x` | stop | `HKeyReconnect` | `R` | reconnect the stream |
| `HKeyVolumeUp` | `+` | volume up | `HKeyVolumeDown` | `-` | volume down |
| `HKeyNormalize` | `v` | loudness normalization | `HKeyRecord` | `y` | record |
| `HKeyBack30` | `[` | back 30 s | `HKeyFwd30` | `]` | forward 30 s |
| `HKeyBack5m` | `{` | back 5 min | `HKeyGoLive` | `}` | go live |
| `HKeySleepTimer` | `Z` | sleep timer | `HKeySearch` | `/` | search |
| `HKeySort` | `T` | sort order | `HKeyPresets` | `P` | PRESETS menu |
| `HKeyBrowser` | `S` | RADIO BROWSER menu | `HKeyLists` | `K` | STATION LISTS menu |
| `HKeyHistory` | `H` | listening history | `HKeyStations` | `L` | big STATIONS overlay |
| `HKeyOsciMenu` | `O` | oscilloscope tuning | `HKeyEqMenu` | `E` | equalizer |
| `HKeySpectroMenu` | `I` | spectrogram menu | `HKeyBarsMenu` | `B` | spectrum bars menu |
| `HKeySpectroFull` | `U` | spectrogram full screen | `HKeyNormMenu` | `V` | loudness overlay |
| `HKeyChladniMenu` | `>` | Chladni options | `HKeyChladniFull` | `CTRL+g` | Chladni full screen |
| `HKeyChladniWindow` | `CTRL+w` | Chladni window | `HKeyVideoExtraWindow` | `CTRL+e` | video window |
| `HKeyScopeBig` | `=` | oscilloscope full screen | `HKeyScopeToggle` | `.` | next view of the field |
| `HKeyScopeToggleBack` | `,` | previous view of the field | `HKeyScopeWindow` | `)` | scope window |
| `HKeySpectroWindow` | `(` | spectrogram window | `HKeyMilkdropWindow` | `\|` | MilkDrop window |
| `HKeyChladniMenu` | `>` | Chladni options (radio) | `HKeyChladniFull` / `HKeyChladniWindow` | `G` / `*` | Chladni full screen / window (radio) |
| `HKeyVideoFx` | `g` | next effect of the MilkDrop visuals | `HKeyVideoFxBack` | `h` | previous effect |
| `HKeySettings` | `s` | settings | `HKeyAudioDevice` | `&` | choose audio device |
| `HKeyWizard` | `W` | help wizard | `HKeyCheatsheet` | `?` | cheat sheet |
| `HKeyMenus` | `<` | menus index | `HKeyQuit` | `q` | quit |

### Not done yet

- Station lists steer `n` / `b` / `#`, but not yet the presets: the presets always refer to the overall station list.
- The PRESETS menu has no page-jump keys (arrows only).
- The radio is untested on macOS and Windows beyond what is described here.

---

## 12. Audio book mode

The third mode of Mousiki Plus is the music player shaped in an optimized way for listening to **audio books**: the left pane lists the books, the right pane the chapters of the open book (it takes the place of the queue), an **opening book** turns where the disk is, seeking gets faster the longer you hold the key, and the tag editor knows what a book has: author, narrator, chapter.

Everything the audio book player has in common with the music player (progress bar, volume, equalizer, loudness normalization, sleep timer, oscilloscope, spectrogram, sphere, settings, cheat sheet, help wizard, remote control) works as described in chapters 1 to 10. **This chapter only describes what is new or different.** It is a second player inside the same program, like the radio is: the music player keeps its queue, its position and its screen while you are in another mode.

### Switching, setting up and the screen

**Switching.** `SHIFT` and `+` (German keyboard; the `'` key on an English one) goes to the next mode, `SHIFT` and `-` (the `;` key on an English one) to the previous one. The order is music player → radio → audio books by default. **Settings → GENERAL → MODES** has *Use Music Player*, *Use Radio*, *Use Audio Books* (a mode that is off is skipped; one mode always stays on), *Mode Order 1..3* and *Start Mode*. The rows are in the settings of every mode.

**Setting it up.** **Settings → PATHS → AUDIO BOOK PATH** takes **one** folder. Every folder in it (also nested ones) that directly holds audio files is one **book**; its files are the chapters. A single long file (an `.m4b` or `.mp3`, for example) in a folder of its own is a book with one chapter. Under the path a note says that a `.cue` file beside each book records where you last stopped listening. The first time the audio book mode opens, Mousiki scans the folder; **SHIFT+r** scans it again.

**Walking through folders.** The books pane (left) shows one folder level at a time: a folder that only holds audio files is a **book**; a folder that holds other books is shown as `▸ Name` with the number of books below it. `ENTER` on it goes in: the level below lists first the container's own audio files (when it has any, as a book named like the folder, `this folder` in the parent column), then its books and sub folders; the first row `← ..` (`ENTER`) goes back up and keeps the cursor on the folder you came from. While a search (`/`) is typed the list is flat, with every matching book of any level.

<img alt="The main screen of the audio book mode" src="images_audio_book/audio_book_main_ui.jpg" width="510" />

*The audio book player: the books on the left, the chapters on the right, the opening book where the disk is, the meta data of the book and the field for the visualizations.*

<img alt="The main screen of the audio book mode, second view" src="images_audio_book/audio_book_main_ui2.jpg" width="510" />

*The audio book player, a second view of the main screen.*

**The screen** is the music player's screen with these differences:

| Where | Music player | Audio book player |
|---|---|---|
| Disk | The spinning disk | A picture of a woman reading a book, or the cover of the open book (see *Audio book disk* below) |
| Library pane (left) | Titles | **Only folders**: one row per book with its number of chapters. |
| Queue pane (right) | The queue | The **chapters** of the open book |
| Field with the visualizations | Lyrics or a visualization | The notes field: a visualization (sphere, oscilloscope, spectrogram, as in the player). While **no book is loaded** a **stack of books** builds itself up there. |
| Meta data | Title, artist, album, year, … | **Book**, **Author**, **Narrator**, **Chapter** (number and title), **Publisher** (with the year), **Genre**, the **Length** of the whole book and how much of it you have **Heard** (a `+` after the length: not every chapter length is known yet), then sampling, format and file size (no location in this mode) |

#### Audio book disk

**The standard picture**
- A **picture of a woman reading a book** (a grey version of a colour picture with a transparent background), drawn as small braille dots (a dithered 60 x 60 dot field), centred between the left border and the `:` of the separator.
- It is a still picture. The colour wave of the radio's ON AIR sign (from the disk colour to the disk colour end) runs over it **diagonally** from the upper left to the lower right. The wave runs a little slower than the ON AIR sign's.
- **Pixel image:** where the terminal speaks Kitty graphics or Sixel (Windows Terminal 1.22+, Kitty, WezTerm, Ghostty, foot ...), the picture is a **real transparent image** at the full pixel resolution of the field (the original, 494 x 505 pixels, scaled down with an area average; its dark parts are dark grey, its transparent background stays transparent), and the diagonal colour wave runs over it. Without Kitty or Sixel the braille picture is used.
- The image resolution follows *SHIFT+o → Image Resolution* (`ImageScale`) and the protocol *GfxProtocol*, like the oscilloscope's image style. While the picture is an image, the oscilloscope in the audio book mode is drawn in braille.
- Where the visualizations are, a **stack of books** builds itself up in the same braille look while no book is loaded.
- Original image by Kamara Rahmat (iyaniyan) from Unsplash (https://unsplash.com/de/grafiken/young-woman-reading-a-blue-book-on-a-blanket-outdoors-brNfZ1TdBN0).

**Book Cover** (*Settings → GENERAL → AUDIO → **Book Cover***, `BookCover`; replaces the former *Eliment Book* and *Book Pic Image* rows: the field is always there and always a picture)
- *false* shows the standard picture. *true* shows the **cover image of the open book** where its folder holds one: a file named `cover`, `folder`, `front` or `albumart`, else the first picture there (jpg, png, webp, bmp, gif, tif); with no picture file, the cover art inside the first audio file. It is decoded by ffmpeg in the background.
- Like every switch the row changes with `←` / `→`.
- The cover is a real image, so it needs **Sixel or Kitty**. Windows Terminal speaks Sixel only, not Kitty graphics, so Sixel is the right protocol there. If the terminal is not recognised, `OsciImageProtocol=sixel` in `config.txt` forces it.
- When you switch Book Cover on, the status line reports the protocol and the cover file that was found (`book cover: on | sixel | cover: cover.jpg`) or why there is none (`no cover: ffmpeg could not read ...`). If the cover cannot be read, the console log (`t`) has the full path.
- The cover is scaled to fit the field with its own proportions, centred, with a row of room above and below and a column at the sides (the standard picture fills the field). A book without a cover image shows the standard picture.
- The chapter list is always shown in this mode (there is no *Chapter Display* row).

**Colours and contrast**
- ***Book Gradient Wave*** (`BookCoverWave`, `←` / `→` toggle true / false, the row below Book Cover): the cover has the same grey and colour wave; set to *false* it is drawn in its own colours (240 colours, no wave).
- **Cover Contrast** (the same row as in the music player, `CoverContrast=`, 0 to 200 % in steps of 5) adds contrast to the book's cover.


### Books, chapters and the keys

| Key | What it does in the audio book player |
|---|---|
| `ENTER` | On a **book**: opens it, its chapters fill the right pane and the focus moves there. On a **chapter**: plays it. |
| `TAB` | Moves the focus between the books and the chapters (the `◀` marks it). |
| `↑` / `↓` | Move in the pane that has the focus. |
| `/` | Searches the **books** (fuzzy, over the folder names). `ESC` shows all books again. In the **chapter pane** `ESC` moves the focus back to the library pane. In the library pane, **inside a folder**, `←` and `ESC` both go **one step up** in the folder tree (the `← ..` row); at the top level `ESC` shows all books again. |
| `n` / `b` | The next / the previous chapter (asks about a bookmark first, [Bookmarks and book notes](#bookmarks-and-book-notes)). The same happens when a chapter ends (`m`, below, can change that). |
| `m` | Cycles the play mode: **on to the next chapter**, **repeat the chapter**, **stop after the chapter**. |
| `→` / `←` | Seek forward / backward: **5 seconds** with the first press, then **faster and faster the longer the key is held**; after a few seconds one second of holding jumps by minutes, so a long book can be crossed quickly. Releasing the key and pressing it again starts with 5 seconds again. |
| `SHIFT+→` / `SHIFT+←` | Seek forward / backward **one minute**. |
| `CTRL+→` / `CTRL+←` | **Playback speed** faster / slower in steps of 0.05, from **0.5x to 3.0x**. The voice keeps its pitch (the audio is stretched in time, not played faster like a record). A small box **left of the play-mode box** (right of the search bar) shows the speed, `1.0x`, `1.25x` ...; it is as wide as its text and the search bar gives up those columns. The speed is saved at once (`BookSpeed=` in `config.txt`) and is also a row in Settings -> GENERAL -> AUDIO (*Playback Speed*). Times, bookmarks, notes and the progress bar stay in the time of the book itself: at 1.5x a 60-minute chapter still shows 60:00, it just takes 40 minutes. The music player and the radio always play at 1.0x. |
| `°` (other keyboards `&`) | The **CHOOSE AUDIO DEVICE** overlay, as in the player (chapter 10, GENERAL -> AUDIO). |
| `p`, `+` / `-`, `x`, `SHIFT+z`, `SHIFT+e`, `SHIFT+v` | Pause, volume, mute, sleep timer, equalizer, loudness normalization: as in the player. |
| `SHIFT+m` | The **book tag editor** ([The book tag editor](#the-book-tag-editor-shiftm)). |
| `SHIFT+b`, `SHIFT+n`, `SHIFT+l`, `CTRL+SHIFT+u` | A **bookmark**, a **note**, the **notes overlay** and the **undo** of a deleted time stamp ([Bookmarks and book notes](#bookmarks-and-book-notes)). |
| `SHIFT+k` | The **list of time stamps**: the auto-marks, bookmarks and notes of all books ([The list of time stamps](#the-list-of-time-stamps-the-library-overlay-and-the-reading-history)). |
| `SHIFT+s` | The **library overlay**: search pane and books with their chapters ([The list of time stamps](#the-list-of-time-stamps-the-library-overlay-and-the-reading-history)). |
| `SHIFT+h` | The **reading history** ([The list of time stamps](#the-list-of-time-stamps-the-library-overlay-and-the-reading-history)). |
| `ALT+l` (macOS: `SHIFT+j`) | **Chapter marks** and cutting a file into chapters ([Chapter marks and cutting a file into chapters](#chapter-marks-and-cutting-a-file-into-chapters)). |
| `SHIFT+c` | The **file conversion** overlay works on the audio books too; `/f:` searches folders (the way it does in the player). |

### The book tag editor (`SHIFT+m`)

`SHIFT+m` opens a small overlay instead of the meta editor of chapter 7. It is **only an editor**: nothing is fetched, no AcoustID, no MusicBrainz. It shows **one chapter at a time** with seven rows:

| Row | Stored as |
|---|---|
| File name | The file's name (a rename; the extension stays, typing `Chapter 3` gives `Chapter 3.mp3`) |
| Book title | the `album` tag |
| Author | the `artist` and `album_artist` tags |
| Narrator | the book's `.cue` file (`REM NARRATOR`), also the `composer` and `narrator` tags (many taggers keep the narrator as the composer) |
| Chapter | the `title` tag |
| Publisher, Year | the `publisher` and `date` tags: one row, written like `Penguin, 2019` (a last part with four digits is the year) |
| Genre | the `genre` tag |

`↑` / `↓` pick a row, `ENTER` types into it (a second `ENTER` puts the cursor away; the usual text keys work: `SHIFT+←/→` mark, `CTRL+C/X/V`, `HOME`, `END`). A changed row is drawn in the header colour. `←` / `→` go to the other chapters (with unsaved changes they ask you to save or drop them first). `s` writes this chapter, `d` drops the changes. **`a`** writes the changed **book rows** (book title, author, narrator, publisher + year, genre) to **every chapter** of the book in one go; the chapter title stays each chapter's own. **The file name row** edits the name only: the ending (`.mp3`, `.m4a`, …) is shown after it and cannot be changed. **The chapter number always goes in front of the name** (`01 Dune`, `02 Dune`, …): the folder is sorted by name, so the number keeps the chapters in their order however the titles are changed.

With `a` a changed file name becomes the base of **all** files and every file gets its number in front; before it does so, the editor says it in the note rows and waits for `y` (rename all) or `n` (back). With `s` the renamed chapter gets its chapter number in front of the new name. **A number that is there already is not added twice:** the editor looks at all file names of the folder; if every name starts with its own number, that number stays; if every name **ends** with its own number (`Dune 01`), the numbers are **removed from the end and put in front** of **every** file of the folder (`01 Dune`) - with a warning that says why (to keep the track order from getting jumbled) and waits for `y` / `n`. A number you type yourself in front (or at the end, where the folder has them) is not doubled.

The bookmarks, the auto-mark, the chapter marks and the notes follow the new file names. The files are renamed in two steps, so a chapter may take the name another one has just left, and if anything fails every file is put back. The legend of the editor is centred in several rows, in the colour of the bottom border. `ESC` leaves; with unsaved changes it asks `y` save / `n` discard / `ESC` keep editing.

Every file is a copy through `ffmpeg -c copy` (the audio is not touched), one file per frame, so the screen stays alive while a whole book is written. **Narrator, publisher and year** are also written to the book's **`.cue` file** (`<book folder>/<folder name>.cue`: `REM NARRATOR "…"`, `REM PUBLISHER "…"`, `REM DATE 2019`, and with `a` also `TITLE` / `PERFORMER`), and the cue is read first, so they survive in a **WAV** file, which has no tags for them. Other lines in the cue are kept as they are. A file that is being played cannot be replaced on Windows (the status line says so); pause or pick another chapter first. The tag values shown in the chapter pane and the meta data block are read again afterwards.

### Bookmarks and book notes

A book carries **three kinds of time stamps**. They all live in the book's own files and all of them can be listed ([The list of time stamps](#the-list-of-time-stamps-the-library-overlay-and-the-reading-history)), played from and deleted:

| Kind | What it is | Where it is kept |
|---|---|---|
| **Auto-mark** | Where you stopped listening. The program writes it by itself every 30 seconds while a chapter plays, when you pause and when you leave (change the chapter, switch the mode, quit). A book has one. | `REM AUTOMARK "Dune 01.wav" 1234.5 <date>` in the `.cue` |
| **Bookmark** | A place you set on purpose. A book (and a chapter) may carry **many**; they are numbered automatically: *Bookmark 1*, *Bookmark 2* … in the order they were set. | `REM BOOKMARK "Dune 01.wav" 1234.5 <date>` in the `.cue` |
| **Note** | A bookmark **with a text** ([Bookmarks and book notes](#bookmarks-and-book-notes), below). A note works like a bookmark; if it has no title it is numbered automatically: *Note 1*, *Note 2* … | `<folder>_notes.txt` |

In the chapter pane the chapter that carries the newest bookmark is drawn in the **header colour** with a `◆` in front of its title. When you open the book (`ENTER`), the cursor is on it.

| Key / event | What happens |
|---|---|
| `SHIFT+b` | Sets a bookmark **right now** (chapter and exact time); the status line says which number it got. Several bookmarks can be set in a book and in one chapter. |
| `d` (chapter pane) | **Deletes the bookmark** of the chosen chapter: a small overlay asks first (`y` / `ENTER` delete, `n` / `ESC` keep). `CTRL+SHIFT+u` brings it back. |
| `n`, `b`, `ENTER` on another chapter | Before the chapter changes, a question asks **Set a bookmark here?** with the chapter and the exact time (`mm:ss` or `h:mm:ss`) and what you are about to do. `y` / `ENTER` sets it, `n` does not, `ESC` stays where you are (the audio goes on). **The audio is paused while the question is open.** |
| `SHIFT` and `+` / `SHIFT` and `-` (another mode), `q` (quit) | The same question first (for `q`: *Really want to quit Mousiki?*), then the mode switches or Mousiki quits. |
| `ENTER` on a chapter that was left and **not bookmarked** (it only carries the auto-mark) | The question **Do you want to continue where you left?** with the time: **`y`** / `ENTER` **Continue** there: the chapter starts at the auto-mark (from there you can listen on or set a bookmark by hand). **`n`** **Leave, but keep the auto-mark**: nothing is played, the auto-mark stays as it is. **`b`** **Convert auto-mark to bookmark and leave**: the auto-mark becomes a regular bookmark (kept for good), nothing is played. Only *yes* starts the chapter; after a leave you open the chapter again on purpose. `ESC` cancels like `n`. |
| `ENTER` on a chapter with **one bookmark** | The **Resume** overlay: *right on the spot*, *10 / 20 / 30 / 60 seconds before* (each with the time it jumps to), or *the start of the chapter*. `↑` / `↓` and `ENTER`, or `1` to `6`; `ESC` does not play it (the chapter that was paused for the question goes on). `n` / `b` arriving at the chapter show it as well. |
| `ENTER` on a chapter with **several time stamps** (a bookmark and the auto-mark, or more bookmarks) | An overlay lists them with their time: **Auto-mark**, **Bookmark 1**, **Bookmark 2** …, the notes of the chapter by their title (or *Note 1* …) and *the start of the chapter*. `↑` / `↓` and `ENTER`, or `1` to `9`; the choice opens the Resume overlay above. An auto-mark within five seconds of a bookmark is the same place and is not listed twice. |
| `CTRL+SHIFT+u` | **Undo**: brings back the last deleted time stamp (bookmark, note or auto-mark), at its old place in the list. Up to 30 deletions are remembered, newest first; it works in the book window, in the `SHIFT+k` list and in the notes overlay. |

*Settings → GENERAL → BOOKMARKS → Ask for Bookmark* switches the question *Set a bookmark here?* off (`BookmarkAsk=false`); `SHIFT+b` still works and the auto-mark is written in any case.

**Notes.** A note is a title and a text that belongs to a point in a chapter. **The point is the time at which you pressed `SHIFT+n`**, not the time at which you save: it is shown in the editor's header (*set when SHIFT+n was pressed* where there is room). The header and the line under a shown note are `chapter  @ h:mm:ss`; when the field is narrow the **chapter name is cut (`...`) and the time stamp always stays whole** and stays while you type, also when the chapter changes meanwhile.

| Key | What it does |
|---|---|
| `SHIFT+n` | **Writes a note** at the current time. The field of the visualizations turns into the editor: the first line is the **title**, `ENTER` goes on to the text (`ENTER` is a new line there, `↑` / `↓` change the line, the usual text keys work). The audio goes on. `CTRL+SHIFT+s` saves (the legend under the editor wraps to the width of the field). `ESC` stops the typing; then `SHIFT+s` saves, `ENTER` types on and `ESC` again discards (it asks `y` / `n` when there is text). Long lines wrap to the width of the field or the overlay (only on the screen, the text keeps its lines); `CTRL+C` copies instead of ending the program: in the editor the marked text (nothing marked: the whole text), on a note that is shown in the field or chosen in the notes overlay the whole note. |
| `CTRL+n` | **Small field ↔ big overlay.** In the small field (while you write a note, or while one is shown) `CTRL+n` opens the **big notes overlay** with the same note: the text and the caret stay where they are and you go on writing in the right pane. A note that is only shown is opened there for editing; with no note in the field a new one starts there. In the overlay's editor `CTRL+n` goes back to the small field. |
| `SHIFT+s` / `SHIFT+k` / `SHIFT+m` / `SHIFT+l` (in one of these overlays) | The library overlay, the time stamp list, the tag editor and the notes overlay **switch to each other** without closing first (not while something is typed or asked; the tag editor with unsaved changes asks first). The key of the overlay that is open closes it, as before. |
| `.` / `,` | Switch the field between the notes and the visualizations (forward / backward); a note that is shown is put away by `.`, and the view that was on before the note (sphere, oscilloscope, spectrogram or lyrics) comes back. `,` on a note that is shown (for example right after saving it) **writes it again**: the note opens in the editor. |
| `SHIFT+l` | The **notes overlay**, a big window. **The window fills the whole terminal.** **Left:** every note with its chapter number, file name, time and title (the bookmarks and the auto-marks are in the [list of time stamps](#the-list-of-time-stamps-the-library-overlay-and-the-reading-history) as well). **Right:** the chosen note. `↑` / `↓` choose. `ENTER` (or `t`) **changes the note right there** (see below). **`f`** shows the note in the field of the main screen (the overlay closes). **`SHIFT+p`** opens the note and **starts playing from that point**; the overlay stays, and the note is in the field once you close it. The right pane becomes the editor (title, then the text; the keys are those of the editor in the field: `ENTER` new line, `CTRL+SHIFT+s` saves, `ESC` stops typing, then `SHIFT+s` saves or `ESC` throws it away) and the list stays visible.<br><br>**`n`** writes a **new note** at the point that plays, also in the overlay.<br><br>`x` deletes a note (asks `y` / `n`; `CTRL+SHIFT+u` brings it back). **`SHIFT+t`** sorts the list: by **chapter** with the highest chapter and, inside a chapter, the furthest time on top (the default), or by the **last edit**, the most recently written or changed note first (notes without a date come last); `ESC` closes the window and the next one opens in the chapter order again. `ESC` closes. The legend below the window is a small table like the legends of the meta editor: the group names (*List*, *Note*, *File*) in the header colour, the keys and their descriptions in the legend and command colours. |
| `SHIFT+e` / `SHIFT+i` (in the overlay) | **Export / import** the notes: a path field appears (the file `<folder>_notes_export.txt` in the folder **`notes`** inside the book folder is suggested; the folder is made when the file is written); `ENTER` does it. An import adds only the notes you do not have yet and says how many it added. |

The notes are saved in **`<book folder>/<folder name>_notes.txt`**, a text file you can read and edit by hand:

```
=== Dune 01.wav | 0:12:34 | The title of the note
the text of the note,
as many lines as it takes
```

While a chapter plays and passes the time of a note, the note **shows itself in the field** (for 20 seconds, or until the chapter changes); the oscilloscope and spectrogram are shown whenever no note is. A text line that starts with `===` is written with a space in front of it.

<img alt="A note shown in the field of the visualizations on the audio book main screen" src="images_audio_book/audio_book_main_ui_notes.jpg" width="510" />

*The main screen while a note is shown in the field of the visualizations (it appears when the playback passes it, or with `f` / `,`).*

<img alt="The big notes editor over the audio book main screen" src="images_audio_book/audio_book_main_ui_notes_big_editor.jpg" width="510" />

*The big notes overlay (`SHIFT+l`, or `CTRL+n` from the small field) with the note being edited in the right pane.*

### The list of time stamps, the library overlay and the reading history

A book has an **auto-mark**, any number of **bookmarks** and **notes** ([Bookmarks and book notes](#bookmarks-and-book-notes)). Three big windows help to find your way around the books. Like the notes overlay they fill the whole terminal and have their legend in the table of the meta editor's legends: categories in the header colour, then the keys with their descriptions (list of time stamps: *List*, *Time stamp*; library overlay: *Open*, *Play*, *Find*; chapter marks: *Marks*, *Listen*, *Cut*).

**The list of time stamps (`SHIFT+k`).** Every auto-mark, bookmark and note of every book, one row each: when it was set (notes have no date: `-`), the **TYPE** (*Auto-mark*, *Bookmark* or *Note*), the book, the chapter (a bookmark with its number, a note with its title or number) and the time; the newest first, the notes after them. `↑` / `↓` choose (`SHIFT+↑` / `SHIFT+↓` turn a page). **`ENTER`** opens that book, goes to its chapter and shows the *Resume* choices of [Bookmarks and book notes](#bookmarks-and-book-notes) (after the usual question about a bookmark where you are). **`SHIFT+p`** opens the book and plays at once from the time stamp; the list stays open. **`SHIFT+b`** converts an **auto-mark** into a regular bookmark (the row turns into *Bookmark N*).

**`SHIFT+t`** switches the sorting: **by the date the time stamp was set** (the newest first; the default; a note counts from the day it was written, older notes have no date: `-`) or **by book** (the books A-Z; inside a book the **highest chapter first**, inside a chapter the **furthest mark first**, so the top row of a book is how far you have come). `ESC` goes back to the date sorting and closes the list. **`SHIFT+d`** discards the chosen time stamp of **any** kind: a warning in the header colour says so, `y` does it, anything else cancels. **`CTRL+SHIFT+u`** brings the last discarded time stamp back (up to 30). `ESC` (or `SHIFT+k` again) closes.

<img alt="The list of auto-marks, bookmarks and notes of all books" src="images_audio_book/bookmarks_automark_notes_overlay.jpg" width="510" />

*The list of time stamps (`SHIFT+k`): auto-marks, bookmarks and notes of every book with the TYPE column.*

**The library overlay (`SHIFT+s`).** A big window made like the folder overlay of the player: the **search pane** on top (`/` types, the words narrow the list, `ESC` / `ENTER` / `TAB` leave the field) and the **audio book pane** below it: the book folder and its books with their number of chapters. `ENTER` (or `→`) on a book **opens it and inserts its chapters** below it, `←` closes it again (or goes up to the book). A `◆` in front of a chapter marks a bookmark. The book that is open in the chapter pane is opened already. **`ENTER` on a chapter** plays it (the question about a bookmark comes first, then the continue question, the Resume choices or the list of time stamps if the chapter carries any), **`CTRL+p`** plays it from the start at once and the overlay stays, **`f`** opens the book in the chapter pane and closes the overlay. `SHIFT+↑` / `SHIFT+↓` turn a page. `ESC` or `SHIFT+s` closes. The playback keys (pause, seek, volume) work while it is open.

<img alt="The library overlay of the audio book mode with the search pane" src="images_audio_book/search_overlay.jpg" width="510" />

*The library overlay (`SHIFT+s`): the search pane on top, the books below with their chapters inserted.*

**The reading history (`SHIFT+h`).** The listening history of the player, made for books and kept in its own file, **`reading_history.json`**, next to `history.json`. Every chapter you listen to is recorded with the book as its "artist" and "playlist". Four tabs (`←` / `→` or `1` to `4`): **HISTORY** (the last plays: when, chapter, book, length, whether it was played to the end or skipped), **TOP CHAPTERS**, **TOP BOOKS** (how often and how long each book was heard) and **HABITS** (when you listen). `ENTER` on a chapter of the history opens its book and plays it. `ESC` closes. (The history is switched off for everything with *History* off in the settings, as in the player.)

### Audio book files with chapters inside (.m4b, .mka, MP3 with chapters)

The usual audio book file is an **`.m4b`**: one long file (or a few) with the chapter list **inside** it. The audio book mode reads that list with `ffprobe` when a book is opened and shows **every embedded chapter as a row of the chapter pane**, with its own title and length, exactly like a separate audio file in a folder: the same numbering, the `◆` bookmark sign, `n` / `b` and `ENTER`, the question about a bookmark when leaving, the resume choices and the list of time stamps. The same goes for **Matroska audio (`.mka`)** and **MP3 files with chapter frames**.

- **Playing:** `ENTER` on a chapter starts the file at the chapter's start (when the file already plays, the position just jumps there). `n` / `b` go to the next / previous chapter; inside one file that is a jump, with the next file it is a new file as before. The chapter shown in the book block is `3/12  Title`.
- **Play mode:** *on to the next chapter* just plays on (the file does not stop at a chapter's end, there is no gap); *repeat the chapter* jumps back to the start of the **chapter** when it ends; *stop after the chapter* **pauses where the next chapter starts** (`p` goes on).
- **Bookmarks, auto-mark and notes** belong to the file and the second, as always, and show up on the chapter row that holds that second. The chapter marks (`ALT+l`) and the cutting work on the file, as for any long file.
- **Which files are asked:** every `.m4b` / `.mka` and any file of a book that has at most two files (a long `.mp3` or `.m4a`); a folder of many files is not probed one by one (12 files at most per opening of a book), so a big folder of ordinary tracks opens fast. A file with fewer than two chapters is one row. Chapters shorter than one second are merged into the one before.
- **Limits:** the chapter titles come from the file and **cannot be edited or renamed** in Mousiki (the tag editor edits the file's tags); the time shown in the progress bar is the position in the **file**, not in the chapter; the book list's "chapters" count is the number of files.

### Chapter marks and cutting a file into chapters

A book often is **one long file**. `ALT+l` (macOS: `SHIFT+j`; the key of the lyrics timing in the player) opens the **chapter marks** of the chapter that plays; if nothing plays, the chapter under the cursor starts. A big window shows where you are (`playing at 0:12:34 of 1:20:00`), and a list of the marks: number, time, title, length; the part you are in is marked with a `▶`. You set marks while you listen:

| Key | What it does |
|---|---|
| `m` | **Marks the point you are listening at.** The first mark also adds the start (`0:00:00`, *Chapter 1*). A new mark gets the **standard title "Chapter N"** (N is the number of the chapter at that place; the standard titles are renumbered when a mark is inserted), and the title field opens with the title selected: `ENTER` keeps it, typing replaces it. |
| `a` | Adds a mark **by its time**, typed as `h:mm:ss` (or `m:ss`; the field starts with the current time, selected); then the title field. |
| `t` / `r` | Change the **time** (`h:mm:ss`) or the **title** of the chosen mark. The first mark always stays at `0:00:00`. |
| `x` | Deletes the mark (asks `y` / `n`). |
| `←` / `→` | **Seek** as in the player: 5 seconds at first, **faster and faster the longer the key is held**, up to jumps of minutes; `p` pauses, `+` / `-` change the volume. |
| `ENTER` | Plays from the chosen mark. |
| `c` | **Cuts the file** (below). |
| `SHIFT+d` | **Deletes the backup** (below). |
| `ESC` | Closes (the marks are saved in the book's `.cue` after every change, as `REM CHAPTER "Dune.wav" 3723.5 "Chapter 4"` lines, and are there when you come back). |

**Cutting.** `c` asks once (`y` / `n`) how many chapters the file becomes. **`t`** answers yes **and trims the blank audio** at the edges of the parts: ffmpeg (`silencedetect`, -50 dB, stretches of 2.5 s or more) looks for silence at the start and the end of every part, and a blank of, say, 10 s is cut down to **2 s** (the blank at the end of one part and at the start of the next are each trimmed). The audio itself loses nothing (see below). A part that is blank nearly all through is left alone. Bookmarks, the auto-mark and notes follow the new times: a place inside the removed blank moves to the edge of its part. The status row says how many parts were trimmed. Then `ffmpeg` copies the parts **without re-encoding** (`-c copy`, the audio is not touched -- only FLAC parts are written as FLAC again, which loses nothing, so that each has its own length; the tags of the file are copied, and each part gets its chapter title as title tag and its number as track) into the book folder as **`01 Chapter 1.wav`, `02 The Storm.wav`, …** (the number comes first so the natural order is the order of the book; characters a file system refuses are left out of the title). The playback of that file stops while the cut runs (one part per frame, the screen stays alive). If anything fails, the new files are removed again and the original is untouched.

**The backup.** When all parts are written, the original is renamed to **`Dune.wav.mousiki-backup`** in the book folder (it has no audio ending, so the library does not list it as a book or a chapter) and **stays there until you delete it on purpose**: `SHIFT+d` in the chapter marks window shows how many files and how much space they take, and asks `y` / `n` (*the uncut original is gone then*). Mousiki lets go of the file itself first (the decoder that plays or analyses a long file is told to close it). If another program still holds the file (a virus scanner, a sync client) Mousiki **waits for it for up to 90 seconds** (the status row counts the seconds) before it gives up with the system's reason; nothing is changed then. A book with a backup says so in the status row of the window. To get the original back, delete the new parts and remove the `.mousiki-backup` ending by hand.

**Bookmark and notes follow the cut.** The bookmark and every note that pointed into the cut file are moved to the part that holds their place, with the time inside that part (a note at 0:25:00 of the old file, with a chapter starting at 0:10:00, is at 0:15:00 of the new second chapter). Bookmarks and notes in other files are not touched; the marks that were used up are removed from the `.cue`. The library is scanned again, so the new chapters show up in the chapter pane at once.

### Settings in the audio book mode

The settings are the same screen as in the other modes, with the rows that make no sense for a book left out (and *Ask for Bookmark* added under BOOKMARKS): the GENERAL tab has no *Playback*, no lyrics switches, but *Playback Speed* under AUDIO (the same value as `CTRL+←` / `CTRL+→`); the ANIMA/VIZ tab no lyrics rows and no *Disk Speed*, but *Notes/Viz Default*, *When No Notes Show* and the *Viz/Notes Order* (**Viz Order 1 … 5**: sphere, osci, spectro, notes and milkdrop -- the book has no video view) and the **MILKDROP** block. The PATHS tab is the same in every mode.

**MilkDrop in the audio book.** The book's field has the **MilkDrop view** too (`.` reaches it, `:` opens the visuals overlay; see [MilkDrop visuals](#milkdrop-visuals)). Its options belong to the book's own look (`audiobook_config.txt`): the book can show other presets, at another frame rate, or none at all, while the music player keeps its own.

**Force Note** (`BookForceNote=`, default **on**; category TOGGLE VIZ/NOTES): while a note is shown or written in the field, only the note is drawn there -- a MilkDrop picture that is the field's view is not drawn behind it. With it off, a note that is only shown does not appear while MilkDrop fills the field (a picture is a layer over the text, so the two cannot share the place); a note you are writing always does. The audio book's `:` overlay has no *Override Individual Settings* row (there are no individual settings per track).

**Multi-Viz in the audio book.** The category MULTI-VIZ (*Multi-Viz*, *Main Viz*, *2nd Viz*, *3rd Viz*; right below TOGGLE VIZ/NOTES) works as in the music player: on a very wide window the *Viz/Notes* field is split into up to three panes (the first one as the field is set, with the notes; the others the oscilloscope, the spectrogram, the sphere, MilkDrop or the Chladni figures -- there is no video in the book). A note that is shown or written takes the first pane only. The settings belong to the book's own look (`audiobook_config.txt`).

**Rows with the book's own names.** A few rows carry other names in the audio book mode, with the same meaning as in the music player: *Viz/Notes Field* (= *Viz/Lyrics Field*, the field under the meta data: the book's notes, the oscilloscope, the spectrogram, the sphere), *Use Book Notes* (= *Use Lyrics Engine*: the notes view takes part in the `,` / `.` cycle), *Notes/Viz Default* (= *Lyrics/Viz Default*, `NoLyricsViz` / `LyricViz` keys), *When No Notes Show* (= *When No Lyrics Show*) and *Viz Order 1* to *4* (the order of the views in the cycle; the player has five). *Mode Order 1* to *3* is the order of the modes in the mode switch. *Normalize Volume* is the same switch as the first row of the `SHIFT+v` overlay, and *Book Gradient Wave* is described under *Colours and contrast* in [Switching, setting up and the screen](#switching-setting-up-and-the-screen).

**The audio book mode has its own look.** Its colours and theme, the border characters, which elements and visualizations are shown (with their oscilloscope and spectrogram settings), the volume bar, the disk and spectrum tuning, the list display (*Show meta data only*), the play mode and the sound (loudness normalization, equalizer, stereo / mono) are kept apart from the music player's and the radio's, in **`audiobook_config.txt`** next to `config.txt` (same notation, only these lines). It starts with the theme **Rose Pine** (a profile that is still an untouched copy of the player's look gets it, too); from then on a theme picked or a colour changed in the audio book mode changes nothing in the other modes and the other way round. Everything that concerns all players stays shared in `config.txt`: the paths (library, download, playlists, history, conversion, audio books), the hotkeys, the mode switches and their order, Black Background, the remote app, buffer size, media keys and the like. The radio keeps its own look in `radio_config.txt` as before.

---

## 13. Remote & CLI Control

Three ways to control Mousiki without the main keys: **from outside** with `mousiki --cmd ...` (a window manager's key binding, a script, SSH), **from a phone** (the remote app) and **from inside** with the command line (CLI: `/c:` in the search bar, or the bottom pane of the console `t`; see *The command line (CLI)* below). The outside commands and the CLI share most commands.

A running Mousiki (player, radio **or** audio book player) can be controlled from outside with the same program:

```
mousiki --cmd next             mousiki --cmd volume 60       mousiki --cmd seek +10
mousiki --status               what is playing (state, title, artist, volume, playback mode ...)
mousiki --cmd --help           the list of commands (also: mousiki --cmd help, mousiki --remote-help)
mousiki --remote-info          address and PIN of the remote app (13.1)
mousiki --help / --version     the command line options / the version
mousiki --info                 version, system, programs and libraries with their versions
mousiki --selftest-fetch       the fetch health check (below)
```

**Fetch health check.** `mousiki --selftest-fetch` (in a terminal; no window, no sound) checks everything Mousiki fetches or downloads and prints one line per check: `OK`, `WARN` (works partly or is optional, e.g. no `yt-dlp` or `fpcalc`), `FAIL` (that part cannot do its job right now) or `SKIP`. It tests the two lyrics sources (Better Lyrics and LRCLIB) with a lookup of a famous song, MusicBrainz and the Cover Art Archive with a famous album, the GitHub releases page of the update check, the helper programs (`ffmpeg`, `ffprobe`, `yt-dlp`, `fpcalc`), the helper scripts, and whether the downloads pinned for the kanji reader still exist on their servers. Options: `--offline` (only what needs no internet), `--verify-pins` (downloads the pinned files and compares their SHA-256), `--only lyrics,cover,update,tools,pins,scripts` and `--json`. The exit code is 0 when nothing FAILed. Use it first when lyrics or covers suddenly stop arriving: a website that changed its address or went down shows up here in seconds, and network failures that happen only once are simply a reason to run it again. The same program is `scripts/selftest_fetch.py` (`python3 scripts/selftest_fetch.py`).

**Checksum failures.** Downloads that are pinned (the kanji reader on Windows or with `setup.sh --with-kanji`, SDL2, the SID player of `setup.sh`) are compared with their SHA-256 before anything is installed. A damaged download is tried a second time; if the checksum still differs, nothing is installed, the message names the expected and the received checksum, and Mousiki simply works without that optional part. Run the installer again later; if it keeps failing, the file on the server is not the one that version of Mousiki was built with (update Mousiki, or report it on GitHub). Never install such a file by hand.

Commands: `play-pause`, `play`, `pause`, `stop`, `next`, `prev`, `shuffle` (player: shuffle next; radio: a random station), `volume-up`, `volume-down` (optional number, default 5), `volume <0-100>` (`+10` / `-10` change it), `mute`, `unmute`, `toggle-mute`, `seek <seconds>` (`-30` jumps back; in the radio inside the timeshift buffer), `live` (radio), `playback-mode` (player: the next play mode like `m`; radio: S ↔ L like `m`), `wizard` (opens / closes the help wizard), `switch-mode`, `quit`. Exit code: 0 sent, 1 nothing running, 2 wrong command or value.

**Keyboards without media keys.** Mousiki itself only sees keys while its terminal has the focus. For keys that work everywhere, bind **any key combination you like** in your system to a `mousiki --cmd ...` line:

| System | Where |
|---|---|
| GNOME | Settings -> Keyboard -> Custom Shortcuts: name *Mousiki next*, command `mousiki --cmd next`, shortcut e.g. `Ctrl+Alt+Right` |
| KDE Plasma | System Settings -> Shortcuts -> Add Command |
| i3 / sway | `bindsym Ctrl+Mod1+Right exec mousiki --cmd next` in the config file |
| Hyprland | `bind = CTRL ALT, Right, exec, mousiki --cmd next` |
| Windows | AutoHotkey: `^!Right::Run "mousiki.exe" --cmd next, , Hide` |
| macOS | Shortcuts app (action *Run Shell Script*, then a keyboard shortcut) or skhd: `ctrl + alt - right : mousiki --cmd next` |

How it works: the program keeps a small folder `control/` in the config folder. The client writes one command file; the running Mousiki reads and deletes it (about ten times a second) and writes `status` once a second. Only the fixed command names above with a short number are accepted; anything else is ignored.

### The command line (CLI)

Inside Mousiki commands can be typed, scripted, started by a timer or by an event, and sent from outside (a shell, Home Assistant). The player and the audio book player share one language; the radio has its own commands (*The command line in the radio*, below). **Every command answers with what happened**, not just "ok". Two places to type, one interpreter:

- **`/c:` in the search bar**: press the search key, type `c:`; the bar is labelled **COMMAND LINE**, the list below stays as it was. `ENTER` runs the line, the reply shows in the top border of the bar (a long reply such as `status` **scrolls** like a long title) and the bar stays open for the next command. `ESC` leaves, like clearing any other search.
- While `/c:` is on, the **library pane shows COMMAND HISTORY / OUTPUT**: the lines you typed and their replies, the newest at the bottom, in place of the title list (a hint while it is empty; the console `t` keeps the whole history). **`SHIFT+↑` / `SHIFT+↓` scroll** the output back and forth (the bottom border shows `scrolled up n`; a new command jumps back to the newest line). `queue` lists the whole queue (100 titles at most) and says that file names are shown for local files. `ESC` brings the list back. With `/cs:words` the library pane lists the **matching scripts** with their first command (`morning   volume 60`) and the count at the bottom; `ENTER` opens them in the script overlay.
- **The console (`t`), third pane COMMAND LINE** at the very bottom: `TAB` moves to it, then every key is typed (`t` is text there), `ENTER` runs, `ESC` clears the line, a second `ESC` closes the console. It shows the last four reply lines (`SHIFT+↑` / `SHIFT+↓` scroll them); the log pane above shows what the commands logged (also `CLI error:` lines of scripts and timers, and the full `help`): the place to look when a script does not do what you expect.

Keys in both: `↑` / `↓` recall earlier lines (the last 100), **`CTRL+RIGHT` completes** (not `TAB`; `CTRL+RIGHT` is not a word jump in a command line): the first word to a command or alias (several candidates: up to what they share, the candidates in the reply), the text after `play`, `queue` or `search` to the title of the best local match, the word after `run` to a script, after `set` / `get` to a setting, after `help` to a command.

<img alt="The console (`t`): CONSOLE / LOGS, STATUS MESSAGES and COMMAND LINE" src="images/log_status_cli.jpg" width="850" />

**A line is a chain**: commands separated by `;` run one after the other (`volume 30; wait 2s; next`). An error ends the chain. Quotes keep a `;` or spaces together (`play "beta;tune"`).

| Command | What it does |
|---|---|
| `play-pause` (`toggle`), `pause`, `stop`, `next` (`skip`), `prev`, `shuffle` | as the keys / `mousiki --cmd`; `play` alone resumes |
| `volume 60`, `volume +10` (`vol`), `volume-up [n]`, `volume-down [n]`, `mute`, `unmute`, `toggle-mute` | volume and mute |
| `seek -30`, `seek +60` | jump in seconds |
| `playback-mode` (`m`), `switch-mode [-1]`, `wizard` | like their keys |
| `play <words>` | play the first local title that matches (like a `/` search) |
| `queue`, `queue <words>` (`q`), `queue next <words>`, `queue remove <n>`, `queue shuffle`, `queue clear` | the queue: show it (the output ends with the saved playlists its titles came from); add the first match to the end / as the next title; remove title n; shuffle; clear |
| `search <words>` (`s`) | filter the local list as `/l:` does; `search` alone clears the filter |
| `playlists`, `playlist <n>`, `track <n>`, `book-open <n>` | the playlists with numbers; queue playlist n; play title n of the list (a number the list does not have is an error: `track 99: no such title (the list has 3)`); audio book: open row n of the library tree |
| `load <file>` | add the titles of a playlist file (`.m3u`, `.m3u8`, `.pls`, or `.txt` with one path per line) from **any folder** to the queue; give the **full path** (in quotes if it holds a `;`). Relative paths *inside* the file count from the file's folder; web addresses and missing files are skipped. **Nothing is saved** to the playlist folder. It starts playing only when nothing is loaded; to replace the queue: `force clear-queue; load <file>` (e.g. `mousiki --query "force clear-queue; load /home/me/list.m3u"`). Not from the network |
| `status` (`now`), `get <what>` | what plays now; one value: `volume`, `state`, `title`, `artist`, `album`, `position`, `duration`, `queue`, `mode`, `muted`, or any setting `settings` lists |
| `set <setting> <value>`, `settings [words]` | change and **save** a flag (`on` / `off` / `toggle`) or number setting (`set VideoGradientSaturation 60`); `settings` lists the ones that can be changed. Texts, colours, paths, keys and the remote app's address, port and PIN cannot be reached |
| `open <where>` | `console`, `settings`, `cheatsheet`, `wizard`, `history`, `queue`, `folders`, `equalizer`, `playlist`, `scripts` |
| `window <scope\|spectro\|milkdrop\|chladni\|video\|all> [on\|off\|toggle]` (`windows`) | the extra visualisation windows (oscilloscope, spectrogram, MilkDrop, Chladni figures, video), one by one or **all at once** (`window all`, `window all off`; without `on` / `off` it toggles; `mousiki --cmd window all` works from outside too) |
| `edit [script]` | open the script overlay (below), on that script |
| `filter`, `filter add <name> <query>`, `filter save <name> <query>`, `filter remove <name>`, `filter use <name>`, `filter off` | the **library filters** of `SHIFT+t` (see *Library filters* below): `add` makes one for this session only, `save` a permanent one (kept in `cli/filters.txt`); `use` shows one in the library pane now, `off` goes back to the folder order; alone: the list |
| `rescan` | scan the music folders again |
| `info` | version, build, system, terminal, sound device, the programs Mousiki calls (ffmpeg, yt-dlp, Python ...) and the libraries with their versions; takes a few seconds; not from the network. Without a running Mousiki: `mousiki --info`. It shows file paths (with your user name): look through it before posting it |
| `library-check` | open the Messy Library? report (Settings → GENERAL); the check runs in the background, `mousiki --status library_check` shows `running` / `done` |
| `update`, `update yt-dlp` | `update` compares the installed yt-dlp with the newest release (the answer follows in the status line, the console log and the list of the command line); `update yt-dlp` **updates** it (`yt-dlp -U`; a pip copy with pip; a copy that a package manager owns is left alone and the answer names its command). In a script or timer it needs `force update yt-dlp`; not from the network. The radio's command line has both too (`update yt-dlp` only when typed there, not from a script; the standalone `mousiki_radio` build has no scripts folder and says so) |
| `echo <text>`, `log <text>` | write text (a script's message) / into the log of the console |
| `wait <time>` | the chain or script waits (`5`, `5s`, `2m`, `1h30m`; at most 1 h; `sleep` is the same) |
| `in <time> <command>`, `timers`, `cancel [n \| all]` | run a command later (`in 45m pause`, up to 24 h, 50 timers); list them; cancel one or all |
| `if <condition> <command>` | run the command only when the condition holds: `playing`, `paused`, `stopped`, `muted`, `unmuted`, `queue-empty`, `queue-nonempty`, `volume>50`, `volume<50`, `volume=50`, `position>60` ... (`!` or `not` in front negates) |
| `run <script>`, `scripts` | run a script of the cli folder; list the scripts |
| `alias <name> = <commands>`, `alias`, `unalias <name>` | a short name for a chain (`alias night = volume 25; in 45m pause`), kept in `aliases.cli`; text after the alias name is added to its last command |
| `hooks` | list the event hooks of `hooks.cli` (below) |
| `clear-queue`, `quit`, `force <command>`, `yes` | see *Safety* |
| `clear`, `help [command]` | clear the reply rows; list the commands (in the output pane; from outside, `mousiki --query help`: as the answer) or explain one |

**A command that starts a title waits for it.** A title loads in the background (a moment for a file, longer for a video or an online title). `next`, `prev`, `shuffle`, `track <n>` and `play <words>` therefore wait while another title is still loading (up to 4 seconds), and they answer when the new title is playing -- with the title that really plays and, for `next` / `prev`, `(was: ...)` for the one before. The commands after them in the chain or script wait as well, so `next; next; get title` skips two titles and `play beta; seek 30` seeks in *beta* (before this was done, a command that came while a title loaded was dropped, and the answer named the old title). `mousiki --query next` answers when the title is there (after 4 s with `the title is still loading`).

**What the replies look like.** Examples with the playlist *Meow-Music* (Kaneko Ayano: *Sayōnara anata* / さよーならあなた, *Romance sengen*; The Smashing Pumpkins: *Tonight, Tonight*, *Cupid de Locke*; the part before the dash is the folder name of the title):

| You type | Reply |
|---|---|
| `playlists` | `1. Meow-Music` |
| `playlist 1` | `playlist 1 queued: 4 titles  now: ...` |
| `play tonight` | `playing Tonight, Tonight - The Smashing Pumpkins` |
| `pause` | `paused: Tonight, Tonight - The Smashing Pumpkins  01:23/04:14  vol 60%` (a second `pause`: `already paused: ...`) |
| `stop` | `paused (stop pauses: the position is kept, `play` resumes): ...` (Mousiki has no real stop) |
| `play` | `resumed: Tonight, Tonight ...` (while playing: `already playing: ...`) |
| `seek 30` | `seek +30 s -> Tonight, Tonight - The Smashing Pumpkins  01:53/04:14  vol 60%` |
| `volume 40` | `volume 60% -> 40%` |
| `mute` | `muted  volume 40%` (`unmute`: `sound on ...`) |
| `next` | `next: Cupid de Locke - The Smashing Pumpkins  00:00/04:20  vol 40%  (was: Tonight, Tonight)` |
| `queue romance sengen` | `queued Romance sengen - Kaneko Ayano  (queue 1)` |
| `playback-mode` | `playback mode: list -> loop` |
| `status` | `playing: Cupid de Locke - The Smashing Pumpkins  01:07/04:20  vol 40%  mode loop  queue 1` |
| `get title` | `Cupid de Locke` |

A script for the evening (`meow.cli`, start it with `run meow`):

```
# the evening playlist
playlist 1
play romance sengen
queue cupid de locke
queue next tonight tonight
volume 35
in 2h pause
```

**Event hooks.** `hooks.cli` (`edit hooks`) runs commands when something happens, one line each: `on <event> = <commands>`. Events: `track-change` (a different title), `pause`, `resume`, `queue-empty` (the last queued title was taken), `idle` (playback ended, nothing loaded). In the commands `{title}`, `{artist}`, `{album}`, `{state}`, `{volume}`, `{queue}` and `{position}` are replaced by the current values; a `;` and control characters are taken out of them, so a title can never start a second command. The hooks run as a script (nothing that asks for `yes` runs without `force`), every run is written to the log (`CLI hook ...`), the file is read when an event happens, and a hook that causes its own event (`on pause = play`) is stopped: at most 8 hook runs in 10 seconds (the log says so once). A pause or resume within 0.8 s of a `track-change` (a title that loads paused and starts a moment later) belongs to it and fires nothing of its own.

```
on track-change = log now: {title} by {artist}
on pause = in 20m volume 25
on queue-empty = playlist 1
```

**Scripts.** A script is a text file `<config folder>/cli/<name>.cli` (next to `config.txt`; `~/.config/mousiki/cli/` on Linux): one command (or chain) per line, `#` starts a comment, blank lines are skipped, a line that starts with `-` may fail without ending the script. `run <name>` runs it (also from `mousiki --run <name>`, an alias or a timer); a script may `run` another one (a script that calls itself ends after 1000 lines). `mousiki --scripts` lists them. A script called **`startup.cli`** runs once, about 2.5 seconds after Mousiki has started (the player and the audio book player; its lines count as a script: caution commands need `force`). Example `night.cli`:

```
# quiet down and stop in 45 minutes
volume 25
in 45m pause
in 45m echo good night
```

**The script overlay** (`open scripts`, `edit [name]`, or `ENTER` on a `/cs:` search): the **library** of the scripts on the left (the two special files **startup** and **aliases** are always listed, so they can be created here; a `•` marks the one in the editor, `*` unsaved changes) and a **multi-line editor** on the right with the **OUTPUT** rows underneath (what the last runs answered, including `error:` lines).
- `TAB` changes the pane. **Library:** `↑` / `↓` choose (`SHIFT`: 8), `ENTER` (or `e`) loads the script into the editor, `/` searches names and text, `n` makes a **new** script (asks for a name; the file is created with a comment line), `m` **renames** the script under the cursor (asks for the new name). The two special names are looked after: renaming `startup` or `aliases` leaves a **fresh empty file** of that name behind, and naming a script `startup` or `aliases` first keeps the current file as `startup_old1` (`aliases_old1`; the next free number is used), `x` deletes, `r` runs the script on disk, `h` opens the **list of all CLI commands** with a very short description each (in the editor's place; `↑` / `↓` / `PgUp` / `PgDn` / `HOME` / `END` scroll, `ESC` or `h` closes it; the same list as `help`), `c` clears the output. **Delete never erases**: the file is moved to the folder `deleted/` inside the cli folder (a second one with the same name gets a number).
- **Editor:** type, `ENTER` splits the line, `BACKSPACE` at the start joins it with the line above (`DELETE` at the end with the one below), the arrows move (`PgUp` / `PgDn` a page), the usual caret / selection / copy keys of the text fields work in the line. **Whole lines:** `SHIFT+↑` / `SHIFT+↓` mark lines (shown in reverse video; the legend changes), then `CTRL+c` copies them to the system clipboard, `CTRL+x` cuts them, `DELETE` / `BACKSPACE` deletes them, `CTRL+v` replaces them with the clipboard, and `ESC` (or any other key) unmarks. `CTRL+v` without a mark puts copied lines **above** the caret's line; a text of several lines from another program (also pasted with the terminal's paste) is spliced in at the caret instead of being joined into one line. `CTRL+S` saves, **`CTRL+R` runs the text in the editor** (also unsaved text; shown in the output as such). A run is a script: caution commands need `force`, `wait` and timers go on in the background, the answers arrive in OUTPUT. At most 500 lines per script.
- `ESC` closes; with unsaved changes the first `ESC` only warns (`CTRL+S` saves, a second `ESC` closes without saving). Choosing another script with unsaved changes asks the same way.

**Library filters.** A filter is a name and a query; it is a saved *view* of the library. `SHIFT+t` in the library pane (and in the library pane of the playlist editor) cycles through the sorts and, after them, through every filter, so the filters are always one key away:

| Command | What it does |
|---|---|
| `filter add jazz artist:coltrane type:flac` | a **temporary** filter: it exists until Mousiki quits |
| `filter save 90s year:1990-1999` | a **permanent** filter: kept in `cli/filters.txt` (one `name = query` per line, which you can also edit by hand) |
| `filter` | list them (`*` marks the one the library pane shows) |
| `filter use jazz` / `filter off` | show a filter in the library pane now / back to the folder order |
| `filter remove jazz` | delete one (a permanent one is removed from the file) |

The query: **words** (every one has to be in the title, artist, album or path; case and accents do not matter), `"a phrase"`, `-word` (must **not** be there), and fields `artist:` `title:` `album:` `genre:` `year:` (`year:1999` or `year:1990-1999`) `folder:` `file:` `type:` (the extension: `type:flac`) `path:`. **Several words with commas mean "any of them"**: `genre:rock,jazz` (a rock **or** a jazz track), `artist:coltrane,davis`, `year:1960-1969,1980-1989`, `-genre:pop,metal` (neither); a phrase can be one of them (`genre:"hard bop",rock`). Separate terms all have to hold: `genre:rock genre:blues` is a track with both genres, `genre:rock year:1970-1979` a rock track of the seventies. Examples: `filter save quiet album:ambient -live`, `filter save mellow genre:jazz,blues,soul -live`. From outside: `mousiki --cli "filter save 90s year:1990-1999"`. A filter uses the tags the lists have read so far (a file whose tags are not read yet is tested by its file name and folder). **The genre is read together with the other tags** by the background tag sweep (once per file, kept in the tag cache), so a `genre:` filter is as fast as any other: nothing extra is read when it is shown. A plain search never looks at the genre, only a `genre:` term in a filter does. A file whose tags the sweep has not reached yet is hidden by a `genre:` filter, so the list fills up while the first sweep goes on (after an update the tag cache is read once again to pick up the genres). In the library pane the filter also applies to a search result; the playlist editor's library pane shows `filter: <name>` in its title.

**Safety.** Anything that can be reached from a script, a timer, the phone or any program on the computer (`mousiki --cmd` works for every process of the user) is limited on purpose:
- There is **no command that deletes** files, playlists, settings or the library. `set` reaches flags and numbers only (never texts, colours, paths, keys, the remote app's PIN, port or address).
- A command that **cannot be undone** here (`quit`, `clear-queue`, `queue clear`) asks first when you type it: *`... cannot be undone: type yes (within 20 s)`*; `yes` runs it, `force <command>` runs it without asking. In a **script, a timer or from outside** it is refused unless written `force <command>` (`mousiki --query "force quit"`), so a typo or a stray file cannot close the player.
- A timer is a script line: it never asks, so it cannot use `quit` without `force` either.
- **From the network** (`/api/cli`, below) there is no `quit`, `force`, `yes`, `set`, `alias`, `unalias`, `edit`, `open`, `window`, `clear-queue`, `queue clear`, `filter save` / `filter remove`, `rescan`, `library-check`, `wizard`, `switch-mode`, `update`; a script or timer started from there keeps these limits. The endpoint is **off** unless `RemoteAppCli=true` is in `config.txt`.

**From outside.** `mousiki --cmd <name> [number]` is the old command with a number (`next`, `volume 60`, `seek -10` ...). Anything else after `--cmd` (a name that is no such command, or text such as `play "beta tune"`) is sent as a command line. For scripting use the explicit forms:
- `mousiki --cli "volume 30; next"`: sends the line and returns at once.
- `mousiki --query get volume`: sends the line, waits (5 s, `--timeout <s>`) and **prints the answer**; exit code `0` ok, `3` the program answered with an error (printed to stderr), `4` no answer, `1` Mousiki is not running.
- `mousiki --run night`: runs the script `night.cli`. `mousiki --scripts` lists the scripts.
- `mousiki --status` prints `key=value` lines; `--status --json` one JSON object (numbers for `position_sec`, `duration_sec`, `speed`, `volume`, `queue_len`), `--status --format "{artist} - {title}"` a template (status bars such as waybar, polybar, a Stream Deck), `--status volume` one value. Besides the playback keys it has `library_tracks` (what the startup scan found) and `library_check` (`idle`, `running`, `done`: the Messy Library? check). The status is rewritten about once a second; `--query get ...` is exact.
A line is at most 600 characters (use a script for more). In Home Assistant on the same computer (a `shell_command` or `command_line` integration) or over SSH these are the calls to use; from another computer use the HTTP endpoint:

**HTTP endpoint (Home Assistant, scripts on other computers).** Switch the remote app on (*The remote app*, below) and put `RemoteAppCli=true` into `config.txt` (off by default; read at the start; Settings has no row for it on purpose). Then `GET http://<address>:4747/api/cli?pin=<PIN>&line=<command line, URL-encoded>[&wait=<seconds>]` runs the line and answers with JSON: `{"ok":true,"reply":"...","lines":["...","..."]}` (`ok:false` when a command failed; `lines` has one entry per reply line). `403`: wrong PIN, or `RemoteAppCli` is off; `400`: no or a too long line (400 characters, no control characters); `504`: no answer within `wait` (default 4 s, at most 30; a line with `wait 10s` needs a larger one). The PIN may also be sent as the header `X-Mousiki-Pin: <PIN>` instead of `?pin=` (it then stays out of logs and histories). The same PIN rules as for the phone apply (10 wrong PINs lock that device for a minute, only the home network is let in) and the restricted command set of *Safety*. `GET /api/status?pin=<PIN>` gives what plays as JSON. Home Assistant `configuration.yaml`:

```
rest_command:
  mousiki:
    url: "http://192.168.1.20:4747/api/cli?pin=123456&line={{ line | urlencode }}"
# an automation action:  service: rest_command.mousiki   data: { line: "playlist 1; volume 30" }
```

Tried on this side only with the tests and a local client on Linux; a real Home Assistant was not available.

**The command line in the radio.** The radio understands chains, `wait`, `in`, `timers`, `cancel`, `if`, `run`, `scripts`, `echo`, `help [command]`, `status`, `get` and the scripts of the same `cli/` folder (so `mousiki --cli`, `--query`, `--run` and `/api/cli` work in it), plus its own commands: `stations [words]` (numbered, 10 shown), `tune <n | words>` (station n or the first one whose name, genre or country has all the words; `play <n | words>` is the same, as in the player), `next`, `prev`, `shuffle` (a random station), `pause` (the live stream is paused and keeps buffering), `play`, `stop`, `live` (back to the live edge), `seek <s>`, `volume`, `mute`, `unmute`, `toggle-mute`, `playback-mode` (station order: list / shuffle). Replies say what happened: `tuning: Radio Paradise (Rock, Switzerland)  [1/42]`, `paused: Jazz FM (the stream keeps buffering; play continues here, live jumps to the live edge)`, `back at the live edge: Jazz FM  (was 1m12s behind)`. The radio has the **`window`** command as well: `window <scope|spectro|milkdrop|chladni|all> [on|off|toggle]` (no video window in the radio; not over the network).

**Typing commands in the radio** works like in the player: **`/` then `c:`** in the SEARCH box makes the box the command line (the STATIONS pane then shows the **COMMAND HISTORY / OUTPUT**; `ENTER` runs the line, `↑`/`↓` recall earlier lines, `CTRL+→` completes the command word, `ESC` leaves), **`cs:` + words** searches the scripts (the pane lists the matches with their first command, `ENTER` opens them in the **script overlay**: scripts on the left, a multi-line editor on the right, `CTRL+S` saves, `CTRL+R` runs the editor text and shows the answers below it, `n`ew / `m` rename / `x` delete / `h` the list of the radio's commands in the library, `SHIFT+↑` / `SHIFT+↓` mark whole lines in the editor for `CTRL+c` / `x` / `v` / `DELETE`, `ESC` closes), and **`SHIFT+c`** opens the **console** (the log of what the radio did, including every command typed; `TAB` switches to the command line, `v` switches the verbose log, `↑`/`↓`/`HOME`/`END` scroll).

(In the player the console is `t`; in the radio `t` is the preset key of slot 5, so the console has its own, rebindable key, **Console / Log / Command Line** in the REFERENCE tab of the radio settings.) Also in the radio: **Settings → GENERAL → CLI / REMOTE / UPDATES → CLI Scripts** (`ENTER`) opens the script overlay, and `open console|scripts|settings|history|cheatsheet` and `edit [script]` are commands (not over the network). The radio's console has the same three boxes as the player's, one above the other: the **log**, the **STATUS MESSAGES** (every status line the radio showed under its hints, with the time; 500 at most) and the **COMMAND LINE** (the last two replies and the line being typed). `TAB` moves the keys from box to box (log, status messages, command line, round), `↑` `↓` `HOME` `END` scroll the box that has them, `v` switches the verbose log; a small window leaves out the status box first, then the command line.

The radio also has **aliases** (`alias night = volume 25; stop`, `unalias`; the same `aliases.cli` as the player), **`settings [words]` / `set <setting> <on|off|toggle>` / `get <setting>`** for its on/off settings (`PulseWave`, `OnAirAscii`, `DummyButtons`, `Visualizer`, `StereoSound`, `NormalizeVolume`, `TuneNoise`, `MarqueeScrolling`, `UseOscilloscope`, `UseSpectrogram`; saved at once; `set` is not allowed over the network) and **hooks** (`hooks.cli`: `on station-change | pause | resume | stream-error | idle = <commands>` with `{station}` `{title}` `{artist}` `{state}` `{volume}`, at most 8 runs in 10 s; `hooks` lists them; the file is shared with the player, so `pause` / `resume` hooks fire in both, `track-change` / `queue-empty` only in the player). There are no yes / force in the radio, so `quit` there is only `mousiki --cmd quit` (typed, it answers with the key that closes the radio).

### The remote app (Android / phone browser)

Mousiki can be controlled from a phone in the same network. It is part of the program itself: it works the same with a Mousiki you built yourself and with an installed one -- nothing else has to be installed on the computer.

**Setting it up:** Settings (`s`) -> GENERAL → CLI / REMOTE / UPDATES → Remote App -> `ENTER` (or `←`/`→`) opens the **REMOTE APP** overlay (player or radio; one setting for both):

* **REMOTE APP** `< ON >` / `< OFF >` (`←`/`→`/`ENTER`): switches the small web server on; the first time a 6-digit PIN is made.
* **PORT** (`ENTER`, type, `ENTER`): 1024-65535, default 4747. **PIN** (`ENTER`, type 4-8 digits, `ENTER`); `n` makes a new random PIN.
* **ADDRESS** and **SERVER** (running / off / why it does not run, e.g. the port is in use) are shown, and a **QR code**: scan it with the phone camera and the remote opens in the phone's browser, already logged in (the code carries the PIN). The QR code needs a window of about 70 x 27; in a smaller one the address is written out instead.
* `ESC` closes the overlay; `s` on the settings screen saves (as for every setting). `mousiki --remote-info` prints the address and the PIN as well.

<img alt="The REMOTE APP overlay with the QR code" src="images/Remote_app_overlay.jpg" width="510" />

*The REMOTE APP overlay: switch, port, PIN, address and the QR code for the phone.*

* **Android app** (`remote_app/android`, APK from the GitHub workflow *Remote app (Android)*, see `remote_app/README.md`): enter the address (or tap *FIND MOUSIKI IN THIS NETWORK*) and the PIN once; it connects by itself from then on.
* **Any phone browser:** open the address, enter the PIN ("Add to home screen" makes it look like an app).

The phone shows a narrow version of the main screen, **drawn by Mousiki itself** in the colours of the theme in use (the border gradient included), and follows the mode:

* **Player:** the spinning braille disk (speed 0.10; tap its middle: play / pause; tap its right or left side: the visuals, see below), the meta data, the waveform progress bar (tap: jump there), the dummy buttons -- working here: `<<<` / `>>>` seek 5 s, PLAY / PAUSE -- the volume bar (tap: mute), and boxes for PREV (`b`), RANDOM (`#`), NEXT (`n`), VOL - / VOL +, MUTE, the playback mode (`m`, shows the current one), LISTS and MANUAL (opens this manual on the phone).
* **Visuals on the phone** (player): a tap on the **right third** of the disk's field steps to the next view, a tap on the **left third** to the one before; the **middle** stays play / pause. The views are those of the small field, in the same order (*Viz Order*, only the ones that are switched on): sphere, oscilloscope, spectrogram, lyrics, video, MilkDrop, Chladni figures. **The small field on the computer changes with the phone**, and a view picked on the computer (`.` / `,`) shows on the phone too. Past the last view (or before the first) the disk is back; the computer keeps the view it has. The name of the view stands under it.
  * Sphere, oscilloscope, spectrogram, Chladni figures and lyrics are drawn in braille / text at the size of the phone's field (the braille style, whatever the computer uses).
  * **Video** and **MilkDrop** are sent as **small pictures** (at most 160 x 120 pixels, up to about 20 a second), to keep the traffic low.
  * The visuals move at up to about 20 frames a second (a slow Wi-Fi gives fewer). The text is sent compressed: about 40-100 KB/s, depending on the view and the picture. While a phone shows a visual, *Reduce Motion* does not slow Mousiki down.
  * **CPU:** the computer draws these a second time for the phone, only while a phone shows them: a few percent of one processor core at most, except the Chladni figures (about 7 % more).
  * Needs the Viz/Lyrics Field to be on (with it off the disk is just play / pause). The radio and the audio book player have no visuals on the phone yet.
* **LISTS** (player) opens two lists. On top **LOCAL AUDIO FILES**, the local list as it is sorted and filtered on the computer (the playing title marked ▶; it opens on its page): tap a title and it plays (`mousiki --cmd track <n>`). Below it, smaller, **PLAYLISTS**, your saved playlists (A-Z, with the number of titles): tap one and its titles go into the queue; when nothing was playing, the first one starts (`mousiki --cmd playlist <n>`).
  * One list has the focus (▶ and the colour of the current tab in its title). A tap on the other list only gives it the focus; then its titles can be tapped. ▲ UP / ▼ DOWN move the list in focus by a whole page, BACK returns to the main screen.
  * **CLEAR QUEUE (n)** at the very bottom clears the queue: tap it, then tap again within 5 seconds (`TAP AGAIN TO CLEAR`). `CTRL+SHIFT+Z` on the computer brings it back (`mousiki --cmd clear-queue` clears at once).
* **Radio:** the ON AIR / OFF AIR sign with its colour wave (tap: pause / resume), the station, the state (LIVE, PAUSED, how far behind live), `<<<` / `>>>` previous / next station, PLAY / PAUSE, the volume bar, RANDOM, MUTE, STOP, VOL - / VOL +, LIVE, MODE S / L, STATIONS, MANUAL.
* **STATIONS** (radio) opens the whole station list (number, name, genre, bitrate / codec, country; the tuned one is marked ▶): tap a station and it is tuned. ▲ UP / ▼ DOWN page, BACK returns. Same as `mousiki --cmd tune <n>`.
* **Audio book player:** the same screen as the player, but the picture of the audio book mode (the standard picture, or the cover of the book when *Book Cover* is on) takes the disk's place (tap: play / pause) -- as a real picture at full resolution (the phone fetches it once per book; the cover in its own colours, or in the disk colours when the colour wave is on; braille dots only while the cover is being read or when the picture cannot be loaded) (meta data of the chapter, waveform, the buttons); PREV / NEXT walk the chapters (no questions are asked on the computer: the auto-mark is kept and the chapter plays from its start), RANDOM does nothing. **LISTS** opens the **library** in the style of the big library overlay, with its folder hierarchy: a folder (`▸` closed, `▾` open, with the number of chapters below it) opens and closes with a tap, the books and their chapters are indented below it, the chapter that plays is marked ▶, and the book that is open is already unfolded. A tap on a chapter plays it from its start (`mousiki --cmd track <n>`; `mousiki --cmd book-open <n>` opens / closes row n). There is no search field. ▲ UP / ▼ DOWN page, BACK returns.
* **[PLAYER] [RADIO] [BOOKS]** at the top (the modes that are on, in the order of the mode key; or `Switch >>` at the right, which goes to the next mode) changes the mode: a tap on a tab goes to that mode (`mousiki --cmd switch-mode` the next one, `switch-mode -1` the previous one).
* Long-press anywhere or tap the title: the remote's own settings -- the 16 base colours (pick the scheme of your terminal: Windows Terminal, xterm, GNOME), the size of the braille dots (thick / normal / small), the PIN, the manual.

<p align="center"><img width="225" alt="The phone remote, music player" src="images/Remote_app_phone_player.jpg" /> &nbsp; <img width="225" alt="The phone remote, radio" src="images_radio/radio_remote_phone.jpg" /></p>
<p align="center"><img width="225" alt="The phone remote: LISTS (local list and playlists)" src="images/Remote_app_phone_playlists.jpg" /> &nbsp; <img width="225" alt="The phone remote: the STATIONS list" src="images_radio/radio_remote_phone_stations.jpg" /></p>

*The phone remote in the music player (theme SeriousMeowerShell) and in the radio (theme Cyberpunk).*

**No connection?** Check, in this order:

1. **Same network:** the phone in the same Wi-Fi as the computer (not the mobile network, not a guest Wi-Fi that keeps devices apart).
2. **VPN on the computer (or the phone):** most VPN apps send everything through the VPN and block the home network. Switch on *allow local network / LAN access* (the name differs: "Local network sharing", "Allow LAN", "Split tunneling" ...) in the VPN app, or switch the VPN off. In **NordVPN** turn **off** *Stay invisible on LAN* (and check its Kill Switch and Threat Protection): its local-network block stays active even while the VPN is disconnected. With a VPN the overlay marks it in red and lists the computer's other addresses (**ALSO**): the phone needs the home-network one (usually `192.168.x.x`), which the overlay puts first.
3. **Windows firewall:** if Windows' question was answered with "cancel", or the network is marked *public*, incoming connections are blocked. `f` in the REMOTE APP overlay adds a rule that opens the port (Windows asks for administrator rights); by hand: `netsh advfirewall firewall add rule name="Mousiki Remote" dir=in action=allow protocol=TCP localport=4747 profile=any` in an administrator terminal.
4. **Port:** another program on 4747 (the overlay's SERVER line says so): choose another PORT.
5. **Test on the computer:** open `http://127.0.0.1:4747` in its browser. If that page loads, Mousiki works and the block is between the phone and the computer (points 1-3).

**FAQ: it worked before and now nothing connects, not even the QR code.** On the computer, open `http://127.0.0.1:4747` in its browser, then the address the REMOTE APP overlay shows (for example `http://192.168.0.71:4747`):

* *The first page loads, the second does not* (the browser says "connection failed", `curl` says "Bad access", the phone app says "no answer"): something on the computer throws the connection away before Mousiki sees it, so nothing in Mousiki can fix it. The usual cause is a **VPN or a security program**. NordVPN's **Stay invisible on LAN** (also its Kill Switch and Threat Protection) blocks the whole home network, **even while the VPN is disconnected**, and an update of the VPN can switch such a setting on. Turn it off in the VPN app (other VPN apps: *allow local network / LAN access*) and test again. A Windows firewall rule does not help against it.
* *Neither page loads:* Mousiki is not running, Remote App is off, or the port is in use. The SERVER line of the overlay says which.
* *Both load on the computer, but not on the phone:* the phone is in another network (guest Wi-Fi, mobile data), runs a VPN or private DNS of its own, or the router keeps devices apart (client / AP isolation, often switched on by a router update).
* *Which part of Windows throws it away?* In an administrator terminal: `auditpol /set /subcategory:"{0CCE9225-69AE-11D9-BED3-505054503030}" /success:disable /failure:enable`, open the address once, then `Get-WinEvent -FilterHashtable @{LogName='Security';Id=5152} -MaxEvents 20 | Format-List TimeCreated,Message`. An entry whose *filter origin* is "Unknown" (not the firewall) comes from another program, such as a VPN. Switch the logging off again with the same line and `/failure:disable`.

The boxes are labelled with the keys of the computer (your own key bindings). Settings rows `RemoteApp=`, `RemoteAppPort=` (default 4747) and `RemoteAppPin=` are in `config.txt`, and `RemoteAppCli=` (default `false`: also answer `/api/cli`, the command line over HTTP; see *The command line (CLI)*). **Security:** off by default; only the home network can reach it (nothing is forwarded to the internet unless you set that up in your router); it answers only addresses of the home network and the computer itself (192.168.x, 10.x, 172.16-31.x, link-local; anything else is turned away -- Tailscale and some phone hotspots use 100.64-127.x, which is let in only with `RemoteAppSharedRange=true` in `config.txt`, because carrier-grade NAT gives that range to other customers of an internet provider too; the REMOTE APP overlay names the setting when it turned such a device away); every command needs the PIN, and 10 wrong PINs in a row lock **that device** out for a minute (another device on the Wi-Fi cannot lock your phone out by guessing; and 30 wrong PINs within 10 minutes from devices that never showed the right one close the door to *new* devices for 10 minutes, and for twice as long each time it happens again (up to 12 hours; a new PIN set at the computer ends it), so guessing with many addresses gets nowhere, while a phone that already connected keeps working); only the fixed remote commands exist; a request that a **web page in a browser** sends (the browser marks it as cross-site) is refused; the request's **Host** must be an IP address (or `localhost`), so a web page in your browser that points its own domain name at your computer (*DNS rebinding*) is turned away.

Reaching Mousiki by a name (`mousiki.home`, a reverse proxy, Home Assistant with a DNS name) needs that name in `RemoteAppHosts=` (comma separated) in `config.txt`. The connection is plain HTTP, like most remotes for the home network: someone who can read your Wi-Fi traffic can read the PIN, so use it on a network you trust, and change the PIN in the REMOTE APP overlay if you think it got out. For an encrypted connection see *HTTPS through a reverse proxy* below. On Windows the firewall asks once whether Mousiki may accept connections: allow *private networks*.

**About the PIN.** The PIN keeps other people on your Wi-Fi from using the remote; it is not a strong lock. It has only 4 to 8 digits, and because the connection is plain HTTP it travels **unencrypted**: it is visible to anyone who can read the traffic of your network, the page of the remote (phone browser and Android app) sends it in the header `X-Mousiki-Pin`, so it stays out of the address, but anything that writes `...?pin=...` into the address (a script, Home Assistant, an old bookmark) can leave it in the history of a browser or in the logs of a router or proxy (use the header there too), and the lock-outs only slow a guesser down: 10 tries per device, 30 per 10 minutes for all devices that have not shown the right PIN yet. So: use **6 to 8 digits** (`n` makes a random one), use the remote only on a network you trust, **never forward its port to the internet** (no port forwarding, no public address; if you need it away from home, use a VPN into your home network), and press `n` for a new PIN if you think it got out.

#### HTTPS through a reverse proxy

Mousiki itself speaks plain HTTP. For HTTPS, a **reverse proxy** takes the encrypted connection and passes it on to Mousiki; this is for users who are at home with certificates. The example uses [Caddy](https://caddyserver.com) (`winget install CaddyServer.Caddy`, or the package of your system) on the **same computer** as Mousiki, with the address `192.168.1.20` (put in your own, and give the computer a fixed address in your router). It was tried on Linux with a desktop browser and `curl`, not with a real phone.

1. Switch the remote app on as usual.
2. Save this as a file named `Caddyfile`:

```
{
    auto_https disable_redirects
    default_sni 192.168.1.20
}
https://192.168.1.20:8443 {
    bind 192.168.1.20
    tls internal
    reverse_proxy 127.0.0.1:4747
}
```

3. In that folder run `caddy run`, and allow it in the firewall for the private network.
4. Caddy signs the certificate with an authority of its own. Copy its `root.crt` (the folder `pki/authorities/local` in Caddy's data folder: `%AppData%\Caddy` on Windows, `~/.local/share/caddy` on Linux, `~/Library/Application Support/Caddy` on macOS) to the phone and install it. Android: *Settings → Security → Encryption & credentials → Install a certificate → CA certificate* (the names differ between phones). iPhone: open the file, install the profile, then switch it on under *Settings → General → About → Certificate Trust Settings*. Copy only `root.crt`, never `root.key`: whoever has the key can fake any website for your phone.
5. Open `https://192.168.1.20:8443` in the phone's browser, or type `https://192.168.1.20:8443` as the address in the Android app (version 1.1.0 or newer). The search for Mousiki in the app finds only the plain HTTP address.

For **Home Assistant**, use `https://192.168.1.20:8443/api/cli?...` and send the PIN in the header `X-Mousiki-Pin`. Its REST integrations check certificates by default; either make Home Assistant trust `root.crt` or set `verify_ssl: false` (still encrypted, but it no longer checks who answers).

Three things to know:

- **Never forward the proxy's port to the internet.** Mousiki sees only the proxy (`127.0.0.1`), so its rule "home network only" cannot turn anyone away. The `bind` line and your router are what keep others out.
- **All devices share the wrong-PIN lockout**, for the same reason: use an 8 digit PIN.
- Mousiki still answers on `http://...:4747`. To leave only HTTPS reachable, block Mousiki's port for the home network in the firewall; the proxy on the same computer is not affected.

For use away from home, a VPN (for example Tailscale, with `RemoteAppSharedRange=true`) encrypts the connection without any of this.

### System media controls: media keys and now playing (Windows, Linux, macOS)

Mousiki (player **and** radio) shows what is playing to the operating system and answers its media controls, so the keys of your keyboard and headset, the volume pop-up and the lock screen work without any set-up:

| System | What you get |
|---|---|
| **Linux** | **MPRIS**, the desktop standard: Mousiki is listed as *Mousiki Plus* in the media widgets of GNOME, KDE, Cinnamon, XFCE panels and in tools such as `playerctl` (`playerctl -p mousiki next`, `playerctl metadata`). Play / pause, next, previous, stop, seeking (the position slider) and the volume slider work; the title, artist, album and length are shown. Needs a desktop session with D-Bus (a normal Linux desktop); on a server or over SSH the feature stays off by itself. The D-Bus library (`libdbus-1`) is loaded when needed, nothing has to be installed for Mousiki. |
| **macOS** | **Now Playing** (the widget in the menu bar / Control Center) shows the title, artist, album and position, and the media keys (play/pause, next, previous) and the headphone buttons control Mousiki. |
| **Windows** | The **System Media Transport Controls**: Mousiki appears in the media pop-up of the volume flyout and on the lock screen with title, artist, album and a position bar, and the media keys (play/pause, next, previous, stop) and headset buttons control it. If your keyboard has none, bind keys to `mousiki --cmd ...` (see above). |

In the radio, a live station has no length, so the position slider is off; the song is the title and the station is shown as album (or as the title when the station sends no song name). Switch the feature off with Settings -> GENERAL → CLI / REMOTE / UPDATES → Media Keys or `MediaKeys=false` in `config.txt` (read at the next start). If another Mousiki is already running, the second one registers under its own name (`org.mpris.MediaPlayer2.mousiki.instance<pid>`).

*Good to know (macOS):* the system sends the media keys to the app it considers "the" Now Playing app. A program started from a terminal is not always picked for that; when the keys still go to Music, start playback in Mousiki first (so it becomes the last app that played), or use the `mousiki --cmd` bindings above.

### Scrobbling to Last.fm and ListenBrainz

The music player can tell [Last.fm](https://www.last.fm) and [ListenBrainz](https://listenbrainz.org) what you listened to ("scrobbling"), so your listening statistics there include what you hear in Mousiki. It is **off** until you connect an account; the radio and the audio books are never scrobbled.

**Connecting:** Settings (`s`) → GENERAL → SCROBBLING → **Last.fm** or **ListenBrainz** → `ENTER` opens the **SCROBBLING** overlay:

| Row | What it does |
|---|---|
| LAST.FM | `ENTER` connects: Mousiki asks Last.fm for a one-time request and opens the **Last.fm page in your browser**. You log in there (on last.fm -- Mousiki never sees your password) and allow *Mousiki*; the overlay notices it by itself within a few seconds and shows *connected as <name>*. No browser on this computer (SSH, a server)? The overlay shows the address and a **QR code**: approve on the phone or on another computer. You have 15 minutes; `DEL` cancels. When connected, `DEL` disconnects (it asks first: `y`). |
| Scrobble (Last.fm) | on / off: off sends nothing (the account stays connected). Shows how many scrobbles wait to be sent. |
| LISTENBRAINZ | `ENTER` opens a field for your **user token**: copy it from *listenbrainz.org → Settings → User token* and paste it (`CTRL+v` or the terminal's paste). It is shown as dots with the last four characters in clear. `ENTER` checks it with ListenBrainz (*connected as <name>*, or *the token is not valid*). When connected, `DEL` disconnects (asks first). |
| Scrobble (ListenBrainz) | on / off, like Last.fm. |
| NOW PLAYING | on / off (default on): also tells both services what is playing right now (shown on your profile while it plays; not stored as a listen). |
| LAST.FM API KEY | Last.fm requires an *API key* of the program. A release of Mousiki may have one built in (*built in*); otherwise (*none*) create your own at [last.fm/api/account/create](https://www.last.fm/api/account/create) (any name, no callback address needed; **Last.fm now asks for a Pro subscription to create an API account**) and enter its **API key** and **shared secret** here (32 characters each; shown masked). `DEL` deletes your own key. Changing the key disconnects Last.fm (a connection belongs to the key it was made with). |

**When a track counts:** the track is **longer than 30 seconds** and you heard **half of it or 4 minutes** -- whichever comes first (the rule of Last.fm, which ListenBrainz follows). Only time really heard counts (the same measure as the listening history: pause time and seeking do not count). Then the scrobble is sent with the time the track **began**. A track needs an **artist and a title tag**; untagged files and most online streams (no artist tag) are not sent.

**What is sent:** artist, title, album, length and when it began playing -- nothing else, and only to the services you connected. Mousiki identifies itself as *Mousiki <version>*.

**No network?** Scrobbles wait in a queue (`scrobble_queue.json`, up to 3,000) and are sent later, oldest first, up to 50 at a time; after a failure Mousiki waits 30 seconds, then 1, 2, 4 ... minutes (at most 30) before it tries again. Last.fm does not take scrobbles older than 14 days: those are left out for Last.fm (the overlay says how many; ListenBrainz still gets them). When a service refuses a request because of one scrobble it does not take (a broken tag, say), Mousiki sends smaller and smaller parts until that one is found alone: only it is left out, the others go through. If single scrobbles are refused again and again, the refusal is about the service, not the scrobbles: they are kept and tried again later. If Last.fm refuses the program's **API key** itself (invalid, suspended, wrong secret), nothing more is sent to Last.fm and the scrobbles wait until the key is changed (the overlay says so).

**Disconnecting** deletes the session key (Last.fm) or the token (ListenBrainz) from your computer **at once**, and the scrobbles still waiting for that service. To end the access completely, also revoke it on the site: Last.fm → *Settings → Applications*; ListenBrainz → *Settings* → reset the token. If an access is revoked on the site while connected, the overlay says *access revoked: connect again* and nothing more is sent.

**Safety:** the key / token is kept in `scrobble.json` in the config folder (readable only by you on Linux / macOS; in your user profile on Windows), never in `config.txt`, never in the console log, never on a program's command line (curl reads the request from its input), and it cannot be read or changed through the command line, `--cmd` or the remote app. Everything goes over **HTTPS** with the certificate checked. Sending uses **curl** (built into Windows 10 and later and macOS; on Linux install `curl` if the overlay says it is missing).

## 14. Automated tests

`cmake -DMOUSIKI_BUILD_TESTS=ON ..` then `make mousiki_tests && ./mousiki_tests` (Windows: `cmake --build . --config Release --target mousiki_tests`, then `Release\mousiki_tests.exe`) runs the checks of the text editor and fuzzy search, themes, settings files and their upgrade backup, the shared oscilloscope settings, Share Profiles, the remote control, the remote app's server and phone screen, the oscilloscope drawing, the JSON reader, the lyrics text helpers, saved playlists, the listening history of the player and of the radio, the playback speed (time stretching keeps the pitch), the library's tag cache and the audio device setting, that text from outside reaches the screen without control characters, the remote's per-device lockout and home-network check, and Mousiki's own terminal font (227 tests).

On GitHub the workflow *Tests* builds and runs them on Linux, macOS and Windows with every push. `./mousiki_tests remote` runs only the tests whose name contains "remote". The tests use a temporary config folder and never touch yours. GCC and Clang builds (Linux, macOS, MinGW) compile Mousiki's own sources with the warnings `-Wall -Wextra` (the vendored libraries in `third_party/` stay quiet); `-DMOUSIKI_WARNINGS=OFF` switches that off. Warnings never stop a build; MSVC keeps its `/W3`.

**Faster full builds.** The core is built with a **precompiled header** (`app.h` and the standard headers it pulls in, about 127,000 lines that 52 sources used to parse each): CMake option `MOUSIKI_PCH` (default `ON`; not used on Windows, where it was not tried; `-DMOUSIKI_PCH=OFF` switches it off). Measured on a 2-core Linux machine: a source that includes `app.h` compiles in about 1.8 s instead of 2.9 s (roughly 37 % less); sources that do not include it are unaffected (0.85 s vs 0.92 s). The wall time of a whole build was not measured.

**Faster builds while developing.** `cmake -DCMAKE_BUILD_TYPE=Dev ..` compiles with `-O1` instead of `-O3` (about a third faster per file; the program is a little slower). The player and `mousiki_tests` are linked from the same compiled objects (the object library `mousiki_core` holds everything but `main()`), so building the tests does not compile the program a second time. `tests/ui_smoke.py` starts its scenarios in parallel worker processes: `MOUSIKI_SMOKE_JOBS=<n>` sets how many run at once (default: the number of cores, at most 4; `1` runs them one after the other; `--only name,name` runs some of them).

**Screen and installer tests (Python, no extra build).** `ctest` also runs three Python checks next to `mousiki_tests` (build the target `mousiki` as well: `cmake --build . --target mousiki mousiki_tests`). `tests/ui_smoke.py <path to mousiki>` starts the real program in a pseudo terminal (needs `pip install pyte`, it is reported as *skipped* without it; a pseudo console on Windows 10 1809 and newer) with a temporary home folder and a tiny generated library and walks through the first-start help wizard, the lists, the cheat sheet, the MENUS index, every settings tab, the meta editor with its cover options (in a Kitty-graphics terminal too: `[t]` must switch between the picture and braille dots), the radio mode's Latin-letters key and `mousiki --selftest-fetch`, and checks that nothing crashes, that frames keep their right border in one column, and that the Latin-letters key really turns Japanese and Korean titles into Latin ones and back. `tests/test_install_kanji_reader.py` runs the kanji installer against a local web server (right checksum, wrong checksum, a damaged download that is fine on the second try, a wheel with an unsafe path). The third check runs the offline part of the fetch health check. On GitHub they run with every push on Linux, macOS and Windows. On a Windows computer `.\tools\test_windows.ps1` builds into `build-tests` and runs everything, with the recording test of LISTEN (it plays a quiet tone); the output also goes into `test-windows.log` (`-NoScreens`, `-Only name,name`).

## 15. Upgrades and your settings

**New version notice.** With **Update Notice** on (Settings -> GENERAL -> CLI / REMOTE / UPDATES, `UpdateCheck=true`, the default), Mousiki asks the project's releases page once a day, in the background, whether a newer version exists and tells you **once per version** with a small window (*Mousiki 4.7.1 is out. You are using 4.6.0.* and the address of the release, plus the note that your configuration stays the same when you update by installing the newer version (a new command whose default key you already use for something else is left unbound, see Settings -> REFERENCE; the status line names it once when Mousiki starts, e.g. *new command without a key: HKeyVisualsMenu (its key ":" is HKeyX's)*); for the portable versions the note says: unzip the new version over the old folder, or copy your `data` folder into the new one, and keep `portable.txt` next to the launcher (without it the configs in `data` are not found); `ESC` Close, `o` Go to release).

It appears as soon as the main screen is showing (not on top of a menu or the help wizard). It never installs anything -- how to update depends on how you installed Mousiki (`winget upgrade`, `scoop update`, `brew upgrade`, the installer or the `.deb`). The answer is kept in `update_check.txt` in the config folder. **Check Update** (Settings -> GENERAL -> CLI / REMOTE / UPDATES, the row under *Update Notice*) does the same check at once: press `ENTER` on the row and the answer appears on the settings screen; it ignores the once-a-day rule and works even when *Update Notice* is off.

**Old yt-dlp.** Online search and video downloads depend on yt-dlp keeping up with YouTube; an old copy is the usual reason for downloads that suddenly stop working. With **Update Notice** on, Mousiki also compares the installed yt-dlp with the newest release on `github.com/yt-dlp/yt-dlp` (once a day, from the same small script; `yt-dlp --version` is run at every start) and writes one line into the console log, e.g. *yt-dlp: yt-dlp 2026.07.01 is installed, 2026.10.26 is the newest (about 4 months newer)*. When the installed one is **at least 14 days behind**, a small **Old yt-dlp** window shows the same sentence once per newest release: `u` updates now, `o` opens the releases page, `ESC` closes it. The command line does the same: **`update`** compares (and writes the answer), **`update yt-dlp`** updates.

The update runs `yt-dlp -U` (a copy that was downloaded as a program file replaces itself) or, for a copy that came from pip, `python -m pip install --user --upgrade yt-dlp`. A copy that **a package manager owns** (apt, dnf, pacman, Homebrew, Scoop, winget ...) is never touched: the answer says which command to use. A program folder you may not write to (the bundled copy under *Program Files*, say) is reported too, with the reason. Nothing runs with administrator rights, and ffmpeg and other programs are not updated by Mousiki (`setup.sh --upgrade` / `setup.ps1 -UpgradeFfmpeg` do that). The answer to a late `update` arrives in the status line, the console log and the list of the command line; `MOUSIKI_NO_YTDLP_CHECK=1` switches the start-up look off for one session.

Installing a new version never deletes your settings (`config.txt`, `radio_config.txt` ... live in the config folder, not in the program folder). The first time a new version saves a settings file, the previous file is kept as **`config.txt.bak`** / **`radio_config.txt.bak`** next to it (one backup, replaced at the next upgrade), so you can go back if something looks wrong. The files carry a `# Written by Mousiki v...` line for that.

<!-- DEFAULTS BEGIN -->
## 16. Default values

What every setting is when `config.txt` does not mention it (a new installation, or a line you delete). The list is generated from the program's own defaults, so it is always current; the key names are the ones of `config.txt`. The radio keeps its own file (`radio_config.txt`) with the same names for the rows it shares, and the audio book mode keeps its own look in `audiobook_config.txt`.

### Colors

Colour numbers of the 256-colour palette (`ColorCodes=palette`).

| Key | Default | Key | Default |
|---|---|---|---|
| `ColorCodes` | `palette` | `ColorSearchBg` | `199` |
| `ColorBorderTop` | `170` | `ColorSearchInactiveFg` | `75` |
| `ColorBorderBottom` | `104` | `ColorSearchInactiveBg` | (empty) |
| `BorderGradient` | `smooth` | `ColorListInactiveFg` | `75` |
| `ColorDiskTop` | `170` | `ColorListInactiveBg` | (empty) |
| `ColorDiskBottom` | `30` | `ColorListPlayingFg` | `16` |
| `ColorMetadataKey` | `140` | `ColorListPlayingBg` | `182` |
| `ColorMetadataVal` | `182` | `ColorListCursorFg` | `227` |
| `ColorVizLeft` | `170` | `ColorListCursorBg` | `238` |
| `ColorVizRight` | `30` | `ColorQueueInactiveFg` | `75` |
| `ColorProgressBarPlayed` | `213` | `ColorQueueInactiveBg` | (empty) |
| `ColorProgressBarPending` | `182` | `ColorQueuePlayingFg` | `16` |
| `ColorHeader` | `227` | `ColorQueuePlayingBg` | `182` |
| `ColorLegend` | `199` | `ColorQueueCursorFg` | `75` |
| `ColorLegendCommand` | `213` | `ColorQueueCursorBg` | `240` |
| `ColorTabCurrent` | `199` | `ColorLyricsInactiveFg` | `75` |
| `ColorTabOther` | `227` | `ColorLyricsInactiveBg` | (empty) |
| `ColorChangeFg` | `231` | `ColorLyricsActiveLineFg` | `182` |
| `ColorChangeBg` | `199` | `ColorLyricsActiveLineBg` | (empty) |
| `ColorFocus` | `183` | `ColorLyricsActiveWordFg` | `75` |
| `ColorInfo` | `244` | `ColorLyricsActiveWordBg` | (empty) |
| `ColorSearchFg` | `231` | | |

### General settings

Switches, numbers and texts of the GENERAL tab and the files they belong to.

| Key | Default | Key | Default |
|---|---|---|---|
| `ElimentDisk` | `true` | `MilkDropHardCuts` | `true` |
| `ElimentDiskBorder` | `false` | `MilkDropHardCutInterval` | `20` |
| `SharpCorners` | `false` | `MilkDropLockPreset` | `false` |
| `ThickBorders` | `0` | `MilkDropTransition` | `3` |
| `TopPaneStyle` | `0` | `MilkDropShowName` | `true` |
| `LatinLetters` | `false` | `MilkDropAspectCorrection` | `true` |
| `LyricsNameVariants` | `true` | `MilkDropMeshDetail` | `1` |
| `LyricsBetterSource` | `true` | | |
| `LatinMacrons` | `false` | `MilkDropDurationVariance` | `0` |
| `LatinWo` | `false` | `MilkDropCleanStart` | `false` |
| `LatinNameLookup` | `false` | `MilkDropBrightness` | `50` |
| `LatinHanziDefault` | `leave` | `MilkDropSaturation` | `100` |
| `AlbumCover` | `false` | `MilkDropContrast` | `0` |
| `CoverMode` | `disk` | `MilkDropShuffleFolder` | (empty) |
| `CoverContrast` | `0` | `MilkDropEffect` | `off` |
| `CoverBrightness` | `50` | `MilkDropEffectOn` | `true` |
| `CoverColors` | `0` | `MilkDropAspectRatio` | `auto` |
| `CoverGradientSaturation` | `30` | `MilkDropSixelColors` | `adaptive` |
| `DiskVividness` | `0` | `VizOrder` | `sphere,osci,spectro,lyrics,video,milkdrop,chladni` |
| `WaveformVividness` | `0` | `OsciDecay` | `0.80` |
| `ScopeVividness` | `as disk` | `OsciDotThreshold` | `0.28` |
| `SpectrogramVividness` | `as disk` | `OsciTailBrightness` | `0.45` |
| `BarsVividness` | `as disk` | `OsciInterpolation` | `true` |
| `VolumeBarVividness` | `as disk` | `OsciZAxis` | `false` |
| `CoverVividness` | `as disk` | `OsciZDepth` | `0.70` |
| `BulkAddSave` | `true` | `OsciZSource` | `speed` |
| `BulkAddVideo` | `false` | `OsciTraceLength` | `1024` |
| `CoverChroma` | `off` | `OsciRotate` | `false` |
| `CoverSearch` | `default` | `OsciMonoPhase` | `true` |
| `ElimentDummyButtons` | `true` | `OsciPalette` | `gradient` |
| `ElimentQueue` | `true` | `OsciGlow` | `0.60` |
| `ElimentWaveForm` | `true` | `OsciFrameRate` | `30` |
| `VolumeIndicator` | `disk` | `OsciMusicMode` | `false` |
| `VolumeGradient` | `false` | `OsciCrtBeam` | `false` |
| `VizLyricsField` | `true` | `OsciLowRateBlanking` | `true` |
| `ElimentLyrics` | `true` | `OsciDwellBrightness` | `true` |
| `LyricViz` | `osci` | `OsciRoughMode` | `true` |
| `VizDefault` | `osci` | `OsciImageDecay` | `0.80` |
| `VideoLyrics` | `lyrics` | `OsciImageDotThreshold` | `0.28` |
| `VideoAuto` | `true` | `OsciImageTailBrightness` | `0.45` |
| `BigVideoMilkdropNoVideo` | `false` | `OsciImageInterpolation` | `true` |
| `VideoCover` | `cover` | `OsciImageZAxis` | `false` |
| `VideoSize` | `full` | `OsciImageZDepth` | `0.70` |
| `VideoFx` | `off` | `OsciImageZSource` | `speed` |
| `VideoContrast` | `0` | `OsciImageTraceLength` | `1024` |
| `VideoBrightness` | `50` | `OsciImageRotate` | `false` |
| `VideoColors` | `100` | `OsciImageMonoPhase` | `true` |
| `VideoGradientSaturation` | `85` | `OsciImagePalette` | `gradient` |
| `VideoGradientVividness` | `0` | `OsciImageGlow` | `0.60` |
| `VideoRound` | `true` | `OsciImageFrameRate` | `30` |
| `VideoClap` | `none` | `OsciImageMusicMode` | `false` |
| `VideoChroma` | `subtle` | `OsciImageCrtBeam` | `true` |
| `VideoBase` | `clean` | `OsciImageLowRateBlanking` | `true` |
| `VideoBaseDefault` | `clean` | `OsciImageDwellBrightness` | `true` |
| `VideoEffectContrast` | `reduced` | `OsciImageRoughMode` | `false` |
| `VideoDither` | `interleaved noise` | `ScopeGrid` | `true` |
| `VideoResolution` | `standard` | `ScopeValues` | `true` |
| `VideoFrameRate` | `25` | `ScopeGridColor` | (empty) |
| `VideoBuffer` | `32` | `ScopeYtTimeUnit` | `ms` |
| `VideoHardwareDecoding` | `false` | `ProcessingThreads` | `auto` |
| `VideoMp3` | `true` | `ScopeYtTimeDiv` | `8` |
| `VideoLayout` | `0` | `ScopeYtValueDiv` | `4` |
| `VideoFullSource` | `video` | `ScopeYtInfo` | `both` |
| `VideoFullMilkDropLayout` | `0` | `ScopeXyDiv` | `4` |
| `VideoLayoutOsciStyle` | `default` | `ScopeXyInfo` | `both` |
| `VideoLayoutOsciMode` | `default` | `OsciMode` | `xy` |
| `VideoLayoutSpectroStyle` | `default` | `OsciStyle` | `braille` |
| `VideoLayoutSpectroView` | `default` | `OsciImageProtocol` | `auto` |
| `VideoLayoutScales` | `true` | `OsciImageResolution` | `half` |
| `VideoDownHeight` | `720` | `OsciImageDetail` | `normal` |
| `VideoMode` | `true` | `SpectroStyle` | `image` |
| `VideoView` | `false` | `SpectroMotion` | `sweep` |
| `NoVideoViz` | `lyrics` | `SpectroScale` | `mel` |
| `NoLyricsViz` | `osci` | `SpectroMinFreq` | `0` |
| `UseLyrics` | `true` | `SpectroMaxFreq` | `20000` |
| `BookForceNote` | `true` | `SpectroGain` | `20` |
| `MultiViz` | `false` | `MultiVizMain` | `0` |
| `MultiViz2` | `3` | `MultiViz3` | `0` |
| `TopPaneRatio` | `2` | `MultiVizRatio` | `0` |
| `TopPaneWideSpectrum` | `false` | | |
| `UseOscilloscope` | `true` | `SpectroRange` | `80` |
| `UseSpectrogram` | `true` | `SpectroFrequencyGain` | `0` |
| `UseSphere` | `true` | `SpectroWindowSize` | `2048` |
| `UseMilkDrop` | `true` | `SpectroZeroPadding` | `2` |
| `MilkDropView` | `false` | `SpectroColors` | `roseus` |
| `MilkDropPresets` | (empty) | `SpectroChannels` | `both` |
| `MilkDropDefaultPreset` | (empty) | `SpectroTimeSpan` | `30` |
| `MilkDropGpu` | (empty) | `SpectroLabels` | `true` |
| `MilkDropFrameRate` | `30` | `SpectroView` | `spectrogram` |
| `MilkDropResolution` | `480` | `SpectroWaterfallGraphs` | `40` |
| `MilkDropWindowResolution` | `1280` | `SpectroWaterfallSpacing` | `120` |
| `MilkDropPresetDuration` | `25` | `SpectroWaterfallSlant` | `25` |
| `MilkDropAuto` | `false` | `SpectroWaterfallHeight` | `30` |
| `MilkDropAutoVideoWas` | `false` | `SpectroWaterfallResolution` | `normal` |
| `MilkDropShuffle` | `true` | `SpectroLastStyle0` | `1` |
| `MilkDropShuffleFavourites` | `false` | `Visualizer` | `true` |
| `MilkDropHardCutSensitivity` | `20` | `MetaDataOnly` | `false` |

### Anima/Viz, emoji, marquee, sound

ANIMA/VIZ tab: visuals, video, MilkDrop, the field, emoji, marquee, stereo and loudness normalization.

| Key | Default | Key | Default |
|---|---|---|---|
| `VisualizerFluidity` | `10` | `HifiFrequencyScale` | `mel` |
| `WaveformStyle` | `smooth` | `HifiGain` | `-2` |
| `DiskRotationSpeed` | `0.1` | `HifiRange` | `68` |
| `StartMode` | `player` | `HifiFluidity` | `10` |
| `UseModePlayer` | `true` | `HifiDegradationSpeed` | `8` |
| `UseModeRadio` | `true` | `HifiViscosity` | `3` |
| `UseModeAudiobook` | `true` | `HifiAdapt` | `on` |
| `ModeOrder` | `player,radio,audiobook` | `HifiSplit` | `add` |
| `BlackBackground` | `true` | `HifiColor` | `gradient` |
| `RemoteApp` | `false` | `LyricsAlignment` | `center` |
| `RemoteAppPort` | `4747` | `LyricsAnimation` | `full` |
| `RemoteAppPin` | (empty) | `ReplaceEmoji` | `true` |
| `ShareProfiles` | `false` | `MarqueeScrolling` | `true` |
| `SpectroHistory` | `true` | `StereoPlayback` | `true` |
| `BookmarkAsk` | `true` | `NormalizeVolume` | `true` |
| `BookCoverWave` | `true` | `FadeIn` | `false` |
| `TerminalDefaultFont` | `false` | `FadeOut` | `false` |
| `TerminalFont` | `Mousiki Mono` | `Crossfade` | `false` |
| `AudioDevice` | (empty) | `FadeLength` | `4000` |
| `BookSpeed` | `1.00` | `FadeCurve` | `0` |
| `BookCover` | `false` | `TrimSilence` | `false` |
| `UpdateCheck` | `true` | `TrimThreshold` | `-60` |
| `TrackBufferMB` | `24` | `NormalizeTargetLufs` | `-16` |
| `TerminalCols` | `120` | `NormalizeMaxBoostDb` | `9` |
| `TerminalRows` | `32` | `EqualizerEnabled` | `false` |
| `UseTerminalSettings` | `false` | `EqualizerBands` | `0,0,0,0,0,0,0,0,0,0` |
| `FullScreen` | `false` | `ConsoleVerbosity` | `basic` |
| `ReduceMotionWhenPaused` | `true` | `SleepFade` | `true` |
| `LowResourceMode` | `false` | `MilkDropDither` | `auto` |
| `UseChladni` | `true` | `ChladniStyle` | `image` |
| `ChladniShapes` | `shifting` | | |
| `ChladniGrains` | `60000` | | |
| `ChladniVoices` | `4` | `ChladniMorphSpeed` | `50` |
| `ChladniAgitation` | `50` | `ChladniLineWidth` | `40` |
| `ChladniGlow` | `60` | `ChladniAfterglow` | `30` |
| `ChladniMinFreq` | `55` | `ChladniMaxFreq` | `3520` |
| `ChladniComplexity` | `16` | `ChladniLayout` | `one plate` |
| `ChladniColors` | `gradient` | `ChladniFrameRate` | `30` |
| `ChladniDotThreshold` | `28` | `ChladniEffect` | `off` |
| `ChladniEffectOn` | `true` | `ChladniDither` | `auto` |
| `ChladniWindowResolution` | `800` | | |
| `ChladniBrailleGrains` | `25000` | | |
| `ChladniBrailleLineWidth` | `25` | `ChladniBrailleGlow` | `10` |
| `ChladniBrailleAfterglow` | `25` | `ChladniBrailleColors` | `gradient` |
| `ChladniBrailleFrameRate` | `30` | `ChladniBrailleDotThreshold` | `40` |
| `ChladniBrailleEffect` | `off` | `ChladniBrailleEffectOn` | `true` |
| `ChladniBrailleDither` | `auto` | | |
| `ReduceMotionUnfocused` | `false` | `ReduceMotionDelay` | `3` |
| `RateCap96` | `true` | `MenuIndexClassic` | `false` |
| `PauseFade` | `true` | `WizardSeen` | `false` |
| `AutoPlay` | `false` | `SidPlayLength` | `180` |
| `Gapless` | `off` | `KaraokeLyricsSize` | `1` |
| `PauseSphere` | `false` | `TranslateService` | `google` |
| `MediaKeys` | `true` | `TranslateTo` | `en` |
| `RemoteAppCli` | `false` | `TranslateFrom` | `auto` |
| `RemoteAppHosts` | (empty) | `AutoSave` | `true` |
| `PlaybackMode` | `list` | `AutoSaveIndicator` | `true` |
| `VisualizerDegradationSpeed` | `8` | `AutoSaveDelayInSec` | `30` |
| `VisualizerViscosity` | `3` | `AutoSaveChr` | `•` |
| `VisualizerStyle` | `hifi` | `AutoSaveIndicatorType` | `blink` |
| `HifiResolution` | `fine` | `AutoSaveC1` | (empty) |
| `HifiChannels` | `stereo` | `AutoSaveC2` | (empty) |
| `HifiScale` | `low` |  | |

### Hotkeys

The hotkeys as they are bound without a `HKey...=` line in `config.txt` (the word after `HKey` is the action).

| Key | Default | Key | Default |
|---|---|---|---|
| `Setting` | `s` | `QueueMoveTop` | `$` |
| `NavigateUp` | `ARROW_KEY_UP` | `CoverNext` | `CTRL+Z` |
| `NavigateDown` | `ARROW_KEY_DOWN` | `ToggleLyrics` | `.` |
| `Play` | `ENTER` | `Playlist` | `P` |
| `PlayNextSong` | `n` | `QueueMoveUp` | `4` |
| `PlayPreviousSong` | `b` | `SleepTimer` | `Z` |
| `TogglePlayPause` | `p` | `Cheatsheet` | `?` |
| `CyclePlayMode` | `m` | `SpectroWindow` | `(` |
| `CyclePlayModeBack` | `j` | `MilkdropWindow` | `;` |
| `Search` | `/` | `QueueAddEnd` | `e` |
| `SeekForward` | `ARROW_KEY_RIGHT` | `SpectroFull` | `U` |
| `SeekBackward` | `ARROW_KEY_LEFT` | `NormMenu` | `V` |
| `IncreaseVolume` | `+` | `VisualsMenu` | `:` |
| `DecreaseVolume` | `-` | `VideoFx` | `g` |
| `AddHoveringSongToQueue` | `a` | `AddToPlaylist` | `A` |
| `RemoveHoveringSongFromQueue` | `d` | `QueueUndoClear` | `CTRL+SHIFT+Z` |
| `SwitchBetweenCards` | `TAB` | `QueueToPlaylist` | `CTRL+SHIFT+U` |
| `FilterForFolder` | `f` | `VideoFxBack` | `h` |
| `ClearFilter` | `c` | `BulkAdd` | `G` |
| `Quit` | `q` | `StyleOptions` | `S` |
| `DownloadStream` | `y` | `VideoFetch` | `ALT+V` |
| `ToggleNormalize` | `` | `Translit` | `"` |
| `ToggleMetaOnly` | `N` | `RefreshUi` | `CTRL+R` |
| `RestartTrack` | `r` | | |
| `MetaEditor` | `M` | `LyricsTiming` | `ALT+L` |
| `History` | `H` | `Creator` | `^` |
| `Equalizer` | `E` | `FetchTags` | `B` |
| `ScopeWindow` | `)` | `Rescan` | `R` |
| `Console` | `t` | `Karaoke` | `k` |
| `ListOverlay` | `L` | `ScopeBig` | `=` |
| `ClearQueue` | `X` | `QueueMoveBottom` | `%` |
| `CycleSortMode` | `T` | `QueueLock` | `!` |
| `QueueMoveDown` | `5` | `ToggleWaveform` | `w` |
| `ToggleLyricsBack` | `,` | `QueueOverlay` | `K` |
| `ShuffleNext` | `#` | `SpectroMenu` | `I` |
| `CoverFetch` | `ALT+C` | `ModePrev` | `_` |
| `RetryLyrics` | `l` | `FolderOverlay` | `F` |
| `Video` | `Y` | `ModeNext` | `*` |
| `ToggleMute` | `x` | `ConvertOverlay` | `C` |
| `AudioDevice` | `&` | `CoverPrev` | `CTRL+T` |
| `Menus` | `<` | `Bookmark` | `B` |
| `BarsMenu` | `B` | `VideoFull` | `v` |
| `OscMenu` | `O` | `ReadLyrics` | `CTRL+L` |
| `KaraokeBigger` | `*` | `Wizard` | `W` |
| `KaraokeSmaller` | `_` |  | |

<!-- DEFAULTS END -->

---

## About this app

### Original developer of v1.0

| | | | |
|---|---|---|---|
| **Developer** | ender | **GitHub** | [itzender5820](https://github.com/itzender5820) |
| **Email** | itz.ender5820@gmail.com | **Version** | original and final v1.0 |
| | | **Licence** | Apache Licence 2.0 |

### Windows port, incl. extensive modifications up to v5.6.0 (including the radio and audio book modes)

| | | | |
|---|---|---|---|
| **Developer** | Steffen Schwerdtfeger | **GitHub** | [StSchwerdtfeger](https://github.com/StSchwerdtfeger) |
| **Email** | fanti.blub@gmail.com | **Version** | current v5.6.0 |
| | | **Licence** | Apache Licence 2.0 |

### Third-party software and licences

Mousiki is licensed under the Apache Licence 2.0 (file `LICENSE`). It contains or uses the following third-party software; the full licence texts are in `THIRD_PARTY_LICENSES.txt`, which is next to the program in every installer and portable package (and in the repository root).

| Component | Used for | Licence | How |
|---|---|---|---|
| miniaudio 0.11.26 | Audio output and decoding of MP3 / FLAC / WAV | Public domain (Unlicense) or MIT-0 | Compiled in |
| KISS FFT | Spectrum visualizer, spectrogram | BSD-3-Clause | Compiled in |
| miniz 3.1.2 | Compresses the image-style pictures (Kitty graphics) | MIT | Compiled in |
| Roseus colour map | Default spectrogram colours | CC0 1.0 | Compiled in |
| Chromaprint 1.6.2 (with its own KISS FFT) | `fpcalc`, the AcoustID fingerprint helper | MIT (upstream treats the full project as LGPL-2.1 because of FFmpeg parts that are not included here) | Compiled into `fpcalc` |
| SDL2 | Scope window and spectrogram window | zlib | Loaded at run time; `SDL2.dll` is included in the Windows packages |
| FFmpeg (`ffmpeg`, `ffprobe`) | Decoding, metadata, tag writing, radio streams, recordings | GPL-3.0 (bundled builds) | Separate program; bundled on Windows and in the Linux portable zip |
| yt-dlp | YouTube / SoundCloud / Bandcamp streams and downloads | Unlicense | Separate program; bundled in the packages |
| Python (embeddable, Windows) | Lyrics, fast search, AcoustID and Bandcamp scripts (standard library only, no PyPI packages) | PSF | Bundled in the Windows package |
| sidplayfp, libopenmpt, libgme | C64 SID tunes, tracker modules, game music | GPL-2.0+ / BSD-3-Clause / LGPL-2.1+ | Optional, not bundled (sidplayfp runs as a program, the others through FFmpeg) |
| curl | The radio's Radio Browser search | curl licence | Separate program (part of Windows 10+, macOS and most Linux systems) |

Each package also has a `THIRD-PARTY.txt` that lists the tools bundled in exactly that package, with their download sources.
