// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): when its RefreshIndicator comes,
// refreshes and goes (refresh_indicator.dart, RefreshIndicatorState).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line without a file name is one of refresh_indicator.dart, as in "(:486)".

#pragma once

#include "motion/motionclock.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

namespace Material3 {

// What RefreshIndicator.qml is built on: the states of a pull to refresh and the one number that
// moves through them. What is drawn follows from it there.
//
// Where a pull comes from are three values: whether a finger drags the list, how far it has been
// pulled since that began, and whether the list still scrolls. Unless one of them is set they are
// read from the target. A scroller of the app's that moves the target by itself knows them
// better: the app binds all three to it.
class RefreshPull : public QQuickItem, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *target READ target WRITE setTarget NOTIFY targetChanged FINAL)
    Q_PROPERTY(bool dragging READ isDragging WRITE setDragging NOTIFY draggingChanged FINAL)
    Q_PROPERTY(qreal dragDistance READ dragDistance WRITE setDragDistance
               NOTIFY dragDistanceChanged FINAL)
    Q_PROPERTY(bool scrolling READ isScrolling WRITE setScrolling NOTIFY scrollingChanged FINAL)
    Q_PROPERTY(Status status READ status NOTIFY statusChanged FINAL)
    Q_PROPERTY(bool allowsStretch READ allowsStretch NOTIFY statusChanged FINAL)
    Q_PROPERTY(qreal share READ share NOTIFY moved FINAL)
    Q_PROPERTY(qreal circleScale READ circleScale NOTIFY moved FINAL)
    QML_ELEMENT

public:
    // RefreshIndicatorStatus (:46-67), None for its null
    enum Status {
        None,
        Drag, // the list is pulled
        Armed, // so far that letting go refreshes
        Snap, // the circle goes to its place
        Refresh, // it turns, until finish()
        Done, // it shrinks
        Canceled // it goes back
    };
    Q_ENUM(Status)

    // The way to the maximum, as a share of the list's height (_kDragContainerExtentPercentage,
    // :23)
    static constexpr double extent = 0.25;
    // How much further than its place the circle can be pulled (_kDragSizeFactorLimit, :27)
    static constexpr double limit = 1.5;
    static constexpr double snapDuration = 150.0; // _kIndicatorSnapDuration, :31
    static constexpr double goneDuration = 200.0; // _kIndicatorScaleDuration, :35

    explicit RefreshPull(QQuickItem *parent = nullptr);
    ~RefreshPull() override;

    // The Flickable
    QQuickItem *target() const { return m_target; }
    void setTarget(QQuickItem *target);
    bool isDragging() const { return m_dragging; }
    void setDragging(bool dragging);
    qreal dragDistance() const { return m_distance; }
    void setDragDistance(qreal distance);
    bool isScrolling() const { return m_scrolling; }
    void setScrolling(bool scrolling);

    Status status() const { return m_status; }
    // Whether the list may stretch at its start: not while it is pulled and not armed, where the
    // circle is the answer to the finger (_handleIndicatorNotification(), :542-551)
    bool allowsStretch() const { return m_status != Drag; }
    // _positionController, 0 to 1: the circle is at its place at 1 / limit
    qreal share() const { return m_share; }
    // _scaleFactor
    qreal circleScale() const { return m_scale; }

    // Lets the circle come and asks for the refresh, as a pull does (show(), :664-672)
    Q_INVOKABLE void show();
    // The refresh has ended: the circle goes. Without effect while none runs: during Snap the app
    // has not been asked for it yet
    Q_INVOKABLE void finish();

signals:
    void targetChanged();
    void draggingChanged();
    void dragDistanceChanged();
    void scrollingChanged();
    void statusChanged();
    void moved();
    // The app has to load anew now, and calls finish() once it has
    void refresh();

private slots:
    void readMovement();
    void readPlace();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;

    void setStatus(Status status);
    void place(qreal share, qreal scale);
    void changeDragging(bool dragging);
    void changeDistance(qreal distance);
    void changeScrolling(bool scrolling);
    void begin();
    void pull();
    void letGo();
    void run(Status status);
    qreal contentY() const;
    qreal start() const;

    QPointer<QQuickItem> m_target;
    // Whether the three values come from the app
    bool m_told = false;
    bool m_dragging = false;
    qreal m_distance = 0.0;
    bool m_scrolling = false;

    Status m_status = None;
    qreal m_share = 0.0;
    qreal m_scale = 1.0;
    // What runs: the time since it began and the share it began at
    double m_elapsed = 0.0;
    qreal m_from = 0.0;
};

} // namespace Material3
