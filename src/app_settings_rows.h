#pragma once
// App::SettingsRowDef: one row of the GENERAL / ANIMA/VIZ tabs that follows a common pattern (a switch, a pick from a list of words,
// a percentage, a vividness). The table itself is in app_settings_rows.cpp, which also says what each field means; the test
// tests/test_settings_screen.cpp reads it too.
#include <string>
#include <vector>

#include "app.h"

namespace mousiki {

struct App::SettingsRowDef {
    enum Kind { kFlag, kChoice, kPercent, kVivid };
    int id = -1;
    const char* key = nullptr;            // the key of config.txt the value is saved under (a test checks that the row changes that line)
    Kind kind = kFlag;
    bool& (*flag)(Settings&) = nullptr;   // kFlag
    int& (*num)(Settings&) = nullptr;     // kChoice, kPercent, kVivid
    std::vector<const char*> names;       // kChoice: the word of each stored value 0, 1, 2 ...
    std::vector<int> order;               // kChoice: the stored values in the order the row offers them (empty: 0, 1, 2 ...)
    int shown_else = -1;                  // kChoice: the word shown for a stored value outside the list (-1: the nearest end of it)
    int unknown = -1;                     // kChoice: what a word that is not in the list stores (-1: the value stays)
    int hi = 100;                         // kPercent: the highest percentage
    void (*after)(App& a, bool on) = nullptr;                              // what a change sets in motion (on: a switch's new state)
    void (*status)(App& a, int id, const std::string& note) = nullptr;     // the status line after cycling (nullptr: "TOGGLED -> value")
};

}  // namespace mousiki
