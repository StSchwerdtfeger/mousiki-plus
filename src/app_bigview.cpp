// "," and "." in a big view (lyrics / karaoke, oscilloscope, spectrogram, video, MilkDrop, Chladni full screen): on to the big view of
// the previous / next visual, in the order of the small field (Settings -> ANIMA/VIZ -> Viz Order). The sphere has no big view.
#include "app.h"
#include "app_internal.h"
#include "creator_state.h"
#include "settings.h"

#include <algorithm>

namespace mousiki {

// The big view that is open, as its number in the Viz Order (1 osci, 2 spectro, 3 lyrics, 4 video, 5 MilkDrop, 6 Chladni); -1: none,
// or one that has its own panel or text field open (the keys are theirs then).
int App::big_view_current() const {
    if (mode_ == Mode::Karaoke) return 3;
    if (mode_ != Mode::Browse || creator_->show) return -1;
    if (chladni_full_) return 6;
    if (video_full_) return video_opts_open_ ? -1 : vfull_wants_md() && milkdrop_usable() ? 5 : 4;
    if (scope_big_) return scope_big_color_edit_ ? -1 : 1;
    if (spectro_.full) return 2;
    return -1;
}

bool App::big_view_usable(int v) const {
    if (v == 3) return !audiobook_ && !listening_ && settings_.use_lyrics;
    if (v == 4 && listening_) return listen_viz_possible(4);
    if (v == 4) // (like the video key: only for a track that has a video)
        return !audiobook_ && !listening_ && settings_.video_mode && has_track_ && !video_shown_for(current_.path).empty();
    if (v == 5) return !audiobook_ && milkdrop_usable();   // (the big video overlay shows it: not in the audio book player)
    return v != 0 && settings_.viz_usable(v);
}

void App::big_view_step(int dir) {
    const int cur = big_view_current();
    if (cur < 0) return;
    int pos = 0;
    for (int i = 0; i < 7; ++i)
        if (settings_.viz_order[i] == cur) pos = i;
    int next = cur;
    for (int k = 1; k < 7 && next == cur; ++k) {
        const int c = settings_.viz_order[((pos + dir * k) % 7 + 7) % 7];
        if (big_view_usable(c)) next = c;
    }
    if (next == cur) return;

    // close the one that is open ...
    if (mode_ == Mode::Karaoke && karaoke_size_dirty_) {
        save_settings(settings_);
        karaoke_size_dirty_ = false;
    }
    mode_ = Mode::Browse;
    chladni_full_ = chladni_only_ = false;
    scope_big_ = scope_metrics_open_ = false;
    spectro_.full = false;
    video_full_ = video_only_ = false;
    video_pic_key_.clear();
    milkdrop_pic_key_.clear();
    chladni_pic_key_.clear();

    // ... and open the next one
    const char* name = "";
    switch (next) {
        case 1:
            scope_big_ = true;
            name = "oscilloscope";
            break;
        case 2:
            spectro_.full = true;
            name = "spectrogram";
            break;
        case 3:
            mode_ = Mode::Karaoke;
            name = "lyrics";
            break;
        case 6:
            chladni_full_ = true;
            name = "chladni";
            break;
        default:   // 4 video, 5 MilkDrop: the big video overlay with that source
            if (listening_ && next == 4) listen_window_full_toggle();
            else video_full_toggle();
            settings_.vfull_milkdrop = next == 5;
            name = next == 5 ? "milkdrop" : "video";
            break;
    }
    status_line_ = std::string("full screen: ") + name + "  (" + hotkey_text("HKeyToggleLyricsBack", ",") + " / " + hotkey_text("HKeyToggleLyrics", ".") +
        " switch, ESC closes)";
    force_redraw_ = true;
}

} // namespace mousiki
