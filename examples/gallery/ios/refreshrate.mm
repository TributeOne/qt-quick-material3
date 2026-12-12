// SPDX-License-Identifier: BSD-3-Clause
// The gallery's request for the high refresh rate of an iPhone (refreshrate.h). Compiled
// with ARC (../CMakeLists.txt).
//
// Qt 6.11 drives a window's frames from a CADisplayLink (QIOSScreen) that asks for no frame
// rate range, which iOS holds at 60 Hz even with CADisableMinimumFrameDurationOnPhone in
// the Info.plist; both are needed for 120 Hz. Qt offers no way to reach its link, so
// -addToRunLoop:forMode: of CADisplayLink is swapped for a method that first asks for 80 to
// 120 Hz. QIOSScreen adds its link while the QGuiApplication is constructed, hence the rule
// to call this before. The same way as the high refresh rate of the BSD-licensed project
// qt-native-extras (src/core/refreshrate_ios.mm), reduced to what the gallery needs: a
// comparison of the style's motion with the original's on a 120 Hz iPhone.
#include "refreshrate.h"

#import <QuartzCore/QuartzCore.h>
#import <objc/runtime.h>

@interface CADisplayLink (GalleryRefreshRate)
- (void)gallery_addToRunLoop:(NSRunLoop *)runLoop forMode:(NSRunLoopMode)mode;
@end

@implementation CADisplayLink (GalleryRefreshRate)
// reached as -addToRunLoop:forMode: once the methods are swapped
- (void)gallery_addToRunLoop:(NSRunLoop *)runLoop forMode:(NSRunLoopMode)mode
{
    self.preferredFrameRateRange = CAFrameRateRangeMake(80, 120, 120);
    [self gallery_addToRunLoop:runLoop forMode:mode]; // the original, after the swap
}
@end

namespace Gallery {

void requestHighRefreshRate()
{
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        Class cls = CADisplayLink.class;
        method_exchangeImplementations(
                class_getInstanceMethod(cls, @selector(addToRunLoop:forMode:)),
                class_getInstanceMethod(cls, @selector(gallery_addToRunLoop:forMode:)));
    });
}

} // namespace Gallery
