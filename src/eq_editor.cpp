// The equaliser overlay's preset rules (eq_editor.h).
#include "eq_editor.h"

#include <algorithm>
#include <cmath>

#include "settings.h"

namespace mousiki {

int EqEditor::preset_count(const Settings& s) { return static_cast<int>(kEqPresets.size() + s.eq_custom_presets.size()); }

const EqGains& EqEditor::preset_gains(const Settings& s, int index) {
    const int builtin = static_cast<int>(kEqPresets.size());
    if (index < builtin) return kEqPresets[std::clamp(index, 0, builtin - 1)].gains;
    const int c = std::clamp(index - builtin, 0, static_cast<int>(s.eq_custom_presets.size()) - 1);
    return s.eq_custom_presets[c].gains;
}

std::string EqEditor::preset_name(const Settings& s, int index) {
    const int builtin = static_cast<int>(kEqPresets.size());
    if (index < builtin) return kEqPresets[std::clamp(index, 0, builtin - 1)].name;
    const int c = index - builtin;
    if (c < static_cast<int>(s.eq_custom_presets.size())) return s.eq_custom_presets[c].name;
    return "Custom";
}

int EqEditor::current_preset(const Settings& s) const {
    const int n = preset_count(s);
    const EqGains& g = s.eq_gains;
    if (last_preset >= 0 && last_preset < n && eq_gains_equal(preset_gains(s, last_preset), g)) return last_preset;
    for (int i = 0; i < n; ++i) {
        if (eq_gains_equal(preset_gains(s, i), g)) return i;
    }
    return -1;
}

void EqEditor::open(const Settings& s) {
    const int m = current_preset(s);
    if (m >= 0) last_preset = m;
    naming = false;
    name_buf.clear();
    status.clear();
    delete_armed = false;
}

void EqEditor::set_gain(Settings& s, int b, float db) {
    b = std::clamp(b, 0, kEqBands - 1);
    s.eq_gains[b] = std::clamp(std::round(db), kEqMinDb, kEqMaxDb);
    s.eq_enabled = true;
}

void EqEditor::select_preset(Settings& s, int dir) {
    const int n = preset_count(s);
    const int cur = current_preset(s);
    const int base = cur >= 0 ? cur : std::clamp(last_preset, 0, n - 1);
    const int next = ((base + dir) % n + n) % n;
    s.eq_gains = preset_gains(s, next);
    s.eq_enabled = true;
    last_preset = next;
}

void EqEditor::begin_naming(const Settings& s) {
    name_buf.clear();
    const int builtin = static_cast<int>(kEqPresets.size());
    if (current_preset(s) < 0 && last_preset >= builtin && last_preset < preset_count(s)) name_buf = preset_name(s, last_preset);
    naming = true;
}

bool EqEditor::commit_name(Settings& s) {
    std::string name;
    for (char c : name_buf) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (u < 32 || u == 127) continue;                   // control characters
        name.push_back((c == '=' || c == '{' || c == '}') ? '-' : c); // would confuse the config parser
    }
    while (!name.empty() && name.front() == ' ') name.erase(name.begin());
    while (!name.empty() && name.back() == ' ') name.pop_back();

    if (name.empty()) {
        status = "Nothing saved: the name is empty";
        naming = false;
        name_buf.clear();
        return false;
    }
    if (eq_name_reserved(name)) {
        status = "\"" + name + "\" is a built-in name, pick another";
        naming = false;
        name_buf.clear();
        return false;
    }
    const int builtin = static_cast<int>(kEqPresets.size());
    int existing = -1;
    for (size_t i = 0; i < s.eq_custom_presets.size(); ++i) {
        if (eq_name_equal(s.eq_custom_presets[i].name, name)) {
            existing = static_cast<int>(i);
            break;
        }
    }
    if (existing >= 0) {
        s.eq_custom_presets[existing].name = name;
        s.eq_custom_presets[existing].gains = s.eq_gains;
        last_preset = builtin + existing;
        status = "Updated \"" + name + "\"";
    } else if (s.eq_custom_presets.size() >= kEqMaxCustomPresets) {
        status = "Limit of " + std::to_string(kEqMaxCustomPresets) + " custom presets reached";
        naming = false;
        name_buf.clear();
        return false;
    } else {
        EqCustomPreset cp;
        cp.name = name;
        cp.gains = s.eq_gains;
        s.eq_custom_presets.push_back(std::move(cp));
        last_preset = builtin + static_cast<int>(s.eq_custom_presets.size()) - 1;
        status = "Saved \"" + name + "\"";
    }
    naming = false;
    name_buf.clear();
    return true;
}

bool EqEditor::delete_custom(Settings& s, bool confirmed) {
    const int builtin = static_cast<int>(kEqPresets.size());
    const int cur = current_preset(s);
    if (cur < builtin) {
        status = cur < 0 ? "Select a custom preset to delete it" : "Built-in presets cannot be deleted";
        return false;
    }
    const std::string name = preset_name(s, cur);
    if (!confirmed) {
        delete_armed = true;
        status = "Press DEL / X again to delete \"" + name + "\"";
        return false;
    }
    s.eq_custom_presets.erase(s.eq_custom_presets.begin() + (cur - builtin));
    last_preset = cur - 1;
    status = "Deleted \"" + name + "\"";
    return true;
}

}  // namespace mousiki
