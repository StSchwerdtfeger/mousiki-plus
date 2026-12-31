# Mousiki Remote (Android app)

Controls a Mousiki that runs on a computer in the same network: the spinning braille disk, the meta data, the working
dummy buttons (seek / play-pause), next / previous, random, volume, playback mode, the local list and the saved playlists (tap: play / into the queue), clear queue, the station list (tap: tune), the manual and the
switch between the music player, the radio and the audio book player (its LISTS is the library with folders, books and chapters; the book cover or the default picture is shown at full resolution) -- in the colours of the theme Mousiki uses.

## How it works

* Mousiki has a small web server, **off by default** and built into the program (your own build works the same as an
  installed one): Settings -> ON/OFF -> MODES -> **Remote App** -> `ENTER` opens the REMOTE APP overlay -- switch it on,
  scan the QR code with the phone camera (opens the remote, logged in), or note the address and PIN for the app; port
  and PIN can be changed there. `mousiki --remote-info` prints the address and the PIN too.
* Mousiki draws the phone screen itself (`src/app_phone.cpp`, `build_phone_screen()` in `src_radio/radio_ui.cpp`) and
  sends it as lines of terminal text. The page `web/index.html` (built into Mousiki by `tools/web_to_inc.py`) paints them
  the way a terminal does -- braille as thick round dots, box lines as lines -- and sends back the command of the box
  you tap. So the app always looks like the Mousiki version it talks to.
* The Android app (`android/`) is a full-screen view of that page plus a connect screen (address, port, PIN, and a search
  for Mousiki in the network), the back button, haptic feedback and "keep the screen on".
* Without the app: open `http://<computer>:4747` in the phone's browser (same page; "Add to home screen" works too).

In the music player, tapping the right / left side of the disk steps through the visuals of the small field (the
computer follows); video and MilkDrop are sent as small pictures.

Long-press anywhere (or tap the title) for the remote's own settings: the 16 base colours (Windows Terminal, xterm,
GNOME -- match your terminal's scheme), the size of the braille dots, the PIN, the manual.

## Cannot connect?

Open `http://127.0.0.1:4747` in the computer's browser, then the address the REMOTE APP overlay shows (e.g.
`http://192.168.0.71:4747`). If the first loads and the second does not, something on the computer blocks the home
network before Mousiki sees the connection -- usually a **VPN**: in NordVPN turn **off** *Stay invisible on LAN* (and check
Kill Switch / Threat Protection; its local-network block stays on even while disconnected), in other VPN apps allow
*local network / LAN access*. Also check that the phone is in the same Wi-Fi (no guest network, no VPN on the phone) and
that the router does not isolate clients. More in the user manual, chapter 13 ("No connection?" and the FAQ).

## Getting the APK

* **Download apk.zip from above** Download mousiki-remote-apk-v1.1.0.zip from above and install - might take a while to install (specially when scanned first by Google protect protocols). For me it worked after the second attempt...
* **GitHub:** the workflow `.github/workflows/remote-app.yml` builds it on every change of `remote_app/android/` (or by
  hand: Actions -> "Remote app (Android)" -> Run workflow). The APK is under the run's *Artifacts* (`mousiki-remote-apk`).
* **Android Studio:** open `remote_app/android`, then Build -> Build APK(s).
* **Command line** (JDK 17 and the Android SDK installed, `ANDROID_HOME` set): `cd remote_app/android && ./gradlew assembleDebug`
  -> `app/build/outputs/apk/debug/app-debug.apk`.

Install it on the phone (allow "install unknown apps" for the file manager or browser you open it with).

## Security

The server only answers in the local network (it listens on the computer's addresses; a router does not forward it to
the internet unless you set that up). It also turns away every address that is not one of the home network (or the computer itself). Every command needs the PIN;
10 wrong PINs in a row lock that device out for a minute (only that one: another device cannot lock your phone out). The
connection is plain HTTP, so use it on a network you trust; a new PIN (REMOTE APP overlay) ends every lock-out.
For HTTPS put a reverse proxy in front (user manual, *HTTPS through a reverse proxy*); app 1.1.0 and newer accepts an
`https://` address and trusts the certificate authorities installed on the phone.
Only the fixed remote commands exist -- nothing can read or change files. Turn Remote App off when you do not use it.
