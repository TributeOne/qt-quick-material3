// SPDX-License-Identifier: BSD-3-Clause
// Derived from material-components-android 1.14.0
// (https://github.com/material-components/material-components-android): the drag of its
// swipeable list item (ListItemLayout.java:303-318, 356-390, 447-455), on the
// release velocity of AndroidX customview 1.2.0 (ViewDragHelper.java:1557-1563), which is
// that of Android's VelocityTracker (android frameworks/native android-16.0.0_r1; SwipeVelocity
// in swipemotion.h), and the framework's fling limits (ViewConfiguration.java:240, 245; see
// swipemotion.h), with the press of the style's DragFilter, which follows the Flutter
// framework 3.47.9 (https://github.com/flutter/flutter; gesture/dragfilter.h).
// The copyright lines of the files it is derived from:
// Copyright 2025 The Android Open Source Project (mdc-android: listitem/ListItemLayout.java)
// Copyright 2018 The Android Open Source Project (androidx customview: ViewDragHelper.java)
// Copyright (C) 2006 The Android Open Source Project (android frameworks/base:
//     ViewConfiguration.java)
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. Copyright 2014 The Flutter
// Authors. Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and
// all changes are part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "gesture/dragfilter.h"
#include "swipemotion.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>

QT_BEGIN_NAMESPACE
class QPointingDevice;
QT_END_NAMESPACE

namespace Material3 {

class SwipeArea;

// The presses of a swipeable row as DragFilter sees them, the inside of SwipeArea.
//
// A press lands on what the app put into the row, a ListTile or a button, which keeps it
// and is tapped as ever. The area sees the events of those items before they do and follows
// the press; when it becomes the row's drag, the area takes the grab from the item, which
// tells canceled(), and from then on the events come to the area itself.
class SwipeInput : public DragFilter
{
public:
    explicit SwipeInput(SwipeArea *area);

    // An event of an item inside the area, before the item has it. Returns whether it is
    // kept from the item: when the area took the grab with it.
    bool filterChild(QPointerEvent *event);
    // An event of the area itself
    void filterOwn(QPointerEvent *event);
    // The area lost its grab while a press was followed
    void lose();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void grabKept() override;

    bool pressBegan(const QPointF &place) override;
    void tapLost() override { }
    bool dragBegan(const QPointF &place) override;
    bool dragMoved(const QPointF &place) override;
    bool tapEnded(const QPointF &) override { return true; }
    bool dragEnded(const QPointF &place) override;

private:
    // Returns whether the area has the grab of the point after the event
    bool handle(QPointerEvent *event);
    void watch(const QPointingDevice *device);

    SwipeArea *m_area;
    // The event being handled, while it is
    QPointerEvent *m_event = nullptr;
    double m_lastX = 0.0;
    // the release velocity along the row, in logical pixels a second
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
    QML_ELEMENT

public:
    explicit SwipeArea(QQuickItem *parent = nullptr);
    ~SwipeArea() override;

    // Whether a press may become a drag (the content's swipeEnabled, LIL:356-359)
    bool isInteractive() const { return m_interactive; }
    void setInteractive(bool interactive);
    bool isDragging() const { return m_dragging; }

signals:
    void interactiveChanged();
    void draggingChanged();
    // The drag began; moved by the pixels to the right since the last; ended with the
    // velocity in pixels a second to the right, as ViewDragHelper reports it (flingVelocity)
    void dragStarted();
    void dragMoved(qreal delta);
    void dragEnded(qreal velocity);

protected:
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
