// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "../ink/steppedscene.h"
#include "timedtouch.h"

#include <QtCore/QElapsedTimer>
#include <QtCore/QEvent>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QScopedValueRollback>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

// Quick strokes of a finger on pages, and strokes that are not the pages', for the tests of what
// swipes pages.

// Strokes of one finger on pages of 300 by 200, and the page the source rests on after them. Its
// numbers: TabBarView and CarouselView (itemExtent 300, itemSnapping) of material_ui 1.14.0 with
// Flutter 3.47.9, each stroke played with the times of its events, and with the move its engine
// sends before a lift at another place. The finger comes down at 240, 150 of the pages, which hear
// taps.
struct Swipe
{
    // What is around the pages or in them: nothing, a vertical list they lie in, or one in each
    enum Around { Plain, Outer, Inner };
    struct Step
    {
        int time;
        double x;
        double y;
    };
    const char *name;
    Around around;
    // The events a second
    int rate;
    // The moves, and the lift as the last one
    QList<Step> steps;
    // On Android, iOS and macOS
    int pages[3];
    // On all three it is a tap on what is under the finger
    bool tapped = false;
};

inline const QList<Swipe> &swipes()
{
    static const QList<Swipe> all {
        { "swipe 25ms 60Hz 60,0", Swipe::Plain, 60,
          { { 17, -40, 0 }, { 25, -40, 0 } },
          { 0, 1, 1 } },
        { "swipe 25ms 60Hz 100,0", Swipe::Plain, 60,
          { { 17, -66.667, 0 }, { 25, -66.667, 0 } },
          { 0, 1, 1 } },
        { "swipe 33ms 60Hz 60,0", Swipe::Plain, 60,
          { { 17, -30.303, 0 }, { 33, -30.303, 0 } },
          { 0, 0, 1 } },
        { "swipe 33ms 60Hz 100,0", Swipe::Plain, 60,
          { { 17, -50.505, 0 }, { 33, -50.505, 0 } },
          { 0, 1, 1 } },
        { "swipe 50ms 60Hz 60,0", Swipe::Plain, 60,
          { { 17, -20, 0 }, { 33, -40, 0 }, { 50, -40, 0 } },
          { 1, 1, 1 } },
        { "swipe 50ms 60Hz 100,0", Swipe::Plain, 60,
          { { 17, -33.333, 0 }, { 33, -66.667, 0 }, { 50, -66.667, 0 } },
          { 1, 1, 1 } },
        { "swipe 80ms 60Hz 60,0", Swipe::Plain, 60,
          { { 17, -12.5, 0 }, { 33, -25, 0 }, { 50, -37.5, 0 }, { 67, -50, 0 }, { 80, -50, 0 } },
          { 1, 1, 1 } },
        { "swipe 80ms 60Hz 100,0", Swipe::Plain, 60,
          { { 17, -20.833, 0 }, { 33, -41.667, 0 }, { 50, -62.5, 0 }, { 67, -83.333, 0 },
            { 80, -83.333, 0 } },
          { 1, 1, 1 } },
        { "jitter 50ms 60Hz 12,0", Swipe::Plain, 60,
          { { 17, -4, 0 }, { 33, -8, 0 }, { 50, -8, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 17,0", Swipe::Plain, 60,
          { { 17, -5.667, 0 }, { 33, -11.333, 0 }, { 50, -11.333, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 12,12", Swipe::Plain, 60,
          { { 17, -4, 4 }, { 33, -8, 8 }, { 50, -8, 8 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 17,17", Swipe::Plain, 60,
          { { 17, -5.667, 5.667 }, { 33, -11.333, 11.333 }, { 50, -11.333, 11.333 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 0,12", Swipe::Plain, 60,
          { { 17, 0, 4 }, { 33, 0, 8 }, { 50, 0, 8 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 24,0", Swipe::Plain, 60,
          { { 17, -8, 0 }, { 33, -16, 0 }, { 50, -16, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 24,24", Swipe::Plain, 60,
          { { 17, -8, 8 }, { 33, -16, 16 }, { 50, -16, 16 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 0,-100", Swipe::Plain, 60,
          { { 17, 0, -33.333 }, { 33, 0, -66.667 }, { 50, 0, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 12,-100", Swipe::Plain, 60,
          { { 17, -4, -33.333 }, { 33, -8, -66.667 }, { 50, -8, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 24,-100", Swipe::Plain, 60,
          { { 17, -8, -33.333 }, { 33, -16, -66.667 }, { 50, -16, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 40,-100", Swipe::Plain, 60,
          { { 17, -13.333, -33.333 }, { 33, -26.667, -66.667 }, { 50, -26.667, -66.667 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 60,-100", Swipe::Plain, 60,
          { { 17, -20, -33.333 }, { 33, -40, -66.667 }, { 50, -40, -66.667 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 90,-100", Swipe::Plain, 60,
          { { 17, -30, -33.333 }, { 33, -60, -66.667 }, { 50, -60, -66.667 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 100,-100", Swipe::Plain, 60,
          { { 17, -33.333, -33.333 }, { 33, -66.667, -66.667 }, { 50, -66.667, -66.667 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 100,-90", Swipe::Plain, 60,
          { { 17, -33.333, -30 }, { 33, -66.667, -60 }, { 50, -66.667, -60 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 100,-60", Swipe::Plain, 60,
          { { 17, -33.333, -20 }, { 33, -66.667, -40 }, { 50, -66.667, -40 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 100,-24", Swipe::Plain, 60,
          { { 17, -33.333, -8 }, { 33, -66.667, -16 }, { 50, -66.667, -16 } },
          { 1, 1, 1 } },
        { "corner list first 60Hz", Swipe::Plain, 60,
          { { 17, 0, -30 }, { 33, -30, -30 }, { 50, -70, -30 }, { 67, -110, -30 },
            { 71, -110, -30 } },
          { 1, 1, 1 } },
        { "corner pages first 60Hz", Swipe::Plain, 60,
          { { 17, -30, 0 }, { 33, -30, -30 }, { 50, -30, -70 }, { 67, -30, -110 },
            { 71, -30, -110 } },
          { 0, 0, 0 } },
        { "rested 60Hz 230,0", Swipe::Plain, 60,
          { { 17, -47.917, 0 }, { 33, -95.833, 0 }, { 50, -143.75, 0 }, { 67, -191.667, 0 },
            { 200, -230, 0 } },
          { 1, 1, 1 } },
        { "swipe 25ms 120Hz 60,0", Swipe::Plain, 120,
          { { 8, -20, 0 }, { 17, -40, 0 }, { 25, -40, 0 } },
          { 1, 1, 1 } },
        { "swipe 25ms 120Hz 100,0", Swipe::Plain, 120,
          { { 8, -33.333, 0 }, { 17, -66.667, 0 }, { 25, -66.667, 0 } },
          { 1, 1, 1 } },
        { "swipe 33ms 120Hz 60,0", Swipe::Plain, 120,
          { { 8, -15.152, 0 }, { 17, -30.303, 0 }, { 25, -45.455, 0 }, { 33, -45.455, 0 } },
          { 1, 1, 1 } },
        { "swipe 33ms 120Hz 100,0", Swipe::Plain, 120,
          { { 8, -25.253, 0 }, { 17, -50.505, 0 }, { 25, -75.758, 0 }, { 33, -75.758, 0 } },
          { 1, 1, 1 } },
        { "swipe 50ms 120Hz 60,0", Swipe::Plain, 120,
          { { 8, -10, 0 }, { 17, -20, 0 }, { 25, -30, 0 }, { 33, -40, 0 }, { 42, -50, 0 },
            { 50, -50, 0 } },
          { 1, 1, 1 } },
        { "swipe 50ms 120Hz 100,0", Swipe::Plain, 120,
          { { 8, -16.667, 0 }, { 17, -33.333, 0 }, { 25, -50, 0 }, { 33, -66.667, 0 },
            { 42, -83.333, 0 }, { 50, -83.333, 0 } },
          { 1, 1, 1 } },
        { "swipe 80ms 120Hz 60,0", Swipe::Plain, 120,
          { { 8, -6.25, 0 }, { 17, -12.5, 0 }, { 25, -18.75, 0 }, { 33, -25, 0 },
            { 42, -31.25, 0 }, { 50, -37.5, 0 }, { 58, -43.75, 0 }, { 67, -50, 0 },
            { 75, -56.25, 0 }, { 80, -56.25, 0 } },
          { 1, 1, 1 } },
        { "swipe 80ms 120Hz 100,0", Swipe::Plain, 120,
          { { 8, -10.417, 0 }, { 17, -20.833, 0 }, { 25, -31.25, 0 }, { 33, -41.667, 0 },
            { 42, -52.083, 0 }, { 50, -62.5, 0 }, { 58, -72.917, 0 }, { 67, -83.333, 0 },
            { 75, -93.75, 0 }, { 80, -93.75, 0 } },
          { 1, 1, 1 } },
        { "jitter 50ms 120Hz 12,0", Swipe::Plain, 120,
          { { 8, -2, 0 }, { 17, -4, 0 }, { 25, -6, 0 }, { 33, -8, 0 }, { 42, -10, 0 },
            { 50, -10, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 17,0", Swipe::Plain, 120,
          { { 8, -2.833, 0 }, { 17, -5.667, 0 }, { 25, -8.5, 0 }, { 33, -11.333, 0 },
            { 42, -14.167, 0 }, { 50, -14.167, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 12,12", Swipe::Plain, 120,
          { { 8, -2, 2 }, { 17, -4, 4 }, { 25, -6, 6 }, { 33, -8, 8 }, { 42, -10, 10 },
            { 50, -10, 10 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 17,17", Swipe::Plain, 120,
          { { 8, -2.833, 2.833 }, { 17, -5.667, 5.667 }, { 25, -8.5, 8.5 },
            { 33, -11.333, 11.333 }, { 42, -14.167, 14.167 }, { 50, -14.167, 14.167 } },
          { 0, 0, 0 } },
        { "jitter 50ms 120Hz 0,12", Swipe::Plain, 120,
          { { 8, 0, 2 }, { 17, 0, 4 }, { 25, 0, 6 }, { 33, 0, 8 }, { 42, 0, 10 }, { 50, 0, 10 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 24,0", Swipe::Plain, 120,
          { { 8, -4, 0 }, { 17, -8, 0 }, { 25, -12, 0 }, { 33, -16, 0 }, { 42, -20, 0 },
            { 50, -20, 0 } },
          { 1, 1, 1 } },
        { "jitter 50ms 120Hz 24,24", Swipe::Plain, 120,
          { { 8, -4, 4 }, { 17, -8, 8 }, { 25, -12, 12 }, { 33, -16, 16 }, { 42, -20, 20 },
            { 50, -20, 20 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 0,-100", Swipe::Plain, 120,
          { { 8, 0, -16.667 }, { 17, 0, -33.333 }, { 25, 0, -50 }, { 33, 0, -66.667 },
            { 42, 0, -83.333 }, { 50, 0, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 12,-100", Swipe::Plain, 120,
          { { 8, -2, -16.667 }, { 17, -4, -33.333 }, { 25, -6, -50 }, { 33, -8, -66.667 },
            { 42, -10, -83.333 }, { 50, -10, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 24,-100", Swipe::Plain, 120,
          { { 8, -4, -16.667 }, { 17, -8, -33.333 }, { 25, -12, -50 }, { 33, -16, -66.667 },
            { 42, -20, -83.333 }, { 50, -20, -83.333 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 40,-100", Swipe::Plain, 120,
          { { 8, -6.667, -16.667 }, { 17, -13.333, -33.333 }, { 25, -20, -50 },
            { 33, -26.667, -66.667 }, { 42, -33.333, -83.333 }, { 50, -33.333, -83.333 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 60,-100", Swipe::Plain, 120,
          { { 8, -10, -16.667 }, { 17, -20, -33.333 }, { 25, -30, -50 }, { 33, -40, -66.667 },
            { 42, -50, -83.333 }, { 50, -50, -83.333 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 90,-100", Swipe::Plain, 120,
          { { 8, -15, -16.667 }, { 17, -30, -33.333 }, { 25, -45, -50 }, { 33, -60, -66.667 },
            { 42, -75, -83.333 }, { 50, -75, -83.333 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 100,-100", Swipe::Plain, 120,
          { { 8, -16.667, -16.667 }, { 17, -33.333, -33.333 }, { 25, -50, -50 },
            { 33, -66.667, -66.667 }, { 42, -83.333, -83.333 }, { 50, -83.333, -83.333 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 100,-90", Swipe::Plain, 120,
          { { 8, -16.667, -15 }, { 17, -33.333, -30 }, { 25, -50, -45 }, { 33, -66.667, -60 },
            { 42, -83.333, -75 }, { 50, -83.333, -75 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 100,-60", Swipe::Plain, 120,
          { { 8, -16.667, -10 }, { 17, -33.333, -20 }, { 25, -50, -30 }, { 33, -66.667, -40 },
            { 42, -83.333, -50 }, { 50, -83.333, -50 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 100,-24", Swipe::Plain, 120,
          { { 8, -16.667, -4 }, { 17, -33.333, -8 }, { 25, -50, -12 }, { 33, -66.667, -16 },
            { 42, -83.333, -20 }, { 50, -83.333, -20 } },
          { 1, 1, 1 } },
        { "corner pages first 120Hz", Swipe::Plain, 120,
          { { 8, -30, 0 }, { 17, -30, -30 }, { 25, -30, -70 }, { 33, -30, -110 },
            { 37, -30, -110 } },
          { 0, 0, 0 } },
        { "rested 120Hz 230,0", Swipe::Plain, 120,
          { { 8, -23.958, 0 }, { 17, -47.917, 0 }, { 25, -71.875, 0 }, { 33, -95.833, 0 },
            { 42, -119.792, 0 }, { 50, -143.75, 0 }, { 58, -167.708, 0 }, { 67, -191.667, 0 },
            { 75, -215.625, 0 }, { 200, -230, 0 } },
          { 1, 1, 1 } },
        { "swipe 25ms 60Hz 100,0", Swipe::Outer, 60,
          { { 17, -66.667, 0 }, { 25, -66.667, 0 } },
          { 0, 1, 1 } },
        { "swipe 33ms 60Hz 100,0", Swipe::Outer, 60,
          { { 17, -50.505, 0 }, { 33, -50.505, 0 } },
          { 0, 1, 1 } },
        { "swipe 50ms 60Hz 100,0", Swipe::Outer, 60,
          { { 17, -33.333, 0 }, { 33, -66.667, 0 }, { 50, -66.667, 0 } },
          { 1, 1, 1 } },
        { "swipe 80ms 60Hz 100,0", Swipe::Outer, 60,
          { { 17, -20.833, 0 }, { 33, -41.667, 0 }, { 50, -62.5, 0 }, { 67, -83.333, 0 },
            { 80, -83.333, 0 } },
          { 1, 1, 1 } },
        { "jitter 50ms 60Hz 12,0", Swipe::Outer, 60,
          { { 17, -4, 0 }, { 33, -8, 0 }, { 50, -8, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 17,0", Swipe::Outer, 60,
          { { 17, -5.667, 0 }, { 33, -11.333, 0 }, { 50, -11.333, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 12,12", Swipe::Outer, 60,
          { { 17, -4, 4 }, { 33, -8, 8 }, { 50, -8, 8 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 17,17", Swipe::Outer, 60,
          { { 17, -5.667, 5.667 }, { 33, -11.333, 11.333 }, { 50, -11.333, 11.333 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 0,12", Swipe::Outer, 60,
          { { 17, 0, 4 }, { 33, 0, 8 }, { 50, 0, 8 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 24,0", Swipe::Outer, 60,
          { { 17, -8, 0 }, { 33, -16, 0 }, { 50, -16, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 24,24", Swipe::Outer, 60,
          { { 17, -8, 8 }, { 33, -16, 16 }, { 50, -16, 16 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 0,-100", Swipe::Outer, 60,
          { { 17, 0, -33.333 }, { 33, 0, -66.667 }, { 50, 0, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 12,-100", Swipe::Outer, 60,
          { { 17, -4, -33.333 }, { 33, -8, -66.667 }, { 50, -8, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 24,-100", Swipe::Outer, 60,
          { { 17, -8, -33.333 }, { 33, -16, -66.667 }, { 50, -16, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 40,-100", Swipe::Outer, 60,
          { { 17, -13.333, -33.333 }, { 33, -26.667, -66.667 }, { 50, -26.667, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 60,-100", Swipe::Outer, 60,
          { { 17, -20, -33.333 }, { 33, -40, -66.667 }, { 50, -40, -66.667 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 90,-100", Swipe::Outer, 60,
          { { 17, -30, -33.333 }, { 33, -60, -66.667 }, { 50, -60, -66.667 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 100,-100", Swipe::Outer, 60,
          { { 17, -33.333, -33.333 }, { 33, -66.667, -66.667 }, { 50, -66.667, -66.667 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 100,-90", Swipe::Outer, 60,
          { { 17, -33.333, -30 }, { 33, -66.667, -60 }, { 50, -66.667, -60 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 100,-60", Swipe::Outer, 60,
          { { 17, -33.333, -20 }, { 33, -66.667, -40 }, { 50, -66.667, -40 } },
          { 1, 1, 1 } },
        { "slant 50ms 60Hz 100,-24", Swipe::Outer, 60,
          { { 17, -33.333, -8 }, { 33, -66.667, -16 }, { 50, -66.667, -16 } },
          { 1, 1, 1 } },
        { "corner list first 60Hz", Swipe::Outer, 60,
          { { 17, 0, -30 }, { 33, -30, -30 }, { 50, -70, -30 }, { 67, -110, -30 },
            { 71, -110, -30 } },
          { 0, 0, 0 } },
        { "corner pages first 60Hz", Swipe::Outer, 60,
          { { 17, -30, 0 }, { 33, -30, -30 }, { 50, -30, -70 }, { 67, -30, -110 },
            { 71, -30, -110 } },
          { 0, 0, 0 } },
        { "rested 60Hz 230,0", Swipe::Outer, 60,
          { { 17, -47.917, 0 }, { 33, -95.833, 0 }, { 50, -143.75, 0 }, { 67, -191.667, 0 },
            { 200, -230, 0 } },
          { 1, 1, 1 } },
        { "swipe 25ms 120Hz 100,0", Swipe::Outer, 120,
          { { 8, -33.333, 0 }, { 17, -66.667, 0 }, { 25, -66.667, 0 } },
          { 1, 1, 1 } },
        { "swipe 33ms 120Hz 100,0", Swipe::Outer, 120,
          { { 8, -25.253, 0 }, { 17, -50.505, 0 }, { 25, -75.758, 0 }, { 33, -75.758, 0 } },
          { 1, 1, 1 } },
        { "swipe 50ms 120Hz 100,0", Swipe::Outer, 120,
          { { 8, -16.667, 0 }, { 17, -33.333, 0 }, { 25, -50, 0 }, { 33, -66.667, 0 },
            { 42, -83.333, 0 }, { 50, -83.333, 0 } },
          { 1, 1, 1 } },
        { "swipe 80ms 120Hz 100,0", Swipe::Outer, 120,
          { { 8, -10.417, 0 }, { 17, -20.833, 0 }, { 25, -31.25, 0 }, { 33, -41.667, 0 },
            { 42, -52.083, 0 }, { 50, -62.5, 0 }, { 58, -72.917, 0 }, { 67, -83.333, 0 },
            { 75, -93.75, 0 }, { 80, -93.75, 0 } },
          { 1, 1, 1 } },
        { "jitter 50ms 120Hz 12,0", Swipe::Outer, 120,
          { { 8, -2, 0 }, { 17, -4, 0 }, { 25, -6, 0 }, { 33, -8, 0 }, { 42, -10, 0 },
            { 50, -10, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 17,0", Swipe::Outer, 120,
          { { 8, -2.833, 0 }, { 17, -5.667, 0 }, { 25, -8.5, 0 }, { 33, -11.333, 0 },
            { 42, -14.167, 0 }, { 50, -14.167, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 12,12", Swipe::Outer, 120,
          { { 8, -2, 2 }, { 17, -4, 4 }, { 25, -6, 6 }, { 33, -8, 8 }, { 42, -10, 10 },
            { 50, -10, 10 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 17,17", Swipe::Outer, 120,
          { { 8, -2.833, 2.833 }, { 17, -5.667, 5.667 }, { 25, -8.5, 8.5 },
            { 33, -11.333, 11.333 }, { 42, -14.167, 14.167 }, { 50, -14.167, 14.167 } },
          { 0, 0, 0 } },
        { "jitter 50ms 120Hz 0,12", Swipe::Outer, 120,
          { { 8, 0, 2 }, { 17, 0, 4 }, { 25, 0, 6 }, { 33, 0, 8 }, { 42, 0, 10 }, { 50, 0, 10 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 24,0", Swipe::Outer, 120,
          { { 8, -4, 0 }, { 17, -8, 0 }, { 25, -12, 0 }, { 33, -16, 0 }, { 42, -20, 0 },
            { 50, -20, 0 } },
          { 1, 1, 1 } },
        { "jitter 50ms 120Hz 24,24", Swipe::Outer, 120,
          { { 8, -4, 4 }, { 17, -8, 8 }, { 25, -12, 12 }, { 33, -16, 16 }, { 42, -20, 20 },
            { 50, -20, 20 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 0,-100", Swipe::Outer, 120,
          { { 8, 0, -16.667 }, { 17, 0, -33.333 }, { 25, 0, -50 }, { 33, 0, -66.667 },
            { 42, 0, -83.333 }, { 50, 0, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 12,-100", Swipe::Outer, 120,
          { { 8, -2, -16.667 }, { 17, -4, -33.333 }, { 25, -6, -50 }, { 33, -8, -66.667 },
            { 42, -10, -83.333 }, { 50, -10, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 24,-100", Swipe::Outer, 120,
          { { 8, -4, -16.667 }, { 17, -8, -33.333 }, { 25, -12, -50 }, { 33, -16, -66.667 },
            { 42, -20, -83.333 }, { 50, -20, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 40,-100", Swipe::Outer, 120,
          { { 8, -6.667, -16.667 }, { 17, -13.333, -33.333 }, { 25, -20, -50 },
            { 33, -26.667, -66.667 }, { 42, -33.333, -83.333 }, { 50, -33.333, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 60,-100", Swipe::Outer, 120,
          { { 8, -10, -16.667 }, { 17, -20, -33.333 }, { 25, -30, -50 }, { 33, -40, -66.667 },
            { 42, -50, -83.333 }, { 50, -50, -83.333 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 90,-100", Swipe::Outer, 120,
          { { 8, -15, -16.667 }, { 17, -30, -33.333 }, { 25, -45, -50 }, { 33, -60, -66.667 },
            { 42, -75, -83.333 }, { 50, -75, -83.333 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 100,-100", Swipe::Outer, 120,
          { { 8, -16.667, -16.667 }, { 17, -33.333, -33.333 }, { 25, -50, -50 },
            { 33, -66.667, -66.667 }, { 42, -83.333, -83.333 }, { 50, -83.333, -83.333 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 100,-90", Swipe::Outer, 120,
          { { 8, -16.667, -15 }, { 17, -33.333, -30 }, { 25, -50, -45 }, { 33, -66.667, -60 },
            { 42, -83.333, -75 }, { 50, -83.333, -75 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 100,-60", Swipe::Outer, 120,
          { { 8, -16.667, -10 }, { 17, -33.333, -20 }, { 25, -50, -30 }, { 33, -66.667, -40 },
            { 42, -83.333, -50 }, { 50, -83.333, -50 } },
          { 1, 1, 1 } },
        { "slant 50ms 120Hz 100,-24", Swipe::Outer, 120,
          { { 8, -16.667, -4 }, { 17, -33.333, -8 }, { 25, -50, -12 }, { 33, -66.667, -16 },
            { 42, -83.333, -20 }, { 50, -83.333, -20 } },
          { 1, 1, 1 } },
        { "corner list first 120Hz", Swipe::Outer, 120,
          { { 8, 0, -30 }, { 17, -30, -30 }, { 25, -70, -30 }, { 33, -110, -30 },
            { 37, -110, -30 } },
          { 0, 0, 0 } },
        { "corner pages first 120Hz", Swipe::Outer, 120,
          { { 8, -30, 0 }, { 17, -30, -30 }, { 25, -30, -70 }, { 33, -30, -110 },
            { 37, -30, -110 } },
          { 0, 0, 0 } },
        { "rested 120Hz 230,0", Swipe::Outer, 120,
          { { 8, -23.958, 0 }, { 17, -47.917, 0 }, { 25, -71.875, 0 }, { 33, -95.833, 0 },
            { 42, -119.792, 0 }, { 50, -143.75, 0 }, { 58, -167.708, 0 }, { 67, -191.667, 0 },
            { 75, -215.625, 0 }, { 200, -230, 0 } },
          { 1, 1, 1 } },
        { "swipe 25ms 60Hz 100,0", Swipe::Inner, 60,
          { { 17, -66.667, 0 }, { 25, -66.667, 0 } },
          { 0, 1, 1 } },
        { "swipe 33ms 60Hz 100,0", Swipe::Inner, 60,
          { { 17, -50.505, 0 }, { 33, -50.505, 0 } },
          { 0, 1, 1 } },
        { "swipe 50ms 60Hz 100,0", Swipe::Inner, 60,
          { { 17, -33.333, 0 }, { 33, -66.667, 0 }, { 50, -66.667, 0 } },
          { 1, 1, 1 } },
        { "swipe 80ms 60Hz 100,0", Swipe::Inner, 60,
          { { 17, -20.833, 0 }, { 33, -41.667, 0 }, { 50, -62.5, 0 }, { 67, -83.333, 0 },
            { 80, -83.333, 0 } },
          { 1, 1, 1 } },
        { "jitter 50ms 60Hz 12,0", Swipe::Inner, 60,
          { { 17, -4, 0 }, { 33, -8, 0 }, { 50, -8, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 17,0", Swipe::Inner, 60,
          { { 17, -5.667, 0 }, { 33, -11.333, 0 }, { 50, -11.333, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 12,12", Swipe::Inner, 60,
          { { 17, -4, 4 }, { 33, -8, 8 }, { 50, -8, 8 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 17,17", Swipe::Inner, 60,
          { { 17, -5.667, 5.667 }, { 33, -11.333, 11.333 }, { 50, -11.333, 11.333 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 0,12", Swipe::Inner, 60,
          { { 17, 0, 4 }, { 33, 0, 8 }, { 50, 0, 8 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 24,0", Swipe::Inner, 60,
          { { 17, -8, 0 }, { 33, -16, 0 }, { 50, -16, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 60Hz 24,24", Swipe::Inner, 60,
          { { 17, -8, 8 }, { 33, -16, 16 }, { 50, -16, 16 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 0,-100", Swipe::Inner, 60,
          { { 17, 0, -33.333 }, { 33, 0, -66.667 }, { 50, 0, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 12,-100", Swipe::Inner, 60,
          { { 17, -4, -33.333 }, { 33, -8, -66.667 }, { 50, -8, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 24,-100", Swipe::Inner, 60,
          { { 17, -8, -33.333 }, { 33, -16, -66.667 }, { 50, -16, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 40,-100", Swipe::Inner, 60,
          { { 17, -13.333, -33.333 }, { 33, -26.667, -66.667 }, { 50, -26.667, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 60,-100", Swipe::Inner, 60,
          { { 17, -20, -33.333 }, { 33, -40, -66.667 }, { 50, -40, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 90,-100", Swipe::Inner, 60,
          { { 17, -30, -33.333 }, { 33, -60, -66.667 }, { 50, -60, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 100,-100", Swipe::Inner, 60,
          { { 17, -33.333, -33.333 }, { 33, -66.667, -66.667 }, { 50, -66.667, -66.667 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 100,-90", Swipe::Inner, 60,
          { { 17, -33.333, -30 }, { 33, -66.667, -60 }, { 50, -66.667, -60 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 100,-60", Swipe::Inner, 60,
          { { 17, -33.333, -20 }, { 33, -66.667, -40 }, { 50, -66.667, -40 } },
          { 0, 0, 0 } },
        { "slant 50ms 60Hz 100,-24", Swipe::Inner, 60,
          { { 17, -33.333, -8 }, { 33, -66.667, -16 }, { 50, -66.667, -16 } },
          { 1, 1, 1 } },
        { "corner list first 60Hz", Swipe::Inner, 60,
          { { 17, 0, -30 }, { 33, -30, -30 }, { 50, -70, -30 }, { 67, -110, -30 },
            { 71, -110, -30 } },
          { 0, 0, 0 } },
        { "corner pages first 60Hz", Swipe::Inner, 60,
          { { 17, -30, 0 }, { 33, -30, -30 }, { 50, -30, -70 }, { 67, -30, -110 },
            { 71, -30, -110 } },
          { 0, 0, 0 } },
        { "rested 60Hz 230,0", Swipe::Inner, 60,
          { { 17, -47.917, 0 }, { 33, -95.833, 0 }, { 50, -143.75, 0 }, { 67, -191.667, 0 },
            { 200, -230, 0 } },
          { 1, 1, 1 } },
        { "swipe 25ms 120Hz 100,0", Swipe::Inner, 120,
          { { 8, -33.333, 0 }, { 17, -66.667, 0 }, { 25, -66.667, 0 } },
          { 1, 1, 1 } },
        { "swipe 33ms 120Hz 100,0", Swipe::Inner, 120,
          { { 8, -25.253, 0 }, { 17, -50.505, 0 }, { 25, -75.758, 0 }, { 33, -75.758, 0 } },
          { 1, 1, 1 } },
        { "swipe 50ms 120Hz 100,0", Swipe::Inner, 120,
          { { 8, -16.667, 0 }, { 17, -33.333, 0 }, { 25, -50, 0 }, { 33, -66.667, 0 },
            { 42, -83.333, 0 }, { 50, -83.333, 0 } },
          { 1, 1, 1 } },
        { "swipe 80ms 120Hz 100,0", Swipe::Inner, 120,
          { { 8, -10.417, 0 }, { 17, -20.833, 0 }, { 25, -31.25, 0 }, { 33, -41.667, 0 },
            { 42, -52.083, 0 }, { 50, -62.5, 0 }, { 58, -72.917, 0 }, { 67, -83.333, 0 },
            { 75, -93.75, 0 }, { 80, -93.75, 0 } },
          { 1, 1, 1 } },
        { "jitter 50ms 120Hz 12,0", Swipe::Inner, 120,
          { { 8, -2, 0 }, { 17, -4, 0 }, { 25, -6, 0 }, { 33, -8, 0 }, { 42, -10, 0 },
            { 50, -10, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 17,0", Swipe::Inner, 120,
          { { 8, -2.833, 0 }, { 17, -5.667, 0 }, { 25, -8.5, 0 }, { 33, -11.333, 0 },
            { 42, -14.167, 0 }, { 50, -14.167, 0 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 12,12", Swipe::Inner, 120,
          { { 8, -2, 2 }, { 17, -4, 4 }, { 25, -6, 6 }, { 33, -8, 8 }, { 42, -10, 10 },
            { 50, -10, 10 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 17,17", Swipe::Inner, 120,
          { { 8, -2.833, 2.833 }, { 17, -5.667, 5.667 }, { 25, -8.5, 8.5 },
            { 33, -11.333, 11.333 }, { 42, -14.167, 14.167 }, { 50, -14.167, 14.167 } },
          { 0, 0, 0 } },
        { "jitter 50ms 120Hz 0,12", Swipe::Inner, 120,
          { { 8, 0, 2 }, { 17, 0, 4 }, { 25, 0, 6 }, { 33, 0, 8 }, { 42, 0, 10 }, { 50, 0, 10 } },
          { 0, 0, 0 }, true },
        { "jitter 50ms 120Hz 24,0", Swipe::Inner, 120,
          { { 8, -4, 0 }, { 17, -8, 0 }, { 25, -12, 0 }, { 33, -16, 0 }, { 42, -20, 0 },
            { 50, -20, 0 } },
          { 1, 1, 1 } },
        { "jitter 50ms 120Hz 24,24", Swipe::Inner, 120,
          { { 8, -4, 4 }, { 17, -8, 8 }, { 25, -12, 12 }, { 33, -16, 16 }, { 42, -20, 20 },
            { 50, -20, 20 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 0,-100", Swipe::Inner, 120,
          { { 8, 0, -16.667 }, { 17, 0, -33.333 }, { 25, 0, -50 }, { 33, 0, -66.667 },
            { 42, 0, -83.333 }, { 50, 0, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 12,-100", Swipe::Inner, 120,
          { { 8, -2, -16.667 }, { 17, -4, -33.333 }, { 25, -6, -50 }, { 33, -8, -66.667 },
            { 42, -10, -83.333 }, { 50, -10, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 24,-100", Swipe::Inner, 120,
          { { 8, -4, -16.667 }, { 17, -8, -33.333 }, { 25, -12, -50 }, { 33, -16, -66.667 },
            { 42, -20, -83.333 }, { 50, -20, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 40,-100", Swipe::Inner, 120,
          { { 8, -6.667, -16.667 }, { 17, -13.333, -33.333 }, { 25, -20, -50 },
            { 33, -26.667, -66.667 }, { 42, -33.333, -83.333 }, { 50, -33.333, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 60,-100", Swipe::Inner, 120,
          { { 8, -10, -16.667 }, { 17, -20, -33.333 }, { 25, -30, -50 }, { 33, -40, -66.667 },
            { 42, -50, -83.333 }, { 50, -50, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 90,-100", Swipe::Inner, 120,
          { { 8, -15, -16.667 }, { 17, -30, -33.333 }, { 25, -45, -50 }, { 33, -60, -66.667 },
            { 42, -75, -83.333 }, { 50, -75, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 100,-100", Swipe::Inner, 120,
          { { 8, -16.667, -16.667 }, { 17, -33.333, -33.333 }, { 25, -50, -50 },
            { 33, -66.667, -66.667 }, { 42, -83.333, -83.333 }, { 50, -83.333, -83.333 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 100,-90", Swipe::Inner, 120,
          { { 8, -16.667, -15 }, { 17, -33.333, -30 }, { 25, -50, -45 }, { 33, -66.667, -60 },
            { 42, -83.333, -75 }, { 50, -83.333, -75 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 100,-60", Swipe::Inner, 120,
          { { 8, -16.667, -10 }, { 17, -33.333, -20 }, { 25, -50, -30 }, { 33, -66.667, -40 },
            { 42, -83.333, -50 }, { 50, -83.333, -50 } },
          { 0, 0, 0 } },
        { "slant 50ms 120Hz 100,-24", Swipe::Inner, 120,
          { { 8, -16.667, -4 }, { 17, -33.333, -8 }, { 25, -50, -12 }, { 33, -66.667, -16 },
            { 42, -83.333, -20 }, { 50, -83.333, -20 } },
          { 1, 1, 1 } },
        { "corner list first 120Hz", Swipe::Inner, 120,
          { { 8, 0, -30 }, { 17, -30, -30 }, { 25, -70, -30 }, { 33, -110, -30 },
            { 37, -110, -30 } },
          { 0, 0, 0 } },
        { "corner pages first 120Hz", Swipe::Inner, 120,
          { { 8, -30, 0 }, { 17, -30, -30 }, { 25, -30, -70 }, { 33, -30, -110 },
            { 37, -30, -110 } },
          { 0, 0, 0 } },
        { "rested 120Hz 230,0", Swipe::Inner, 120,
          { { 8, -23.958, 0 }, { 17, -47.917, 0 }, { 25, -71.875, 0 }, { 33, -95.833, 0 },
            { 42, -119.792, 0 }, { 50, -143.75, 0 }, { 58, -167.708, 0 }, { 67, -191.667, 0 },
            { 75, -215.625, 0 }, { 200, -230, 0 } },
          { 1, 1, 1 } },
    };
    return all;
}

// The stroke of that name in those surroundings, or the same one to the other side
inline Swipe swipeNamed(QByteArrayView name, bool mirrored = false,
                        Swipe::Around around = Swipe::Plain)
{
    for (const Swipe &swipe : swipes()) {
        if (name != swipe.name || swipe.around != around)
            continue;
        Swipe found = swipe;
        for (Swipe::Step &step : found.steps)
            step.x *= mirrored ? -1.0 : 1.0;
        return found;
    }
    qFatal("no such stroke");
}

// So quick that the Flickable hears one move of it. On Android the source wants three samples,
// which 60 events a second do not give.
inline const char *oneMove(const QByteArray &platform)
{
    return platform == "Android" ? "swipe 25ms 120Hz 100,0" : "swipe 25ms 60Hz 100,0";
}

// The first of 60 frames a second comes when the second of two moves has come too
inline constexpr double afterTwoMoves = 0.3;

// Plays a stroke in real time with frames at a display's pace. A window hands on what moves of a
// finger it has with a frame, so each comes where a display would have it: the frames are asked for
// here, and no other one is drawn meanwhile.
class SwipePlayer : public QObject
{
public:
    explicit SwipePlayer(QQuickWindow *window) : m_window(window)
    {
        window->installEventFilter(this);
    }

    // Later than any stroke before: a device takes no time before its last one
    static ulong later()
    {
        static ulong time = 100000;
        return time += 4000;
    }

    // The first frame comes after that part of the time between two
    void play(const Swipe &swipe, QPointF press, int framesASecond, double phase)
    {
        const QScopedValueRollback<bool> playing(m_playing, true);
        const ulong epoch = later();
        const double period = 1000.0 / framesASecond;
        double frame = phase * period;
        QElapsedTimer clock;
        clock.start();
        const auto drawUntil = [&](double time) {
            for (; frame <= time; frame += period) {
                waitFor(clock, frame);
                if (m_timePasses)
                    steppedAnimationDriver()->advanceBy(int(std::lround(period)));
                draw();
            }
            waitFor(clock, time);
        };
        touchAt(m_window, epoch, QEventPoint::Pressed, press);
        QElapsedTimer sinceMove;
        int moved = 0;
        for (const Swipe::Step &step : swipe.steps) {
            drawUntil(step.time);
            const bool lifts = &step == &swipe.steps.constLast();
            if (lifts) {
                if (m_beforeTheLift)
                    m_beforeTheLift();
            } else {
                sinceMove.start();
                moved = step.time;
            }
            touchAt(m_window, epoch + ulong(step.time),
                    lifts ? QEventPoint::Released : QEventPoint::Updated,
                    press + QPointF(step.x, step.y));
            // asked behind the lift: the machine may as well come late while it is delivered
            if (lifts)
                m_heldUp = step.time - moved <= restsAfter && sinceMove.elapsed() >= restsAfter;
        }
        // how late an event was at the most
        m_late = std::max(m_late, clock.nsecsElapsed() / 1e6 - swipe.steps.constLast().time);
    }

    double late() const { return m_late; }
    // Whether the machine came to the last lift so late that the finger had rested by then, which
    // the stroke does not. It says nothing and is to be played again.
    bool heldUp() const { return m_heldUp; }

    // For what is on its way during the stroke: each frame brings it on
    void letTimePass() { m_timePasses = true; }
    void beforeTheLift(const std::function<void()> &look) { m_beforeTheLift = look; }

    // A frame now. What is laid out in the polish, the way of a bar to its new tab among it, begins
    // with it.
    void draw()
    {
        const QScopedValueRollback<bool> drawing(m_drawing, true);
        QEvent update(QEvent::UpdateRequest);
        QCoreApplication::sendEvent(m_window, &update);
    }

protected:
    bool eventFilter(QObject *, QEvent *event) override
    {
        return event->type() == QEvent::UpdateRequest && m_playing && !m_drawing;
    }

private:
    static void waitFor(const QElapsedTimer &clock, double time)
    {
        while (clock.nsecsElapsed() / 1e6 < time) {
            if (time - clock.nsecsElapsed() / 1e6 > 2)
                QCoreApplication::processEvents();
        }
    }

    // gestures/velocity_tracker.dart:142
    static constexpr int restsAfter = 40;

    QQuickWindow *m_window;
    bool m_heldUp = false;
    bool m_timePasses = false;
    std::function<void()> m_beforeTheLift;
    bool m_playing = false;
    bool m_drawing = false;
    double m_late = 0.0;
};

// The same for a finger that has rested before. Those two events alone are no velocity on Android,
// there as in the source, so what needs one is played on iOS.
inline constexpr const char *twoEvents = "swipe 25ms 120Hz 100,0";

// The stroke of a finger that has been down at press since long before that time, with one frame
// right before the lift: a Flickable hears one move of it. Returns whether the machine was quick
// enough for the finger not to have rested.
inline bool strokeOfOneMove(QQuickWindow *window, SwipePlayer &player, const Swipe &swipe,
                            QPointF press, ulong time)
{
    QElapsedTimer sinceMove;
    for (const Swipe::Step &step : swipe.steps) {
        const QPointF at = press + QPointF(step.x, step.y);
        if (&step == &swipe.steps.constLast()) {
            player.draw();
            touchAt(window, time + ulong(step.time), QEventPoint::Released, at);
        } else {
            sinceMove.start();
            touchAt(window, time + ulong(step.time), QEventPoint::Updated, at);
        }
    }
    return sinceMove.elapsed() < 40;
}

// The stroke of a finger that is a list's by its slant, on a scroll view that goes sideways with
// lists in it: past Qt's distance sideways first, so the scroll view has it
inline bool slantToTheLeft(QQuickWindow *window, SwipePlayer &player, QPointF press)
{
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    QElapsedTimer sinceMove;
    QPointF at;
    for (const QPointF way : { QPointF(-16, -9), QPointF(-40, -30), QPointF(-100, -60) }) {
        at = press + way;
        sinceMove.start();
        touchAt(window, time += 8, QEventPoint::Updated, at);
        player.draw();
    }
    touchAt(window, time + 8, QEventPoint::Released, at);
    return sinceMove.elapsed() < 40;
}

// A row for each platform, what is around the pages, and the pace of the events and the frames
inline void addSwipeRows()
{
    QTest::addColumn<int>("platform");
    QTest::addColumn<int>("around");
    QTest::addColumn<int>("rate");
    QTest::addColumn<int>("frames");
    const char *platforms[] = { "Android", "iOS", "macOS" };
    const char *arounds[] = { "plain", "in a list", "lists in them" };
    for (int platform = 0; platform < 3; ++platform) {
        for (const int around : { Swipe::Plain, Swipe::Outer, Swipe::Inner }) {
            for (const auto &[rate, frames] :
                 { std::pair(60, 60), std::pair(120, 120), std::pair(120, 60) }) {
                QTest::addRow("%s, %s, %d events, %d frames", platforms[platform], arounds[around],
                              rate, frames)
                        << platform << around << rate << frames;
            }
        }
    }
}

// Plays the strokes of a row on the pages: the QML of an item that ends before its last brace, for
// a Repeater with the pages to be added. It has the objectName view, the property flickable, and
// the size 300 by 200; toFirst brings it back to the first page. The bar with the id bar has four
// tabs. Which page they rest on is the source's, and so is what is a tap, but for the known
// differences (docs/known-differences.md) that are named here.
inline void playSwipes(const QByteArray &pages, int count,
                       const std::function<void(const SteppedScene &)> &toFirst)
{
    QFETCH(int, platform);
    QFETCH(int, around);
    QFETCH(int, rate);
    QFETCH(int, frames);
    const char *names[] = { "Android", "IOS", "MacOS" };
    const QByteArray page = around == Swipe::Inner
            ? "ListView { model: 20; delegate: MouseArea { width: 300; height: 60\n"
              "onClicked: ++scene.taps } }"
            : "Item { MouseArea { width: 300; height: 200; onClicked: ++scene.taps } }";
    const QByteArray all = pages + "\nRepeater { model: " + QByteArray::number(count) + "; " + page
            + " } }";
    SteppedScene scene("Item { id: scene; property int taps: 0; width: 300; height: 448\n"
                       "Theme.brightness: Theme.Light; Theme.platform: Theme."
                       + QByteArray(names[platform])
                       + "\nTabBar { id: bar; objectName: \"bar\"; y: 400; width: 300\n"
                         "Repeater { model: 4; TabButton { text: \"T\" } } }\n"
                       + (around == Swipe::Outer
                                  ? "Flickable { objectName: \"list\"; width: 300; height: 400\n"
                                    "contentHeight: 2200\n"
                                    "flickableDirection: Flickable.VerticalFlick\n" + all + " }"
                                  : all)
                       + " }");
    QVERIFY(scene.isValid());
    auto *view = scene.find(QStringLiteral("view"));
    QVERIFY(view);
    auto *flickable = view->property("flickable").value<QQuickItem *>();
    QVERIFY(flickable);
    auto *list = scene.find(QStringLiteral("list"));
    const auto *bar = scene.find(QStringLiteral("bar"));
    const auto settle = [&] {
        for (int i = 0; i < 90; ++i)
            scene.step(16);
        QVERIFY(!view->property("dragging").toBool());
        QVERIFY(!view->property("moving").toBool());
        // on the way to a chosen tab it is the bar that moves
        const auto *strip = bar->property("strip").value<QObject *>();
        QVERIFY(strip && !strip->property("animating").toBool());
    };
    // Until nothing has moved for three frames. The time is that of the animations, and a page
    // takes 300 ms (TabMotion::duration).
    const auto comeToRest = [&] {
        constexpr int longest = 5000;
        const auto *strip = bar->property("strip").value<QObject *>();
        QVERIFY(strip);
        double last = flickable->property("contentX").toDouble();
        int still = 0;
        for (int waited = 0; still < 3; waited += 16) {
            QVERIFY2(waited < longest, "the pages do not come to rest after a stroke held up");
            scene.step(16);
            const double at = flickable->property("contentX").toDouble();
            const bool moves = at != last || view->property("dragging").toBool()
                    || view->property("moving").toBool() || strip->property("animating").toBool();
            still = moves ? 0 : still + 1;
            last = at;
        }
    };
    QTest::qWait(20);

    SwipePlayer player(scene.root()->window());
    QSignalSpy dragged(view, SIGNAL(draggingChanged()));
    QStringList wrong;
    int played = 0;
    for (const Swipe &swipe : swipes()) {
        if (swipe.around != around || swipe.rate != rate)
            continue;
        const QByteArrayView name(swipe.name);
        // The first move goes 10 px to the side and more down: Qt's list takes the finger then
        // (tst_tabbarviewswipes.cpp, slantThatTheListHasFirst())
        const bool listsFirst = around == Swipe::Outer && frames == 120
                && name == "slant 50ms 120Hz 60,-100";
        const int expected = listsFirst ? 0 : swipe.pages[platform];
        // Two moves past Qt's distance, 10 px here, and the Flickable drags, where the source
        // waits for 18
        const bool takenAsADrag = name == "jitter 50ms 120Hz 17,0";
        // where the frames lie decides how much of a quick swipe there is for the pages
        const bool quick = name.startsWith("swipe");
        for (const double phase : quick ? QList<double> { 0.25, 0.75 } : QList<double> { 0.25 }) {
            for (int attempt = 0;; ++attempt) {
                toFirst(scene);
                if (list)
                    list->setProperty("contentY", 0.0);
                player.draw();
                settle();
                if (QTest::currentTestFailed())
                    return;
                QVERIFY2(flickable->property("contentX").toDouble() == 0.0,
                         "not on the first page");
                scene.root()->setProperty("taps", 0);
                dragged.clear();

                player.play(swipe, QPointF(240, 150), frames, phase);
                SKIP_IF_ACTIVATION_LOST(scene);
                if (!player.heldUp())
                    break;
                if (attempt == 20)
                    QSKIP("The machine is too busy for a lift within 40 ms.");
                // It may turn the page all the same, where the machine came late with the lift
                // itself. Until the pages are there the bar has the first tab as the chosen one,
                // and toFirst() would change nothing.
                comeToRest();
                if (QTest::currentTestFailed())
                    return;
            }
            QCoreApplication::processEvents();
            settle();
            if (QTest::currentTestFailed())
                return;
            const QString what = QStringLiteral("%1, %2 of a frame, %3: ")
                                         .arg(QLatin1String(swipe.name)).arg(phase)
                                         .arg(QLatin1String(dragged.isEmpty() ? "never dragged"
                                                                              : "dragged"));
            const double at = flickable->property("contentX").toDouble() / 300;
            ++played;
            if (std::abs(at - expected) > 0.01)
                wrong << what + QStringLiteral("page %1, not %2").arg(at).arg(expected);
            const int taps = scene.root()->property("taps").toInt();
            if (expected != 0 && taps != 0)
                wrong << what + QStringLiteral("tapped");
            if (swipe.tapped && taps != (takenAsADrag ? 0 : 1))
                wrong << what + QStringLiteral("tapped %1 times").arg(taps);
        }
    }
    QVERIFY(played > 10);
    if (!wrong.isEmpty())
        qInfo("%d strokes, %d not as the source, an event at most %.1f ms late", played,
              int(wrong.size()), player.late());
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(u'\n')));
}
