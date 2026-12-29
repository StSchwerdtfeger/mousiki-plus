// The Video mode of the music player (HKeyVideo): video files in the library, and the "video" view of the Viz / Lyrics field: the
// picture of the track's video (a real picture in Kitty / Sixel terminals, braille dots elsewhere) with the current lyric line under it.
// The sound is the player's as always; the picture only follows its clock (video_player.h).
#include <cstdio>
#include "app.h"
#include "app_state_listen.h"
#include "video_track_rules.h"
#include "scope_window.h"
#include "milkdrop.h"
#include "chladni.h"
#include "app_state_device.h"
#include "app_internal.h"
#include "console_log.h"
#include "video_timing.h"
#include "path_utf8.h"
#include "utf8_util.h"
#include "video_links.h"
#include "lyrics_translate.h"
#include "scope_big.h"

#include <type_traits>
#include <algorithm>
#include <sstream>
#include <system_error>
#include <chrono>
#include <cmath>

namespace mousiki {

namespace {
std::string lower_stem(const fs::path& p) {
    std::string s = path_utf8(p.stem());
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
}  // namespace

// The video file that belongs to a track: the one linked to it by hand; else the track itself when it is a video file; else a video file of the same name in the
// same folder; else any video file of the library with the same name (case does not matter).
std::string App::video_source_for(const fs::path& track) const {
    if (track.empty()) return std::string();
    if (LocalSource::is_video_file(track)) return path_utf8(track);
    if (VideoLinks::get().is_none(path_utf8(track))) return std::string(); // the connection was removed on purpose: no pairing by file name either
    { // linked by hand ([ Video Option ] in the meta editor, a Search YT download): that one, when the file is there
        const std::string linked = VideoLinks::get().video_for(path_utf8(track));
        std::error_code lec;
        if (!linked.empty() && fs::exists(path_from_utf8(linked), lec)) return linked;
    }
    // The search of the folder and the library below is the costly part (a directory listing and a pass over every track), and the
    // meta panel asks for it on every frame: the answer is kept per track.
    const std::string key = path_utf8(track);
    const auto now = std::chrono::steady_clock::now();
    {
        std::lock_guard<std::mutex> lk(vsrc_mu_);
        if (vsrc_rev_ != static_cast<uint64_t>(video_rev_) || vsrc_n_ != all_local_tracks_.size()) {
            vsrc_.clear();
            vsrc_rev_ = static_cast<uint64_t>(video_rev_);
            vsrc_n_ = all_local_tracks_.size();
        }
        const auto hit = vsrc_.find(key);
        if (hit != vsrc_.end() && now - hit->second.second < std::chrono::seconds(2)) return hit->second.first;
    }
    std::string found;
    const std::string stem = lower_stem(track);
    std::error_code ec;
    for (const fs::path& dir : {track.parent_path()}) {
        for (fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end && found.empty(); it.increment(ec)) {
            std::error_code e2;
            if (!it->is_regular_file(e2)) continue;
            if (LocalSource::is_video_file(it->path()) && lower_stem(it->path()) == stem) found = path_utf8(it->path());
        }
    }
    if (found.empty())
        for (const auto& t : all_local_tracks_)
            if (LocalSource::is_video_file(t.path) && lower_stem(t.path) == stem) {
                found = path_utf8(t.path);
                break;
            }
    {
        std::lock_guard<std::mutex> lk(vsrc_mu_);
        if (vsrc_.size() > 512) vsrc_.clear();
        vsrc_[key] = {found, now};
    }
    return found;
}

std::string App::paired_song_for_video(const std::string& video) const {
    if (video.empty() || !LocalSource::is_video_file(path_from_utf8(video))) return std::string();
    const auto now = std::chrono::steady_clock::now();
    {
        std::lock_guard<std::mutex> lk(psong_mu_);
        const auto hit = psong_.find(video);
        if (hit != psong_.end() && now - hit->second.second < std::chrono::seconds(2)) return hit->second.first;
    }
    std::string found;
    const std::vector<std::string> linked = VideoLinks::get().tracks_for(video);
    if (!linked.empty()) found = linked.front();
    if (found.empty()) {
        const std::string stem = lower_stem(path_from_utf8(video));
        for (const auto& t : all_local_tracks_)
            if (!LocalSource::is_video_file(t.path) && lower_stem(t.path) == stem) {
                found = path_utf8(t.path);
                break;
            }
    }
    std::lock_guard<std::mutex> lk(psong_mu_);
    if (psong_.size() > 512) psong_.clear();
    psong_[video] = {found, now};
    return found;
}

bool App::song_paired_with_video(const fs::path& track) const {
    return settings_.video_mode && !track.empty() && !LocalSource::is_video_file(track) && !video_source_for(track).empty();
}

// A video of the library that is paired with a track (by hand, a download, or the same name beside it) has no tags of its own most of
// the time: the lists show the tags of that track for it. Tags the video has itself win. Runs when tags arrived, a pairing changed or
// the library changed; takes the borrowed tags out again when the pairing is gone or the Video mode is off.
void App::borrow_video_tags() {
    const uint64_t ver = row_meta_tags_version_.load(std::memory_order_relaxed);
    if (ver == bv_ver_ && video_rev_ == bv_rev_ && all_local_tracks_.size() == bv_n_ && settings_.video_mode == bv_mode_) return;
    bv_ver_ = ver;
    bv_rev_ = video_rev_;
    bv_n_ = all_local_tracks_.size();
    bv_mode_ = settings_.video_mode;
    auto lower = [](std::string s) {
        for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    };
    std::unordered_map<std::string, std::string> by_stem; // folder + file name without the extension -> the audio track
    std::unordered_map<std::string, std::string> link_of; // video -> a linked track
    std::vector<std::string> videos;
    if (settings_.video_mode) {
        for (const LocalTrack& t : all_local_tracks_) {
            if (LocalSource::is_video_file(t.path)) videos.push_back(path_utf8(t.path));
            else by_stem[lower(path_utf8(t.path.parent_path())) + "/" + lower(path_utf8(t.path.stem()))] = path_utf8(t.path);
        }
        for (const auto& kv : VideoLinks::get().all()) link_of[kv.second] = kv.first;
    }
    bool changed = false;
    {
        std::lock_guard<std::mutex> lk(row_meta_mutex_);
        std::unordered_map<std::string, RowMeta> now;
        for (const std::string& v : videos) {
            std::string tr;
            const auto li = link_of.find(v);
            if (li != link_of.end()) tr = li->second;
            if (tr.empty()) {
                const fs::path vp = path_from_utf8(v);
                const auto si = by_stem.find(lower(path_utf8(vp.parent_path())) + "/" + lower(path_utf8(vp.stem())));
                if (si != by_stem.end()) tr = si->second;
            }
            if (tr.empty() || VideoLinks::get().is_none(tr)) continue;
            const auto vit = row_meta_cache_.find(v);
            const auto tit = row_meta_cache_.find(tr);
            if (vit == row_meta_cache_.end() || tit == row_meta_cache_.end() || !tit->second.tags_resolved) continue;
            const RowMeta& src = tit->second;
            if (src.artist.empty() && src.title.empty() && src.album.empty() && src.year.empty()) continue;
            const auto bi = borrowed_tags_.find(v);
            const bool is_borrowed = bi != borrowed_tags_.end() && bi->second.artist == vit->second.artist && bi->second.title == vit->second.title &&
                bi->second.album == vit->second.album && bi->second.year == vit->second.year;
            const RowMeta& own = vit->second;
            if (!is_borrowed && (!own.artist.empty() || !own.title.empty() || !own.album.empty())) continue; // the video has tags of its own
            RowMeta nm = own;
            nm.artist = src.artist;
            nm.title = src.title;
            nm.album = src.album;
            nm.year = src.year;
            nm.tags_resolved = true;
            if (nm.artist != own.artist || nm.title != own.title || nm.album != own.album || nm.year != own.year || !own.tags_resolved) {
                vit->second = nm;
                changed = true;
            }
            now[v] = nm;
        }
        for (const auto& kv : borrowed_tags_) { // no longer paired (or the mode is off): the video is read again
            if (now.count(kv.first)) continue;
            const auto vit = row_meta_cache_.find(kv.first);
            if (vit != row_meta_cache_.end() && vit->second.artist == kv.second.artist && vit->second.title == kv.second.title) {
                row_meta_cache_.erase(vit);
                changed = true;
            }
        }
        borrowed_tags_ = std::move(now);
    }
    if (changed) {
        search_.idx.clear(); // (rebuilt on the next search, with the tags the lists show now)
        bv_ver_ = row_meta_tags_version_.fetch_add(1, std::memory_order_relaxed) + 1;
    }
}

// The Format line of the metadata: a video file shows its own type ("MP4"); a track with a paired video (Video mode on) shows both
// ("MP3, MP4"); anything else what the probe found. Cached per track / pairing state.
std::string App::format_text() const {
    auto ext_up = [](const fs::path& p) {
        std::string e = path_utf8(p.extension());
        if (!e.empty() && e[0] == '.') e.erase(0, 1);
        for (auto& c : e) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return e;
    };
    if (current_.path.empty()) return metadata_.format;
    const std::string key = path_utf8(current_.path) + "|" + std::to_string(video_rev_) + (settings_.video_mode ? "1" : "0") + "|" + metadata_.format;
    if (key == fmt_key_) return fmt_val_;
    std::string out = metadata_.format;
    if (LocalSource::is_video_file(current_.path)) {
        const std::string e = ext_up(current_.path);
        if (!e.empty()) out = e;
    } else if (settings_.video_mode) {
        const std::string v = video_source_for(current_.path);
        const std::string ve = v.empty() ? std::string() : ext_up(path_from_utf8(v));
        const std::string te = ext_up(current_.path);
        if (!ve.empty()) out = (te.empty() ? metadata_.format : te) + ", " + ve;
    }
    fmt_key_ = key;
    fmt_val_ = out;
    return out;
}

// Auto Video: at every new track, a track with a video switches the field to the video view; one without it to the Lyrics/Viz Default.
void App::video_auto_apply() {
    auto why_no_video = [&]() { // for the log: why this track has no video view
        if (video_own(path_utf8(current_.path)).on == 0) return std::string("\"Video of this track\" is off (individual video settings)");
        if (VideoLinks::get().is_none(path_utf8(current_.path))) return std::string("the connection to its video was removed (Manually Couple Local Files)");
        return std::string("no video file found for it");
    };
    if (audiobook_ || !settings_.video_mode || !settings_.video_auto || !current_.is_local || current_.path.empty()) return;
    if (!video_shown_for(current_.path).empty()) {
        if (!settings_.video_view) { // the view you were on (changed with "." / ",") comes back on a track without a video
            auto_prev_view_ = settings_.milkdrop_view ? 5
                : settings_.element_lyrics            ? 3
                                                      : (settings_.lyric_viz == 6 ? 6 : std::clamp(settings_.lyric_viz, 0, 2));
            auto_prev_known_ = true;
            auto_prev_set_ = true;
        }
        settings_.element_lyrics = true;
        settings_.video_view = true;
        settings_.milkdrop_view = false; // (the video takes the field from the MilkDrop visuals too; "last used" brings them back)
        return;
    }
    log_event("auto video: " + path_utf8(current_.path.filename()) + " has no video: " + why_no_video());
    if (!settings_.video_view) { // a track without a video on another view: the view you chose stays (and is remembered for "last used")
        auto_prev_view_ = settings_.milkdrop_view ? 5 : settings_.element_lyrics ? 3 : (settings_.lyric_viz == 6 ? 6 : std::clamp(settings_.lyric_viz, 0, 2));
        auto_prev_known_ = true;
        return;
    }
    // The video had the field, this track has none. What comes now is decided by the Lyrics/Viz Default of Settings, as it says:
    //   a view (0 .. 3)  -> that view, whatever the field showed before the video
    //   4 last used      -> the view the field was on before the video took it
    //   5 video          -> stays on the video view: "When No Video Shows" (Settings) decides what the field shows
    // (It used to be the view from before the video whatever the default said, and "last used" / "video" always ended on the lyrics.)
    const int dflt = settings_.viz_default;
    auto_prev_set_ = false;
    if (dflt == 5 || (dflt == 4 && !auto_prev_known_))
        return; // (last used, but the field was already on the video when Mousiki started: nothing to go back to, "When No Video Shows" decides)
    settings_.video_view = false;
    const int back = dflt == 4 ? (auto_prev_view_ == 5 || auto_prev_view_ == 6 ? auto_prev_view_ : std::clamp(auto_prev_view_, 0, 3))
        : dflt == 6            ? 5
        : dflt == 7            ? 6
                               : std::clamp(dflt, 0, 3);
    if (back == 5) {
        settings_.element_lyrics = false;
        settings_.milkdrop_view = true;
    } // (MilkDrop before the video)
    else if (back <= 2 || back == 6) {
        settings_.element_lyrics = false;
        settings_.lyric_viz = back;
    } else settings_.element_lyrics = true;
}

void App::video_toggle() {
    settings_.video_mode = !settings_.video_mode;
    if (!settings_.video_mode) {
        settings_.video_view = false;
        video_.stop();
        if (local_sort_mode_ == 4) local_sort_mode_ = 0;
    }
    refresh_local_view(); // the video files join / leave the library list
    if (settings_.video_mode && settings_.video_auto && !audiobook_ && current_.is_local && !current_.path.empty() && !video_shown_for(current_.path).empty()) {
        if (!settings_.video_view) {
            auto_prev_view_ = settings_.milkdrop_view ? 5
                : settings_.element_lyrics            ? 3
                                                      : (settings_.lyric_viz == 6 ? 6 : std::clamp(settings_.lyric_viz, 0, 2));
            auto_prev_known_ = true;
        }
        settings_.element_lyrics = true; // turned on while a track with a video plays: the field jumps to the video at once
        settings_.video_view = true;
        settings_.milkdrop_view = false;
    }
    status_line_ = settings_.video_mode ? "video mode: on (video files are listed, " + hotkey_text("HKeyToggleLyrics", ".") + " cycles to the video view, " +
            hotkey_text("HKeyCycleSortMode", "T") + " shows only the videos)"
                                        : "video mode: off";
    log_event(status_line_);
}

namespace {

// A string with escape sequences as tokens: an escape sequence (ESC [ ... letter) is one, every other UTF-8 character is one.
std::vector<std::pair<bool, std::string>> ansi_tokens(const std::string& s) {
    std::vector<std::pair<bool, std::string>> out;
    for (size_t i = 0; i < s.size();) {
        if (s[i] == '\x1b') {
            size_t j = i + 1;
            if (j < s.size() && s[j] == '[') {
                ++j;
                while (j < s.size() && !(s[j] >= '@' && s[j] <= '~')) ++j;
                if (j < s.size()) ++j;
            }
            out.emplace_back(true, s.substr(i, j - i));
            i = j;
        } else {
            size_t j = i + 1;
            while (j < s.size() && (static_cast<unsigned char>(s[j]) & 0xC0) == 0x80) ++j;
            out.emplace_back(false, s.substr(i, j - i));
            i = j;
        }
    }
    return out;
}

// The padding spaces (outside of escape sequences) a rendered lyric row has at its left / right.
void ansi_pad(const std::string& s, int& lead, int& trail) {
    const auto t = ansi_tokens(s);
    lead = trail = 0;
    for (const auto& tk : t) {
        if (tk.first) continue;
        if (tk.second == " ") ++lead;
        else break;
    }
    for (size_t k = t.size(); k-- > 0;) {
        if (t[k].first) continue;
        if (t[k].second == " ") ++trail;
        else break;
    }
}

// The row without `lead` spaces at the left and `trail` at the right (escape sequences stay), on a black background: every reset
// of the row's own colours gives the black back.
std::string ansi_black_box_row(const std::string& s, int lead, int trail) {
    auto t = ansi_tokens(s);
    int cut = lead;
    for (auto& tk : t) {
        if (cut <= 0) break;
        if (!tk.first && tk.second == " ") {
            tk.second.clear();
            --cut;
        }
    }
    cut = trail;
    for (size_t k = t.size(); k-- > 0 && cut > 0;) {
        if (!t[k].first && t[k].second == " ") {
            t[k].second.clear();
            --cut;
        }
    }
    std::string o = "\x1b[48;2;0;0;0m "; // (true black, not the terminal theme's "black")
    for (const auto& tk : t) {
        o += tk.second;
        if (tk.first && (tk.second == "\x1b[0m" || tk.second == "\x1b[m" || tk.second == "\x1b[49m")) o += "\x1b[48;2;0;0;0m";
    }
    return o + " \x1b[0m";
}

} // namespace


std::string App::video_shown_for(const fs::path& track) const {
    if (track.empty()) return std::string();
    if (video_own(path_utf8(track)).on == 0) return std::string(); // hidden for this track (Style Option)
    return video_source_for(track);
}

// (the rules: video_track_rules.cpp; a track without a path has no options of its own)
VideoTrackOpts App::video_own_for(const fs::path& track) const { return track.empty() ? VideoTrackOpts() : video_own(path_utf8(track)); }
int App::video_size_for(const fs::path& track) const { return video_size_of(video_own_for(track), settings_); }
bool App::video_lyrics_for(const fs::path& track) const { return video_lyrics_of(video_own_for(track), settings_); }
bool App::video_round_for(const fs::path& track) const { return video_round_of(video_own_for(track), settings_); }
int App::video_res_for() const { return video_res_of(has_track_ ? video_own_for(current_.path) : VideoTrackOpts(), settings_); }

int App::video_pic_width() const {
    // (sixel_auto_pct_: the terminal is too slow for the full width, see app.cpp)
    return video_pic_width_of(video_res_for(), gfxs_.proto == GfxProto::Sixel, video_.has_video() ? video_.source_width() : -1, sixel_auto_pct_);
}

VideoLook App::video_look_for(const fs::path& track) const { return video_look_of(video_own_for(track), settings_); }

// The look of the MilkDrop pictures: their own effect (MilkDropEffect=) and dither pattern (MilkDropDither=) with the video's base layer, effect contrast and
// gradient; and the grade of the visuals overlay (Brightness, Saturation, Contrast: milkdrop_bright / _sat / _contrast); no chromatic aberration.
VideoLook App::milkdrop_look() const {
    // (the track's own effect first; Settings shows its own value; Use Effect off: none)
    return milkdrop_look_of(settings_, milkdrop_eff().fx_on, mode_ != Mode::Settings ? md_track_fx_ : -1);
}

VideoLook App::chladni_look() const { return chladni_look_of(settings_); }

void App::chladni_colour(int hue, int& r, int& g, int& b) const {
    osci_palette_rgb(settings_, settings_.chladni.palette, static_cast<float>(hue) / 255.0f, r, g, b);
}

// The newest audio into the engine (the oscilloscope's ring holds it for the player and the radio alike).
double App::chladni_feed() const {
    chladni_mono_.resize(8192);
    const size_t n = scope_.recent_mono(chladni_mono_.data(), chladni_mono_.size());
    const auto now = std::chrono::steady_clock::now();
    const double dt = std::clamp(
        chladni_last_ == std::chrono::steady_clock::time_point() ? 1.0 / 30.0 : std::chrono::duration<double>(now - chladni_last_).count(), 0.004, 0.25);
    chladni_last_ = now;
    chladni_.analyse(chladni_mono_.data(), n, std::max(8000, player_.sample_rate()), settings_.chladni, dt);
    return dt;
}

int App::video_fx_for(const fs::path& track) const { return video_fx_of(video_own_for(track), settings_); }

void App::video_ensure_source() const {
    const std::string cur = path_utf8(current_.path);
    if (cur != video_for_track_) {
        video_for_track_ = cur;
        video_.set_source(video_shown_for(current_.path));
        video_pic_key_.clear();
    }
}

// The lyric block (line + translation) for the video's views. The translation is shown in ( ) in the inactive lyrics colour, without any
// highlighting of its own: the sung words are lit on the lyric line only.
std::vector<std::string> lyric_translation_rows(const std::vector<LyricLine>& lines, const std::vector<std::string>* tr, int act, double lt, int width,
                                                int mode, const Settings& settings) {
    if (lines.empty() || act < 0 || act >= static_cast<int>(lines.size())) return {};
    const LyricLine& cur = lines[static_cast<size_t>(act)];
    std::string text;
    if (tr && mode >= 2 && act < static_cast<int>(tr->size())) text = (*tr)[static_cast<size_t>(act)];
    if (text == cur.full_text) text.clear(); // (the lyrics already are in that language)
    if (mode == 1 || text.empty()) return render_lyric_line_wrapped(cur, lt, width, true, settings); // (no translation for this line: the lyric line)
    LyricLine tl;
    tl.start_time = cur.start_time;
    tl.full_text = "(" + text + ")";
    std::vector<std::string> rows;
    if (mode == 2) rows = render_lyric_line_wrapped(cur, lt, width, true, settings);
    for (const std::string& r : render_lyric_line_wrapped(tl, lt, width, false, settings)) rows.push_back(r);
    return rows;
}

// The saved translations of the lyrics that play (the caller holds lyrics_.mutex if `cur` is lyrics_.result.lines). The lyrics are read the way
// READ LYRICS reads them (that is what a translation's fingerprint was made from). With several lyrics files that have a translation the
// one that was edited last is used; its translations are listed with the one for Translate To first.
const std::vector<App::VTr>& App::video_translations(const std::vector<LyricLine>& cur) const {
    static const std::vector<VTr> none;
    if (!has_track_ || audiobook_ || cur.empty()) return none;
    const std::string key = path_utf8(current_.path) + "|" + settings_.translate_to + "|" + settings_.translate_service + "|" + std::to_string(cur.size()) +
        "|" + cur.front().full_text;
    const auto now = std::chrono::steady_clock::now();
    if (key == vtr_key_ && (!vtr_all_.empty() || now - vtr_at_ < std::chrono::seconds(3))) return vtr_all_;
    vtr_key_ = key;
    vtr_at_ = now;
    vtr_all_.clear();
    std::vector<LyricsVersion> vs = list_lyrics_versions(current_.path);
    auto edited = [](const LyricsVersion& v) {
        std::error_code ec;
        if (v.file.empty()) return fs::file_time_type::min();
        const auto t = fs::last_write_time(v.file, ec);
        return ec ? fs::file_time_type::min() : t;
    };
    std::stable_sort(vs.begin(), vs.end(), [&](const LyricsVersion& a, const LyricsVersion& b) {
        const auto ta = edited(a), tb = edited(b);
        if (ta != tb) return ta > tb; // the file edited last first
        return a.active && !b.active;
    });
    for (const LyricsVersion& v : vs) {
        double delay = 0.0;
        const std::vector<LyricLine> timed = lyrics_read_lines(read_lyrics_version_text(current_.path, v), &delay);
        if (timed.empty()) continue;
        std::vector<std::string> plain;
        for (const LyricLine& l : timed) plain.push_back(l.full_text);
        std::vector<TranslationInfo> tl = list_lyrics_translations(current_.path, v, plain);
        if (tl.empty()) continue;
        std::stable_sort(tl.begin(), tl.end(), [&](const TranslationInfo& a, const TranslationInfo& b) {
            const int ra = (a.to == settings_.translate_to ? 2 : 0) + (a.service == settings_.translate_service ? 1 : 0);
            const int rb = (b.to == settings_.translate_to ? 2 : 0) + (b.service == settings_.translate_service ? 1 : 0);
            return ra > rb;
        });
        std::vector<VTr> found;
        for (const TranslationInfo& info : tl) {
            LyricsTranslation t;
            if (!load_lyrics_translation(current_.path, v, info.to, plain, t, info.service) || t.same || t.lines.size() != plain.size()) continue;
            // line by line: the same time stamp (or, with equal counts, the same place)
            std::vector<std::string> out(cur.size());
            bool any = false;
            for (size_t k = 0; k < cur.size(); ++k) {
                int at = -1;
                if (cur.size() == timed.size()) at = static_cast<int>(k);
                else
                    for (size_t m = 0; m < timed.size(); ++m)
                        if (std::abs(timed[m].start_time - cur[k].start_time) < 0.02 && timed[m].full_text == cur[k].full_text) {
                            at = static_cast<int>(m);
                            break;
                        }
                if (at >= 0) {
                    out[k] = t.lines[static_cast<size_t>(at)];
                    if (!out[k].empty()) any = true;
                }
            }
            if (any) found.push_back({info.to + "|" + info.service, std::move(out)});
        }
        if (found.empty()) continue;
        // two translations into the same language (other services): the service tells them apart
        for (VTr& f : found) {
            const std::string to = f.label.substr(0, f.label.find('|'));
            int same = 0;
            for (const VTr& g : found)
                if (g.label.substr(0, g.label.find('|')) == to) ++same;
            f.label = same > 1 ? to + " (" + f.label.substr(f.label.find('|') + 1) + ")" : to;
        }
        vtr_all_ = std::move(found);
        break;
    }
    return vtr_all_;
}

int App::video_lyr_mode_for(const fs::path& track) const {
    const int own = track.empty() ? -1 : video_own(path_utf8(track)).lyrics;
    return std::clamp(own >= 0 ? own : settings_.video_lyrics, 0, 3);
}

std::vector<std::string> App::video_lyric_rows(int width, double elapsed, int mode, int tr_idx, bool all_shown) const {
    std::vector<std::string> rows;
    std::lock_guard<std::mutex> lock(lyrics_.mutex);
    if (audiobook_ || !settings_.lyrics_on() || !lyrics_.ready || lyrics_.result.lines.empty()) return rows;
    std::vector<LyricLine> lines = lyrics_.result.lines;
    const TranslitHold translit_hold(latinize_lyrics(lines)); // (the kanji reader is not through yet: the lyrics stay as they are until it is)
    const double lt = elapsed - lyrics_.result.delay;
    int act = 0;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].start_time <= lt) act = static_cast<int>(i);
        else break;
    }
    const std::vector<std::string>* tr = nullptr;
    if (mode >= 2) {
        const std::vector<VTr>& all = video_translations(lyrics_.result.lines);
        if (!all.empty()) tr = &all[static_cast<size_t>(std::clamp(tr_idx, 0, static_cast<int>(all.size()) - 1))].lines;
    }
    return lyric_translation_rows(lines, tr, act, all_shown ? 1e9 : lt, width, mode, settings_); // (all_shown: every word lit - the size of the box)
}

