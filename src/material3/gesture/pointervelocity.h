// SPDX-License-Identifier: BSD-3-Clause
// Derived from Android's VelocityTracker (android frameworks/native android-16.0.0_r1,
// https://android.googlesource.com/platform/frameworks/native: libs/input/VelocityTracker.cpp,
// include/input/VelocityTracker.h), as AndroidX customview 1.2.0
// (https://developer.android.com/jetpack/androidx; androidx/customview/widget/
// ViewDragHelper.java) reads it at a release, with the fling limits of the Android framework
// (https://android.googlesource.com/platform/frameworks/base at 1cdfff555f4a:
// core/java/android/view/ViewConfiguration.java).
// Copyright (C) 2012 The Android Open Source Project (android frameworks/native:
//     VelocityTracker.cpp, VelocityTracker.h)
// Copyright 2018 The Android Open Source Project (androidx customview: ViewDragHelper.java)
// Copyright (C) 2006 The Android Open Source Project (android frameworks/base:
//     ViewConfiguration.java)
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: VT android frameworks/native android-16.0.0_r1: libs/input/
// VelocityTracker.cpp, VTH the same tag's include/input/VelocityTracker.h, VDH androidx
// customview 1.2.0: androidx/customview/widget/ViewDragHelper.java, VC android frameworks/base
// 1cdfff555f4a: core/java/android/view/ViewConfiguration.java.

#pragma once

#include "composevelocity.h"
#include "fingerway.h"
#include "scrollfling.h"

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QElapsedTimer>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtGui/QTransform>

#include <optional>

QT_BEGIN_NAMESPACE
class QPointerEvent;
class QPointingDevice;
class QWheelEvent;
QT_END_NAMESPACE

namespace Material3 {

// The velocity of a drag at its release, as ViewDragHelper takes it from Android's
// VelocityTracker: every event of the press goes to the tracker (VDH:1089, 1223), and at the
// lift computeCurrentVelocity(1000, max) gives the velocity in positions a second
// (VDH:1557-1559), which fling() then clamps as clampMag does. It is the tracker's default
// strategy for a position, LSQ2 (VT:68-71), from the times of the events, not from the clock:
// a drag that QTest or the stepped clock times has the velocity of its times. Positions here
// are logical pixels, the tracker's are device pixels; the velocity is in logical pixels a
// second, as the thresholds of the parts that use it are (the swipeable list item's and the
// side sheet's, taken at the density 3.0, docs/decisions/0025).
// - A press begins anew (ACTION_DOWN clears the tracker, VT:284-288) with its position; a move
//   adds one (VT:298-300). A move more than 40 ms after the last one, ASSUME_POINTER_STOPPED_TIME
//   (VT:83), drops what came before (VT:249-257) and begins with itself. A move at the time of
//   the last one replaces it (VT:400-408).
// - Of the samples only the last 20 (HISTORY_SIZE, VTH:176) within 100 ms of the newest one
//   (HORIZON, VTH:221; dropped at each addition, VT:415-419) count.
// - The velocity is the slope at the newest sample of the least-squares fit of a polynomial of
//   degree 2 to the positions over their age, unweighted (Weighting NONE, VT:177-179), solved as
//   the tracker's optimized fit does (VT:603-646); with two samples the degree falls to 1, the
//   least-squares line (VT:661-667, solveLeastSquares VT:482-596, which here is the plain slope);
//   with one there is none (VT:661-667). The tracker computes in float, this in double.
// - A lift adds no movement and keeps the velocity, unless it came more than 40 ms after the
//   last move: then the pointer counts as stopped, and there is none (VT:309-330). No velocity
//   counts as 0, as ViewDragHelper reads it then.
class PointerVelocity
{
public:
    // Positions at times in whole milliseconds of the events (Qt's events have no finer
    // times; the tracker fits nanoseconds). A time that wraps (QEventPoint::timestamp() is an
    // unsigned long, 32 bits on some platforms, about 49.7 days) gives one wrong velocity.
    void press(qint64 milliseconds, double position);
    void move(qint64 milliseconds, double position);
    // The velocity at a lift at the time, in positions a second; 0 without one
    double release(qint64 milliseconds) const;

