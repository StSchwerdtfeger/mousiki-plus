#pragma once
// Music player <-> radio mode. Both modes live in ONE program, switched with SHIFT and + (the '*' character, a fixed
// key in both modes): a mode ends by returning kExitSwitchMode from its run function and main() starts the other one.
// The radio is destroyed completely on every switch (audio device, threads, caches, terminal state). The player is
// only SUSPENDED while the radio runs (playback paused, its App object kept alive by main()), so coming back to it is
// instant; it really ends when the program quits.
constexpr int kExitSwitchMode = 77;       // ... to the next mode
constexpr int kExitSwitchModeBack = 78;   // ... to the previous one
inline bool is_mode_switch(int rc) { return rc == kExitSwitchMode || rc == kExitSwitchModeBack; }
inline int mode_switch_dir(int rc) { return rc == kExitSwitchModeBack ? -1 : 1; }   // +1 forward, -1 back
inline int mode_switch_exit(int dir) { return dir < 0 ? kExitSwitchModeBack : kExitSwitchMode; }

// There are three modes: the music player (0), the radio (1) and the audio book player (2) -- the player and the audio book
// player are two instances of the same engine (class App). SHIFT and + ('*') goes to the next mode that is switched on
// (Settings -> GENERAL -> MODES: Mode Order), SHIFT and - ('_') to the previous one. A mode says which way with the code it returns
// (kExitSwitchMode / kExitSwitchModeBack); main() picks the next mode with it.
// The keys of the switch, read from config.txt when a mode starts (HKeyModeNext / HKeyModePrev, Settings -> REFERENCE; 0 = none):
// the radio keeps them in its settings model (the player reads its own hotkeys).
struct ModeKeys {
    int next = '*';
    int prev = '_';
};

// The radio mode (src_radio/radio_main.cpp). Returns 0 on a normal quit, kExitSwitchMode / kExitSwitchModeBack for the mode switch.
int radio_main(int argc, char** argv);
