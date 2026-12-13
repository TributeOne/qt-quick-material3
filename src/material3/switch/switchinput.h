// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages) and the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the tap and the horizontal drag of the Switch
// (switch.dart:841-874, 1054-1058; widgets/toggleable.dart:387-392) with the distances of
// the framework's recognizers (gestures/events.dart, gestures/recognizer.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQuick/QQuickItem>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtCore/QPointer>

QT_BEGIN_NAMESPACE
class QEventPoint;
class QPointerEvent;
QT_END_NAMESPACE

namespace Material3 {

class SwitchMotion;

// The presses of the control a switch belongs to, as the source's recognizers see them. The
// inside of SwitchMotion.
//
// It filters the events of the control, a Switch or SwitchDelegate of Qt's templates. The
// control stays the item that is pressed and has the grab, so that a list or a scroller of
// the app deals with a button as before; a pointer handler on it would take the grab away
// from it. The templates have a drag of their own, which begins after another distance and
// takes the place of the pointer over the indicator for the position, from which it also
// takes the new value. So:
// - Until a drag begins, the template is told of no move.
// - A press that began on the switch becomes a drag when it went more than 18 pixels
//   sideways, with a mouse more than 1 (flutter: gestures/events.dart:2552-2562,
//   gestures/constants.dart:65, 103). From then on no Flickable takes it.
// - A press that went more than 18 pixels in any direction is no tap any more (flutter:
//   gestures/recognizer.dart:721-737). The control's pressed and down stay true until the
//   release all the same: that is Qt's way for a switch, which keeps its press, and not the
//   source's. Only what is drawn and what the release does follow the source.
// - The release of a tap, and that of a drag that changes the value, go on to the template,
//   which toggles: toggled() comes once, then released() and clicked(), and a binding of
//   checked stays. Any other release is kept from it, and it tells canceled().
// - A Flickable takes a finger that moves after about half the distance the source's
//   recognizers wait for. So that it does not take a drag that is a little slanted, the
//   control keeps the grab from there on while the finger goes more sideways than up or
//   down, as Qt's own switch does.
class SwitchInput : public QObject
{
public:
    explicit SwitchInput(SwitchMotion *motion);

    QQuickItem *control() const { return m_control; }
    void setControl(QQuickItem *control);
    QQuickItem *area() const { return m_area; }
    void setArea(QQuickItem *area) { m_area = area; }
    void setMirrored(bool mirrored) { m_mirrored = mirrored; }

    // Whether a press is followed
    bool isBusy() const { return m_state != Idle && m_state != Over; }
    // The control has lost its press: what still comes of it is of no interest
    void abort();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    enum State {
        Idle,
        Pressed, // may become a tap or a drag
        Strayed, // too far for a tap, may still become a drag
        Dragging,
        Over, // taken away while the pointer is still down
    };

    bool filterMouse(QPointerEvent *event);
    bool filterTouch(QPointerEvent *event);
    void press(const QPointerEvent *event, const QEventPoint &point, bool touch);
    bool move(const QEventPoint &point);
    bool release();
    void keepGrab(bool keep);

    SwitchMotion *m_motion;
    QPointer<QQuickItem> m_control;
    QPointer<QQuickItem> m_area;
    bool m_mirrored = false;

    State m_state = Idle;
    bool m_touch = false;
    int m_pointId = -1;
    bool m_onSwitch = false;
    bool m_kept = false;
    double m_dragSlop = 0.0;
    QPointF m_start;
    double m_lastX = 0.0;
};

} // namespace Material3
