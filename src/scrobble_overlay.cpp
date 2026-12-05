// The SCROBBLING overlay (scrobble_overlay.h).
#include "scrobble_overlay.h"

#include <algorithm>

#include "qr_code.h"
#include "string_util.h"
#include "terminal_ui.h"

namespace mousiki::scrobble_ui {

namespace {

constexpr const char* kR = "\x1b[0m";
constexpr const char* kWarn = "\x1b[38;5;203m";
constexpr size_t kTokenMax = 128;

int vis(const std::string& s) {
    std::string plain;
    for (size_t k = 0; k < s.size(); ++k) {
        if (s[k] == '\x1b' && k + 1 < s.size() && s[k + 1] == '[') {
            k += 2;
            while (k < s.size() && !(s[k] >= 0x40 && s[k] <= 0x7e)) ++k;
            continue;
        }
        plain += s[k];
    }
    return display_width(plain);
}
std::string blanks(int n) { return std::string(static_cast<size_t>(std::max(0, n)), ' '); }
std::string rep(const std::string& g, int n) {
    std::string o;
    for (int i = 0; i < n; ++i) o += g;
    return o;
}
std::string on_off(bool on) { return on ? "< ON >" : "< OFF >"; }
// what is being typed, as it is shown: dots, the last four characters of a token / key in clear (to check the end of a paste)
std::string shown_buffer(const State& st) {
    const std::string& b = st.buffer;
    const size_t clear = b.size() > 8 ? 4 : 0;
    std::string o;
    for (size_t i = 0; i + clear < b.size(); ++i) o += "\xE2\x80\xA2";
    return o + b.substr(b.size() - clear);
}
bool printable_ascii(int k) { return k > 0x20 && k < 0x7f; }

}  // namespace

std::string row_value(const scrobble::View& v, int which) {
    if (which == 0) {
        if (v.lf_stage == 1) return "connecting ...  [ENTER] settings";
        if (v.lf_stage == 2) return "waiting for the approval in the browser  [ENTER]";
        if (v.lf_connected && v.lf_key_refused) return "API key refused  [ENTER] settings";
        if (v.lf_connected)
            return std::string(v.lf_enabled ? "on" : "off") + " (" + (v.lf_user.empty() ? std::string("connected") : v.lf_user) + ")  [ENTER] settings";
        if (v.lf_lost) return "access revoked: connect again  [ENTER]";
        return "not connected  [ENTER] connect";
    }
    if (v.lb_checking) return "checking the token ...  [ENTER] settings";
    if (v.lb_connected)
        return std::string(v.lb_enabled ? "on" : "off") + " (" + (v.lb_user.empty() ? std::string("connected") : v.lb_user) + ")  [ENTER] settings";
    if (v.lb_lost) return "token refused: connect again  [ENTER]";
    return "not connected  [ENTER] connect";
}

std::vector<std::string> build(const State& st, const scrobble::View& v, const remote_ui::Style& s, int max_w, int max_h, int& width) {
    // the approval page as a QR code (to approve on the phone when no browser opened here), when there is room for it
    std::vector<std::string> qr;
    if (v.lf_stage == 2 && !v.lf_auth_url.empty()) qr = qr::render_half_blocks(qr::encode(v.lf_auth_url), 2);
    const int qr_w = qr.empty() ? 0 : vis(qr[0]);
    int inner = std::min(std::max(40, max_w - 4), 76);
    if (!qr.empty() && (qr_w + 4 > inner || static_cast<int>(qr.size()) + 24 > max_h)) qr.clear();
    width = inner + 4;

    std::vector<std::string> out;
    auto line = [&](const std::string& content) {
        out.push_back("\x01" + s.v + kR + " " + content + kR + blanks(inner - vis(content)) + " " + "\x01" + s.v + kR);
    };
    auto wrap = [&](const std::string& style, const std::string& text) {   // a long text over several lines
        std::string rest = text;
        while (!rest.empty()) {
            size_t take = rest.size();
            if (display_width(rest) > inner) {
                take = 0;
                size_t last_space = std::string::npos;
                for (size_t i = 0; i < rest.size(); ++i) {
                    if (display_width(rest.substr(0, i + 1)) > inner) break;
                    take = i + 1;
                    if (rest[i] == ' ') last_space = i;
                }
                if (last_space != std::string::npos && last_space > 0) take = last_space + 1;
                if (take == 0) take = 1;
            }
            line(style + rest.substr(0, take) + kR);
            rest.erase(0, take);
        }
    };
    {
        const std::string title = " SCROBBLING ";
        out.push_back("\x01" + s.ul + s.h + kR + s.header + title + kR + "\x01" + rep(s.h, inner + 1 - vis(title)) + s.ur + kR);
    }
    line("");
    auto row = [&](int r, const std::string& label, const std::string& value, const std::string& tail) {
        std::string val;
        if (st.editing && st.row == r) val = s.change + " " + shown_buffer(st) + "_ " + kR;
        else val = (st.row == r ? s.cursor : s.value) + " " + value + " " + kR;
        std::string l = s.header + pad_right(label, 16) + kR + ": " + val;
        const int room = inner - vis(l) - 2;
        if (!tail.empty() && room > 8) l += "  " + s.legend + truncate_str(tail, room) + kR;
        line(l);
    };
    // Last.fm
    {
        std::string val, tail;
        if (v.lf_stage == 1) val = "connecting ...";
        else if (v.lf_stage == 2) {
            val = "waiting for your approval";
            tail = "[ENTER] opens the page again  [DEL] cancel";
        } else if (v.lf_connected && v.lf_key_refused) {
            val = "the API key was refused";
            tail = "change LAST.FM API KEY; [DEL] disconnect";
        } else if (v.lf_connected) {
            val = "connected" + (v.lf_user.empty() ? std::string() : " as " + v.lf_user);
            tail = "[DEL] disconnect";
        } else {
            val = v.lf_lost ? "access revoked" : "not connected";
            tail = "[ENTER] connect in the browser";
        }
        row(kRowLastfm, "LAST.FM", val, tail);
        row(kRowLastfmOn, "  Scrobble", on_off(v.lf_enabled), v.lf_pending ? std::to_string(v.lf_pending) + " waiting to be sent" : std::string());
    }
    // ListenBrainz
    {
        std::string val, tail;
        if (st.editing == 1) tail = "paste the token (CTRL+v), [ENTER]";
        else if (v.lb_checking) val = "checking the token ...";
        else if (v.lb_connected) {
            val = "connected" + (v.lb_user.empty() ? std::string() : " as " + v.lb_user);
            tail = "[DEL] disconnect";
        } else {
            val = v.lb_lost ? "token refused" : "not connected";
            tail = "[ENTER] paste your user token";
        }
        row(kRowLb, "LISTENBRAINZ", val, tail);
        row(kRowLbOn, "  Scrobble", on_off(v.lb_enabled), v.lb_pending ? std::to_string(v.lb_pending) + " waiting to be sent" : std::string());
    }
    row(kRowNowPlaying, "NOW PLAYING", on_off(v.now_playing), "tell both what plays right now");
    {
        std::string val, tail;
        if (st.editing == 2) tail = "the API key (32 characters), [ENTER]";
        else if (st.editing == 3) tail = "the shared secret (32 characters), [ENTER]";
        else if (v.lf_own_key) {
            val = "your own " + v.lf_key_masked;
            tail = "[ENTER] another  [DEL] delete";
        } else if (v.lf_has_key) {
            val = "built in";
            tail = "[ENTER] use your own instead";
        } else {
            val = "none";
            tail = "[ENTER] enter your own (needs Last.fm Pro)";
        }
        row(kRowApiKey, "LAST.FM API KEY", val, tail);
    }
    line("");
    // what happened last
    if (!v.lf_note.empty()) wrap(s.text, "Last.fm: " + v.lf_note);
    if (!v.lb_note.empty()) wrap(s.text, "ListenBrainz: " + v.lb_note);
    if (v.curl_missing) wrap(kWarn, "curl was not found: it sends the scrobbles (Windows 10+ and macOS have it; Linux: install curl).");
    if (!v.lf_note.empty() || !v.lb_note.empty() || v.curl_missing) line("");
    // the approval
    if (v.lf_stage == 2) {
        wrap(s.header, "Allow Mousiki on Last.fm");
        wrap(s.text, "The page opened in your browser: log in there (on last.fm, not here) and allow the access. This window notices it by itself.");
        if (!qr.empty()) {
            wrap(s.legend, "No browser here? Scan the code with the phone:");
            for (const auto& q : qr) line(q);
        } else {
            wrap(s.legend, "No browser here? Open this address anywhere:");
            wrap(s.text, v.lf_auth_url);
        }
        line("");
    } else {
        wrap(s.header, "How it works");
        wrap(s.text, "Last.fm: [ENTER] opens last.fm in your browser; you log in there and allow Mousiki. Mousiki never sees your password.");
        if (!v.lf_has_key)   // (no key built into this build: the user needs an API account of their own)
            wrap(s.legend,
                 "Last.fm also needs an API key of the program: none is built into this build. Creating your own API account "
                 "(last.fm/api/account/create) now needs a Last.fm Pro subscription; then enter it in LAST.FM API KEY.");
        wrap(s.text, "ListenBrainz: copy the user token from listenbrainz.org/settings and paste it here.");
        wrap(s.legend,
             "Sent once half a track (or 4 minutes) was heard: artist, title, album, length and when it played -- nothing else, only to the "
             "services you connected. Disconnecting deletes the key here; revoke it on the site too.");
        line("");
    }
    if (st.ask) {
        const char* q = st.ask == 1 ? "Disconnect Last.fm and delete its key here? [y] yes  [any other key] no"
            : st.ask == 2           ? "Disconnect ListenBrainz and delete the token here? [y] yes  [any other key] no"
                                    : "Delete your own API key (Last.fm is disconnected too)? [y] yes  [any other key] no";
        wrap(kWarn, q);
    } else line(st.status.empty() ? std::string() : "\x1b[38;5;246m" + truncate_str(st.status, inner) + kR);
    {
        const std::string legend =
            st.editing ? " [CTRL+v] Paste  [ENTER] Apply  [ESC] Cancel " : " [↑↓] Select  [ENTER/←→] Change  [DEL] Disconnect  [ESC] Back ";
        const std::string lg = truncate_str(legend, inner - 1);
        out.push_back("\x02" + s.ll + s.h + kR + s.legend + lg + kR + "\x02" + rep(s.h, inner + 1 - vis(lg)) + s.lr + kR);
    }
    if (static_cast<int>(out.size()) > max_h && max_h > 3) {   // a very small window: keep the top and the bottom line
        const std::string last = out.back();
        out.resize(static_cast<size_t>(max_h - 1));
        out.push_back(last);
    }
    const size_t n = out.size();
    for (size_t i = 0; i < n; ++i) {
        const float t = n > 1 ? static_cast<float>(i) / static_cast<float>(n - 1) : 0.0f;
        const std::string top = s.border_at ? s.border_at(t) : s.border;
        const std::string bottom = s.border_at ? s.border_at(t) : s.border_bottom;
        std::string& l = out[i];
        for (size_t at = l.find('\x01'); at != std::string::npos; at = l.find('\x01', at + top.size())) l.replace(at, 1, top);
        for (size_t at = l.find('\x02'); at != std::string::npos; at = l.find('\x02', at + bottom.size())) l.replace(at, 1, bottom);
    }
    return out;
}

void paste(State& st, const std::string& text) {
    if (!st.editing) return;
    const size_t max = st.editing == 1 ? kTokenMax : 32;
    for (char c : text) {
        if (st.buffer.size() >= max) break;
        // printable characters and blanks (a blank inside makes it no token: refused, not quietly taken out); quotes and line breaks out
        const unsigned char u = static_cast<unsigned char>(c);
        if ((printable_ascii(u) || u == ' ') && c != '"' && c != '\'') st.buffer += c;
    }
}

Action key(State& st, const scrobble::View& v, int k, bool arrow) {
    Action a;
    if (st.ask) {   // only y says yes
        const int what = st.ask;
        st.ask = 0;
        if (arrow || (k != 'y' && k != 'Y')) {
            st.status = "nothing changed";
            return a;
        }
        if (what == 3) a.kind = Action::ClearKey;
        else {
            a.kind = Action::Disconnect;
            a.which = what == 1 ? 0 : 1;
        }
        st.status.clear();
        return a;
    }
    if (st.editing) {
        if (!arrow && k == 27) {
            st.editing = 0;
            st.buffer.clear();
            st.key.clear();
            st.status = "nothing changed";
            return a;
        }
        if (!arrow && (k == 8 || k == 127)) {
            if (!st.buffer.empty()) st.buffer.pop_back();
            return a;
        }
        if (!arrow && (k == '\r' || k == '\n')) {
            const std::string typed = scrobble::token_trim(st.buffer);
            if (st.editing == 1) {
                if (!scrobble::token_ok(typed)) {
                    st.status = "a ListenBrainz token has letters, digits and dashes (listenbrainz.org/settings)";
                    return a;
                }
                a.kind = Action::LbConnect;
                a.text = typed;
            } else if (st.editing == 2) {
                if (!scrobble::api_key_ok(typed)) {
                    st.status = "an API key is 32 characters, 0-9 and a-f (last.fm/api/accounts)";
                    return a;
                }
                st.key = typed;
                st.buffer.clear();
                st.editing = 3;
                st.status = "now the shared secret of the same API account";
                return a;
            } else {
                if (!scrobble::api_key_ok(typed)) {
                    st.status = "the shared secret is 32 characters, 0-9 and a-f";
                    return a;
                }
                a.kind = Action::SetKey;
                a.text = st.key;
                a.text2 = typed;
            }
            std::fill(st.buffer.begin(), st.buffer.end(), '\0');
            std::fill(st.key.begin(), st.key.end(), '\0');
            st.buffer.clear();
            st.key.clear();
            st.editing = 0;
            st.status.clear();
            return a;
        }
        if (!arrow && (printable_ascii(k) || k == ' ')) paste(st, std::string(1, static_cast<char>(k)));
        return a;
    }
    if (!arrow && (k == 27 || k == 'q' || k == 'Q')) {
        a.kind = Action::Close;
        return a;
    }
    if (arrow && (k == 'A' || k == 'B')) {
        st.row = (st.row + (k == 'A' ? kRows - 1 : 1)) % kRows;
        st.status.clear();
        return a;
    }
    const bool enter = !arrow && (k == '\r' || k == '\n');
    const bool change = enter || (!arrow && k == ' ') || (arrow && (k == 'C' || k == 'D'));
    const bool del = !arrow && (k == kKeyDelete || k == 'd' || k == 'D');
    switch (st.row) {
        case kRowLastfm:
            if (del) {
                if (v.lf_stage != 0) a.kind = Action::LfCancel;
                else if (v.lf_connected) st.ask = 1;
                else st.status = "not connected";
                return a;
            }
            if (!enter) return a;
            if (v.lf_stage == 2) a.kind = Action::LfOpenPage;
            else if (v.lf_stage == 1) st.status = "asking Last.fm ...";
            else if (v.lf_connected) st.status = "connected; [DEL] disconnects";
            else a.kind = Action::LfConnect;
            return a;
        case kRowLb:
            if (del) {
                if (v.lb_connected) st.ask = 2;
                else st.status = "not connected";
                return a;
            }
            if (!enter) return a;
            if (v.lb_connected) st.status = "connected; [DEL] disconnects";
            else {
                st.editing = 1;
                st.buffer.clear();
                st.status = "your token: listenbrainz.org/settings (\"User token\")";
            }
            return a;
        case kRowLastfmOn:
        case kRowLbOn:
            if (!change) return a;
            a.kind = Action::SetEnabled;
            a.which = st.row == kRowLastfmOn ? 0 : 1;
            a.on = !(a.which == 0 ? v.lf_enabled : v.lb_enabled);
            st.status = std::string(a.which == 0 ? "Last.fm" : "ListenBrainz") + (a.on ? ": scrobbling on" : ": scrobbling off (nothing is sent)");
            return a;
        case kRowNowPlaying:
            if (!change) return a;
            a.kind = Action::SetNowPlaying;
            a.on = !v.now_playing;
            st.status = a.on ? "now playing: on" : "now playing: off";
            return a;
        case kRowApiKey:
            if (del) {
                if (v.lf_own_key) st.ask = 3;
                else st.status = "no own API key to delete";
                return a;
            }
            if (!enter) return a;
            st.editing = 2;
            st.buffer.clear();
            st.key.clear();
            st.status = "the API key of your Last.fm API account (last.fm/api/account/create, needs Last.fm Pro)";
            return a;
        default: return a;
    }
}

}  // namespace mousiki::scrobble_ui
