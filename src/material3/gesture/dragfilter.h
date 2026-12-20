// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the
// distances and the rules of its tap and horizontal drag recognizers (gestures/events.dart,
// gestures/recognizer.dart, gestures/monodrag.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQuick/QQuickItem>
#include <QtGui/QEventPoint>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtCore/QPointer>

QT_BEGIN_NAMESPACE
class QPointerEvent;
QT_END_NAMESPACE

namespace Material3 {

// The deadline of the source's tap recognizer, kPressTimeout (flutter: gestures/tap.dart:212,
// 343, gestures/constants.dart:14): a press that competes with a drag is shown, or counts,
// once it lasted that long. On the clock of the control that has it.
struct PressTimer
{
    static constexpr double timeout = 100.0;
    // how long it waits: the timeout unless a control sets another (a swipeable row's tapTimeout)
    double duration = timeout;

    void start() { elapsed = 0.0; }
    void stop() { elapsed = -1.0; }
    bool isRunning() const { return elapsed >= 0.0; }
    // Whether the timeout is over with these milliseconds, once; excess is the time since
    bool advance(double milliseconds, double *excess);

    double elapsed = -1.0;
};

// A press of a control that can be tapped and dragged sideways, as the source's recognizers
// see it: the base of what Switch and Slider do with a press.
//
// It filters the events of the control, which is one of Qt's templates. The control stays
// the item that is pressed and has the grab, so that a list or a scroller of the app deals
// with it as with a button; a pointer handler on it would take the grab away from it. The
// filter decides what the template hears of:
// - Until a drag begins, the template is told of no move.
// - A press becomes a drag when it went more than 18 pixels sideways, with a mouse more
//   than 1 (flutter: gestures/events.dart:2552-2562, gestures/constants.dart:65, 103). From
//   then on no Flickable takes it.
// - A press that went more than 18 pixels in any direction is no tap any more (flutter:
//   gestures/recognizer.dart:721-737), and its release is kept from the template.
// - A Flickable takes a finger that moves after about half the distance the source's
//   recognizers wait for. So that it does not take a drag that is a little slanted, the
//   control keeps the grab from there on while the finger does not go more up or down
//   than sideways, as Qt's own controls do. A scroller that takes the grab itself has to ask
//   QQuickItem::keepTouchGrab().
//   A control that is no part of the source's arena, as the swipeable list item of Material's
//   Android library, turns this off (setKeepsEarly()): it keeps the grab only from the start
//   of its drag on.
//
// The base follows fingers. What a mouse does is up to the control, which can hand it to
// press(), move() and release() too.
class DragFilter : public QObject
{
public:
    ~DragFilter() override;

    QQuickItem *control() const { return m_control; }
    void setControl(QQuickItem *control);

    // Whether a press is followed
    bool isBusy() const { return m_state != Idle && m_state != Over; }
    // The control has lost its press: what still comes of it is of no interest
    virtual void abort();

    // Whether a press at the place in the scene, for the item, is one that a filter follows as
    // a drag: the item, or one of its parents below the given one, is the control of a filter,
    // and the place is on the part it drags from (dragsFrom()). Such a control waits with its
    // pressed look itself (PressTimer); a row that holds back a finger's press (SwipeArea) hands
    // it such a press at once.
    static bool followsItsDrag(const QQuickItem *item, const QQuickItem *below,
                               const QPointF &scenePosition);

protected:
    enum State {
        Idle,
        Pressed, // may become a tap or a drag
        Strayed, // too far for a tap, may still become a drag
        Dragging,
        Over, // taken away while the pointer is still down
    };

    DragFilter() = default;

    bool eventFilter(QObject *watched, QEvent *event) override;

    // What the control does, with places in its coordinates. A press began; returns whether
    // a drag may come of it.
    virtual bool pressBegan(const QPointF &place) = 0;
    // The press is no tap any more
    virtual void tapLost() = 0;
    // The press is a drag from now on. The way up to here does not count for the source's
    // DragStartBehavior.start (flutter: gestures/monodrag.dart:806-809). These return whether
    // the move goes on to the template
    virtual bool dragBegan(const QPointF &place) = 0;
    virtual bool dragMoved(const QPointF &place) = 0;
    // The press ended as a tap or as a drag; returns whether the release goes on to the
    // template
    virtual bool tapEnded(const QPointF &place) = 0;
    virtual bool dragEnded(const QPointF &place) = 0;
    // and one that was neither
    virtual bool strayEnded() { return false; }
    // Whether a press at the place in the scene may become the control's drag: anywhere on it
    // unless a control says otherwise
    virtual bool dragsFrom(const QPointF &) const { return true; }

    // Whether the grab is kept before the drag begins, while the press goes more sideways than
    // up or down (see above); true unless a control says otherwise
    void setKeepsEarly(bool keeps) { m_keepsEarly = keeps; }
    // The distance after which a press of a mouse or a touchpad becomes a drag, and whether
    // it also has to have gone more sideways than up or down by then; 1 and no unless a
    // control says otherwise (a finger's and a pen's stay those above)
    void setPreciseDrag(double slop, bool sideways)
    {
        m_preciseSlop = slop;
        m_preciseSideways = sideways;
    }

    State state() const { return m_state; }
    // Whether the control's drag may still begin on the way from the press to the place: the
    // control drags, and the way goes at least as much sideways as up or down. At 45 degrees the
    // sideways drag wins (the early keep below has the same tie). The one direction test of the
    // filter: it is no distance; the drag itself begins only past the slop (moveTo()).
    bool mayDragAlong(const QPointF &place) const;
    bool isTouch() const { return m_touch; }
    // The point being followed
    int pointId() const { return m_pointId; }

    void press(const QPointerEvent *event, const QEventPoint &point, bool touch)
    {
        press(event, point, touch, point.position());
    }
    // Whether the move or the release is kept from the control
    bool move(const QEventPoint &point) { return moveTo(point.position()); }
    bool release(const QEventPoint &point) { return releaseAt(point.position()); }
    // The same with the place in the control's coordinates given, for a point of an event
    // that is delivered to another item, one inside the control
    void press(const QPointerEvent *event, const QEventPoint &point, bool touch,
               const QPointF &place);
    bool moveTo(const QPointF &place);
    bool releaseAt(const QPointF &place);
    // The control is about to keep the grab, before it tells Qt so: a control that filters
    // the events of the items inside it takes the grab from the one that has it here
    virtual void grabKept() { }

private:
    bool filterTouch(QPointerEvent *event);
    void keepGrab(bool keep);

    void forget();

    QPointer<QQuickItem> m_control;
    // the control as it is listed for followsItsDrag(), also while it is being destroyed
    const QQuickItem *m_listed = nullptr;
    QMetaObject::Connection m_destroyed;
    State m_state = Idle;
    bool m_touch = false;
    int m_pointId = -1;
    bool m_draggable = false;
    bool m_kept = false;
    bool m_keepsEarly = true;
    double m_dragSlop = 0.0;
    // kPrecisePointerHitSlop (flutter: gestures/constants.dart:103)
    double m_preciseSlop = 1.0;
    bool m_preciseSideways = false;
    // The drag needs more sideways than up or down travel
    bool m_sideways = false;
    QPointF m_start;
};

} // namespace Material3
