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
class FlickableVelocity
{
public:
    // The content was moved, and not by the part itself: to be called at each contentXChanged() or
    // contentYChanged()
    void moved() { m_sinceMove.start(); }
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

private:
    QElapsedTimer m_sinceMove;
};

} // namespace Material3
