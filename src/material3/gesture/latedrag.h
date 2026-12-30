// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): which of the
// recognizers of a finger wins (gestures/arena.dart, gestures/monodrag.dart,
// gestures/recognizer.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "fingerway.h"

#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

QT_BEGIN_NAMESPACE
class QEvent;
QT_END_NAMESPACE

namespace Material3 {

// A finger that is lifted before its drag has reached the Flickable.
//
// A window hands on one move of a finger a frame, the last one (Qt 6.11.3:
// qquickdeliveryagent.cpp, compressTouchEvent()). With the first one past the platform's distance
// a Flickable only makes up its mind: it keeps the grab, and the item under the finger hears that
// move as before (qquickflickable.cpp, drag(), filterPointerEvent()). With the second one it says
// dragging, from there on it moves its content. A quick swipe has one: the Flickable forgets it at
// the lift, and what is under the finger is clicked. The source's pages have had the finger by
// then.
//
// So whoever has the Flickable in it asks at the lift: did the Flickable make up its mind, or did
// the finger leave it before, and would the finger be its in the source? What the Flickable says is
// asked of it, not guessed, so that all it goes by holds here too: an item that keeps the grab, and
// that a mouse does not drag. One that no finger can drag has none: not interactive, or with
// nothing to scroll.
//
// At the end of its content a Flickable that does not go beyond it leaves a finger that goes on
// against the end to what is under it, however slow it is. In the source the view has that one as
// any other, moves nothing, and nothing is tapped: so the lift ends that one too.
class LateDrag
{
public:
    void setView(QQuickItem *view, Qt::Orientation orientation);

    // For childMouseEventFilter() of an item around the Flickable, before anything else. True once,
    // with the lift of such a finger. The way is the finger's, rivals are who else has heard
    // it, alone says that no other one was down.
    bool endsWith(QQuickItem *receiver, const QEvent *event, const FingerRivals &rivals,
                  const FingerWay &way, bool alone);

private:
    bool isAgainstTheEnd(const FingerWay &way) const;

    QPointer<QQuickItem> m_view;
    Qt::Orientation m_orientation = Qt::Horizontal;
    // What the Flickable made of the finger since its press, or that it hears it no more
    bool m_decided = false;
};

} // namespace Material3