namespace {
std::vector<unsigned char> clapper_open_mask(int w, int h, int art); // (below, with the clapperboard art)
}

// The loading picture of a video: a small open clapperboard in the middle of a W x H cell box (rows: H strings of W columns, set here). In a
// Kitty / Sixel terminal a real picture, transparent round the board (placeholders in `rows`, the picture in `g` with the Kitty id `id`;
// `key` remembers what was made), else braille dots. The colours are the border gradient, dimmed. abs_col / abs_row: 0-based, where the box starts.
void App::clap_loading_fill(std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row, GfxFrame& g, std::string& key_ref, int id) const {
    int cw0 = 10, ch0 = 20;
    gfx_cell_pixels(settings_.cell_pixels, cw0, ch0);
    cw0 = std::max(4, cw0);
    ch0 = std::max(8, ch0);
    const bool picture = gfxs_.proto != GfxProto::None;
    if (H < 4 || W < 12) return;
    // The video is loading: a small open clapperboard in the middle of the picture's place instead of the message (a real picture,
    // transparent round the board, where the terminal has one; else braille dots), in the colours of the border gradient.
    const int mrows = H >= 6 ? 4 : 3;
    int rc0 = 255, gc0 = 255, bc0 = 255, rc1 = 255, gc1 = 255, bc1 = 255;
    if (!try_parse_rgb(settings_.border_color, rc0, gc0, bc0)) { rc0 = gc0 = bc0 = 255; }
    rc1 = rc0;
    gc1 = gc0;
    bc1 = bc0;
    if (settings_.border_smooth && !try_parse_rgb(settings_.border_color_bottom, rc1, gc1, bc1)) {
        rc1 = rc0;
        gc1 = gc0;
        bc1 = bc0;
    }
    auto mix = [&](float u, int& r, int& g, int& b) {
        u = std::clamp(u, 0.0f, 1.0f);
        r = static_cast<int>((rc0 + (rc1 - rc0) * u) * 0.6f);
        g = static_cast<int>((gc0 + (gc1 - gc0) * u) * 0.6f);
        b = static_cast<int>((bc0 + (bc1 - bc0) * u) * 0.6f); // (dimmed: it is only a placeholder)
    };
    if (picture) {
        const int S = mrows * ch0; // the board is square: S x S pixels
        const int mcols = std::min(W, (S + cw0 - 1) / cw0);
        const int iw = mcols * cw0, ih = mrows * ch0;
        const int lead = (W - mcols) / 2, top = (H - mrows) / 2;
        const std::string key = "clap|" + std::to_string(iw) + "x" + std::to_string(ih) + "|" + std::to_string(abs_col + lead) + "," +
            std::to_string(abs_row + top) + "|" + settings_.border_color + settings_.border_color_bottom + (settings_.border_smooth ? "s" : "");
        g.plain = true;
        g.direct = true;
        g.scale = 1;
        g.truecolor = false;
        g.out_cw = cw0;
        g.out_ch = ch0;
        g.cols = mcols;
        g.rows = mrows;
        g.w = iw;
        g.h = ih;
        g.col = abs_col + lead;
        g.row = abs_row + top;
        g.id = id;
        g.grid.clear();
        g.crop = 0;
        g.cut_c = g.cut_r = g.cut_w = g.cut_h = g.cut2_w = 0;
        g.opaque = settings_.black_background;
        g.erase = !settings_.black_background;
        g.active = true;
        const bool again = key != key_ref || g.hue.size() != static_cast<size_t>(iw) * ih;
        g.fresh = again;
        if (again) {
            const std::vector<unsigned char> m = clapper_open_mask(iw, ih, S);
            VideoFrame f;
            f.w = iw;
            f.h = ih;
            f.rgb.resize(static_cast<size_t>(iw) * ih * 3);
            for (int y = 0; y < ih; ++y) {
                int r, gg, b;
                mix(static_cast<float>(y) / static_cast<float>(std::max(1, ih - 1)), r, gg, b);
                for (int x = 0; x < iw; ++x) {
                    const size_t i = (static_cast<size_t>(y) * iw + x) * 3;
                    f.rgb[i] = static_cast<uint8_t>(r);
                    f.rgb[i + 1] = static_cast<uint8_t>(gg);
                    f.rgb[i + 2] = static_cast<uint8_t>(b);
                }
            }
            VideoPlayer::quantize(f, g.hue, g.level);
            for (size_t i = 0; i < m.size(); ++i) g.level[i] = m[i]; // (the opacity: 0 round the board)
            const auto& pal = VideoPlayer::palette();
            for (size_t i = 0; i < pal.size() && i < g.pal.size(); ++i) g.pal[i] = pal[i];
            key_ref = key;
        }
        for (int r = 0; r < H; ++r)
            rows[static_cast<size_t>(r)] = (r >= top && r < top + mrows)
                ? std::string(static_cast<size_t>(lead), ' ') + gfx_hole(mcols) + std::string(static_cast<size_t>(std::max(0, W - lead - mcols)), ' ')
                : std::string(static_cast<size_t>(W), ' ');
    } else {
        const int mcols = std::min(W, mrows * 2); // braille: 2 x 4 dots per cell, the dots are square
        const int top = (H - mrows) / 2, lead = (W - mcols) / 2;
        const std::vector<unsigned char> m = clapper_open_mask(mcols * 2, mrows * 4, mrows * 4);
        static const int dxs[8] = {0, 0, 0, 1, 1, 1, 0, 1}, dys[8] = {0, 1, 2, 0, 1, 2, 3, 3};
        for (int r = 0; r < mrows; ++r) {
            int cr, cg, cb;
            mix((static_cast<float>(r) + 0.5f) / static_cast<float>(mrows), cr, cg, cb);
            std::string line =
                std::string(static_cast<size_t>(lead), ' ') + "\x1b[38;2;" + std::to_string(cr) + ";" + std::to_string(cg) + ";" + std::to_string(cb) + "m";
            for (int c = 0; c < mcols; ++c) {
                int v = 0;
                for (int k = 0; k < 8; ++k)
                    if (m[static_cast<size_t>(r * 4 + dys[k]) * static_cast<size_t>(mcols * 2) + static_cast<size_t>(c * 2 + dxs[k])] >= 100) v |= 1 << k;
                if (v == 0) {
                    line += ' ';
                    continue;
                }
                const unsigned cp = 0x2800u + static_cast<unsigned>(v);
                line += static_cast<char>(0xE0 | (cp >> 12));
                line += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                line += static_cast<char>(0x80 | (cp & 0x3F));
            }
            line += "\x1b[0m" + std::string(static_cast<size_t>(std::max(0, W - lead - mcols)), ' ');
            rows[static_cast<size_t>(top + r)] = line;
        }
    }
}

