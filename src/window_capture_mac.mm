// window_capture.h: the macOS part. The list comes from CoreGraphics, the pictures from ScreenCaptureKit (macOS 12.3 or newer), which
// gives a window's own content even when other windows cover it. Both need the Screen Recording permission of the terminal.
#import <CoreGraphics/CoreGraphics.h>
#import <CoreMedia/CoreMedia.h>
#import <CoreVideo/CoreVideo.h>
#import <Foundation/Foundation.h>
#import <ScreenCaptureKit/ScreenCaptureKit.h>

#include <mach-o/dyld.h>
#include <signal.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <vector>

#include "window_capture.h"

API_AVAILABLE(macos(12.3))
@interface MousikiWindowOutput : NSObject <SCStreamOutput, SCStreamDelegate> {
  @public
    int width;
    int height;
    std::vector<uint8_t> rgb;
    dispatch_semaphore_t ended;
}
@end

@implementation MousikiWindowOutput
- (void)stream:(SCStream*)stream didOutputSampleBuffer:(CMSampleBufferRef)sample ofType:(SCStreamOutputType)type {
    if (type != SCStreamOutputTypeScreen || !CMSampleBufferIsValid(sample)) return;
    CVImageBufferRef image = CMSampleBufferGetImageBuffer(sample);
    if (!image) return; // (nothing changed)
    CVPixelBufferLockBaseAddress(image, kCVPixelBufferLock_ReadOnly);
    const uint8_t* base = static_cast<const uint8_t*>(CVPixelBufferGetBaseAddress(image));
    const size_t stride = CVPixelBufferGetBytesPerRow(image);
    const size_t have_w = CVPixelBufferGetWidth(image), have_h = CVPixelBufferGetHeight(image);
    rgb.assign(static_cast<size_t>(width) * static_cast<size_t>(height) * 3, 0);
    for (size_t y = 0; base && y < static_cast<size_t>(height) && y < have_h; ++y) {
        const uint8_t* in = base + y * stride;
        uint8_t* out = rgb.data() + y * static_cast<size_t>(width) * 3;
        for (size_t x = 0; x < static_cast<size_t>(width) && x < have_w; ++x) {
            out[3 * x] = in[4 * x + 2]; // (BGRA in, RGB out)
            out[3 * x + 1] = in[4 * x + 1];
            out[3 * x + 2] = in[4 * x];
        }
    }
    CVPixelBufferUnlockBaseAddress(image, kCVPixelBufferLock_ReadOnly);
    size_t done = 0;
    while (done < rgb.size()) {
        const ssize_t n = write(STDOUT_FILENO, rgb.data() + done, rgb.size() - done);
        if (n <= 0) _exit(0); // (the reader is gone)
        done += static_cast<size_t>(n);
    }
}
- (void)stream:(SCStream*)stream didStopWithError:(NSError*)error {
    dispatch_semaphore_signal(ended);
}
@end

namespace mousiki {

namespace {
NSArray* window_list(CGWindowListOption option, CGWindowID id) { return (__bridge_transfer NSArray*)CGWindowListCopyWindowInfo(option, id); }

bool bounds_of(NSDictionary* info, int& w, int& h) {
    CGRect r = CGRectZero;
    NSDictionary* b = info[(__bridge NSString*)kCGWindowBounds];
    if (!b || !CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)b, &r)) return false;
    w = static_cast<int>(r.size.width);
    h = static_cast<int>(r.size.height);
    return w > 0 && h > 0;
}
} // namespace

void list_picture_windows(std::vector<CaptureSource>& out) {
    @autoreleasepool {
        if (!CGPreflightScreenCaptureAccess()) CGRequestScreenCaptureAccess(); // (macOS asks once; titles are empty without it)
        for (NSDictionary* info in window_list(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID)) {
            if ([info[(__bridge NSString*)kCGWindowLayer] intValue] != 0) continue; // (menu bar, dock, overlays)
            const pid_t pid = [info[(__bridge NSString*)kCGWindowOwnerPID] intValue];
            int w = 0, h = 0;
            if (pid == getpid() || !bounds_of(info, w, h) || w < 100 || h < 80) continue;
            NSString* owner = info[(__bridge NSString*)kCGWindowOwnerName];
            NSString* title = info[(__bridge NSString*)kCGWindowName];
            CaptureSource s;
            s.kind = CaptureSource::Kind::Window;
            s.pid = static_cast<unsigned long>(pid);
            s.window = [info[(__bridge NSString*)kCGWindowNumber] unsignedIntValue];
            s.name = owner ? owner.UTF8String : "window";
            if (title.length > 0) s.name += std::string(": ") + title.UTF8String;
            for (char& c : s.name)
                if (static_cast<unsigned char>(c) < 0x20 || c == 0x7F) c = ' ';
            out.push_back(s);
        }
    }
}

