// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the
// vertical drag of its gesture recognizers as a pan on a touchpad feeds it
// (gestures/monodrag.dart, gestures/events.dart), with what its macOS embedder makes of the
// system's scroll events (engine/src/flutter/shell/platform/darwin/macos/framework/Source/
// FlutterViewController.mm).
// Copyright 2013 The Flutter Authors (FlutterViewController.mm). Copyright 2014 The Flutter
// Authors. Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration
// and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: MD flutter: gestures/monodrag.dart, FVC flutter 3.47.9:
// engine/src/flutter/shell/platform/darwin/macos/framework/Source/FlutterViewController.mm.

#pragma once

#include "pointervelocity.h"

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQml/qqmlregistration.h>
#include <QtGui/QWheelEvent>
#include <QtCore/QPointer>

#include <memory>
#include <optional>

namespace Material3 {

// TouchpadPan: two fingers on a touchpad as a vertical drag. The inside of VerticalDrag, and
// not an interface for apps.
//
// The source's embedder turns the system's scroll events that have a phase into a pan of a
// pointer of the kind trackpad (FVC:606-625, 699-702), and the drag recognizers take that
// pointer as they take a finger (MD:441-448, 654-727). Qt hands the same events on as wheel
// events with a phase and a pixel delta (QWheelEvent::phase(), pixelDelta()), which an item
// hears and a handler in QML does not tell. This item makes the drag of them.
//
// What Qt sends. Its macOS plugin (Qt 6.11.3, qtbase: src/plugins/platforms/cocoa/
// qnsview_mouse.mm, scrollWheel:) does not hand the system's phases on one to one. It keeps
// the end of the fingers' scroll back when the system's momentum follows, so that the end
// comes after the momentum, and it knows that only from the event that waits in the queue
// behind it. There are three orders:
// - Fingers that lift at rest, no momentum: Qt::ScrollBegin (the fingers come down; when they
//   move only then, the system's own begin follows as a Qt::ScrollUpdate), Qt::ScrollUpdate
//   for every move, Qt::ScrollEnd at the lift.
// - Fingers that lift in the move, and the momentum's begin waits in the queue: the end of
//   the fingers' scroll is dropped; the momentum's begin comes as one more Qt::ScrollUpdate,
//   with a delta, the rest of the momentum as Qt::ScrollMomentum, and Qt::ScrollEnd only when
//   the momentum has died out, up to seconds after the lift.
// - Fingers that lift in the move, and the momentum's begin is not in the queue yet:
//   Qt::ScrollEnd at the lift, and then the momentum as a scroll of its own: its begin as a
//   Qt::ScrollBegin with a delta, Qt::ScrollMomentum, Qt::ScrollEnd.
// The source's embedder sees the system's phases themselves and drops the momentum
// (FVC:617-625).
//
// What this item makes of them:
// - Qt::ScrollBegin is the pointer coming down: pressed(), at the place of the cursor.
//   Whoever uses the pan answers there whether it may drag, by setting blocked; a blocked pan
//   is not taken at all, and released() follows at once.
// - Qt::ScrollUpdate adds its vertical pixel delta to the pan. The delta is the way of the
//   fingers as the system reports it (its scrollingDeltaY, which is the source's pan too,
//   FVC:716-726), downward positive. The drag begins once the sum of the deltas is beyond
//   kTouchSlop, 18, the slop of a trackpad (flutter: gestures/events.dart:2552-2563,
//   MD:697-705): started(). The way up to there is not counted (MD:797-812); every further
//   delta is moved().
// - The fingers lift with Qt::ScrollEnd, or with the first Qt::ScrollMomentum, whichever comes
//   first: ended() with the velocity of the pan in pixels a second, downward positive, over
//   the times of its events (MD:656-667, 875-899), from PointerVelocity as ReleaseVelocity
//   takes a finger's; or released() when the drag had not begun (MD:753-770). At a
//   Qt::ScrollMomentum the update before it was the momentum's begin: it does not count for
//   the velocity, and a drag that only it began ends without one.
// - The momentum after a pan that was taken is taken as well and moves nothing: every
//   Qt::ScrollMomentum up to its Qt::ScrollEnd, and after a Qt::ScrollEnd at the lift a
//   Qt::ScrollBegin with a delta when a Qt::ScrollMomentum follows it. Such a begin is held
//   back until the next event tells what it is. Fingers that come down in the move begin
//   with a delta too, and a Qt::ScrollUpdate follows them: the begin is then sent to the
//   window again, before the update, and is a press like any other. A begin without a delta
//   is fingers that come down at rest, and a press at once.
// - A wheel event without a phase, a mouse wheel, is not taken: in the source it is a pointer
//   signal and no drag (flutter: widgets/scrollable.dart:954-965). Nor is a pan whose begin
//   this item did not get, because something above it took it.
// A second begin within a pan is none (FVC:648-658). The delta of a begin is dropped, as the
// embedder adds only those of the updates (FVC:716-720).
//
// A pan that this item took stays its own until it ends, with its momentum. Qt Quick sends a
// wheel event to the items under the cursor (Qt 6.11.3, qtdeclarative: src/quick/util/
// qquickdeliveryagent.cpp, deliverSinglePointEventUntilAccepted()), and there is no grab for
// it; the cursor stands still while what the pan moves goes away under it. So from the begin
// it took to the end of the pan this item filters the wheel events of its window. In the
// source the pointer of a pan is the recognizer's from its begin to its end (MD:441-448).
//
// A pan whose item is hidden or disabled or leaves its window ends there, as the source
// cancels a drag (flutter: widgets/scrollable.dart:895-909, widgets/scroll_activity.dart:
// 444-447): ended() without a velocity, or released() before the drag had begun. What is
// left of the pan then goes to what lies under the cursor.
//
// Known deviation from the source: the momentum's first event after fingers that lift in the
// move, when it comes as a Qt::ScrollUpdate, is moved() as a move of the fingers is, since
// nothing in Qt's event tells the two apart before the next event; the source's pan has
// ended by then.
//
// Qt tells phases on macOS only (Qt 6.11, QWheelEvent::phase()); elsewhere this item takes
// nothing.
class TouchpadPan : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(bool blocked READ blocked WRITE setBlocked NOTIFY blockedChanged FINAL)
    QML_ELEMENT

public:
    // kTouchSlop (flutter: gestures/constants.dart:65)
    static constexpr qreal slop = 18.0;