// Draws the video's picture into a box of W x H cells (rows: H strings of W columns, the picture's cells as placeholders in a
// picture terminal or braille dots). mode 0: the whole picture, centred | 3: the same, with equal gaps left / right and above / below (the [f] Video only view) | 1: the same with two columns cut off each side | 2: fills
// the box, cropped to fit. `ov`: lyric rows (width ov_w) as a small black box over the bottom of the box (cut out of the picture).
// abs_col / abs_row: where the box starts on the screen. false: no video.
namespace {
// The MilkDrop pictures (milkdrop.h) through the same drawing as a video (video_draw_src): a source that fills any place it is given
// (the visuals are drawn for that very aspect), has no length and no frame before.
class MilkdropSource {
public:
    // ratio: the shape of the picture (width / height in pixels); 0 = the whole place. fixed: exactly that shape (bars at the sides or above and below);
    // else no wider than the ratio. A preset's scene is scaled to the picture's width, so a picture much wider than 16:9 shows only a band of it (a
    // circle cut at the top and bottom): the picture is never cropped to fit, a place of another shape gets bars.
    explicit MilkdropSource(Milkdrop& m, double ratio = 0.0, bool fixed = false) : m_(m), cap_(ratio), fixed_(fixed) {}
    bool has_video() const { return true; }
    double cap() const { return cap_; }
    bool fixed() const { return fixed_; }
    void fit(int bw, int bh, double par, int& ow, int& oh) const {
        ow = bw;
        oh = bh;
        if (cap_ <= 0 || bh <= 0 || bw <= 0) return;
        const double real = bw * par / bh;
        if (real > cap_) ow = std::max(2, static_cast<int>(std::lround(bh * cap_ / std::max(0.01, par))));
        else if (fixed_ && real < cap_) oh = std::max(2, static_cast<int>(std::lround(bw * par / cap_)));
    }
    void fit_cover(int bw, int bh, double, int& ow, int& oh) const {
        ow = bw;
        oh = bh;
    }
    double duration() const { return 0.0; }
    void set_buffer_mb(int) {}
    void set_sharp(bool) {}
    void set_rate_mode(int) {}
    const VideoFrame* frame_for(double, int w, int h, bool, bool* fresh) {
        bool f = false;
        const VideoFrame* p = m_.frame(w, h, f);
        if (fresh) *fresh = f;
        if (keep_prev() && p) { // a new picture: the one shown until now becomes "the frame before"
            if (f && last_slot().w == p->w && last_slot().h == p->h) {
                prev_slot() = last_slot();
                have_prev() = true;
            } else if (f) have_prev() = false;
            if (f) last_slot() = *p;
        }
        return p;
    }
    // (the Interlace look combs against the frame before: kept only while that look is on, see milkdrop_draw)
    const VideoFrame* previous_frame() const { return keep_prev() && have_prev() ? &prev_slot() : nullptr; }
    std::string status() const {
        const std::string s = m_.status();
        return s.empty() ? std::string("milkdrop: starting ...") : s;
    }
    static bool& keep_prev() {
        static bool k = false;
        return k;
    }

private:
    static VideoFrame& last_slot() {
        static VideoFrame v;
        return v;
    }
    static VideoFrame& prev_slot() {
        static VideoFrame v;
        return v;
    }
    static bool& have_prev() {
        static bool h = false;
        return h;
    }
    Milkdrop& m_;
    double cap_;
    bool fixed_;
};
// The Chladni figures (chladni.h) through the same drawing: a source that makes the picture for any place it is given. The picture is drawn into
// `slot` (kept by the App: video_draw_src hands the pointer on while it works with it) from the engine's brightness and colour index with the
// palette of the Colors row (0 = the VIZ gradient from left to right).
class ChladniSource {
public:
    using Colour = std::function<void(int hue, int& r, int& g, int& b)>;
    ChladniSource(ChladniEngine& e, const ChladniSettings& s, VideoFrame& slot, double dt, Colour col)
        : e_(e), s_(s), slot_(slot), dt_(dt), col_(std::move(col)) {}
    bool has_video() const { return true; }
    void fit(int bw, int bh, double, int& ow, int& oh) const {
        ow = bw;
        oh = bh;
    }
    void fit_cover(int bw, int bh, double, int& ow, int& oh) const {
        ow = bw;
        oh = bh;
    }
    double duration() const { return 0.0; }
    void set_buffer_mb(int) {}
    void set_sharp(bool) {}
    void set_rate_mode(int) {}
    const VideoFrame* frame_for(double, int w, int h, bool, bool* fresh) {
        w = std::max(8, w);
        h = std::max(8, h);
        e_.render_image(w, h, s_, dt_, level_, hue_);
        std::array<std::array<uint8_t, 3>, 256> pal{};
        for (int i = 0; i < 256; ++i) {
            int r = 255, g = 255, b = 255;
            col_(i, r, g, b);
            pal[static_cast<size_t>(i)] = {static_cast<uint8_t>(std::clamp(r, 0, 255)), static_cast<uint8_t>(std::clamp(g, 0, 255)),
                                           static_cast<uint8_t>(std::clamp(b, 0, 255))};
        }
        slot_.w = w;
        slot_.h = h;
        slot_.pts = 0.0;
        slot_.rgb.resize(static_cast<size_t>(w) * h * 3);
        const bool by_x = s_.palette == 0;
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const size_t i = static_cast<size_t>(y) * w + x;
                const float v = level_[i] * (1.0f / 255.0f);
                const auto& c = pal[by_x ? static_cast<size_t>(x * 255 / std::max(1, w - 1)) : hue_[i]];
                const float hot = std::max(0.0f, v - 0.80f) * 1.6f; // the densest part glows white, like the core of a beam
                uint8_t* o = &slot_.rgb[i * 3];
                for (int k = 0; k < 3; ++k)
                    o[k] = static_cast<uint8_t>(std::min(255.0f, c[static_cast<size_t>(k)] * v + (255.0f - c[static_cast<size_t>(k)] * v) * hot * 0.5f + 0.5f));
            }
        }
        if (fresh) *fresh = true;
        return &slot_;
    }
    const VideoFrame* previous_frame() const { return nullptr; }
    std::string status() const { return "chladni: starting ..."; }

private:
    ChladniEngine& e_;
    const ChladniSettings& s_;
    VideoFrame& slot_;
    double dt_;
    Colour col_;
    std::vector<uint8_t> level_, hue_;
};
} // namespace

bool App::video_draw(std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row, bool second_slot, double t, int mode,
                     const std::vector<std::string>& ov, int ov_w, bool flush_bottom, bool trim_right, VideoPlayer* vp, const fs::path* look_track) const {
    // vp / look_track: the Style Option preview draws another track's video with its own look (a player of its own); else the playing one
    if (!vp && video_win_on_) { // the video is in its own window: nothing is decoded, converted or sent here; a note in the place instead
        rows.assign(static_cast<size_t>(std::max(0, H)), std::string(static_cast<size_t>(std::max(0, W)), ' '));
        if (H > 0 && W > 8) {
            const std::string msg = truncate_str("The video is in its own window (" + hotkey_text("HKeyVideoExtraWindow", "CTRL+E") + " brings it back)", W);
            const int pad = std::max(0, (W - display_width(msg)) / 2);
            rows[static_cast<size_t>(H / 2)] =
                std::string(static_cast<size_t>(pad), ' ') + msg + std::string(static_cast<size_t>(std::max(0, W - pad - display_width(msg))), ' ');
        }
        return true;
    }
    if (!vp) video_ensure_source();
    VideoPlayer& V = vp ? *vp : video_;
    return video_draw_src(V, vp == nullptr, true, video_pic_key_, rows, W, H, abs_col, abs_row, second_slot, t, mode, ov, ov_w, flush_bottom, trim_right,
                          look_track);
}

// The MilkDrop visuals in a place of the screen, drawn like the video (picture or braille, the hole for a box over it, the worker for
// the looks). mode: as video_draw (2 = fill the place). `ov`: rows of a box over its bottom (the preset's name).
bool App::milkdrop_draw(std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row, bool second_slot, int mode, const std::vector<std::string>& ov,
                        int ov_w, bool flush_bottom, bool trim_right) const {
    milkdrop_apply_settings();
    if (milkdrop_win_on_) { // the pictures are in the extra window: nothing is drawn (or converted, or sent) here; a note in the place instead
        rows.assign(static_cast<size_t>(std::max(0, H)), std::string(static_cast<size_t>(std::max(0, W)), ' '));
        if (H > 0 && W > 8) {
            const std::string msg = truncate_str("MilkDrop is in its own window (" + hotkey_text("HKeyMilkdropWindow", ";") + " brings it back)", W);
            const int pad = std::max(0, (W - display_width(msg)) / 2);
            rows[static_cast<size_t>(H / 2)] =
                std::string(static_cast<size_t>(pad), ' ') + msg + std::string(static_cast<size_t>(std::max(0, W - pad - display_width(msg))), ' ');
        }
        return true;
    }
    milkdrop_drawn_ = true;
    const MilkShape shp = milkdrop_shape(
        settings_.milkdrop_aspect,
        settings_.milkdrop_ratio); // (Aspect Correction: auto = no wider than 16:9; or exactly the chosen shape; bars where the place is not that shape)
    MilkdropSource src(Milkdrop::instance(), shp.ratio, shp.fixed);
    // The effects that move with the time (Glitch, VHS, Film ...) get the clock of the program, like a video gets its position: with a fixed 0 they
    // stood still (one glitch picture for ever).
    static const auto t0 = std::chrono::steady_clock::now();
    const double fx_t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    MilkdropSource::keep_prev() = milkdrop_look().fx == 17;
    // The box over the picture is the preset's name, never a lyric line: video_ov_ref_ (the lyric line fully revealed, which sizes the
    // video's lyric box) is put aside meanwhile. With it the name box took the size of whatever lyric line had the same number of
    // rows -- cut off, too wide, or (an empty lyric row) not there at all.
    std::vector<std::string> lyric_ref;
    lyric_ref.swap(video_ov_ref_);
    const bool r = video_draw_src(src, false, false, milkdrop_pic_key_, rows, W, H, abs_col, abs_row, second_slot, fx_t, mode, ov, ov_w, flush_bottom,
                                  trim_right, nullptr);
    video_ov_ref_.swap(lyric_ref);
    if (r) {
        const GfxFrame& g = second_slot ? gfx2_ : gfx_;
        if (g.active && g.w > 0) {
            md_pic_w_ = g.w;
            md_pic_h_ = g.h;
        }
    }
    return r;
}

// The Chladni figures in a place of the screen, drawn like the MilkDrop pictures (the same effects, braille or a terminal picture).
bool App::chladni_draw(std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row, bool second_slot, int mode, bool flush_bottom,
                       bool trim_right) const {
    chladni_drawn_ = true;
    if (chladni_win_on_) { // the picture is in the extra window: nothing is drawn here; a note in the place instead
        rows.assign(static_cast<size_t>(std::max(0, H)), std::string(static_cast<size_t>(std::max(0, W)), ' '));
        if (H > 0 && W > 8) {
            const std::string msg = truncate_str("Chladni is in its own window (" + hotkey_text("HKeyChladniWindow", "CTRL+W") + " brings it back)", W);
            const int pad = std::max(0, (W - display_width(msg)) / 2);
            rows[static_cast<size_t>(H / 2)] =
                std::string(static_cast<size_t>(pad), ' ') + msg + std::string(static_cast<size_t>(std::max(0, W - pad - display_width(msg))), ' ');
        }
        return true;
    }
    const double dt = chladni_feed();
    static const auto t0 = std::chrono::steady_clock::now();
    const double fx_t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    ChladniSource src(chladni_, settings_.chladni, chladni_frame_, dt, [this](int h, int& r, int& g, int& b) { chladni_colour(h, r, g, b); });
    std::vector<std::string> lyric_ref;
    lyric_ref.swap(video_ov_ref_);
    chladni_pass_ = true;
    const bool r = video_draw_src(src, false, false, chladni_pic_key_, rows, W, H, abs_col, abs_row, second_slot, fx_t, mode, std::vector<std::string>(), 0,
                                  flush_bottom, trim_right, nullptr);
    chladni_pass_ = false;
    video_ov_ref_.swap(lyric_ref);
    return r;
}

// The pictures of the extra window are made by a thread of its own, with an engine of its own: the sand takes 8-20 ms a picture, and on the thread
// of the screen it held back the terminal, the keys and the video. The screen's thread only hands it the newest settings (chladni_window_post());
// the worker reads the sound from the scope's ring (which has its own lock), keeps the frame rate of the Chladni settings and pushes each finished
// picture to the window (a new one replaces an older one that was not taken yet).
struct ChladniWinWorker {
    struct Job {
        ChladniSettings s;
        std::array<std::array<uint8_t, 3>, 256> pal{};
        VideoLook look;
        int rate = 48000, w = 800, h = 600;
    };
    explicit ChladniWinWorker(OscilloscopeVisualizer* sc) : scope_(sc) {
        th_ = std::thread([this] { run(); });
    }
    ~ChladniWinWorker() {
        {
            std::lock_guard<std::mutex> lk(m_);
            stop_ = true;
        }
        cv_.notify_all();
        if (th_.joinable()) th_.join();
    }
    void post(Job&& j) {
        {
            std::lock_guard<std::mutex> lk(m_);
            job_ = std::move(j);
            has_ = true;
        }
        cv_.notify_all();
    }

private:
    void run() {
        using clk = std::chrono::steady_clock;
        std::vector<float> mono(8192);
        VideoFrame vf;
        const auto t0 = clk::now();
        auto last = clk::now(), next = last;
        for (;;) {
            Job j;
            {
                std::unique_lock<std::mutex> lk(m_);
                cv_.wait(lk, [this] { return stop_ || has_; });
                if (stop_) return;
                j = job_; // (kept: the newest settings stay in force until the next ones arrive)
                const auto period = std::chrono::duration_cast<clk::duration>(std::chrono::duration<double>(1.0 / std::max(30, j.s.frame_rate)));
                const auto now = clk::now();
                next = std::max(next + period, now);
                if (next > now) {
                    if (cv_.wait_until(lk, next, [this] { return stop_; })) return;
                }
            }
            const auto now = clk::now();
            const double dt = std::clamp(std::chrono::duration<double>(now - last).count(), 0.004, 0.25);
            last = now;
            const size_t n = scope_->recent_mono(mono.data(), mono.size());
            eng_.analyse(mono.data(), n, j.rate, j.s, dt);
            ChladniSource src(eng_, j.s, vf, dt, [&j](int hue, int& r, int& g, int& b) {
                const auto& c = j.pal[static_cast<size_t>(hue & 255)];
                r = c[0];
                g = c[1];
                b = c[2];
            });
            bool fresh = false;
            if (!src.frame_for(0.0, j.w, j.h, false, &fresh)) continue;
            if (j.look.active()) VideoPlayer::apply_look(vf, j.look, std::chrono::duration<double>(now - t0).count(), false, nullptr);
            if (vf.rgb.size() == static_cast<size_t>(vf.w) * vf.h * 3) chladni_window_push(vf.rgb.data(), vf.w, vf.h);
        }
    }
    OscilloscopeVisualizer* scope_;
    ChladniEngine eng_;
    std::mutex m_;
    std::condition_variable cv_;
    Job job_;
    bool has_ = false, stop_ = false;
    std::thread th_;
};