    // ASSUME_POINTER_STOPPED_TIME (VT:83), HISTORY_SIZE (VTH:176), HORIZON (VTH:221)
    static constexpr qint64 stoppedTime = 40;
    static constexpr int historySize = 20;
    static constexpr qint64 horizon = 100;

    // The framework's minimum and maximum fling velocities, 50 and 8000 dp a second (VC:240,
    // 245), that ViewDragHelper clamps a velocity to (VDH:1556-1564). These are dp:
    // ViewDragHelper reads them scaled to pixels (getScaledMinimumFlingVelocity and
    // getScaledMaximumFlingVelocity, VDH:406-407), so they are logical pixels a second here.
    static constexpr double minFlingVelocity = 50.0;
    static constexpr double maxFlingVelocity = 8000.0;
    // A velocity as ViewDragHelper reports it: 0 below the minimum, at most the maximum
    // (clampMag, VDH:1556-1564)
    static double fling(double velocity);

private:
    struct Movement
    {
        qint64 time;
        double position;
    };
    void add(qint64 milliseconds, double position);
    std::optional<double> velocity() const;

    QList<Movement> m_movements;
    // the time of the last event that added a movement (mLastEventTime, VT:257)
    std::optional<qint64> m_last;
};

// ReleaseVelocity: the velocity at its release of a press that began on an item, in the
// scene's logical pixels a second on both axes, from PointerVelocity (above), as the tracker
// gives it to ViewDragHelper, before its clamp (fling()). The inside of the style's parts
// that drag with Qt's pointer handlers, which tell no event's time, and not an interface for
// apps.
//
// It listens to the item's window, which hears of every event before Qt Quick merges the moves
// of a frame (its touch compression) and before the item's handlers do: at the handler's
// release the velocity of that release is there. One press at a time, of a mouse's left button,
// a finger or a pen. A press that begins a sequence, of any device, on the item or elsewhere,
// ends the one that is followed (whose release may never come to this window) and sets the
// velocity to 0; when it lies on the item, it is followed. A finger pressed on the item while
// no press is followed is followed too; a point pressed elsewhere that comes to the item is not,
// nor is a second finger pressed while the first is followed. The velocity is 0 from a press
// until the followed release, at a release that is not followed (the place decides) and after a
// press that was canceled, as ViewDragHelper releases a canceled drag (VDH:1367-1371).
//
// tracker chooses whose velocity it is: ReleaseVelocity.Android, PointerVelocity, unless it is
// set otherwise, or ReleaseVelocity.Compose, ComposeVelocity (composevelocity.h), the tracker of
// Jetpack Compose's own drags, for what a component of Material 3 Expressive hands a spring.
// ReleaseVelocity.Flutter is the velocity of a drag's end as the drag recognizer of the
// Flutter framework tells it, for the Material 3 level of a component that is ported from the
// Material library (flutter 3.47.9: gestures/monodrag.dart, gestures/velocity_tracker.dart).
// Its tracker is the fit of Compose's (composevelocity.h says how near), so the estimator is
// that one; what differs is what it is fed and what counts:
// - every event of the press is fed, from the press on, also before the drag begins
//   (monodrag.dart:656-666), where Compose's drag leaves out what came before its begin;
// - the velocity counts only as a fling: faster than 50 a second, and further than the hit
//   slop of the device, 1 with a mouse and 18 with a finger or a pen, within the samples of
//   the fit; otherwise there is none (monodrag.dart:942-947 with gestures/constants.dart:90,
//   65, 103, and gestures/events.dart:2552-2563). It is at most 8000 a second
//   (monodrag.dart:954-955, constants.dart:95).
// On every platform: the trackers of iOS and macOS that the framework has are those of its
// scroll views (flutter 3.47.9: widgets/scroll_configuration.dart:213-229), and a drag that is
// no scroll view's has VelocityTracker.withKind (monodrag.dart:95-96).
// ReleaseVelocity.ScrollView is the velocity with which the source's scroll views are let go
// (scrollfling.h), by the platform of setScrollPlatform(). It is for what brings a Flickable to
// rest itself, asks x or y as `dragging` ends, and hears of it after this has heard of the release:
// - it is told by the fingers' places in the item, as it lay in the scene when they were pressed
//   (flutter: gestures/hit_test.dart, the transform of the press);
// - every finger pressed on the item is followed, a second one too, and a release has the velocity
//   of the finger that was lifted (monodrag.dart:413, 875-899). A Flickable ends its drag
//   with the finger its events name first, and of several in one event that one is told;
// - two fingers on a touchpad are a finger as well, from Qt::ScrollBegin on, whose way is the sum
//   of the pixel deltas (monodrag.dart:656-667; touchpadpan.h says what Qt sends). They lift with
//   Qt::ScrollEnd or the first Qt::ScrollMomentum; the update before that one was the momentum's
//   begin and does not count. The momentum itself has no velocity here;
// - a canceled press is let go as a lifted one is (monodrag.dart:724-726): the recognizer of the
//   source ends the drag there with the velocity it has;
// - liftedWay() is the way of the finger that was lifted (fingerway.h), none for a mouse, a
//   pen or a touchpad, and none after the next press.
// Only the one that is chosen is fed. One that is chosen while a press is followed leaves that
// press: its release has no velocity.
//
// Android's is fed every event of the press, as ViewDragHelper feeds it. Compose's is fed as
// Compose's drag feeds it (compose foundation 1.12.0: gestures/Draggable.kt, with the flags of
// that version, ComposeFoundationFlags.kt:184, 220): nothing until the drag begins; then the
// press, at its own time, and the event with which the drag began (Draggable.kt:970-971,
// 1102-1110, 1132-1150), and every move after it (Draggable.kt:1095). What the pointer did
// between the press and the begin of the drag never reaches it. The one who drags tells the
// begin with startDrag(), in the handler of the event that began it; a press that is lifted
// without it has no velocity. Known differences: the drag begins where Qt's handler begins
// it, after its drag threshold (VerticalDrag: 1 px with a mouse, 18 px with a finger) and,
// along one axis, once the way goes mostly along that axis, not after Compose's touch slop,
// so another event can be the first; and Compose
// leaves out a move at which the pointer is at the same place of the dragged thing as
// before (Draggable.kt:1092-1095), which is not known here.
class ReleaseVelocity : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *item READ item WRITE setItem NOTIFY itemChanged FINAL)
    Q_PROPERTY(qreal x READ x NOTIFY velocityChanged FINAL)
    Q_PROPERTY(qreal y READ y NOTIFY velocityChanged FINAL)
    Q_PROPERTY(Tracker tracker READ tracker WRITE setTracker NOTIFY trackerChanged FINAL)
    QML_ELEMENT

