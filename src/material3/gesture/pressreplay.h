// SPDX-License-Identifier: BSD-3-Clause
#pragma once

namespace Material3 {

// Whether a finger's press that a swipeable row held back goes to the window again right now
// (SwipeArea), and nothing an app uses. While it does, the row takes the passive grabs of the
// finger's point from the pointer handlers that had its first press, through an event of its own
// (Qt would take them at the press itself, Qt 6.11.3: QQuickWindow::event()), and the press
// gives them back as it reaches them again, in the same turn: a handler is inactive for that
// moment and then active again. A tooltip
// that times its long press from the finger's press keeps its time through that moment
// (Tooltip.qml), as Android's view counts its long press from the real press, not from the
// end of the tap timeout (android frameworks/base 1cdfff555f4a: core/java/android/view/
// View.java:31499-31511).
class PressReplay
{
public:
    PressReplay() { ++depth(); }
    ~PressReplay() { --depth(); }
    PressReplay(const PressReplay &) = delete;
    PressReplay &operator=(const PressReplay &) = delete;

    static bool isRunning() { return depth() > 0; }

private:
    static int &depth()
    {
        static int replays = 0;
        return replays;
    }
};

} // namespace Material3