// The video window: the picture is decoded at the size the window shows (the video decoder is the one of the screen, which draws a note meanwhile), and
// the video's look (effect, colours) is put over it on a thread of its own before the picture goes to the window.
struct VideoWinWorker {
    VideoWinWorker() {
        th_ = std::thread([this] { run(); });
    }
    ~VideoWinWorker() {
        {
            std::lock_guard<std::mutex> lk(m_);
            stop_ = true;
        }
        cv_.notify_all();
        if (th_.joinable()) th_.join();
    }
    // The newest picture replaces one that the thread has not taken yet.
    void post(const VideoFrame& f, const VideoLook& look) {
        {
            std::lock_guard<std::mutex> lk(m_);
            frame_ = f;
            look_ = look;
            has_ = true;
        }
        cv_.notify_all();
    }

private:
    void run() {
        const auto t0 = std::chrono::steady_clock::now();
        for (;;) {
            VideoFrame f;
            VideoLook look;
            {
                std::unique_lock<std::mutex> lk(m_);
                cv_.wait(lk, [this] { return stop_ || has_; });
                if (stop_) return;
                f = std::move(frame_);
                look = look_;
                has_ = false;
            }
            if (f.w < 2 || f.h < 2 || f.rgb.size() != static_cast<size_t>(f.w) * f.h * 3) continue;
            if (look.active()) VideoPlayer::apply_look(f, look, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), false, nullptr);
            if (f.rgb.size() == static_cast<size_t>(f.w) * f.h * 3) video_window_push(f.rgb.data(), f.w, f.h);
        }
    }
    std::mutex m_;
    std::condition_variable cv_;
    VideoFrame frame_;
    VideoLook look_;
    bool has_ = false, stop_ = false;
    std::thread th_;
};

void App::video_window_toggle() {
    if (video_window_running()) {
        video_window_close();
        video_win_on_ = false;
        video_wk_.reset();
        video_pic_key_.clear();
        force_redraw_ = true;
        status_line_ = "Video window closed";
        return;
    }
    std::string err;
    video_win_title_.clear();
    video_win_on_ = true;
    video_window_sync(false); // the title is there before the first picture
    if (!video_window_open(&err)) {
        video_win_on_ = false;
        status_line_ = err;
        return;
    }
    video_pic_key_.clear();
    force_redraw_ = true;
    status_line_ = "Video window opened: F / double-click fullscreen, T always on top, ESC or " + hotkey_text("HKeyVideoExtraWindow", "CTRL+E") + " closes";
}

// Every frame while the window is open.
void App::video_window_sync(bool check_alive) {
    if (!video_win_on_) {
        video_wk_.reset();
        return;
    }
    if (check_alive && !video_window_running()) { // closed from its side (its X, ESC, q) or failed
        video_win_on_ = false;
        video_wk_.reset();
        video_pic_key_.clear();
        force_redraw_ = true;
        const std::string e = video_window_take_error();
        status_line_ = e.empty() ? "Video window closed" : e;
        return;
    }
    const bool captured = listen_window_has_picture(); // (listening to a window: that window is what is shown here)
    std::string title;
    if (captured) title = listen_source_name();
    else if (has_track_) {
        const TrackMetadata dm = display_metadata();
        title = dm.artist.empty() ? dm.name : dm.artist + " - " + dm.name;
    }
    if (title != video_win_title_ || !check_alive) {
        video_win_title_ = title;
        MilkWinConfig c;
        c.stretch = 0; // (the picture keeps the video's proportions: bars where the window is another shape)
        std::snprintf(c.title, sizeof c.title, "%s", title.c_str());
        video_window_set_config(c);
    }
    if (!check_alive) return;
    if (captured) {
        listen_window_to_extra_window();
        return;
    }
    if (!has_track_) return;
    video_ensure_source();
    if (!video_.has_video()) return;
    if (device_->play_pending_gen.load() != 0) return; // (the audio of a new track is still being handed over: its clock is not in yet)
    // The size: the video's own proportions inside a 4:3 box as wide as the Video Resolution says (the window scales it to its own size).
    const int res = video_res_for();
    int pw = res > 0 ? video_res_width(res, false) : 960;
    pw = std::clamp(std::min(pw, std::max(320, video_.source_width())), 320, 3840);
    int dw = 0, dh = 0;
    video_.fit(pw, pw * 3 / 4, 1.0, dw, dh);
    const bool paused = player_.is_paused();
    double t = std::max(0.0, player_.smooth_elapsed());
    const double vdur = video_.duration();
    if (vdur > 1.0 && t >= vdur) t = std::fmod(t, vdur); // (a video shorter than the track plays again from its start)
    video_.set_buffer_mb(settings_.video_buffer);
    video_.set_sharp(res > 0);
    video_.set_rate_mode(settings_.video_fps);
    bool fresh = false;
    video_screen_ask_ = std::chrono::steady_clock::now();
    const VideoFrame* f = video_.frame_for(t, dw, dh, !paused, &fresh);
    const bool first = !video_wk_;
    if (!video_wk_) video_wk_ = std::make_shared<VideoWinWorker>();
    if (f && f->w >= 2 && (fresh || first)) video_wk_->post(*f, video_look_for(current_.path));
}

void App::listen_window_to_extra_window() {
    VideoPlayer& V = listen_->window;
    const int res = video_res_for();
    int pw = res > 0 ? video_res_width(res, false) : 960;
    pw = std::clamp(std::min(pw, std::max(320, V.source_width())), 320, 3840);
    int dw = 0, dh = 0;
    V.fit(pw, pw * 3 / 4, 1.0, dw, dh);
    listen_->drawn = std::chrono::steady_clock::now();
    bool fresh = false;
    const VideoFrame* f = V.frame_for(0.0, dw, dh, true, &fresh);
    const bool first = !video_wk_;
    if (!video_wk_) video_wk_ = std::make_shared<VideoWinWorker>();
    const fs::path none; // (no track: the looks of Settings)
    if (f && f->w >= 2 && (fresh || first)) video_wk_->post(*f, video_look_for(none));
}

void App::apply_processing_options() const {
    VideoPlayer::set_fx_threads(settings_.proc_threads);
    VideoPlayer::set_decode_threads(settings_.proc_threads);
    VideoPlayer::set_hw_decode(settings_.video_hw);
    gfx_set_threads(settings_.proc_threads);
}

void App::chladni_window_post() const {
    if (!chladni_wk_) chladni_wk_ = std::make_shared<ChladniWinWorker>(&scope_);
    ChladniWinWorker::Job j;
    j.s = settings_.chladni;
    j.look = chladni_look();
    j.rate = std::max(8000, player_.sample_rate());
    j.w = std::clamp(settings_.chladni.win_res, 320, 1920) & ~1;
    j.h = (j.w * 3 / 4) & ~1;
    for (int i = 0; i < 256; ++i) {
        int r = 255, g = 255, b = 255;
        chladni_colour(i, r, g, b);
        j.pal[static_cast<size_t>(i)] = {static_cast<uint8_t>(std::clamp(r, 0, 255)), static_cast<uint8_t>(std::clamp(g, 0, 255)),
                                         static_cast<uint8_t>(std::clamp(b, 0, 255))};
    }
    chladni_wk_->post(std::move(j));
}

// One finished picture of the figures (RGB, w x h) for the extra window.
bool App::chladni_picture(VideoFrame& out, int w, int h, double dt) const {
    ChladniSource src(chladni_, settings_.chladni, out, dt, [this](int hue, int& r, int& g, int& b) { chladni_colour(hue, r, g, b); });
    bool fresh = false;
    if (!src.frame_for(0.0, w, h, false, &fresh)) return false;
    const VideoLook look = chladni_look();
    if (look.active()) {
        static const auto t0 = std::chrono::steady_clock::now();
        VideoPlayer::apply_look(out, look, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), false, nullptr);
    }
    return out.rgb.size() == static_cast<size_t>(out.w) * out.h * 3;
}

