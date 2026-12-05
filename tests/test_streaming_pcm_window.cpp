// The Track Buffer decides both the limit above which a track is not held whole and the length of the window (StreamingPcm::reserve_for_seconds).
#include "test_framework.h"
#include "streaming_pcm.h"

using namespace mousiki;

namespace {
constexpr double kMB = 1024.0 * 1024.0;
}

TEST(streaming_pcm_window_is_as_long_as_the_buffer_holds) {
    {   // 24 MB of CD-quality stereo (353 kB a second): a window of about 71 s; a 5-minute track does not fit whole
        StreamingPcm p;
        p.reserve_for_seconds(300.0, 44100, 2, 24 * kMB);
        CHECK(p.windowed);
        const double secs = static_cast<double>(p.ring_frames) / 44100.0;
        CHECK(secs > 70.0 && secs < 72.0);
    }
    {   // the old limit: the window is the longest, 2 minutes
        StreamingPcm p;
        p.reserve_for_seconds(600.0, 44100, 2, 64 * kMB);
        CHECK(p.windowed);
        CHECK_EQ(p.ring_frames, static_cast<size_t>(120.0 * 44100));
    }
    {   // 8 MB: about 24 s
        StreamingPcm p;
        p.reserve_for_seconds(300.0, 44100, 2, 8 * kMB);
        CHECK(p.windowed);
        const double secs = static_cast<double>(p.ring_frames) / 44100.0;
        CHECK(secs > 23.0 && secs < 25.0);
    }
    {   // a high sample rate does not make the window shorter than 20 s
        StreamingPcm p;
        p.reserve_for_seconds(300.0, 192000, 2, 8 * kMB);
        CHECK(p.windowed);
        CHECK_EQ(p.ring_frames, static_cast<size_t>(20.0 * 192000));
    }
    {   // a short track is held whole whatever the window
        StreamingPcm p;
        p.reserve_for_seconds(60.0, 44100, 2, 24 * kMB);
        CHECK(!p.windowed);
    }
    {   // a file of unknown length is always windowed
        StreamingPcm p;
        p.reserve_for_seconds(30.0, 44100, 2, 64 * kMB, true);
        CHECK(p.windowed);
    }
}
