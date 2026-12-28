// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the state of its DrawerController (drawer.dart), and
// from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the fling of its
// AnimationController (animation/animation_controller.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive, which the Material library does not have for its drawer: which
// springs of the motion scheme open and close it, from Material's library for Jetpack
// Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/NavigationDrawer.kt). Copyright 2021 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
#pragma once

#include "motion/motionclock.h"
#include "spring/springsimulation.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QVariant>

#include <optional>

namespace Material3 {

// How far a drawer is out, 0 closed and 1 open, and what moves it. Not for apps: the inside of
// Drawer.qml.
//
// The source's DrawerController moves its drawer by nothing but AnimationController.fling()
// (drawer.dart:662, 681, 687), a critically damped spring of mass 1 and stiffness 500
// (flutter: animation/animation_controller.dart:40-43) whose end lies 0.01 beyond the
// controller's end (:780-782), so that the value, which is kept between 0 and 1 (:860),
// comes to its end at some speed and the way is over there. open() starts it with 1 a second
// and close() with -1 (drawer.dart:681, 687); a drawer that is let go faster than 365 pixels a
// second goes on with the velocity of the pointer, else it opens or closes as open() and
// close() do, by the half (:653-675). The controller's duration of 246 ms (:68, 523) moves
// nothing: a drawer that open() or close() moves the whole way is there after 296 ms.
//
// Material 3 Expressive (docs/decisions/0032). The source has no form of that level. When the
// theme around the object has it at the moment a way begins, with the numbers of Springs for
// Theme.motionScheme:
// - open() is the default spatial spring (compose material3: NavigationDrawer.kt:354, 173)
//   and close() the fast effects spring (:355, 182), each with the velocity the drawer has
//   (:270) and from where it is (:275). The expressive opening goes a little beyond 1 and
//   comes back: value is above 1 then, which Compose allows on purpose (:277-281).
// - settle() stays the source's. Compose has no spring of the scheme there either: the
//   default spatial one is meant for it (:352, 361), but the state has taken its animation
//   when it was made (:134-146), so that a drawer that is let go decays or takes a tween of
//   256 ms (:1354; compose foundation 1.12.0: gestures/AnchoredDraggable.kt:1062-1083). Which
//   of the two sides it goes to is the source's rule at both levels.
class DrawerMotion : public QObject, private MotionClock::Client
{
    Q_OBJECT
    // Above 1 only while a spring opens the drawer, or closes one that was beyond open
    Q_PROPERTY(qreal value READ value NOTIFY valueChanged FINAL)
    // The same between 0 and 1: what the scrim shows
    Q_PROPERTY(qreal position READ position NOTIFY valueChanged FINAL)
    // What the source's drawerCallback told last (drawer.dart:643-691): true from the moment
    // the drawer begins to open by itself and, while it is dragged, beyond the half
    Q_PROPERTY(bool drawerOpen READ isDrawerOpen NOTIFY drawerOpenChanged FINAL)
    Q_PROPERTY(bool moving READ isMoving NOTIFY movingChanged FINAL)
    // The whole milliseconds the last way that was begun takes, 0 for one that is over at once and
    // when there was no way to go
    Q_PROPERTY(int duration READ duration NOTIFY movingChanged FINAL)
    QML_ELEMENT

public:
    static constexpr double minFlingVelocity = 365.0; // drawer.dart:67
    // SpringDescription.withDampingRatio(mass: 1, stiffness: 500) (flutter:
    // animation/animation_controller.dart:40-43): the ratio 1, the damping 2 * sqrt(500)
    static constexpr SpringDescription flingSpring { 1.0, 500.0, 44.721359549995796 };
    // _kFlingTolerance (:45), how far the end of a fling lies beyond the end of the way
    static constexpr double flingTolerance = 0.01;

    explicit DrawerMotion(QObject *parent = nullptr);
    ~DrawerMotion() override;

    qreal value() const { return m_value; }
    qreal position() const { return qBound(0.0, m_value, 1.0); }
    bool isDrawerOpen() const { return m_drawerOpen; }
    bool isMoving() const { return m_way.has_value(); }
    int duration() const { return m_duration; }

    // open() and close() (drawer.dart:680-691)
    Q_INVOKABLE void open();
    Q_INVOKABLE void close();
    // A pointer came down on it: it stays where it is (drawer.dart:608-611)
    Q_INVOKABLE void hold();
    // The pointer moved it by this share of its width, positive to open (drawer.dart:643-651)
    Q_INVOKABLE void move(qreal share);
    // The pointer let it go with this velocity in pixels a second, positive to open, and it
    // is as wide (drawer.dart:653-675); 0 for one that let go without a drag (:613-622).
    // Returns whether it opens.
    Q_INVOKABLE bool settle(qreal velocity, qreal width);
    // Closed and at rest: the drawer was hidden
    Q_INVOKABLE void reset();

    // Writes a property of the drawer as Qt's own C++ does, open() among it: a binding that an
    // app gave the property stays, where a write from QML would remove it
    Q_INVOKABLE static void write(QObject *drawer, const QString &property, const QVariant &value);

signals:
    void valueChanged();
    void drawerOpenChanged();
    void movingChanged();

private:
    // A way to 0 or to 1: a fling, or a spring of the motion scheme
    struct Way
    {
        SpringSimulation simulation;
        double end;
        bool fling;

        // Where it is at a time in seconds, and whether it is over then
        double at(double time) const;
        bool isOver(double time) const;
    };

    void fling(bool opening, double velocity);
    void spring(bool opening, const SpringDescription &spring);
    void begin(const Way &way);
    double velocity() const;
    void setValue(double value);
    void setDrawerOpen(bool open);

    void advance(double milliseconds) override;
    bool isRunning() const override { return m_way.has_value(); }

    double m_value = 0.0;
    bool m_drawerOpen = false;
    std::optional<Way> m_way;
    double m_elapsed = 0.0;
    int m_duration = 0;
};

} // namespace Material3