// The drawing itself, for the video (VideoPlayer) and the MilkDrop visuals (MilkdropSource). playing_one: the playing track's own video (its
// clock, the wait for the audio hand-over); is_video: a video (its look and effects; the MilkDrop pictures have none). pic_key: the key of
// the picture last made in this place (a size / place change makes the picture anew at once).
template <class Src>
bool App::video_draw_src(Src& V, bool playing_one, bool is_video, std::string& pic_key, std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row,
                         bool second_slot, double t, int mode, const std::vector<std::string>& ov, int ov_w, bool flush_bottom, bool trim_right,
                         const fs::path* look_track) const {
    bool live = playing_one || !is_video; // (drawn as the screen goes: the terminal's pace holds it back; a preview is made at once)
    if constexpr (std::is_same_v<Src, VideoPlayer>) live = live || V.is_live(); // (a captured window goes as the screen goes too)
    const fs::path& LT = look_track ? *look_track : current_.path;
    rows.assign(static_cast<size_t>(std::max(0, H)), std::string(static_cast<size_t>(std::max(0, W)), ' '));
    if (!V.has_video() || W < 4 || H < 2) return false;
    int cw0 = 10, ch0 = 20;
    gfx_cell_pixels(settings_.cell_pixels, cw0, ch0);
    cw0 = std::max(4, cw0);
    ch0 = std::max(8, ch0);
    const bool paused = playing_one ? player_.is_paused() : false;
    const bool picture = gfxs_.proto != GfxProto::None;
    // --- geometry: dw x dh = what the decoder delivers; the visible part (outw x outh pixels, vcols x vrows cells) is cut from it
    // (the MilkDrop pictures are no wider than MilkDrop's own Resolution either: projectM draws them at that width, more pixels would only be
    // made up -- and a smaller picture is what keeps the big overlay smooth on Sixel, where every pixel goes through the terminal)
    const int md_maxw = is_video ? video_pic_width() : std::min(video_pic_width(), std::max(160, chladni_pass_ ? 1024 : settings_.milkdrop_res));
    int vcols = 0, vrows = 0, dw = 0, dh = 0, outw = 0, outh = 0, cx0 = 0, cy0 = 0;
    {
        int fw = 0, fh = 0;
        // (MilkDrop: a picture that is not as big as its place sits exactly in the middle -- the bars on both sides equal -- so its size in cells has the parity
        // of the place's: the nearer of the two sizes, not the rounded one that leaves half a cell more on one side)
        auto centred = [](int v, int total, double ideal, int lo) {
            if (v >= total || ((total - v) & 1) == 0) return v;
            return std::clamp(ideal > v ? v + 1 : v - 1, lo, total);
        };
        if (mode == 2) {
            vcols = W;
            vrows = H;
            if constexpr (std::is_same_v<Src, MilkdropSource>) { // (a place wider than the cap: the picture is centred, bars at the sides)
                const double real = static_cast<double>(W) * cw0 / (static_cast<double>(H) * ch0);
                if (V.cap() > 0 && real > V.cap()) vcols = std::clamp(static_cast<int>(std::lround(H * ch0 * V.cap() / cw0)), 4, W);
                else if (V.cap() > 0 && V.fixed() && real < V.cap()) // (a fixed shape in a taller place: bars above and below)
                    vrows = std::clamp(static_cast<int>(std::lround(W * cw0 / (V.cap() * ch0))), 2, H);
                if (V.cap() > 0) {
                    vcols = centred(vcols, W, H * ch0 * V.cap() / cw0, 4);
                    vrows = centred(vrows, H, W * cw0 / (V.cap() * ch0), 2);
                }
            }
            if (picture) {
                const int maxw = md_maxw;
                const double f = std::min(1.0, static_cast<double>(maxw) / (vcols * cw0));
                outw = std::max(2, static_cast<int>(vcols * cw0 * f) & ~1);
                outh = std::max(2, static_cast<int>(vrows * ch0 * f) & ~1);
                V.fit_cover(outw, outh, 1.0, dw, dh);
            } else {
                outw = vcols * 2;
                outh = vrows * 4;
                V.fit_cover(outw, outh, 2.0 * cw0 / ch0, dw, dh);
            }
            cx0 = (dw - outw) / 2;
            cy0 = (dh - outh) / 2;
        } else {
            if (picture) {
                V.fit(W * cw0, H * ch0, 1.0, fw, fh);
                vcols = std::clamp((fw + cw0 / 2) / cw0, 1, W);
                vrows = std::clamp((fh + ch0 / 2) / ch0, 1, H);
                if (std::is_same_v<Src, MilkdropSource> || mode == 3) {
                    vcols = centred(vcols, W, static_cast<double>(fw) / cw0, 1);
                    vrows = centred(vrows, H, static_cast<double>(fh) / ch0, 1);
                }
                const int maxw = md_maxw;
                const double f = std::min(1.0, static_cast<double>(maxw) / (vcols * cw0));
                dw = std::max(2, static_cast<int>(vcols * cw0 * f) & ~1);
                dh = std::max(2, static_cast<int>(vrows * ch0 * f) & ~1);
            } else {
                V.fit(W * 2, H * 4, 2.0 * cw0 / ch0, fw, fh); // a braille dot is cw0 / 2 wide and ch0 / 4 high
                vcols = std::clamp((fw + 1) / 2, 1, W);
                vrows = std::clamp((fh + 3) / 4, 1, H);
                if (std::is_same_v<Src, MilkdropSource> || mode == 3) {
                    vcols = centred(vcols, W, fw / 2.0, 1);
                    vrows = centred(vrows, H, fh / 4.0, 1);
                }
                dw = vcols * 2;
                dh = vrows * 4;
            }
            outw = dw;
            outh = dh;
            if (mode == 1 && vcols > 8) { // two columns off each side
                const int px = static_cast<int>(std::lround(static_cast<double>(dw) * 2.0 / vcols));
                cx0 = px;
                outw = dw - 2 * px;
                vcols -= 4;
            }
        }
    }
    if constexpr (std::is_same_v<
                      Src,
                      MilkdropSource>) { // (MOUSIKI_MD_DUMP=<folder>: the places asked for are logged when they change -- md_geom.txt, next to the dumped pictures)
        static std::string last_geom;
        if (const char* d = std::getenv("MOUSIKI_MD_DUMP"); d && *d) {
            const std::string g = "W=" + std::to_string(W) + " H=" + std::to_string(H) + " mode=" + std::to_string(mode) + " cell=" + std::to_string(cw0) +
                "x" + std::to_string(ch0) + " vcols=" + std::to_string(vcols) + " vrows=" + std::to_string(vrows) + " dw=" + std::to_string(dw) +
                " dh=" + std::to_string(dh) + " abs=" + std::to_string(abs_col) + "," + std::to_string(abs_row);
            if (g != last_geom) {
                last_geom = g;
                if (FILE* f = std::fopen((std::string(d) + "/md_geom.txt").c_str(), "a")) {
                    std::fprintf(f, "%s\n", g.c_str());
                    std::fclose(f);
                }
            }
        }
    }
    // A picture reaches the screen about one terminal write after it was chosen (a sixel frame takes the terminal 50-150 ms): the frame shown is the
    // one for the moment it will be on screen, so the picture is not that much behind the sound. Only while it plays, only with a picture
    // protocol (a text frame is written at once), and at most a quarter of a second.
    // (between the steps of the sound device: see Player::smooth_elapsed)
    if (playing_one && has_track_ && !paused) t = std::max(t, player_.smooth_elapsed());
    if (!paused) t += present_lead_s_;
    // A video shorter than the track plays again from its start for the rest of the time; a longer one is simply cut off with the track.
    const double vdur = V.duration();
    if (vdur > 1.0 && t >= vdur) t = std::fmod(t, vdur);
    bool fresh = false;
    V.set_buffer_mb(settings_.video_buffer);
    V.set_sharp(video_res_for() > 0);
    V.set_rate_mode(settings_.video_fps);
    if constexpr (std::is_same_v<Src, VideoPlayer>)
        if (playing_one) video_screen_ask_ = std::chrono::steady_clock::now();
    // While the audio of a new track is still being handed to the device (launch_device_play_async()), the playback time is still the one of
    // the track before: a decoder started now would begin at that time and show a frame from the middle of the new video (or of the one
    // before, when [n] is hit fast), then restart at 0. So nothing is started until the new audio clock is in.
    const bool handoff = playing_one && device_->play_pending_gen.load() != 0;
    // The effect list is open over it: the picture stands still on the frame it had (the decoder is the list's preview meanwhile: one video,
    // not two), made again only when its look changes -- it shows the highlighted effect where that would apply to it (fxpick_bg_look()).
    const bool frozen = is_video && playing_one && fxpick_.open && fxpick_freeze_.w >= 4;
    if (frozen && (fxpick_freeze_scaled_.w != dw || fxpick_freeze_scaled_.h != dh)) fxpick_freeze_scaled_ = VideoPlayer::resample(fxpick_freeze_, dw, dh);
    const VideoFrame* frame = frozen ? &fxpick_freeze_scaled_ : handoff ? nullptr : V.frame_for(t, dw, dh, !paused, &fresh);
    VideoFrame scaled; // (the decoder may still deliver the old size for a moment after a resize or a seek: scale what there is)
    if (frame && (frame->w != dw || frame->h != dh)) {
        scaled = VideoPlayer::resample(*frame, dw, dh);
        frame = &scaled;
    }
    const int lead = (W - vcols) / 2, top = (H - vrows) / 2;
    // --- the lyric box over the picture
    int oh = 0, orect_c = 0, orect_r = 0, orect_w = 0;
    std::vector<std::string> otext;
    if (!ov.empty() && ov_w > 0) {
        // The box is measured on the line with ALL its words shown (video_ov_ref_, the same wrap): a word that is not sung yet is blank in
        // `ov`, and measuring that made the box grow word by word -- every size change sends the picture again (a flicker).
        const bool ref_ok = video_ov_ref_.size() == ov.size();
        auto filled = [](const std::string& r) { return display_width(r) > 0 && r.find_first_not_of(' ') != std::string::npos; };
        std::vector<std::string> use, geom;
        for (size_t k = 0; k < ov.size(); ++k) {
            const std::string& g = ref_ok ? video_ov_ref_[k] : ov[k];
            if (filled(g)) {
                geom.push_back(g);
                use.push_back(ov[k]);
            }
        }
        if (use.size() > 6) {
            use.resize(6);
            geom.resize(6);
        } // (a lyric line + its translation may need more than two rows)
        if (!use.empty()) {
            int lmin = ov_w, tmin = ov_w;
            for (const auto& r : geom) {
                int l = 0, tr = 0;
                ansi_pad(r, l, tr);
                lmin = std::min(lmin, l);
                tmin = std::min(tmin, tr);
            }
            oh = static_cast<int>(use.size());
            for (const auto& r : use) otext.push_back(ansi_black_box_row(r, lmin, tmin));
            orect_w = std::max(1, ov_w - lmin - tmin) + 2;
            if (orect_w > W) {
                oh = 0;
                otext.clear();
            } else {
                orect_c = (W - orect_w) / 2;
                orect_r = std::max(0, H - oh - (H >= 8 && !flush_bottom ? 1 : 0));
            }
        }
    }
    // the cells [a, b) of row r outside the lyric box: the picture's placeholders where the picture is, spaces elsewhere
    auto blank_cells = [&](int r, int a, int b) {
        std::string o;
        if (b <= a) return o;
        const bool in_rows = r >= top && r < top + vrows;
        const int p0 = std::clamp(lead, a, b), p1 = std::clamp(lead + vcols, a, b);
        o += std::string(static_cast<size_t>(p0 - a), ' ');
        o += in_rows ? gfx_hole(p1 - p0) : std::string(static_cast<size_t>(p1 - p0), ' ');
        o += std::string(static_cast<size_t>(b - p1), ' ');
        return o;
    };
    auto in_box_rows = [&](int r) { return oh > 0 && r >= orect_r && r < orect_r + oh; };
    const VideoLook look = chladni_pass_ ? chladni_look() : !is_video ? milkdrop_look() : frozen ? fxpick_bg_look(LT, video_look_for(LT)) : video_look_for(LT);
    const int fx = look.fx;
    const bool round_corners = video_round_for(LT);
    // the interlace look combs against the frame before: cut and scaled like the frame itself (only made when a picture is made from it)
    VideoFrame prev_shown;
    auto prev_for_fx = [&]() -> const VideoFrame* {
        if (fx != 17 || !frame) return nullptr;
        const VideoFrame* pf = V.previous_frame();
        if (!pf) return nullptr;
        prev_shown = (pf->w != dw || pf->h != dh) ? VideoPlayer::resample(*pf, dw, dh) : *pf;
        if (cx0 != 0 || cy0 != 0 || outw != dw || outh != dh) prev_shown = VideoPlayer::crop(prev_shown, cx0, cy0, outw, outh);
        return &prev_shown;
    };
    if (frame && picture) {
        GfxFrame& g = second_slot ? gfx2_ : gfx_;
        // the lyric box cuts a hole into the picture: its cells, relative to the picture
        int cut_c = 0, cut_r = 0, cut_w = 0, cut_h = 0;
        if (oh > 0) {
            const int c0 = std::max(orect_c, lead), c1 = std::min(orect_c + orect_w, lead + vcols);
            const int r0 = std::max(orect_r, top), r1 = std::min(orect_r + oh, top + vrows);
            if (c0 < c1 && r0 < r1) {
                cut_c = c0 - lead;
                cut_r = r0 - top;
                cut_w = c1 - c0;
                cut_h = r1 - r0;
            }
        }
        const int trim = trim_right ? std::max(1, outw / std::max(1, vcols) / 2) : 0;
        const int trim_l = trim_right && trim_left_next_
            ? trim
            : 0; // (beside a wall of the three panes: half a cell is left out at the left as well)   // (half a cell of the picture is left out at the right: see video_field_rows)
        const bool tc = gfxs_.proto == GfxProto::Kitty && video_res_for() > 0; // true colour (high / full resolution on Kitty)
        const bool adaptive =
            !is_video && !tc && (chladni_pass_ || !settings_.milkdrop_fixed_colors); // the MilkDrop pictures: their colours from the picture itself
        const std::string key = std::to_string(dw) + "x" + std::to_string(dh) + "|" + std::to_string(outw) + "x" + std::to_string(outh) + "|" +
            std::to_string(vcols) + "x" + std::to_string(vrows) + "|" + std::to_string(abs_col + lead) + "|" + std::to_string(trim_l) + "|" +
            std::to_string(cx0) + "," + std::to_string(cy0) + "|" + std::to_string(cut_c) + "," + std::to_string(cut_r) + "," + std::to_string(cut_w) + "," +
            std::to_string(cut_h) + "|" + look.sig() + "|" + std::to_string(settings_.video_res) + "|" + (round_corners ? "r" : "-") + std::to_string(trim) +
            (tc             ? "|t"
                 : adaptive ? "|a"
                            : "|p");
        const bool resized = key != pic_key || g.w != outw || g.h != outh || g.level.size() != static_cast<size_t>(outw) * outh;
        g.plain = true;
        g.direct = true;
        g.scale = 1;
        g.truecolor = tc;
        g.out_cw = cw0;
        g.out_ch = ch0;
        g.cols = vcols;
        g.rows = vrows;
        g.w = outw;
        g.h = outh;
        g.col = abs_col + lead;
        g.row = abs_row + top;
        g.id = second_slot ? 1 : 0;
        g.grid.clear();
        g.crop = 0;
        g.cut_c = cut_c;
        g.cut_r = cut_r;
        g.cut_w = cut_w;
        g.cut_h = cut_h;
        g.cut2_w = 0;
        g.opaque = settings_.black_background;
        g.erase = !settings_.black_background;
        g.active = true;
        VideoPicParams pp;
        pp.look = look;
        pp.t = t;
        pp.truecolor = tc;
        pp.round_corners = round_corners;
        pp.vcols = vcols;
        pp.vrows = vrows;
        pp.trim = trim;
        pp.trim_left = trim_l;
        pp.cut_c = cut_c;
        pp.cut_r = cut_r;
        pp.cut_w = cut_w;
        pp.cut_h = cut_h;
        pp.adaptive = adaptive;
        // A heavy look (20-40 ms of a frame) is made by a worker (video_pipe.h) so the screen and the keys do not wait for it: the picture is taken at
        // a later pass of the loop, and a frame that comes while the worker is busy replaces the one that waits. A new size / look / cut is made on the
        // spot (it must be on screen at once). The preview of another track (`vp`) always works on the spot: it shares the slot with the playing one.
        VideoPipe& pipe = video_pipe_[second_slot ? 1 : 0];
        // The terminal is still taking the picture before (the writer thread, write_frame_picture_busy()): a new frame of the film is not made into
        // a picture now -- it would wait anyway, and a newer one comes meanwhile. It is owed: the first pass after the terminal is done makes the
        // newest frame there is. (A new size or place is made at once: it must be on screen at once.) So the film is shown as fast as the terminal
        // takes it, every picture the newest, and the loop -- the keys, the sound's clock -- never waits for the terminal.
        bool& owed = video_owed_[second_slot ? 1 : 0];
        const bool hold = live && !resized && write_frame_async_allowed() && write_frame_picture_busy();
        if (!is_video && !chladni_pass_)
            Milkdrop::instance().set_consumer_busy(hold); // (MilkDrop leaves out the pictures the terminal could not take now anyway)
        bool make = fresh || owed;
        if (make && hold) {
            owed = true;
            make = false;
        } else if (make) owed = false;
        if (resized) gfx_urgent_ = true;
        bool on_the_spot = !live || resized || !pipe.wants_thread();
        bool installed = false;
        if (!on_the_spot) {
            bool own = false;
            installed = !hold && pipe.take(key, outw, outh, g.rgb, g.hue, g.level, &pic_pal_buf_, &own);
            if (installed && !tc) {
                if (own) g.pal = pic_pal_buf_;
                else {
                    const auto& pal = VideoPlayer::palette();
                    for (size_t i = 0; i < pal.size() && i < g.pal.size(); ++i) g.pal[i] = pal[i];
                }
            }
            if (make && !pipe.submit(key, *frame, cx0, cy0, outw, outh, prev_for_fx(), pp)) on_the_spot = true; // (no worker thread: as before)
        }
        g.fresh = on_the_spot ? (make || resized) : installed;
        video_timing().worker = !on_the_spot;
        if (on_the_spot && g.fresh) {
            pipe.cancel(); // (a picture made now is newer than anything the worker has)
            VideoFrame shown;
            const VideoFrame* src = frame;
            if (cx0 != 0 || cy0 != 0 || outw != dw || outh != dh) {
                shown = VideoPlayer::crop(*frame, cx0, cy0, outw, outh);
                src = &shown;
            }
            VideoPic pic; // (the buffers of the GfxFrame go through the picture and back: no allocation per frame)
            pic.rgb.swap(g.rgb);
            pic.hue.swap(g.hue);
            pic.level.swap(g.level);
            video_make_picture(*src, prev_for_fx(), pp, pic);
            g.rgb.swap(pic.rgb);
            g.hue.swap(pic.hue);
            g.level.swap(pic.level);
            pipe.note_cost(pic.look_ms + pic.quant_ms);
            if (!tc) {
                if (pic.own_pal) g.pal = pic.pal;
                else {
                    const auto& pal = VideoPlayer::palette();
                    for (size_t i = 0; i < pal.size() && i < g.pal.size(); ++i) g.pal[i] = pal[i];
                }
            }
            pic_key = key;
        }
        for (int r = 0; r < H; ++r) {
            if (in_box_rows(r))
                rows[static_cast<size_t>(r)] = blank_cells(r, 0, orect_c) + otext[static_cast<size_t>(r - orect_r)] + blank_cells(r, orect_c + orect_w, W);
            else rows[static_cast<size_t>(r)] = blank_cells(r, 0, W);
        }
    } else if (frame) {
        VideoFrame shown;
        const VideoFrame* src = frame;
        if (cx0 != 0 || cy0 != 0 || outw != dw || outh != dh) {
            shown = VideoPlayer::crop(*frame, cx0, cy0, outw, outh);
            src = &shown;
        }
        VideoFrame fxf;
        if (look.active()) {
            fxf = *src;
            VideoPlayer::apply_look(fxf, look, t, true, prev_for_fx());
            src = &fxf;
        }
        const auto cells = VideoPlayer::braille(*src, vcols, vrows);
        auto dots = [&](int r, int c0, int c1) {
            std::string line, last_ansi;
            if (r < top || r >= top + vrows) return std::string(static_cast<size_t>(std::max(0, c1 - c0)), ' ');
            for (int c = c0; c < c1; ++c) {
                const int pc = c - lead;
                if (pc < 0 || pc >= vcols) {
                    line += ' ';
                    continue;
                }
                const auto& cell = cells[static_cast<size_t>(r - top)][static_cast<size_t>(pc)];
                if (cell.mask == 0 || (round_corners && vrows >= 3 && vcols >= 4 && (r - top == 0 || r - top == vrows - 1) && (pc == 0 || pc == vcols - 1))) {
                    line += ' ';
                    continue;
                } // (rounded: the four corner cells stay empty)
                const float tt = vcols > 1 ? static_cast<float>(pc) / static_cast<float>(vcols - 1) : 0.0f;
                const float lvl = std::round(cell.level / 255.0f * 7.0f) / 7.0f;
                const std::string ansi = osci_dim_ansi(
                    vivid_gradient_ansi(settings_.visualizer_color, settings_.visualizer_color_end, tt, settings_.vivid_of(settings_.scope_vivid)),
                    0.30f + 0.70f * lvl);
                if (ansi != last_ansi) {
                    line += ansi;
                    last_ansi = ansi;
                }
                const int cp = 0x2800 + cell.mask;
                line += static_cast<char>(0xE0 | (cp >> 12));
                line += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                line += static_cast<char>(0x80 | (cp & 0x3F));
            }
            return line + "\x1b[0m";
        };
        for (int r = 0; r < H; ++r) {
            if (in_box_rows(r)) rows[static_cast<size_t>(r)] = dots(r, 0, orect_c) + otext[static_cast<size_t>(r - orect_r)] + dots(r, orect_c + orect_w, W);
            else rows[static_cast<size_t>(r)] = dots(r, 0, W);
        }
    }
    // No picture yet: the player says "video: starting ..." while it loads, and an EMPTY status when a frame has just arrived but was not
    // there yet when `frame` was fetched (one pass of the loop). Both are "loading", so "none" really shows nothing, not even a flash of text.
    const std::string vstatus = frame ? std::string() : V.status();
    const bool loading = !frame && (vstatus.empty() || vstatus == "video: starting ...");
    if (loading && settings_.video_clap == 1 && H >= 4 && W >= 12) {
        clap_loading_fill(rows, W, H, abs_col, abs_row, second_slot ? gfx2_ : gfx_, pic_key, second_slot ? 1 : 0);
    } else if (loading && settings_.video_clap == 2) {
        // "none": nothing at all while the video loads (an empty field)
    } else if (!frame) { // no picture (yet): say why, in the middle of the picture's place, instead of a mute empty field
        std::string msg = vstatus; // (an empty status counts as loading above; with the text note it reads like the loading text)
        if (msg.empty()) msg = "video: starting ...";
        msg = truncate_str(msg, std::max(1, W - 2));
        const int pad = std::max(0, (W - display_width(msg)) / 2);
        rows[static_cast<size_t>(H / 2)] =
            std::string(static_cast<size_t>(pad), ' ') + msg + std::string(static_cast<size_t>(std::max(0, W - pad - display_width(msg))), ' ');
    }
    return true;
}

