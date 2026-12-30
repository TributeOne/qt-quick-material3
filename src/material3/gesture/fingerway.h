// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): which of the
// recognizers of a finger wins (gestures/arena.dart, gestures/monodrag.dart,
// gestures/recognizer.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtCore/QPointF>
#include <QtCore/QSizeF>
#include <QtCore/Qt>

#include <optional>

QT_BEGIN_NAMESPACE
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// The way of one finger since its press, from every move of it, and where it first counted as a
// drag: more than 18 pixels along an axis, or in any direction, after which it is no tap
// (kTouchSlop, gestures/constants.dart:65; gestures/monodrag.dart:1027-1032,
// gestures/recognizer.dart:721-737). Those are measured as the scene has them, along the item's
// axes; the way itself is in the item's own pixels (gestures/monodrag.dart:693-704).
class FingerWay
{
public:
    // scale: how long a pixel of the item is in the scene, along x and along y. standstill: how
    // far a finger has to go to move the content again after it has stood, 0 without
    void press(QPointF position, QSizeF scale = QSizeF(1.0, 1.0), double standstill = 0.0);
    void move(qint64 milliseconds, QPointF position);

    // The number of the move that first went so far along x or y, or in any direction; 0 without
    int beganAlong(Qt::Orientation axis) const { return axis == Qt::Vertical ? m_y : m_x; }
    int began() const { return m_any; }
    // What moves the content, from there on. The way up to there does not count
    // (DragStartBehavior.start, gestures/monodrag.dart:806-809).
    QPointF sinceBegan() const { return QPointF(m_alongX.sum, m_alongY.sum); }
    // The same from the press on. It counts where the view was on its way: what is in it hears no
    // finger then (widgets/scrollable.dart:846-855, 1038), so the drag has no rival and begins with
    // the press. Not so with a list or other pages around the view: they hear the finger as well.
    QPointF sincePress() const { return QPointF(m_wholeX.sum, m_wholeY.sum); }
    // And as the finger has gone it
    QPointF whole() const { return m_last - m_press; }

private:
    // A scroll view's drag along one axis (ScrollDragController, widgets/scroll_activity.dart).
    // It has stood still as it begins.
    struct Drag
    {
        void begin(qint64 milliseconds);
        void move(qint64 milliseconds, double offset, double standstill);

        double sum = 0.0;
        std::optional<double> sinceStop;
        qint64 moved = 0;
    };

    QPointF m_press;
    QPointF m_last;
    QSizeF m_scale { 1.0, 1.0 };
    double m_standstill = 0.0;
    Drag m_alongX;
    Drag m_alongY;
    Drag m_wholeX;
    Drag m_wholeY;
    int m_moves = 0;
    int m_x = 0;
    int m_y = 0;
    int m_any = 0;
};

// Whether the item is a Flickable whose counterpart in the source takes a finger that way. With
// nothing to scroll a view hears none (widgets/scroll_physics.dart:218-227): so do a Flickable, one
// around a Column (SingleChildScrollView) and a TableView (TwoDimensionalScrollView). A ListView
// and a GridView that go down hear it all the same, by the physics the source gives them where the
// app says nothing, no controller among it (widgets/scroll_view.dart:142-147).
bool scrolls(const QQuickItem *item, Qt::Orientation axis);

// Who else hears a finger that comes down on a view. In the source those there are at the press
// hear of its moves (gestures/binding.dart:432-439): so this is asked then, and keeps no item. One
// that loses its room before the finger has gone 18 px gives it up there
// (widgets/scrollable.dart:780-785), and counts here.
struct FingerRivals
{
    // Between what the finger came down on and the view: one that goes the view's way, which has
    // the finger before it, and one that goes across
    bool insideAlong = false;
    bool insideAcross = false;
    // Around the view, the same: whichever way it goes, the view's drag waits for the 18 px
    bool aroundAlong = false;
    bool aroundAcross = false;
};

// pressed: what the finger came down on, the view itself or an item in it. Which way another one
// goes is its way in the scene.
FingerRivals rivalsOf(const QQuickItem *view, Qt::Orientation orientation,
                      const QQuickItem *pressed);

// Whether the drag of a view is its finger's. Of the scroll views under a finger that is the first
// one along whose axis it has gone 18 pixels, and of two with the same move the inner one. A
// Flickable takes a finger at the platform's drag distance, and of the moves between two frames
// it hears the last one only (Qt 6.11.3: qquickflickable.cpp, drag()), so the finger may be
// another's.
bool isDragOf(Qt::Orientation orientation, const FingerRivals &rivals, const FingerWay &way);

} // namespace Material3
