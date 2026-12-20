// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): what its
// RawTooltip shares between all tooltips (widgets/raw_tooltip.dart): the list of the open
// ones, which one hover keeps, the global pointer route that a press anywhere dismisses
// them by, and Escape, which its WidgetsApp handles (widgets/app.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtCore/QPointer>

namespace Material3 {

// The inside of Tooltip, and nothing an app uses: it may change with Tooltip.qml at any
// time. Each tooltip has one; together they are what the source keeps in statics of
// RawTooltip.
//
// - active: the tooltip is shown or about to be (its timer runs, or a finger is on its
//   target). While a tooltip is active, the window of its target is watched: every press
//   in it, by any pointer, is told by pressed(), before Qt Quick delivers it, as the
//   source's global pointer route sees every PointerDownEvent
//   (raw_tooltip.dart:665-684, 795-798).
// - shown: the tooltip is not dismissed (raw_tooltip.dart:475, 570-584). dismissAll()
//   asks every shown tooltip to dismiss itself; dismissOthers() asks the shown ones that
//   are not hovering, which a tooltip calls when a mouse enters its target
//   (raw_tooltip.dart:738-759).
// - Escape in a window that no item with the focus takes (it reaches the window's root
//   item) dismisses every shown tooltip and is taken when there was one, as the Focus at
//   the root of the source's app does (flutter 3.47.9: widgets/app.dart:1781-1791).
// - claimedPoint: the id of the point of a touch screen or a stylus whose long press on
//   the target was recognized, -1 for none. The source's long press wins the gesture
//   arena then, and every other recognizer of that pointer is rejected, the target's tap
//   among them (flutter 3.47.9: gestures/long_press.dart:641-647,
//   gestures/arena.dart): here the item that holds the exclusive grab of the point is told
//   of a canceled press when the point is released, before the release is delivered,
//   and loses the grab, so that the release does not reach it: a button is not clicked.
//   Until then it gets the moves of the point and shows its press. Handlers keep their
//   grabs.
// - releaseTaken(): whether the target or an item in it held the exclusive grab of the
//   last point of a touch screen or a stylus that was released: the tap of triggerMode
//   tap belongs to the tooltip only when the target did not take it, as the source's tap
//   recognizer loses the arena to one of the child's, a button's, which comes first
//   (flutter 3.47.9: gestures/arena.dart).
// - touchWasLast(): whether the last pointer event in the window of the target came from a
//   finger or a stylus. When a finger is lifted, Qt Quick hovers the item below it for a
//   moment as if a mouse were there, and HoverSensor reports it (Qt 6.11.3); a tooltip
//   does not take that for a mouse that enters, as the source's mouse region never sees
//   a finger (flutter 3.47.9: rendering/mouse_tracker.dart:302).
// - Which tooltip a mouse hovers is asked of the place of the mouse that the watcher saw
//   last, since Qt Quick tells the target that a mouse enters before it tells another
//   that the mouse left it, where the source's mouse tracker tells every exit first
//   (raw_tooltip.dart:744-748).
class TooltipCoordinator : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *target READ target WRITE setTarget NOTIFY targetChanged FINAL)
    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged FINAL)
    Q_PROPERTY(bool shown MEMBER m_shown NOTIFY shownChanged FINAL)
    Q_PROPERTY(bool hovering MEMBER m_hovering NOTIFY hoveringChanged FINAL)
    Q_PROPERTY(int claimedPoint MEMBER m_claimedPoint NOTIFY claimedPointChanged FINAL)
    QML_ELEMENT

public:
    explicit TooltipCoordinator(QObject *parent = nullptr);
    ~TooltipCoordinator() override;

    QQuickItem *target() const { return m_target; }
    void setTarget(QQuickItem *target);
    bool isActive() const { return m_active; }
    void setActive(bool active);

    // Asks every shown tooltip to dismiss itself; whether there was one
    // (RawTooltip.dismissAllToolTips, raw_tooltip.dart:484-495)
    Q_INVOKABLE static bool dismissAll();
    // Asks every shown tooltip but this one that is not hovering to dismiss itself;
    // whether there was one (raw_tooltip.dart:749-755)
    Q_INVOKABLE bool dismissOthers();
    Q_INVOKABLE bool releaseTaken() const;
    // Whether the last pointer event in the window of the target came from a finger or a
    // stylus (see above)
    Q_INVOKABLE bool touchWasLast() const;
    // Whether a press that a swipeable row held back goes to the window again right now: a
    // finger's touch on the target that ends and begins again in that moment is the same
    // touch (gesture/pressreplay.h)
    Q_INVOKABLE static bool pressGivenAgain();

signals:
    void targetChanged();
    void activeChanged();
    void shownChanged();
    void hoveringChanged();
    void claimedPointChanged();
    // A press in the window of the target, at a point of the scene; mouse is true for a
    // mouse or a touch pad, which hover, and false for a finger or a stylus
    void pressed(QPointF scenePosition, bool mouse);
    // The tooltip is asked to dismiss itself
    void dismissRequested();

private:
    friend class TooltipWindowWatcher;

    void watchWindow();
    // Whether a mouse keeps this tooltip: one hovers it and was last seen over the target
    bool keptByMouse() const;

    QPointer<QQuickItem> m_target;
    bool m_active = false;
    bool m_shown = false;
    bool m_hovering = false;
    int m_claimedPoint = -1;
};

} // namespace Material3