// Builds the field's rows for the video view. `line_rows` = the current lyric line, already wrapped, coloured and centred (may be empty).
// false: there is no video for this track (the caller shows the lyrics as usual).
bool App::video_field_rows(std::vector<std::string>& rows, int W, int H, int area_col, bool second_slot, double t, const std::vector<std::string>& line_rows,
                           bool trim_right) const {
    video_ensure_source();
    if (!video_.has_video()) return false;
    const int size = video_size_for(current_.path);
    if (size == 2) { // the full field: the picture fills the place of the oscilloscope, the lyric line is a small box over it
        if (H < 3 || W < 8) return false;
        const int lw = std::max(12, W * 2 / 3);
        return video_draw(rows, W, H, area_col, 1, second_slot, t, 2, video_lyrics_for(current_.path) ? line_rows : std::vector<std::string>(), lw, false,
                          trim_right);
    }
    if (size ==
        3) { // framed: the same, one row and two columns smaller on every side (an empty frame round the picture; a cell is twice as tall as wide, so the frame looks equally wide all round)
        if (H < 5 || W < 12) return false;
        // The lyrics sit on the last two rows of the field: the line in a small box on the picture's last row, a continuation (when the
        // line has to break) on the frame's bottom row below it. (`line_rows` is wrapped to the same width, lw.)
        std::vector<std::string> inner;
        const int lw = std::max(12, (W - 4) * 2 / 3);
        std::vector<std::string> txt;
        if (video_lyrics_for(current_.path))
            for (const auto& r : line_rows)
                if (display_width(r) > 0 && r.find_first_not_of(' ') != std::string::npos) txt.push_back(r);
        std::vector<std::string> in_pic; // (the last row is the frame's bottom row, the ones before it are in the picture's box: it grows upwards)
        for (size_t k = 0; k + 1 < txt.size() || (k == 0 && txt.size() == 1); ++k) in_pic.push_back(txt[k]);
        if (!video_draw(inner, W - 4, H - 2, area_col + 2, 2, second_slot, t, 2, in_pic, lw, true)) return false;
        rows.assign(static_cast<size_t>(H), std::string(static_cast<size_t>(W), ' '));
        for (size_t i = 0; i < inner.size() && i + 2 < static_cast<size_t>(H); ++i) rows[i + 1] = "  " + inner[i] + "  ";
        if (txt.size() > 1) { // (in a black box too, like the first line; the last row of the block)
            int l2 = 0, t2 = 0;
            { // (measured on the fully shown line, like the box in the picture)
                std::vector<std::string> g;
                if (video_ov_ref_.size() == line_rows.size())
                    for (const auto& r : video_ov_ref_)
                        if (display_width(r) > 0 && r.find_first_not_of(' ') != std::string::npos) g.push_back(r);
                ansi_pad(g.size() > 1 ? g.back() : txt.back(), l2, t2);
            }
            const std::string box = ansi_black_box_row(txt.back(), l2, t2);
            const int w2 = display_width(strip_csi(
                box)); // (display_width does not skip escape sequences: counted with them, the row came out far too short and its border jumped to the left)
            const int lead = std::max(0, (W - w2) / 2);
            if (lead + w2 <= W)
                rows[static_cast<size_t>(H - 1)] = std::string(static_cast<size_t>(lead), ' ') + box + std::string(static_cast<size_t>(W - lead - w2), ' ');
        }
        return true;
    }
    // Two rows under the picture are always reserved (the picture keeps its size from line to line): the lyric line sits on the
    // first one, the second is for the continuation when the line has to break. Longer breaks are cut after the second row.
    // With a translation shown the block may need more: the second row is the extra space first, then the block grows upwards (the picture
    // gets smaller, but for the whole track at once - video_need_rows_ is the most any line needs).
    const int kPad0 = video_lyrics_for(current_.path) ? 1 : 0;
    const int kReserve = video_lyrics_for(current_.path) ? std::clamp(video_need_rows_, 2, std::max(2, H - kPad0 - 3))
                                                         : 0; // (Include Lyrics off: the picture gets the whole field)
    const int lrows = std::min<int>(kReserve, static_cast<int>(line_rows.size()));
    const int kPad = video_lyrics_for(current_.path) ? 1 : 0; // one empty row above the picture while the lyrics are on
    const int vavail = H - kReserve - kPad;
    if (vavail < 3 || W < 8) return false;
    std::vector<std::string> box;
    video_draw(box, W, vavail, area_col, 1 + kPad, second_slot, std::max(0.0, t), size == 1 ? 1 : 0, {}, 0);
    rows.assign(static_cast<size_t>(H), std::string(static_cast<size_t>(W), ' '));
    for (int r = 0; r < vavail && r < static_cast<int>(box.size()); ++r) rows[static_cast<size_t>(kPad + r)] = box[static_cast<size_t>(r)];
    for (int k = 0; k < lrows; ++k) rows[static_cast<size_t>(kPad + vavail + k)] = line_rows[static_cast<size_t>(k)];
    return true;
}

VizPrefs App::layout_osci_view() const {
    VizPrefs p = settings_;
    if (settings_.vl_osci_style >= 0) p.osci_style = settings_.vl_osci_style;
    if (settings_.vl_osci_mode >= 0) p.osci_mode = settings_.vl_osci_mode;
    return p;
}

SpectroSettings App::layout_spectro_view() const {
    SpectroSettings sp = settings_.spectro;
    if (settings_.vl_spec_style >= 0) sp.style = settings_.vl_spec_style;
    if (settings_.vl_spec_view >= 0) sp.view = settings_.vl_spec_view;
    return sp;
}

std::vector<int> App::osci_menu_rows() const {
    if (!video_layout_menu()) return osci_visible_rows(settings_);
    std::vector<int> r = osci_visible_rows(layout_osci_view());
    return r;
}

// HKeyVideoFull: the video over the whole screen (a frame like the spectrogram's full screen): the picture fits the screen, the lyric
// line sits as a small black box over its bottom. Keys: UP / DOWN change the effect, SHIFT+UP / DOWN the layout (video, + oscilloscope,
// + spectrogram, + both; they sit in one column right of the video), TAB the lyrics, ESC closes.
// The "no video for this track" picture: a film clapperboard (braille art, 40 x 20 cells). Its clapper arm opens and
// snaps shut again while the whole board drifts a little around the middle of the video field.
// The scope of the big overlay for the moment `lead_s` ahead of the playing position: the same samples the audio callback will play then, taken from
// the track's own buffer (the newest audio of the ring is what is playing NOW, and by the time the picture is on screen it is already past).
// The size is matched to the ring (volume, normalization) by the peaks of the last 4096 frames. Without the track's samples (a stream, a speed
// other than 1, the decoder not that far yet) the ring is taken as it is.
void App::scope_ring_ahead(OscilloscopeVisualizer& dst, double lead_s) const {
    dst.copy_ring_from(const_cast<OscilloscopeVisualizer&>(scope_));
    if (lead_s < 0.02 || !has_track_ || player_.is_paused() || !current_.pcm || std::fabs(player_.speed() - 1.0) > 1e-3) return;
    const StreamingPcm& pcm = *current_.pcm;
    const int sr = pcm.sample_rate, ch = pcm.channels;
    if (sr <= 0 || (ch != 1 && ch != 2)) return;
    constexpr long long kN = 4096;
    const long long cur = static_cast<long long>(player_.poll_elapsed() * sr);
    size_t lo = 0, hi = 0;
    pcm.readable(lo, hi);
    long long end = cur + static_cast<long long>(lead_s * sr);
    end = std::min<long long>(end, static_cast<long long>(hi));
    long long from = std::max<long long>(end - kN, static_cast<long long>(lo));
    if (end - cur < sr / 100 || from < 0 || end - from < 512 || cur - kN < static_cast<long long>(lo)) return;
    const float* src = pcm.data.data();
    auto sample = [&](long long f, int c) {
        const size_t k = pcm.slot(static_cast<size_t>(f));
        return ch == 1 || c == 0 ? src[k] : src[k + 1];
    };
    float pcm_pk = 0.0f;
    for (long long f = cur - kN; f < cur; ++f) pcm_pk = std::max(pcm_pk, std::max(std::fabs(sample(f, 0)), std::fabs(sample(f, 1))));
    const float ring_pk = dst.recent_peak(static_cast<size_t>(kN));
    float g = 1.0f;
    if (pcm_pk > 1e-3f && ring_pk > 1e-4f) g = std::clamp(ring_pk / pcm_pk, 0.02f, 8.0f);
    std::vector<float> blk(static_cast<size_t>(end - from) * 2);
    for (long long f = from; f < end; ++f) {
        blk[static_cast<size_t>(f - from) * 2] = sample(f, 0) * g;
        blk[static_cast<size_t>(f - from) * 2 + 1] = sample(f, 1) * g;
    }
    dst.replace_ring(blk.data(), static_cast<size_t>(end - from));
}

namespace {
const char* const kClapperArt[20] = {
    "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠠⣴⣶⣶⡄⠀⠀", "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠠⣤⣶⣶⣷⣄⠀⠀⠀⠀⠈⠻⣿⣷⠀⠀", "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠠⣤⣴⣶⣶⣄⠀⠀⠀⠀⠈⢻⣿⣿⣿⣷⣄⠀⠀⠀⠀⠙⠉⠀⠀",
    "⠀⠀⠀⠀⠀⠀⠠⣤⣤⣶⣶⣄⠀⠀⠀⠀⠈⢿⣿⣿⣿⣷⣄⠀⠀⠀⠀⠙⠋⠉⠁⠀⠀⠀⠀⠀⠀⠀⠀⠀", "⠀⣴⣦⣤⣄⠀⠀⠈⠻⣿⣿⣿⣷⣄⠀⠀⠀⠀⠙⠛⠉⠉⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀", "⠀⢸⣿⣿⣿⣧⡀⠀⠀⠈⠛⠋⠉⠉⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀",
    "⠀⢸⣿⣿⣿⣿⣿⣆⠀⣠⣤⣤⣤⡤⠀⠀⠀⠀⢠⣤⣤⣤⣤⠀⠀⠀⠀⢀⣤⣤⣤⣤⠀⠀⠀⠀⢀⣤⣤⠀", "⠀⢸⣿⣿⣿⣿⣿⣿⣷⣿⣿⣿⡿⠁⠀⠀⠀⣠⣿⣿⣿⡿⠃⠀⠀⠀⢠⣿⣿⣿⡿⠃⠀⠀⠀⢠⣾⣿⣿⠀", "⠀⠘⢿⣟⣛⣛⣛⣿⣿⣿⣿⣟⣀⣀⣀⣀⣰⣿⣿⣿⣿⣁⣀⣀⣀⣠⣿⣿⣿⣿⣁⣀⣀⣀⣠⣿⣿⣿⠃⠀",
    "⠀⠀⢸⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⠀⠀", "⠀⠀⢸⣿⣧⣭⣧⣥⣼⣽⣧⣾⣿⣿⣿⢿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⠀⠀", "⠀⠀⢸⣿⣿⣷⣵⣶⣿⣿⣿⣿⣿⣿⣿⢸⣧⣤⣽⣿⣿⣿⣿⣿⣿⣿⡇⣿⣦⣤⣿⣿⣿⣿⣿⣿⣿⣿⠀⠀",
    "⠀⠀⢸⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⢸⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡇⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⠀⠀", "⠀⠀⢸⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⢸⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡇⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⠀⠀", "⠀⠀⢸⣿⣿⣯⣯⣽⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⢸⣯⣫⣯⣿⣿⣿⣿⣿⣿⣿⣿⣿⠀⠀",
    "⠀⠀⢸⣿⡏⠉⡍⠉⢩⢩⡍⠍⠩⠉⠉⣭⣭⣭⣭⣭⣭⣭⣭⣭⣭⢸⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⠀⠀", "⠀⠀⢸⣿⡟⡛⣛⠛⠛⣛⣛⣛⣛⣛⣛⣛⣛⣛⣛⣛⣛⣛⣛⣛⣛⣘⣛⣛⣛⣛⣛⣛⣛⣛⣛⣻⣿⣿⠀⠀", "⠀⠀⢸⣿⡷⠷⠿⠶⠶⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⢿⣿⣿⠀⠀",
    "⠀⠀⢸⣿⣧⣥⣼⣧⣤⣤⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⠀⠀", "⠀⠀⠸⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠿⠀⠀",
};

struct ClapperBits {
    static constexpr int W = 40 * 2, H = 20 * 4;
    unsigned char body[H][W] = {}, arm[H][W] = {};
    ClapperBits() {
        for (int r = 0; r < 20; ++r) {
            const std::string line = kClapperArt[r];
            size_t i = 0;
            int c = 0;
            while (i < line.size() && c < 40) {
                const unsigned char b0 = static_cast<unsigned char>(line[i]);
                if (b0 != 0xE2 || i + 2 >= line.size()) {
                    ++i;
                    continue;
                }
                const int v = ((line[i + 1] & 0x3F) << 6 | (line[i + 2] & 0x3F)) & 0xFF; // U+2800 + dots
                i += 3;
                static const int dx[8] = {0, 0, 0, 1, 1, 1, 0, 1}, dy[8] = {0, 1, 2, 0, 1, 2, 3, 3};
                for (int k = 0; k < 8; ++k) {
                    if (!(v & (1 << k))) continue;
                    const int x = c * 2 + dx[k], y = r * 4 + dy[k];
                    const bool is_arm = y < 20 || (y < 24 && x >= 16);
                    (is_arm ? arm : body)[y][x] = 1;
                }
                ++c;
            }
        }
    }
};

// The open board (arm up as drawn) scaled into a w x h mask (0..255 opacity, the art centred, `art` pixels square): the loading
// picture of the small video field. Box filter, so the edges stay smooth at any size.
std::vector<unsigned char> clapper_open_mask(int w, int h, int art) {
    static const ClapperBits bits;
    std::vector<unsigned char> m(static_cast<size_t>(std::max(0, w)) * static_cast<size_t>(std::max(0, h)), 0);
    if (w < 1 || h < 1 || art < 1) return m;
    const int ox = (w - art) / 2, oy = (h - art) / 2;
    const double k = static_cast<double>(ClapperBits::W) / art; // source dots per output pixel (the art is 80 x 80 dots)
    for (int y = 0; y < art; ++y) {
        const int y0 = static_cast<int>(std::floor(y * k)), y1 = std::min(ClapperBits::H, std::max(y0 + 1, static_cast<int>(std::ceil((y + 1) * k))));
        for (int x = 0; x < art; ++x) {
            const int x0 = static_cast<int>(std::floor(x * k)), x1 = std::min(ClapperBits::W, std::max(x0 + 1, static_cast<int>(std::ceil((x + 1) * k))));
            int on = 0, n = 0;
            for (int yy = y0; yy < y1; ++yy)
                for (int xx = x0; xx < x1; ++xx) {
                    ++n;
                    if (bits.body[yy][xx] || bits.arm[yy][xx]) ++on;
                }
            const int px = x + ox, py = y + oy;
            if (n > 0 && px >= 0 && px < w && py >= 0 && py < h)
                m[static_cast<size_t>(py) * static_cast<size_t>(w) + static_cast<size_t>(px)] = static_cast<unsigned char>(on * 255 / n);
        }
    }
    return m;
}

// t: seconds. Returns rows lines of exactly cols cells (an empty vector when the field is too small for the picture).
std::vector<std::string> clapper_frame(int cols, int rows, double t) {
    if (cols < 50 || rows < 26) return {};
    static const ClapperBits bits;
    const double kClosed = 0.21; // radians the arm turns down until it lies flat on the board (its tilt in the picture)
    const double p = std::fmod(t / 7.0, 1.0); // one clap takes seven seconds
    double a = 0.0; // 0 = open as drawn
    auto ease = [](double x) { return x * x * (3.0 - 2.0 * x); };
    if (p >= 0.25 && p < 0.42) a = kClosed * ease((p - 0.25) / 0.17); // closes slowly
    else if (p >= 0.42 && p < 0.54) a = kClosed; // stays shut for a moment
    else if (p >= 0.54 && p < 0.86) a = kClosed * (1.0 - ease((p - 0.54) / 0.32)); // opens again, even slower
    const int W = cols * 2, H = rows * 4;
    std::vector<unsigned char> comp(static_cast<size_t>(W) * static_cast<size_t>(H), 0), img(static_cast<size_t>(W) * static_cast<size_t>(H), 0);
    const double drift_x = 3.0 * std::sin(t * 0.45);
    const double drift_y = 2.0 * std::sin(t * 0.6 + 1.0);
    const int ox = (W - ClapperBits::W) / 2 + static_cast<int>(std::lround(drift_x));
    const int oy = (H - ClapperBits::H) / 2 + static_cast<int>(std::lround(drift_y));
    auto put = [&](int x, int y) {
        x += ox;
        y += oy;
        if (x >= 0 && x < W && y >= 0 && y < H) comp[static_cast<size_t>(y) * static_cast<size_t>(W) + static_cast<size_t>(x)] = 1;
    };
    for (int y = 0; y < ClapperBits::H; ++y)
        for (int x = 0; x < ClapperBits::W; ++x)
            if (bits.body[y][x]) put(x, y);
    const double px = 4.0, py = 21.0, ca = std::cos(a), sa = std::sin(a);
    for (int y = 0; y < 30; ++y)
        for (int x = 0; x < ClapperBits::W; ++x) {
            const double ddx = x - px, ddy = y - py;
            const int sx = static_cast<int>(std::lround(px + ca * ddx + sa * ddy));
            const int sy = static_cast<int>(std::lround(py - sa * ddx + ca * ddy));
            if (sx >= 0 && sx < ClapperBits::W && sy >= 0 && sy < ClapperBits::H && bits.arm[sy][sx]) put(x, y);
        }
    { // the whole board swings a little to both sides, like the radio's satellite but smaller and slower (+-7 degrees, 16 s)
        const double ang = 7.0 * std::sin(2.0 * 3.14159265358979 * t / 16.0) * 3.14159265358979 / 180.0;
        const double cr = std::cos(ang), sr = std::sin(ang), cx = W / 2.0, cy = H / 2.0;
        auto at = [&](int xx, int yy) {
            return (xx < 0 || yy < 0 || xx >= W || yy >= H)
                ? 0.0
                : static_cast<double>(comp[static_cast<size_t>(yy) * static_cast<size_t>(W) + static_cast<size_t>(xx)]);
        };
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                const double qx = cr * (x + 0.5 - cx) + sr * (y + 0.5 - cy) + cx - 0.5, qy = -sr * (x + 0.5 - cx) + cr * (y + 0.5 - cy) + cy - 0.5;
                const int x0 = static_cast<int>(std::floor(qx)), y0 = static_cast<int>(std::floor(qy));
                const double fx = qx - x0, fy = qy - y0;
                const double v =
                    at(x0, y0) * (1 - fx) * (1 - fy) + at(x0 + 1, y0) * fx * (1 - fy) + at(x0, y0 + 1) * (1 - fx) * fy + at(x0 + 1, y0 + 1) * fx * fy;
                if (v >= 0.5) img[static_cast<size_t>(y) * static_cast<size_t>(W) + static_cast<size_t>(x)] = 1;
            }
    }
    static const int dxs[8] = {0, 0, 0, 1, 1, 1, 0, 1}, dys[8] = {0, 1, 2, 0, 1, 2, 3, 3};
    std::vector<std::string> out;
    for (int r = 0; r < rows; ++r) {
        std::string line;
        for (int c = 0; c < cols; ++c) {
            int v = 0;
            for (int k = 0; k < 8; ++k)
                if (img[static_cast<size_t>(r * 4 + dys[k]) * static_cast<size_t>(W) + static_cast<size_t>(c * 2 + dxs[k])]) v |= 1 << k;
            if (v == 0) {
                line += ' ';
                continue;
            }
            const unsigned cp = 0x2800u + static_cast<unsigned>(v);
            line += static_cast<char>(0xE0 | (cp >> 12));
            line += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            line += static_cast<char>(0x80 | (cp & 0x3F));
        }
        out.push_back(line);
    }
    return out;
}
} // namespace

