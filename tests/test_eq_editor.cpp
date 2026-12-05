// The equaliser overlay's preset rules (eq_editor.h).
#include "eq_editor.h"
#include "settings.h"
#include "test_framework.h"

using namespace mousiki;

TEST(eq_editor_cycles_presets_and_turns_the_eq_on) {
    Settings s;
    s.eq_enabled = false;
    EqEditor e;
    const int n = EqEditor::preset_count(s);
    CHECK_EQ(n, static_cast<int>(kEqPresets.size()));
    e.open(s);
    const int start = e.current_preset(s);
    CHECK(start >= 0);   // the default curve is one of the presets (Flat)
    e.select_preset(s, +1);
    CHECK(s.eq_enabled);
    CHECK_EQ(e.current_preset(s), (start + 1) % n);
    for (int i = 0; i < n - 1; ++i) e.select_preset(s, +1);
    CHECK_EQ(e.current_preset(s), start);   // all the way round
    e.select_preset(s, -1);
    CHECK_EQ(e.current_preset(s), (start + n - 1) % n);
    // a band moved: the curve is Custom, the gain snaps to whole dB inside +/-12
    EqEditor::set_gain(s, 3, 30.4f);
    CHECK_NEAR(s.eq_gains[3], kEqMaxDb, 1e-6);
    EqEditor::set_gain(s, 99, -2.6f);   // (the band is clamped too)
    CHECK_NEAR(s.eq_gains[kEqBands - 1], -3.0, 1e-6);
    CHECK_EQ(e.current_preset(s), -1);
    CHECK_EQ(EqEditor::preset_name(s, n + 5), std::string("Custom"));
}

TEST(eq_editor_saves_renames_and_deletes_custom_presets) {
    Settings s;
    EqEditor e;
    EqEditor::set_gain(s, 0, 5.0f);
    e.name_buf = "  My=Curve\x01 ";
    CHECK(e.commit_name(s));
    CHECK_EQ(s.eq_custom_presets.size(), size_t(1));
    CHECK_EQ(s.eq_custom_presets[0].name, std::string("My-Curve"));   // trimmed, '=' made harmless, control characters gone
    CHECK_EQ(e.status, std::string("Saved \"My-Curve\""));
    const int mine = static_cast<int>(kEqPresets.size());
    CHECK_EQ(e.current_preset(s), mine);
    // the sliders move away from it: S starts with its name, ENTER alone updates it
    EqEditor::set_gain(s, 1, 4.0f);
    e.begin_naming(s);
    CHECK(e.naming);
    CHECK_EQ(e.name_buf, std::string("My-Curve"));
    CHECK(e.commit_name(s));
    CHECK_EQ(e.status, std::string("Updated \"My-Curve\""));
    CHECK_EQ(s.eq_custom_presets.size(), size_t(1));
    // names that are refused
    e.name_buf = "custom";
    CHECK(!e.commit_name(s));
    CHECK_EQ(e.status, std::string("\"custom\" is a built-in name, pick another"));
    e.name_buf = "   ";
    CHECK(!e.commit_name(s));
    CHECK_EQ(e.status, std::string("Nothing saved: the name is empty"));
    // delete: asks first, then deletes; built-in presets cannot be deleted
    CHECK(!e.delete_custom(s, false));
    CHECK(e.delete_armed);
    CHECK(e.delete_custom(s, true));
    CHECK(s.eq_custom_presets.empty());
    CHECK_EQ(e.status, std::string("Deleted \"My-Curve\""));
    e.select_preset(s, +1);
    CHECK(!e.delete_custom(s, true));
    CHECK_EQ(e.status, std::string("Built-in presets cannot be deleted"));
}

TEST(eq_editor_keeps_at_most_the_limit_of_custom_presets) {
    Settings s;
    EqEditor e;
    for (size_t i = 0; i < kEqMaxCustomPresets; ++i) {
        EqEditor::set_gain(s, 0, static_cast<float>(i % 12));
        e.name_buf = "P" + std::to_string(i);
        CHECK(e.commit_name(s));
    }
    e.name_buf = "one too many";
    CHECK(!e.commit_name(s));
    CHECK_EQ(e.status, "Limit of " + std::to_string(kEqMaxCustomPresets) + " custom presets reached");
}