    explicit TouchpadPan(QQuickItem *parent = nullptr);

    bool blocked() const { return m_blocked; }
    void setBlocked(bool blocked);

signals:
    void blockedChanged();
    void pressed(qreal x, qreal y);
    void released();
    void started();
    void moved(qreal delta);
    void ended(qreal velocity);

protected:
    void wheelEvent(QWheelEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    enum class State {
        None,
        // the fingers are down
        Possible,
        Accepted,
        // they have lifted and the momentum runs: up to its end
        Coasting,
        // the scroll has ended: a momentum may begin
        Ended,
        // a begin with a delta after the end: the next event tells whether it is a momentum
        Tentative,
    };
    // an update that may turn out to be the momentum's begin
    struct Update
    {
        qint64 time;
        qreal delta;
    };

    void setState(State state);
    bool take(QWheelEvent *event);
    void update(qint64 time, qreal delta);
    void lift(qint64 time, bool momentum);
    void cancel();

    State m_state = State::None;
    bool m_blocked = false;
    // the window whose wheel events are filtered: the item's while a pan is its own
    QPointer<QQuickWindow> m_filtered;
    // the sum of the deltas since the begin, the source's pan
    qreal m_pan = 0.0;
    // the last update, which the tracker has not got yet
    std::optional<Update> m_last;
    // the begin that is held back
    std::unique_ptr<QWheelEvent> m_begin;
    PointerVelocity m_tracker;
};

} // namespace Material3
