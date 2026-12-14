// "Really quit Mousiki?" (Mode::QuitConfirm): the question after the quit key. It also says when a playlist export copy or a metadata fetch is still
// going on, and that both are picked up again at the next start (app_exportjob.cpp, App::meta_resume_fetch()).
#include "app.h"
#include "app_internal.h"
#include "meta_state.h"
#include "overlay_common.h"
#include "text_edit.h"
#include "utf8_util.h"

namespace mousiki {

void App::quit_confirm_open() {
    quit_choice_ = 1;   // No: a stray key never ends the program
    mode_ = Mode::QuitConfirm;
}

// The answer is Yes: the audio book asks about its bookmark first; everything else ends here.
void App::quit_confirmed() {
    mode_ = Mode::Browse;
    if (audiobook_ && book_ask_due()) book_ask_then("Quitting Mousiki", [this]() { quit_ = true; });
    else quit_ = true;
}

// Left = Yes, Right = No, TAB switches, ENTER takes the highlighted one, y / n answer, and the quit key again means Yes. ESC and any other key: No.
void App::handle_quit_confirm_key(int key) {
    const bool arrow = last_key_was_arrow();
    if (arrow && (key == 'C' || key == 'D')) {
        quit_choice_ = (key == 'D') ? 0 : 1;
        return;
    }
    if (!arrow && key == 9) {
        quit_choice_ ^= 1;
        return;
    }
    if (!arrow && (key == 'y' || key == 'Y')) {
        quit_confirmed();
        return;
    }
    if (!arrow && (key == '\r' || key == '\n')) {
        if (quit_choice_ == 0) quit_confirmed();
        else mode_ = Mode::Browse;
        return;
    }
    if (!arrow) {
        auto qk = settings_.hotkeys.find("HKeyQuit");
        if (qk != settings_.hotkeys.end() && hotkey_string_to_key(qk->second) == key) {   // "q" twice
            quit_confirmed();
            return;
        }
    }
    mode_ = Mode::Browse;   // n / N / ESC / anything else: stay
    status_line_.clear();
}

std::vector<std::string> App::build_quit_panel() const {
    const int W = kQuitPanelWidth;
    const int inner = W - 4;
    const std::string border = ansi_for(settings_.border_color, false);
    const std::string border_bottom = ansi_for(settings_.border_color_bottom, false);
    const std::string R = "\x1b[0m", HI = "\x1b[7m";
    const std::string bar = border + settings_.box_vertical + R;
    auto centred = [&](const std::string& plain_in) {
        const std::string plain = truncate_str(plain_in, inner);
        const int fill = std::max(0, inner - display_width(plain));
        const int left = fill / 2;
        return bar + " " + std::string(static_cast<size_t>(left), ' ') + plain + std::string(static_cast<size_t>(fill - left), ' ') + " " + bar;
    };

    // What is still going on (a fixed number of text rows, so the panel keeps its size when a job ends while it is open).
    std::string copy = export_job_note(), fetch;
    if (meta_ && meta_->fetch_running.load()) {
        std::lock_guard<std::mutex> lk(meta_->fetch_mutex);
        fetch = meta_->fetch_progress;
    }
    const bool fetching = meta_ && meta_->fetch_running.load();
    std::string l1, l2, l3;
    if (!copy.empty() || fetching) {
        if (!copy.empty()) l1 = "A playlist export is still copying (" + copy + ").";
        if (fetching) (l1.empty() ? l1 : l2) = "A meta data fetch is still running" + (fetch.empty() ? std::string() : " (" + fetch + ")") + ".";
        l3 = (!copy.empty() && fetching) ? "Both are picked up again the next time Mousiki starts." : "It is picked up again the next time Mousiki starts.";
    }

    const std::string yes = "  Yes  ", no = "  No  ", gap = "    ";
    const int btn_w = display_width(yes) + display_width(gap) + display_width(no);
    const int fill = std::max(0, inner - btn_w);
    const int left = fill / 2;
    const std::string buttons = bar + " " + std::string(static_cast<size_t>(left), ' ') + (quit_choice_ == 0 ? HI + yes + R : yes) + gap +
        (quit_choice_ == 1 ? HI + no + R : no) + std::string(static_cast<size_t>(fill - left), ' ') + " " + bar;

    std::vector<std::string> lines;
    lines.push_back(box_top("Quit", W, border));
    lines.push_back(centred(""));
    lines.push_back(centred("Really want to quit Mousiki?"));
    lines.push_back(centred(l1));
    lines.push_back(centred(l2));
    lines.push_back(centred(l3));
    lines.push_back(centred(""));
    lines.push_back(buttons);
    lines.push_back(centred(""));
    lines.push_back(box_bottom(W, "[y / n]  [ENTER] confirm", border_bottom));
    return lines;
}

}  // namespace mousiki
