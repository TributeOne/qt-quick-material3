// SPDX-License-Identifier: BSD-3-Clause
// Derived from material-components-android 1.14.0
// (https://github.com/material-components/material-components-android): the drag of its
// swipeable list item (ListItemLayout.java:303-318, 356-390, 447-455), on the
// release velocity of AndroidX customview 1.2.0 (ViewDragHelper.java:1556-1564), which is
// that of Android's VelocityTracker (android frameworks/native android-16.0.0_r1; PointerVelocity
// in gesture/pointervelocity.h), and the framework's fling limits (ViewConfiguration.java:240,
// 245; see gesture/pointervelocity.h), with the press of the style's DragFilter, which follows the Flutter
// framework 3.47.9 (https://github.com/flutter/flutter; gesture/dragfilter.h), and the delayed
// press of the framework's views in a scrolling container (View.java:18172-18183,
// 18290-18299).
// The copyright lines of the files it is derived from:
// Copyright 2025 The Android Open Source Project (mdc-android: listitem/ListItemLayout.java)
// Copyright 2018 The Android Open Source Project (androidx customview: ViewDragHelper.java)
// Copyright (C) 2006 The Android Open Source Project (android frameworks/base:
//     ViewConfiguration.java, View.java, ViewGroup.java, FrameLayout.java)
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. Copyright 2014 The Flutter
// Authors. Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and
// all changes are part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "gesture/dragfilter.h"
#include "motion/motionclock.h"
#include "swipemotion.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>

#include <memory>

QT_BEGIN_NAMESPACE
class QPointingDevice;
class QTouchEvent;
QT_END_NAMESPACE

namespace Material3 {

class SwipeArea;

// How many moves of its fingers the window's record keeps (TouchRecord in swipearea.cpp), for the
// tests
qsizetype keptMoves(QQuickWindow *window);

// The presses of a swipeable row as DragFilter sees them, the inside of SwipeArea.
//
// A press lands on what the app put into the row, a ListTile or a button, which keeps it
// and is tapped as ever. The area sees the events of those items before they do and follows
// the press; when it becomes the row's drag, the area takes the grab from the item, which
// tells canceled(), and from then on the events come to the area itself.
//
// A finger's press waits before the item has it (the tap timeout, see SwipeArea): the area
// keeps it with the grab, and it gives it to the window again once it lasted 100 ms, or at a
// lift before, followed by the lift; a drag or a list that takes the touch first drops it.
class SwipeInput : public DragFilter, private MotionClock::Client
{
public:
    explicit SwipeInput(SwipeArea *area);
    ~SwipeInput() override;