public:
    enum Tracker { Android, Compose, Flutter, ScrollView };
    Q_ENUM(Tracker)

    explicit ReleaseVelocity(QObject *parent = nullptr);
    ~ReleaseVelocity() override;

    QQuickItem *item() const { return m_item; }
    void setItem(QQuickItem *item);
    qreal x() const { return m_x; }
    qreal y() const { return m_y; }
    Tracker tracker() const { return m_tracker; }
    void setTracker(Tracker tracker);
    // Whose scroll view ReleaseVelocity.ScrollView is
    void setScrollPlatform(ScrollFling::Platform platform);
    // Of a scroll view: the way of the finger that was lifted last, and whether there was no other
    // one on the item since it came down
    const FingerWay &liftedWay() const { return m_liftedWay; }
    bool wasAlone() const { return m_alone; }
    // Of a scroll view: whether the last pointer event in the window was of two fingers on
    // a touchpad, or of their momentum, wherever they are and wherever their scroll began. Known
    // before the item hears of that event. Not where the system tells of no phases, as iOS does.
    bool isPanned() const { return m_panned; }

    // The drag of the press that is followed begins, with the event that is being handled:
    // Compose's tracker is fed from here on (see above). Nothing for Android's.
    Q_INVOKABLE void startDrag();
    // No velocity: what moves now is no press that is followed (two fingers on a touchpad)
    Q_INVOKABLE void reset();