bool App::vfull_wants_md() const {
    if (settings_.vfull_md_novideo && !audiobook_ && has_track_ && current_.is_local && !current_.path.empty()) {
        const std::string trk = path_utf8(current_.path);
        if (vfull_user_path_ != trk && video_shown_for(current_.path).empty() && (md_individual_off() || cover_track_milkdrop(trk).on != 0))
            return true; // (a song's own "never" wins)
    }
    return settings_.vfull_milkdrop;
}

App::VFullLayout App::vfull_layout() const {
    const bool md_ok = milkdrop_usable();
    return video_full_layout(settings_.video_layout, settings_.milkdrop_layout, md_ok, md_ok && vfull_wants_md());
}

std::string App::build_video_full(int W, const char* clear_prefix) const {
    if (listening_) { // the listened window over the whole screen, nothing else (the last row stays free for Sixel, as below)
        const int rows_all = std::max(2, term_rows_ - (gfxs_.proto == GfxProto::Sixel ? 1 : 0));
        std::vector<std::string> pic;
        listen_window_rows(pic, W, rows_all, 0, 0, false, false);
        std::ostringstream fo;
        fo << clear_prefix << "\x1b[?25l";
        for (int r = 0; r < rows_all; ++r)
            fo << (r < static_cast<int>(pic.size()) ? pic[static_cast<size_t>(r)] : std::string(static_cast<size_t>(W), ' ')) << (r + 1 < rows_all ? "\n" : "");
        return clamp_output_rows(fo.str(), term_rows_);
    }
    if (video_only_ &&
        !video_opts_open_) { // [f] Video only: the picture (the video, or the MilkDrop visuals when the overlay shows them) fills the whole window, nothing else
        // (a Sixel picture that reaches the last row makes the terminal scroll by a line at every frame: whatever is not redrawn every frame -- a panel
        // over the picture -- crawls upwards. The picture keeps the last row free then, as the big overlay's frame does.)
        const int rows_all = std::max(2, term_rows_ - (gfxs_.proto == GfxProto::Sixel ? 1 : 0));
        std::vector<std::string> pic;
        const double el = has_track_ ? player_.poll_elapsed() : 0.0;
        bool ok1 = true;
        // (the MilkDrop visuals when the overlay shows them -- no preset name box; else the video, a track without one shows the clapperboard)
        if (vfull_wants_md() && milkdrop_usable()) {
            milkdrop_draw(pic, W, rows_all, 0, 0, false, 0, std::vector<std::string>(), 0);
        } else {
            // the lyric line (the track's own "Use Lyrics on Video", TAB / SHIFT+' change it) stays over the picture: [f] hides the frame, not the lyrics
            const int lw1 = std::max(12, W * 2 / 3);
            const int lmode1 = video_lyr_mode_for(current_.path);
            const std::vector<std::string> lyr1 = lmode1 != 0 ? video_lyric_rows(lw1, el, lmode1, vfull_tr_idx_, false) : std::vector<std::string>();
            video_ov_ref_ = lmode1 != 0 ? video_lyric_rows(lw1, el, lmode1, vfull_tr_idx_, true) : std::vector<std::string>();
            ok1 = video_draw(pic, W, rows_all, 0, 0, false, el, 3, lyr1, lw1); // (mode 3: centred with equal gaps)
        }
        video_ov_ref_.clear();
        // No video for this track: the clapperboard and its note over the whole window (as in the box), never the MilkDrop visuals
        std::vector<std::string> clap1;
        const int note_rows1 = 3;
        const std::string note1[2] = {"No video for this track.",
                                      "Fetch video via [" + hotkey_text("HKeyVideoFetch", "ALT+V") + "] or pair local video via video options in [" +
                                          hotkey_text("HKeyMetaEditor", "M") + "]"};
        if (!ok1 && rows_all > note_rows1 + 3 && W >= 12) {
            static const auto t1 = std::chrono::steady_clock::now();
            clap1 = clapper_frame(W, rows_all - note_rows1, std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count());
        }
        std::ostringstream fo;
        fo << clear_prefix << "\x1b[?25l";
        for (int r = 0; r < rows_all; ++r) {
            std::string line = r < static_cast<int>(pic.size()) ? pic[static_cast<size_t>(r)] : std::string(static_cast<size_t>(W), ' ');
            if (!ok1) {
                line = std::string(static_cast<size_t>(W), ' ');
                auto centred1 = [&](const std::string& msg0) {
                    const std::string msg = truncate_str(msg0, W);
                    const int pad = std::max(0, (W - display_width(msg)) / 2);
                    return std::string(static_cast<size_t>(pad), ' ') + msg + std::string(static_cast<size_t>(std::max(0, W - pad - display_width(msg))), ' ');
                };
                if (!clap1.empty() && r >= rows_all - note_rows1) {
                    if (r - (rows_all - note_rows1) < 2) line = centred1(note1[r - (rows_all - note_rows1)]);
                } else if (!clap1.empty() && r < static_cast<int>(clap1.size())) {
                    const float gt = static_cast<float>(r + 1) / static_cast<float>(std::max(1, rows_all + 1));
                    line = (settings_.border_smooth ? gradient_ansi(settings_.border_color, settings_.border_color_bottom, gt, false)
                                                    : ansi_for(settings_.border_color, false)) +
                        clap1[static_cast<size_t>(r)] + "\x1b[0m";
                } else if (clap1.empty() && (r == rows_all / 2 - 1 || r == rows_all / 2)) {
                    line = centred1(note1[r - (rows_all / 2 - 1)]);
                }
            }
            fo << line << (r + 1 < rows_all ? "\n" : ""); // (no line break after the last row: the terminal must not scroll)
        }
        return clamp_output_rows(fo.str(), term_rows_);
    }
    const int H = std::max(6, term_rows_ - 1);
    // The picture keeps two empty columns to the left and to the right of it (it is scaled down to fit, never cropped), and the commands
    // take the bottom border line (row 1) and the otherwise empty last terminal row below the box (row 2).
    const int mg = W >= 48 ? 2 : 0;
    const int cols = std::max(4, W - 2 - 2 * mg), rows_n = std::max(2, H - 2);
    const std::string border = ansi_for(settings_.border_color, false);
    const std::string border_bottom = ansi_for(settings_.border_color_bottom, false);
    const std::string legend = ansi_for(settings_.legend_color, false);
    const std::string R = "\x1b[0m";
    const std::string bar = border + settings_.box_vertical + "\x1b[0m";
    std::string title = "VIDEO";
    std::string title_time; // the elapsed and the total time stand next to the track name
    if (has_track_) {
        const TrackMetadata dm = display_metadata();
        title += " - " + (dm.artist.empty() || dm.artist == "-" ? dm.name : dm.artist + " - " + dm.name);
        title_time = "  [ " + fmt_mmss(player_.poll_elapsed()) + " / " + fmt_mmss(static_cast<double>(total_sec_)) + " ]";
    }

    // ---- the layout: what fits (a screen that is too small shows fewer parts) ----
    const VFullLayout VL = vfull_layout();
    int kind = VL.kind; // 0 the main picture + a column on the right, 1 quartet, 2 video | MilkDrop
    bool has_o = VL.has_o, has_s = VL.has_s;
    if (kind == 1 && (cols < 60 || rows_n < 12)) {
        kind = 0;
        has_o = has_s = false;
    } // (too small for four: the main picture alone)
    if (kind == 2 && cols < 40) kind = 0;
    const bool main_md = kind == VL.kind ? VL.main_md : VL.source_md; // (the fallback shows what the overlay is set to: the MilkDrop or the video)
    if (VL.source_md) title.replace(0, 5, "MILKDROP");
    bool right = false;
    int vid_w = cols, vid_rows = rows_n, side_w = 0, osc_rows = 0, sp_rows = 0;
    if (kind == 0) {
        // Video on the left, one column of the full height on the right: the oscilloscope on top, the spectrogram below it (or one of
        // them alone). The video two thirds of the width (VVO / VVS), the column one third. Too small a screen: the video alone.
        const int parts = (has_o ? 1 : 0) + (has_s ? 1 : 0);
        if (parts == 2 && rows_n < 12) has_s = false; // not both: the oscilloscope stays
        if (parts > 0 && (cols < 60 || rows_n < 6)) has_o = has_s = false;
        if (has_o || has_s) {
            right = true;
            side_w = std::max(24, (cols - 1) / 3);
            vid_w = cols - side_w - 1;
            if (has_o && has_s) {
                osc_rows = rows_n / 2;
                sp_rows = rows_n - osc_rows;
            } else if (has_o) osc_rows = rows_n;
            else sp_rows = rows_n;
        }
    }
    const bool scales = settings_.vl_scales;
    std::vector<std::string> pic;
    const double elapsed = has_track_ ? player_.poll_elapsed() : 0.0;
    const int lw = std::max(12, vid_w * 2 / 3);
    // What the lyrics do here is the track's own "Use Lyrics on Video" (Style Option, else Include Lyrics of the VIDEO SETTINGS): the same as in the small field.
    const int lmode = video_lyr_mode_for(current_.path);
    const bool lyr = lmode != 0;
    // The box over the picture is measured on the line with ALL its words shown (video_ov_ref_); it must be this line's, not one left by the small field.
    const std::vector<std::string> lyr_rows = lyr ? video_lyric_rows(lw, elapsed, lmode, vfull_tr_idx_, false) : std::vector<std::string>();
    video_ov_ref_ = lyr ? video_lyric_rows(lw, elapsed, lmode, vfull_tr_idx_, true) : std::vector<std::string>();
    bool ok = true;
    // the quartet / the side by side: the video's place (a note when the track has none) and MilkDrop's
    auto video_cell = [&](int w, int h, int row0) {
        std::vector<std::string> v;
        const int lw3 = std::max(12, w * 2 / 3);
        const std::vector<std::string> lr = lyr ? video_lyric_rows(lw3, elapsed, lmode, vfull_tr_idx_, false) : std::vector<std::string>();
        video_ov_ref_ = lyr ? video_lyric_rows(lw3, elapsed, lmode, vfull_tr_idx_, true) : std::vector<std::string>();
        if (!video_draw(v, w, h, 1 + mg, row0, false, elapsed, 0, lr, lw3)) {
            v.assign(static_cast<size_t>(h), std::string(static_cast<size_t>(w), ' '));
            const std::string msg = truncate_str("No video for this track.", w);
            const int pad = std::max(0, (w - display_width(msg)) / 2);
            if (h > 0)
                v[static_cast<size_t>(h / 2)] =
                    std::string(static_cast<size_t>(pad), ' ') + msg + std::string(static_cast<size_t>(std::max(0, w - pad - display_width(msg))), ' ');
        }
        return v;
    };
    auto md_cell = [&](int w, int h, int col0, int row0, bool slot2) {
        std::vector<std::string> m;
        const std::vector<std::string> nb = milkdrop_name_box(w - 2);
        milkdrop_draw(m, w, h, col0, row0, slot2, 0, nb, nb.empty() ? 0 : w);
        if (m.size() < static_cast<size_t>(h)) m.resize(static_cast<size_t>(h), std::string(static_cast<size_t>(w), ' '));
        return m;
    };
    const int qlw = (cols - 1) / 2, qrw = cols - 1 - qlw; // the two columns of the quartet / the side by side
    const int qtop = kind == 1 ? rows_n / 2 : rows_n, qbot = rows_n - qtop;
    std::vector<std::string> qvid, qmd;
    if (kind == 0) {
        if (main_md) {
            const std::vector<std::string> nb = milkdrop_name_box(vid_w - 2);
            milkdrop_draw(pic, vid_w, vid_rows, 1 + mg, 1, false, 0, nb, nb.empty() ? 0 : vid_w);
        } else {
            ok = video_draw(pic, vid_w, vid_rows, 1 + mg, 1, false, elapsed, 0, lyr ? lyr_rows : std::vector<std::string>(), lw);
        }
    } else if (kind == 1) { // (the pictures first: the video takes the first slot, MilkDrop the second, the oscilloscope's image what is left)
        qvid = video_cell(qlw, qbot, 1 + qtop);
        qmd = md_cell(qrw, qtop, 1 + mg + qlw + 1, 1, true);
    } else {
        qvid = video_cell(qlw, rows_n, 1);
        qmd = md_cell(qrw, rows_n, 1 + mg + qlw + 1, 1, true);
    }

    // ---- the oscilloscope (one picture: XY or YT) in a box of `width` x `rows` cells whose first cell is at the screen row `row0`, column `col0` ----
    auto draw_osci = [&](int width, int rows, int row0, int col0) {
        std::vector<std::string> osc;
        const VizPrefs ov = layout_osci_view();
        const int kind = ov.osci_mode == 1 ? 1 : 0;
        const int lab = scales ? 7 : 0;
        const int oc = std::max(4, width - lab);
        const bool image = ov.osci_style == 1 && gfxs_.proto != GfxProto::None;
        OscilloscopeVisualizer& sc = kind == 1 ? scope_big_yt_ : scope_big_xy_;
        scope_ring_ahead(sc, present_lead_s_);
        OscilloscopeVisualizer::Params pp = osci_scope_params(settings_, viz_dt_, image ? 1 : 0);
        pp.mode = kind;
        const OsciSet& os = settings_.osci_set[image ? 1 : 0];
        const int pal = os.palette;
        const ScopeMetrics& sm = settings_.scope_metrics;
        const int xdiv = kind == 1 ? sm.yt_time_div : sm.xy_div, ydiv = kind == 1 ? sm.yt_value_div : sm.xy_div;
        const std::string grid_ansi = ansi_for(settings_.scope_grid_color.empty() ? settings_.list_color : settings_.scope_grid_color, false);
        std::vector<std::string> pane;
        if (image) {
            GfxFrame& F = !gfx_.active ? gfx_
                : !gfx2_.active        ? gfx2_
                                       : gfx3_; // (the video's / MilkDrop's pictures have the first slots; in the quartet the third is the oscilloscope's)
            gfx_cell_pixels(settings_.cell_pixels, cell_w_, cell_h_);
            const int cw0 = std::max(4, cell_w_), ch0 = std::max(8, cell_h_);
            const int cwq = std::clamp(osci_detail_cap(settings_.image_detail, true) / oc, 4, cw0);
            const int scale = std::clamp(settings_.image_scale, 1, 3);
            const int cws = std::max(2, std::min(cwq, cw0 / scale));
            const int chs = std::max(4, static_cast<int>(std::lround(static_cast<double>(cws) * ch0 / cw0)));
            int gr = 128, gg2 = 128, gb = 128;
            try_parse_rgb(settings_.scope_grid_color.empty() ? settings_.list_color : settings_.scope_grid_color, gr, gg2, gb);
            F.id = &F == &gfx_ ? 0 : &F == &gfx2_ ? 1 : 2;
            F.scale = scale;
            F.out_cw = cw0;
            F.out_ch = ch0;
            F.crop = 0;
            F.cut_w = 0;
            F.cols = oc;
            F.rows = rows;
            F.w = oc * cws;
            F.h = rows * chs;
            F.row = row0;
            F.col = col0 + lab;
            const auto sc0 = std::chrono::steady_clock::now();
            sc.render_image(F.w, F.h, pp, F.level, F.hue);
            video_timing().scope_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - sc0).count();
            if (pal == 0) {
                for (int y = 0; y < F.h; ++y)
                    for (int x = 0; x < F.w; ++x) F.hue[static_cast<size_t>(y) * F.w + x] = static_cast<uint8_t>(x * 255 / std::max(1, F.w - 1));
            }
            for (int h2 = 0; h2 < 256; ++h2) {
                int r = 255, g3 = 255, b = 255;
                osci_palette_rgb(settings_, pal, static_cast<float>(h2) / 255.0f, r, g3, b);
                F.pal[static_cast<size_t>(h2)] = {static_cast<uint8_t>(r), static_cast<uint8_t>(g3), static_cast<uint8_t>(b)};
            }
            if (scales) F.grid = scope_grid_pixels(F.w, F.h, oc, rows, kind, xdiv, ydiv);
            else F.grid.clear();
            F.grid_rgb = {static_cast<uint8_t>(gr), static_cast<uint8_t>(gg2), static_cast<uint8_t>(gb)};
            F.active = true;
            F.fresh = gfxs_.due;
            pane.assign(static_cast<size_t>(rows), gfx_hole(oc));
        } else {
            auto color_of = [&](int tx, int cc, uint8_t hue, float k) {
                if (pal == 0) {
                    const float t = cc > 1 ? static_cast<float>(tx) / static_cast<float>(cc - 1) : 0.0f;
                    return osci_dim_ansi(
                        vivid_gradient_ansi(settings_.visualizer_color, settings_.visualizer_color_end, t, settings_.vivid_of(settings_.scope_vivid)), k);
                }
                int r = 255, gg = 255, b = 255;
                osci_palette_rgb(settings_, pal, hue / 255.0f, r, gg, b);
                return osci_rgb_seq(r, gg, b, k);
            };
            pane = scope_big_pane(sc, pp, oc, rows, scales, kind, grid_ansi, color_of, xdiv, ydiv);
        }
        std::vector<std::string> yl;
        if (scales) yl = scope_ylabels(rows, lab, ydiv);
        for (int r = 0; r < rows; ++r) {
            std::string line = scales ? grid_ansi + yl[static_cast<size_t>(r)] + R : std::string();
            line += r < static_cast<int>(pane.size()) ? pane[static_cast<size_t>(r)] : std::string(static_cast<size_t>(oc), ' ');
            osc.push_back(line);
        }
        return osc;
    };

    // ---- the spectrogram ----
    auto draw_spectro = [&](int width, int rows, int row0, int col0) {
        std::vector<std::string> spl;
        spectro_.used = true;
        spectro_gradient_from(settings_);
        SpectroAnalyzer& a = spectro();
        layout_spectro_ = layout_spectro_view();
        layout_spectro_on_ = true;
        const SpectroSettings& sp = layout_spectro_;
        a.update(sp);
        const int label_w = scales ? 6 : 0, gap = scales ? 1 : 0;
        const int sc_cols = std::max(4, width - label_w - gap);
        const bool image = sp.style == 1 && gfxs_.proto != GfxProto::None;
        int cw = 10, chh = 20;
        if (image) gfx_cell_pixels(settings_.cell_pixels, cw, chh);
        const int unit = image ? std::max(1, chh) : 4;
        const bool wf = sp.view == 1;
        // the waterfall has no time axis: its scale is the frequencies of the front graph, in a ruler row on top
        const bool ruler = scales && wf && rows >= 4;
        const int prow = ruler ? 1 : 0, brows = rows - prow;
        std::vector<std::string> lab(static_cast<size_t>(rows));
        if (scales && !wf)
            for (const auto& l : spectro_axis(sp, a.rate(), rows * unit, unit))
                if (l.first >= 0 && l.first < rows) lab[static_cast<size_t>(l.first)] = l.second;
        std::vector<std::string> body;
        if (image) {
            spectro_.area[0] = row0 + prow;
            spectro_.area[1] = col0 + label_w + gap;
            spectro_.area[2] = sc_cols;
            spectro_.area[3] = brows;
        } else body = a.braille(sp, sc_cols, brows);
        if (ruler) {
            std::string rl(static_cast<size_t>(sc_cols), ' ');
            for (const auto& l : spectro_axis_x(sp, a.rate(), sc_cols * (image ? cw : 2), image ? cw : 2))
                for (size_t k = 0; k < l.second.size() && l.first >= 0 && static_cast<size_t>(l.first) + k < rl.size(); ++k)
                    rl[static_cast<size_t>(l.first) + k] = l.second[k];
            spl.push_back(std::string(static_cast<size_t>(label_w + gap), ' ') + legend + rl + R);
        }
        for (int r = 0; r < brows; ++r) {
            std::string line = scales ? legend + pad_left(lab[static_cast<size_t>(r)], label_w) + R + " " : std::string();
            if (image) line += gfx_hole(sc_cols);
            else line += r < static_cast<int>(body.size()) ? body[static_cast<size_t>(r)] : std::string(static_cast<size_t>(sc_cols), ' ');
            spl.push_back(line);
        }
        return spl;
    };

    std::vector<std::string> osc, spl;
    if (kind == 1) { // quartet: the oscilloscope top left, the spectrogram bottom right
        osc = draw_osci(qlw, qtop, 1, 1 + mg);
        spl = draw_spectro(qrw, qbot, 1 + qtop, 1 + mg + qlw + 1);
    } else if (kind == 0) {
        if (has_o) osc = draw_osci(side_w, osc_rows, 1, 1 + mg + vid_w + 1);
        if (has_s) spl = draw_spectro(side_w, sp_rows, 1 + osc_rows, 1 + mg + vid_w + 1);
    }

    std::vector<std::string> clap;
    const int note_rows = 3; // under the clapperboard: the note (2 lines) and a free line
    const std::string note[2] = {"No video for this track.",
                                 "Fetch video via [" + hotkey_text("HKeyVideoFetch", "ALT+V") + "] or pair local video via video options in [" +
                                     hotkey_text("HKeyMetaEditor", "M") + "]"};
    if (!ok) {
        static const auto t0 = std::chrono::steady_clock::now();
        clap = clapper_frame(vid_w, vid_rows - note_rows,
                             std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()); // (moved up to make room for the note)
    }
    auto centred_note = [&](const std::string& msg0) {
        const std::string msg = truncate_str(msg0, vid_w);
        const int pad = std::max(0, (vid_w - display_width(msg)) / 2);
        return std::string(static_cast<size_t>(pad), ' ') + msg + std::string(static_cast<size_t>(std::max(0, vid_w - pad - display_width(msg))), ' ');
    };
    std::ostringstream f;
    f << clear_prefix << "\x1b[?25l";
    const std::string title_shown = apply_font_map(title, settings_.font_map); // (the Latin letters switch and the font map, as in the main screen)
    f << box_top(truncate_str(title_shown, std::max(8, W - 6 - display_width(title_time))) + title_time, W, border) << "\n";
    std::vector<std::string> side = osc;
    side.insert(side.end(), spl.begin(), spl.end());
    auto row_of = [](const std::vector<std::string>& v, int r, int w) {
        return r >= 0 && r < static_cast<int>(v.size()) ? v[static_cast<size_t>(r)] : std::string(static_cast<size_t>(w), ' ');
    };
    for (int r = 0; kind != 0 && r < rows_n; ++r) { // the quartet / the side by side
        std::string line;
        if (kind == 1) line = r < qtop ? row_of(osc, r, qlw) + " " + row_of(qmd, r, qrw) : row_of(qvid, r - qtop, qlw) + " " + row_of(spl, r - qtop, qrw);
        else line = row_of(qvid, r, qlw) + " " + row_of(qmd, r, qrw);
        f << bar << std::string(static_cast<size_t>(mg), ' ') << line << std::string(static_cast<size_t>(mg), ' ') << bar << "\n";
    }
    for (int r = 0; kind == 0 && r < vid_rows; ++r) {
        std::string line = r < static_cast<int>(pic.size()) ? pic[static_cast<size_t>(r)] : std::string(static_cast<size_t>(vid_w), ' ');
        if (!ok && !clap.empty() && r >= vid_rows - note_rows) {
            line = r - (vid_rows - note_rows) < 2 ? centred_note(note[r - (vid_rows - note_rows)]) : std::string(static_cast<size_t>(vid_w), ' ');
        } else if (!ok && !clap.empty()) {
            const float gt = static_cast<float>(r + 1) / static_cast<float>(std::max(1, vid_rows + 1)); // the colour the border has on this row
            line = (settings_.border_smooth ? gradient_ansi(settings_.border_color, settings_.border_color_bottom, gt, false)
                                            : ansi_for(settings_.border_color, false)) +
                clap[static_cast<size_t>(r)] + "\x1b[0m";
        } else if (!ok && (r == vid_rows / 2 - 1 || r == vid_rows / 2)) { // (no room for the picture: the note alone)
            line = centred_note(note[r - (vid_rows / 2 - 1)]);
        }
        if (right) line += " " + (r < static_cast<int>(side.size()) ? side[static_cast<size_t>(r)] : std::string(static_cast<size_t>(side_w), ' '));
        f << bar << std::string(static_cast<size_t>(mg), ' ') << line << std::string(static_cast<size_t>(mg), ' ') << bar << "\n";
    }
    static const char* kLayoutName[5] = {"Video", "Video+Osci", "Video+Spectro", "Video+Osci+Spectro", "Quartet"};
    static const char* kMdLayoutName[5] = {"MilkDrop", "MilkDrop+Osci", "MilkDrop+Osci+Spectro", "Quartet", "Video+MilkDrop"};
    const std::string fx = std::string("Effect: ") +
        (VL.source_md
             ? (milkdrop_eff().fx_on ? video_fx_name(video_fx_canon(std::clamp(md_track_fx_ >= 0 ? md_track_fx_ : settings_.milkdrop_fx, 0, kVideoFxCount - 1)))
                                     : "Off")
             : video_fx_name(video_fx_for(current_.path)));
    const std::string keys = "[" + hotkey_text("HKeyVideoFull", "v") + " / ESC] Close";
    const std::string lay =
        std::string("[SHIFT+↑↓] Layout: ") + (VL.source_md ? kMdLayoutName[std::clamp(settings_.milkdrop_layout, 0, 4)] : kLayoutName[VL.video_l]);
    const std::string grid = "[SHIFT+g] Grid/Scale";
    const bool md_here = VL.md_ok; // (projectM installed: the m key switches)
    const std::string opts = std::string("[" + hotkey_text("HKeyVideo", "&") + "] Options  [f] " + std::string(VL.source_md ? "Viz. only" : "Video only")) +
        (VL.has_o ? "  [" + hotkey_text("HKeyOscMenu", "O") + "] Osci" : "") + (VL.has_s ? "  [" + hotkey_text("HKeySpectroMenu", "I") + "] Spectro" : "") +
        (md_here ? std::string(VL.source_md ? "  [m] Video" : "  [m] MilkDrop") : std::string()) + (md_here ? "  [" + visuals_key_text() + "] Visuals" : "");
    std::string tab_state = "on";
    if (!lyr) tab_state = "off";
    else if (lmode >= 2) {
        std::string lab;
        {
            std::lock_guard<std::mutex> lk(lyrics_.mutex);
            const std::vector<VTr>& all = video_translations(lyrics_.result.lines);
            if (!all.empty()) lab = all[static_cast<size_t>(std::clamp(vfull_tr_idx_, 0, static_cast<int>(all.size()) - 1))].label;
        }
        tab_state = std::string(lmode == 3 ? "transl." : "+ transl.") + (lab.empty() ? "" : " " + lab);
    }
    const std::string tab = "[TAB] Lyrics " + tab_state;
    auto pick = [&](const std::vector<std::string>& cands, int w) { // the first that fits (display columns), the last one cut otherwise
        for (const std::string& s : cands)
            if (display_width(s) <= w) return s;
        return truncate_str(cands.back(), w);
    };
    // line 1 sits ON the bottom border line: what changes the picture | line 2 below the box, in the otherwise empty last terminal row:
    // the panels and leaving (the same commands at every size; only the wording gets shorter)
    const std::string l1 = pick({"[↑↓] " + fx + "   " + lay + "   " + tab + "   " + grid, "[↑↓] " + fx + "   [SHIFT+↑↓] Layout   [TAB] Lyrics   " + grid,
                                 "[↑↓] Effect   [SHIFT+↑↓] Layout   [TAB] Lyrics   [SHIFT+g] Grid"},
                                W - 6);
    const std::string ovl = "[" + hotkey_text("HKeyQueueOverlay", "K") + "] Queue  [" + hotkey_text("HKeyListOverlay", "L") + "] List  [" +
        hotkey_text("HKeyFolderOverlay", "F") + "] Folders";
    const std::string ovl_short = "[" + hotkey_text("HKeyQueueOverlay", "K") + "/" +
        hotkey_text("HKeyListOverlay", "L").substr(hotkey_text("HKeyListOverlay", "L").rfind('+') + 1) + "/" +
        hotkey_text("HKeyFolderOverlay", "F").substr(hotkey_text("HKeyFolderOverlay", "F").rfind('+') + 1) + "] Queue/List/Folders";
    const bool md_vis = VL.source_md || VL.kind == 1; // (the visuals are on the screen: their preset keys)
    const std::string pre = md_vis ? "  [CTRL/ALT+←→] Preset" : std::string();
    const std::string l2 = pick({opts + pre + "   " + ovl_short + "   " + keys, opts + "   " + ovl_short + "   " + keys, opts + "   " + keys,
                                 "[" + hotkey_text("HKeyVideo", "&") + "] Options  [f] " + std::string(VL.source_md ? "Viz. only" : "Video only") + pre +
                                     "   " + ovl_short + "   " + keys,
                                 "[" + hotkey_text("HKeyVideo", "&") + "] Options   " + ovl_short + "   " + keys,
                                 "[" + hotkey_text("HKeyVideo", "&") + "] Options   " + keys, keys},
                                W - 2);
    f << centred_bottom(settings_, W, l1, border_bottom) << "\n";
    const int w2 = display_width(l2);
    const int lp = std::max(0, (W - w2) / 2);
    std::string out = clamp_output_rows(f.str(), term_rows_); // (the clamp would cut a row after the box: row 2 is added behind it)
    if (term_rows_ > H) out += std::string(static_cast<size_t>(lp), ' ') + legend + l2 + R; // (no line break: the terminal must not scroll)
    return out;
}

} // namespace mousiki
