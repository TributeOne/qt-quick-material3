// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): what its
// RawScrollbarState does with presses (widgets/scrollbar.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short reference: SB is flutter: widgets/scrollbar.dart.

#pragma once

#include "motion/animationcontroller.h"
#include "motion/motionclock.h"
#include "scrollbargeometry.h"

#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

namespace Material3 {

class ScrollbarLook;

// What a ScrollBar does with a press, and nothing an app uses: an item over the bar that takes
// the presses in the place of Qt's template, whose own thumb jumps under a press beside it and
// knows no page. ScrollbarLook makes it when the bar is first seen, and shows it as long as the
// bar is: a bar that is hidden takes no press. It writes what the template would, pressed and
// position, and position moves the list through Qt's attached object.
//
// - The thumb is dragged from the press on, by the way from the place of the press (SB:1638-
//   1705), and stops at the ends.
// - A mouse takes it where it is drawn, a finger in 48 by 48 around its middle as well
//   (SB:719-819). Beside the bar a finger has the row below too: the row gets the press and
//   a tap, and a finger that moves along the bar goes over to the thumb at the first pixel (a
//   recognizer without a distance to wait for, SB:2025): ScrollbarFinger.qml. A finger that some
//   item of the row keeps for itself (QQuickItem::keepTouchGrab()) stays there.
// - A press on the track beside the thumb scrolls by a page, not on iOS (SB:1850-1888). One
//   there does not reach the list while the bar is seen (SB:719-737).
// - Who else writes the list's place: every move of a drag writes where the thumb has to be,
//   whatever was written before it, so the drag has the last word. The beginning of a drag
//   writes too, hardly a hundredth of a pixel and back, which ends a flick of Qt's and lets an
//   app's scroller hear that somebody else has the list. A page that is scrolled ends when
//   somebody else writes.
class ScrollbarInput : public QQuickItem, private MotionClock::Client
{
    Q_OBJECT

public:
    // A page on the track (SB:1883-1887)
    static constexpr double pageDuration = 100.0;

    ScrollbarInput(ScrollbarLook *look, QQuickItem *bar);

    // Where the track and the thumb are, in the coordinates of the ScrollbarLook
    void setAreas(const QRectF &track, const QRectF &thumb);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseUngrabEvent() override;
    void touchEvent(QTouchEvent *event) override;
    void touchUngrabEvent() override;

    void itemChange(ItemChange change, const ItemChangeData &value) override;

private slots:
    void fingerPressed(const QPointF &place);
    void fingerDragged(const QPointF &place);
    void fingerReleased();

private:
    enum State {
        Idle,
        Beside, // a finger beside the bar: the row has the press
        OnTrack,
        Dragging,
    };

    void advance(double milliseconds) override;
    bool isRunning() const override { return m_page.running; }

    QPointF inLook(const QPointF &point) const;
    double along(const QPointF &place) const;
    bool press(const QPointF &place, bool touch);
    void beginDrag();
    void dragTo(double pointer);
    void release();
    void letGo();
    void page(double pointer);
    void write(double place, bool snap);

    ScrollbarLook *m_look;
    QQuickItem *m_bar;
    QPointer<QQuickItem> m_finger;
    State m_state = Idle;
    int m_pointId = -1;
    double m_pressed = 0.0; // where the pointer went down
    Scrollbar::Drag m_drag;

    AnimationController m_page { pageDuration };
    double m_pageFrom = 0.0;
    double m_pageTo = 0.0;
    double m_written = 0.0;
};

} // namespace Material3