signals:
    void itemChanged();
    void trackerChanged();
    void velocityChanged();
    // Of a scroll view alone, and sent before the item hears of the event. pressed(): a finger came
    // down on the item, or two on a touchpad; wasAlone() says if it is the first. lifted(): once
    // after any number of these, when the last finger is up or canceled, and also when the item
    // is hidden, deleted, taken out of its window or not followed any longer, or its window is
    // hidden. Where the item itself is deleted it comes from its destroyed(), and item() is null.
    // Out of its window, or in the destructor of what it lies in, the item is hidden, and it comes
    // at once. Straight from one window into another it stays visible: it comes with the next turn
    // of the event loop. Two fingers on a touchpad go on after the item was hidden: it comes with
    // their end.
    // The item may be deleted in a slot of these, and this with it. As with any signal of an item,
    // it is to be deleted later where it is told because the item is hidden.
    void pressed();
    void lifted();
    void pannedChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void watchWindow();
    void releaseUnfollowed(const QPointerEvent *event);
    void setVelocity(qreal x, qreal y);
    double flutterFling(const ComposeVelocity &tracker, qint64 time) const;
    // A finger of a scroll view, or a touchpad's two, which have no id
    struct Finger
    {
        const QPointingDevice *device;
        int id;
        // from the scene to the item, at the press
        QTransform toItem;
        ScrollFling x;
        ScrollFling y;
        FingerWay way;
        // since the last sample, on the program's clock
        QElapsedTimer sinceMove;
    };
    static constexpr int touchpad = -1;
    void followFingers(const QPointerEvent *event);
    void followTouchpad(const QWheelEvent *event);
    Finger *finger(const QPointingDevice *device, int id);
    void pressFinger(const QPointingDevice *device, int id, qint64 time, QPointF scenePos);
    void moveFinger(Finger *finger, qint64 time, QPointF position);
    void lift(Finger *finger);
    void tellLifted();
    void tellHidden();

    QPointer<QQuickItem> m_item;
    QPointer<QQuickWindow> m_window;
    QMetaObject::Connection m_windowChanged;
    // the press being followed: its device, its point and whether it is a mouse's
    const QPointingDevice *m_device = nullptr;
    int m_pointId = -1;
    bool m_mouse = false;
    Tracker m_tracker = Android;
    PointerVelocity m_trackerX;
    PointerVelocity m_trackerY;
    ComposeVelocity m_composeX;
    ComposeVelocity m_composeY;
    // For Compose's tracker: the press and the last event of the press that is followed,
    // until its drag begins, and whether it has begun
    struct Event
    {
        qint64 time = 0;
        QPointF position;
    };
    Event m_down;
    Event m_latest;
    bool m_moved = false;
    bool m_dragging = false;
    // For a scroll view's
    ScrollFling::Platform m_scrollPlatform = ScrollFling::Android;
    QList<Finger> m_fingers;
    QPointF m_pan;
    FingerWay m_liftedWay;
    bool m_alone = true;
    // one came down with the event that is being handled; pressed() was told, lifted() not yet
    bool m_cameDown = false;
    bool m_toldDown = false;
    bool m_panned = false;
    qreal m_x = 0.0;
    qreal m_y = 0.0;
};

} // namespace Material3