bool picture_window_size(unsigned long long window, int& w, int& h) {
    @autoreleasepool {
        NSArray* list = window_list(kCGWindowListOptionIncludingWindow, static_cast<CGWindowID>(window));
        return list.count > 0 && bounds_of(list[0], w, h);
    }
}

std::string mac_own_program() {
    char path[4096];
    uint32_t size = sizeof path;
    return _NSGetExecutablePath(path, &size) == 0 ? std::string(path) : std::string("mousiki");
}

int mac_window_capture_run(unsigned long long window, int w, int h, int fps) {
    signal(SIGPIPE, SIG_IGN);
    if (w < 2 || h < 2 || w > 4096 || h > 4096 || fps < 1 || fps > 120) return 2;
    if (@available(macOS 12.3, *)) {
        @autoreleasepool {
            CGMainDisplayID(); // (a program without windows of its own has to open the graphics connection first)
            __block SCShareableContent* content = nil;
            dispatch_semaphore_t got = dispatch_semaphore_create(0);
            [SCShareableContent getShareableContentWithCompletionHandler:^(SCShareableContent* c, NSError* error) {
              content = c;
              dispatch_semaphore_signal(got);
            }];
            if (dispatch_semaphore_wait(got, dispatch_time(DISPATCH_TIME_NOW, 10 * NSEC_PER_SEC)) != 0 || !content) {
                std::fprintf(stderr, "no access to the screen (System Settings -> Privacy & Security -> Screen Recording)\n");
                return 1;
            }
            SCWindow* target = nil;
            for (SCWindow* x in content.windows)
                if (x.windowID == static_cast<CGWindowID>(window)) target = x;
            if (!target) {
                std::fprintf(stderr, "that window is gone\n");
                return 1;
            }
            SCContentFilter* filter = [[SCContentFilter alloc] initWithDesktopIndependentWindow:target];
            SCStreamConfiguration* config = [[SCStreamConfiguration alloc] init];
            config.width = static_cast<size_t>(w);
            config.height = static_cast<size_t>(h);
            config.pixelFormat = kCVPixelFormatType_32BGRA;
            config.minimumFrameInterval = CMTimeMake(1, fps);
            config.showsCursor = NO;
            config.scalesToFit = YES;
            config.queueDepth = 3;
            MousikiWindowOutput* sink = [[MousikiWindowOutput alloc] init];
            sink->width = w;
            sink->height = h;
            sink->ended = dispatch_semaphore_create(0);
            SCStream* stream = [[SCStream alloc] initWithFilter:filter configuration:config delegate:sink];
            NSError* error = nil;
            if (![stream addStreamOutput:sink
                                    type:SCStreamOutputTypeScreen
                      sampleHandlerQueue:dispatch_queue_create("mousiki.window", DISPATCH_QUEUE_SERIAL)
                                   error:&error]) {
                std::fprintf(stderr, "the window cannot be read\n");
                return 1;
            }
            [stream startCaptureWithCompletionHandler:^(NSError* failed) {
              if (failed) dispatch_semaphore_signal(sink->ended);
            }];
            // until the capture stops or the window is closed (the parent ends this process when it is not wanted any more)
            while (dispatch_semaphore_wait(sink->ended, dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC)) != 0) {
                int ww = 0, wh = 0;
                if (!picture_window_size(window, ww, wh) || getppid() == 1) break;
            }
            return 0;
        }
    }
    std::fprintf(stderr, "needs macOS 12.3 or newer\n");
    return 1;
}

} // namespace mousiki
