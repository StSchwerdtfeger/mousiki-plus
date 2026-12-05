// The equaliser overlay's preset rules (SHIFT+E, Mode::Equalizer), without the rest of the player: the presets as one list
// (the built-in ones of equalizer.h, then the user's own in Settings.eq_custom_presets, in the order saved), which preset the
// sliders equal, stepping through them, saving the curve under a name and deleting one of the user's own. It works on the
// Settings it is handed (eq_enabled, eq_gains, eq_custom_presets); App sends the result to the player (eq_apply()) and writes
// config.txt where a function says so. The overlay is drawn and its keys are read by App (app_eq.cpp, app_keys_modes.cpp).
// (tests: tests/test_eq_editor.cpp)
#pragma once
#include <string>

#include "equalizer.h"

namespace mousiki {

struct Settings;

class EqEditor {
public:
    int band = 0;                  // selected band 0..kEqBands-1
    int last_preset = 0;           // the preset the cycle continues from while the gains equal none (index as in preset_name())
    bool naming = false;           // the "Save as:" prompt is open
    std::string name_buf;          // its text (App's edit caret belongs to it while open)
    std::string status;            // one-line feedback under the sliders, cleared by the next key
    bool delete_armed = false;     // DEL / X pressed once on a custom preset: the next press deletes it

    // The presets as one list: 0 .. kEqPresets.size()-1 are the built-in ones, then the custom ones in the order saved.
    static int preset_count(const Settings& s);
    static const EqGains& preset_gains(const Settings& s, int index);
    static std::string preset_name(const Settings& s, int index);   // "Custom" past the end
    // The preset the sliders equal, or -1 (Custom). The one the cycle last stopped on wins a tie, so a custom preset saved with
    // the same curve as a built-in one keeps showing under its own name.
    int current_preset(const Settings& s) const;

    void open(const Settings& s);                     // the overlay opens: no prompt, no message
    // Changing a band while the EQ is off switches it on: what you adjust is what you hear. Snaps to whole dB.
    static void set_gain(Settings& s, int band, float db);
    void select_preset(Settings& s, int dir);         // dir +1 next, -1 previous (turns the EQ on)
    // S: the prompt opens; after the sliders were moved away from a custom preset it starts with that preset's name (ENTER alone
    // updates it), otherwise empty.
    void begin_naming(const Settings& s);
    // ENTER in the prompt: stores the curve under the typed name (a custom preset of that name, any capitalisation, is replaced;
    // built-in names and "Custom" are refused). True when the presets changed (App writes config.txt at once).
    bool commit_name(Settings& s);
    // DEL / X: the first press only asks, the second (no other key between) deletes the custom preset the sliders equal; built-in
    // presets cannot be deleted. True when one was deleted (App writes config.txt).
    bool delete_custom(Settings& s, bool confirmed);
};

}  // namespace mousiki