    // An event of the item inside the area the event is for, before the item has it. Returns
    // whether it is kept from the item: when the area took the grab with it.
    bool filterChild(QQuickItem *item, QPointerEvent *event);
    // An event of the area itself
    void filterOwn(QPointerEvent *event);
    // The area lost its grab while a press was followed
    void lose();
    void abort() override;
    // How long a finger's press is held from the item, in milliseconds (SwipeArea::tapTimeout)
    double tapTimeout() const { return m_tapTimer.duration; }
    void setTapTimeout(double milliseconds) { m_tapTimer.duration = milliseconds; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void grabKept() override;

    bool pressBegan(const QPointF &place) override;
    void tapLost() override;
    bool dragBegan(const QPointF &place) override;
    bool dragMoved(const QPointF &place) override;
    bool tapEnded(const QPointF &) override { return true; }
    bool dragEnded(const QPointF &place) override;

private:
    // Returns whether the area has the grab of the point after the event
    bool handle(QPointerEvent *event);
    void watch(const QPointingDevice *device);

    // Whether the press of the event, which began a press that is followed, is held from the
    // item; it is held when it is a finger's, the window's record has it and the item does not
    // follow its own drag
    bool hold(QQuickItem *item, QPointerEvent *event);
    // The held press goes to the window, as Qt's Flickable gives a press it delayed
    // (QQuickFlickablePrivate::replayDelayedPress), and then the given lift, if any
    void replay(QTouchEvent *lift = nullptr);
    // The held press goes to the window again kept from the items inside the row, for what lies
    // behind it and around it, and the row lets the touch go: a finger that went past the slop
    // in a direction the row does not take
    void handOn();
    void drop();

    // MotionClock::Client: the tap timeout runs on the clock of the small motions
    void advance(double milliseconds) override;
    bool isRunning() const override { return m_tapTimer.isRunning(); }

    SwipeArea *m_area;
    // A finger's press held from the item it was for, as the window had it
    std::unique_ptr<QTouchEvent> m_held;
    QPointer<QQuickItem> m_heldFor;
    PressTimer m_tapTimer;
    // while the held press, and its lift, go through the window
    bool m_replaying = false;
    // while it goes to what is behind the row instead (handOn())
    bool m_handingOn = false;
    // The event being handled, while it is
    QPointerEvent *m_event = nullptr;
    double m_lastX = 0.0;
    // the release velocity along the row, in logical pixels a second, from every move the window
    // got, also those Qt Quick merged into one (TouchRecord in swipearea.cpp)
    SwipeVelocity m_tracker;
    double m_velocity = 0.0;
    QMetaObject::Connection m_watch;
};

// The item of a SwipeableListItem that holds its content and its reveal layouts and follows
// the presses on them, and nothing an app uses: it may change with SwipeableListItem at any
// time.
//
// A finger's press becomes the row's drag when it went more than 18 pixels sideways, the slop
// of the style's DragFilter, which Switch and Slider have as well and which agrees with the
// scrollers around the row. The original captures the content after the framework's touch slop
// of 8 dp (ViewDragHelper.java:1426-1442, ViewConfiguration.java:191). A mouse's press takes
// that 8, and only when it went more sideways than up or down by then (SwipeInput's
// constructor): a desktop's click with a little jitter stays a click. From the start of the
// drag on, the way up to there does not count (ViewDragHelper.java:1151-1173, saveLastMotion).
//
// One press at a time: a second finger, or a mouse during a finger, is not followed. A press is
// followed until it ends, also when another item takes it (QPointingDevice::grabChanged()).
//
// The area keeps the touch once the drag began, and from then on for good
// (QQuickItem::keepTouchGrab(), or keepMouseGrab() for a mouse): a Flickable around the row,
// or a scroller of the app that asks keepTouchGrab() of the item that has the touch, leaves it
// alone then. Before that it keeps nothing, unlike Switch and Slider (DragFilter's
// setKeepsEarly()): a finger that goes up or down far enough for a Flickable before it went 18
// pixels sideways, slanted or turned, is the list's, which takes it as it takes it from a
// button.
//
// A drag that is taken away (a popup, the window, an app's ungrabTouchPoints()) ends here as a
// release without a velocity, which decides by the place alone: this project's choice where the
// source is silent. The source says only that an up or a cancel in the row's intercept
// cancels the drag helper (ListItemLayout.java:306-310), not where a captured content goes
// then; a row left half swiped would be worse.
//
// A finger's press waits 100 ms before the item in the row has it: Android's view inside a
// scrolling container shows its press only after the tap timeout (android frameworks/base
// 1cdfff555f4a: core/java/android/view/View.java:18172-18183, PFLAG_PREPRESSED and
// mPendingCheckForTap; core/java/android/view/ViewConfiguration.java:132, TAP_TIMEOUT 100). The
// row is such a view: isInScrollingContainer() (View.java:18290-18299) asks the parents, the
// original's row is a FrameLayout (mdc-android ListItemLayout.java:84), which says no
// (core/java/android/widget/FrameLayout.java:384-386), and the list above it a plain ViewGroup,
// which says yes (core/java/android/view/ViewGroup.java:8090-8092). The area holds the press with
// the grab until then, keeping nothing against a list (no keepTouchGrab()), on the clock of the
// small motions (MotionClock, which tests step), and gives it to the window again, which delivers
// it as ever; a lift before gives the press and then the lift, a tap; a drag, a list that takes
// the touch or a canceled touch first drops it, and the item never had it. A stray past the slop,
// in a direction the row's drag does not go (more up or down than sideways,
// DragFilter::mayDragAlong(), or any on a row that cannot be swiped), hands it on: the press goes
// to the window again past the row's items, for the handlers behind the row and around it, which
// the held press kept from them (Qt ends a press's delivery where a filtering parent takes it),
// and the row lets the touch go (SwipeInput::handOn()). After the press was given again, the row
// follows it only while the area or an item inside it has its grab. The press given again is a
// copy of the window's own event sent by the program: it is not spontaneous (QEvent::spontaneous()
// is false) and has the timestamp of the finger's press, 100 ms old by then. That is the mark by
// which an event filter of the window or of the application tells it from a finger's press; one
// that skips such events sees each press once (at a lift before the timeout the lift is given
// again too). Here the delay is the row's, also outside a list, where the original asks the
// parents: rows are made for lists. Not delayed:
// - a mouse's press: Android's delay is for touch; a desktop's click shows at once;
// - a press that is not spontaneous itself, one that a scroller around held and gives again: a
//   second 100 ms would add up with the first;
// - a press on the part of a control that follows its own drag with the style's DragFilter (a
//   Slider, the switch of a Switch or a SwitchListTile): it waits with its pressed look itself
//   (PressTimer) and keeps its drag early. A press beside the switch, on a SwitchListTile's
//   title, is held;
// - a press that the window had together with other fingers, or that the window's record
//   (TouchRecord in swipearea.cpp) did not see as an event of the window itself: the area
//   cannot give such a press again.
// An app's scroller that holds presses itself is told to hand the row's press over at once
// (pressAtOnce in docs/components.md): the row has it at once, only the item inside it waits.
//
// An item inside the row that keeps the grab itself keeps it. A Switch or a Slider in the
// content keeps its sideways drag, with a finger and with a mouse: it keeps the grab before the
// row's slop is reached (with a finger from Qt's start drag distance on, DragFilter's early keep;
// with a mouse after 1 pixel), and the row then lets the press go
// (tst_swipeablelistitem.cpp, controlInTheContent).
class SwipeArea : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(bool interactive READ isInteractive WRITE setInteractive NOTIFY
                       interactiveChanged FINAL)
    Q_PROPERTY(bool dragging READ isDragging NOTIFY draggingChanged FINAL)
    Q_PROPERTY(int tapTimeout READ tapTimeout WRITE setTapTimeout NOTIFY tapTimeoutChanged FINAL)
    QML_ELEMENT

public:
    explicit SwipeArea(QQuickItem *parent = nullptr);
    ~SwipeArea() override;

