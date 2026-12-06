// The extra windows without a title bar (src/scope_sdl.h, sdl::Chrome): the edges of the picture are the window's edges, so a window
// without a border can still be resized (ExtraWindowBar=auto / never).
#include "scope_sdl.h"
#include "test_framework.h"

namespace mousiki {

TEST(window_chrome_edges_resize_a_window_without_a_bar) {
    using sdl::Chrome;
    const int w = 400, h = 300;
    CHECK_EQ(Chrome::edge_at(200, 150, w, h, true), sdl::kHitNormal);       // the middle: a click (and a drag moves the window)
    CHECK_EQ(Chrome::edge_at(2, 150, w, h, true), sdl::kHitResizeLeft);
    CHECK_EQ(Chrome::edge_at(w - 3, 150, w, h, true), sdl::kHitResizeRight);
    CHECK_EQ(Chrome::edge_at(200, h - 1, w, h, true), sdl::kHitResizeBottom);
    CHECK_EQ(Chrome::edge_at(200, 0, w, h, true), sdl::kHitResizeTop);
    CHECK_EQ(Chrome::edge_at(1, 1, w, h, true), sdl::kHitResizeTopLeft);
    CHECK_EQ(Chrome::edge_at(w - 1, 0, w, h, true), sdl::kHitResizeTopRight);
    CHECK_EQ(Chrome::edge_at(10, h - 2, w, h, true), sdl::kHitResizeBottomLeft);   // a corner reaches a little further along the edge
    CHECK_EQ(Chrome::edge_at(w - 2, h - 12, w, h, true), sdl::kHitResizeBottomRight);
    CHECK_EQ(Chrome::edge_at(Chrome::kEdge, 150, w, h, true), sdl::kHitNormal);   // just inside the edge
}

TEST(window_chrome_auto_bar_keeps_the_top_edge_for_the_bar) {
    using sdl::Chrome;
    const int w = 400, h = 300;
    CHECK_EQ(Chrome::edge_at(200, 0, w, h, false), sdl::kHitNormal);    // (the mouse there brings the bar back)
    CHECK_EQ(Chrome::edge_at(1, 1, w, h, false), sdl::kHitResizeLeft);
    CHECK_EQ(Chrome::edge_at(w - 1, 2, w, h, false), sdl::kHitResizeRight);
    CHECK_EQ(Chrome::edge_at(1, h - 1, w, h, false), sdl::kHitResizeBottomLeft);
}

TEST(window_chrome_with_the_bar_leaves_resizing_to_the_system) {
    sdl::Chrome c;   // (mode always: shown, no hit test set; the callback answers "normal" without an Api)
    sdl::Point p{0, 0};
    CHECK_EQ(sdl::Chrome::hit_test(nullptr, &p, &c), sdl::kHitNormal);
    CHECK_EQ(sdl::Chrome::hit_test(nullptr, &p, nullptr), sdl::kHitNormal);
}

} // namespace mousiki
