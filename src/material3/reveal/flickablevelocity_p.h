// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): when its
// VelocityTracker takes a finger for stopped (gestures/velocity_tracker.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQuick/QQuickItem>
#include <QtCore/QElapsedTimer>
#include <QtCore/QVariant>

namespace Material3 {

// The velocity with which a finger lets a Flickable go, for a part that brings the content to rest
// itself. Flickable is used by its properties, since its class is private in Qt.
//
// A Flickable's horizontalVelocity and verticalVelocity are those of the last step of the content,
// and they are kept while the finger rests: they turn to 0 only when the movement ends, and
// `dragging` ends before that (Qt 6.11.3: qquickflickable.cpp, viewportAxisMoved(),
// movementEnding() and handleReleaseEvent(), which looks for a rest only for its own flick). In the
// source a finger that has not moved for more than 40 ms has stopped, and has no velocity
// (velocity_tracker.dart:142, 181; on iOS and macOS 350 and 423).
//
// The size of a velocity that counts stays Flickable's, not that of the source's fit over the last
// movements. The clock is the program's, as the source's, and starts when the content moves, which
// may be up to a frame after the finger did.
//
// A part that sees the input events can go by their times instead, with moved(time) and
// hasRested(time): how long the finger itself rested, however long the program takes to draw. A
// program that stands still for more than 40 ms before the lift otherwise takes a finger that moved
// up to it for one that rested. The source's clock can be exchanged for the same reason
// (velocity_tracker.dart:151-154, GestureBinding.samplingClock.stopwatch()). A part uses one of the
// two ways and not both.
class FlickableVelocity
{
public:
    // The content was moved, and not by the part itself: to be called at each contentXChanged() or
    // contentYChanged()
    void moved() { m_sinceMove.start(); }
    // The finger moved at this time, the timestamp() of the event. Not for the lift, and not for an
    // event that tells the same place once more. The latter is no rule of the source: there each
    // move event is a sample, also at the same place (gestures/monodrag.dart:666), and a finger
    // that is told to rest has a velocity of 0 by the fit over the last samples. Here such an event
    // leaves the Flickable a velocity, so the rest has to go on through it
    void moved(quint64 time)
    {
        m_sinceMove.start();
        m_time = time;
    }
    // The velocity at a release, in units a second in the direction of contentX or contentY: to be
    // called as the Flickable's `dragging` ends
    qreal atRelease(const QQuickItem *flickable, Qt::Orientation orientation) const
    {
        if (!flickable || !m_sinceMove.isValid() || m_sinceMove.elapsed() > stoppedTime)
            return 0.0;
        return flickable
                ->property(orientation == Qt::Vertical ? "verticalVelocity" : "horizontalVelocity")
                .toReal();
    }

    // _assumePointerMoveStoppedMilliseconds (velocity_tracker.dart:142)
    static constexpr qint64 stoppedTime = 40;

    // Whether a finger that is lifted at this time, that of the event, had stopped or never moved.
    // A lift before the last movement had no rest. Events without a time have 0 for one, and where
    // either has none the program's clock decides
    bool hasRested(quint64 time) const
    {
        if (!m_sinceMove.isValid())
            return true;
        if (time == 0 || m_time == 0)
            return m_sinceMove.elapsed() > stoppedTime;
        return time > m_time && time - m_time > quint64(stoppedTime);
    }

private:
    QElapsedTimer m_sinceMove;
    quint64 m_time = 0; // of the event that moved the finger last
};

} // namespace Material3
