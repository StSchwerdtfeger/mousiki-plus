// listen_: the data of LISTEN (src/app_listen.cpp), in its own header so that a change here only rebuilds the files that use it (see app.h).
#pragma once
#include "app.h"

#include <chrono>

namespace mousiki {

struct App::ListenState {
    int sel = 0;                        // the row of the list
    std::vector<CaptureSource> list;    // read when the overlay opens ([r] reads it again)
    std::string note, error;            // lines under the list
    MicCapture capture;
    VideoPlayer window;                  // the picture of the window that is listened to
    unsigned long long window_id = 0;    // its handle (0: the source has no picture)
    std::chrono::steady_clock::time_point began{}, sized{}, drawn{}; // listening to it started / its size was last read / its picture was last drawn
    std::string source;                 // the name of the source in use
    int rate = 48000;
    bool resume = false;                // a track was playing: it goes on when LISTEN ends
    std::chrono::steady_clock::time_point fed{}; // when the pictures got their last sound
    std::vector<float> lr, mono;
};

} // namespace mousiki