    // Whether a press may become a drag (the content's swipeEnabled, LIL:356-359)
    bool isInteractive() const { return m_interactive; }
    void setInteractive(bool interactive);
    bool isDragging() const { return m_dragging; }
    // How long a finger's press waits before the item has it, in milliseconds: the original's
    // tap timeout of 100 ms by default (ViewConfiguration.java:132, TAP_TIMEOUT), which an app
    // may lengthen
    int tapTimeout() const { return int(m_input.tapTimeout()); }
    void setTapTimeout(int milliseconds);

signals:
    void interactiveChanged();
    void tapTimeoutChanged();
    void draggingChanged();
    // The drag began; moved by the pixels to the right since the last; ended with the
    // velocity in pixels a second to the right, as ViewDragHelper reports it (flingVelocity)
    void dragStarted();
    void dragMoved(qreal delta);
    void dragEnded(qreal velocity);

protected:
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    bool childMouseEventFilter(QQuickItem *item, QEvent *event) override;
    void touchEvent(QTouchEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void touchUngrabEvent() override;
    void mouseUngrabEvent() override;

private:
    friend class SwipeInput;
    void setDragging(bool dragging);

    SwipeInput m_input;
    bool m_interactive = true;
    bool m_dragging = false;
};

} // namespace Material3
