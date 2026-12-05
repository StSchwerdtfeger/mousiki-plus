#pragma once
// The SCROBBLING overlay (Settings -> GENERAL -> SCROBBLING -> Last.fm / ListenBrainz, music player): connect and disconnect the two
// services, switch them and "now playing" on / off, enter a Last.fm API key of one's own. It only draws and turns keys into actions;
// the App hands the actions to the Scrobbler (scrobble_service.h). Drawn like the REMOTE APP overlay (remote_overlay.h: same Style).
// (tests: tests/test_scrobble.cpp)
#include <string>
#include <vector>

#include "remote_overlay.h"   // remote_ui::Style
#include "scrobble_service.h"

namespace mousiki::scrobble_ui {

enum Row { kRowLastfm = 0, kRowLastfmOn, kRowLb, kRowLbOn, kRowNowPlaying, kRowApiKey, kRows };

struct State {
    bool open = false;
    int row = 0;
    // typing: 0 no, 1 the ListenBrainz token, 2 the API key, 3 the API secret (the key typed before it waits in `key`)
    int editing = 0;
    std::string buffer, key;
    // asking "y / n": 0 no, 1 disconnect Last.fm, 2 disconnect ListenBrainz, 3 delete the own API key
    int ask = 0;
    std::string status;
};

struct Action {
    enum Kind { None, Close, LfConnect, LfCancel, LfOpenPage, LbConnect, Disconnect, SetEnabled, SetNowPlaying, SetKey, ClearKey } kind = None;
    int which = 0;        // Disconnect / SetEnabled: 0 Last.fm, 1 ListenBrainz
    bool on = false;      // SetEnabled / SetNowPlaying
    std::string text;     // LbConnect: the token; SetKey: the key
    std::string text2;    // SetKey: the secret
};

// The panel as lines of equal visible width (`width` returns it), at most max_w x max_h.
std::vector<std::string> build(const State& st, const scrobble::View& v, const remote_ui::Style& s, int max_w, int max_h, int& width);

// One key. `arrow`: the key was an arrow ('A'..'D').
Action key(State& st, const scrobble::View& v, int k, bool arrow);
// A paste (CTRL+v, the terminal's paste) into the field being typed in: printable ASCII only, line breaks and blanks dropped.
void paste(State& st, const std::string& text);
// A field is being typed in (CTRL+c / v go to it, the screen keeps the keys).
inline bool typing(const State& st) { return st.editing != 0; }

// The value the Settings screen shows on the two rows (Settings -> GENERAL -> SCROBBLING).
std::string row_value(const scrobble::View& v, int which);

}  // namespace mousiki::scrobble_ui
