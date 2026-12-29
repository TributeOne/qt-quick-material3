// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the way of a
// row that makes room in its SliverReorderableList (widgets/reorderable_list.dart); from
// Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the elevation of the dragged item of its
// ReorderableListView (reorderable_list.dart) and of its Material (material.dart); and, for the
// Material 3 Expressive form, from Jetpack Compose Material 3 1.5.0
// (https://github.com/androidx/androidx): the dragged look of its ListItem (ListItem.kt,
// ListItemDefaults.kt, tokens/ReorderListTokens.kt, tokens/ListTokens.kt,
// tokens/ElevationTokens.kt).
// Copyright 2014 The Flutter Authors (the framework), Copyright 2013 The Flutter Authors
// (material_ui). Used under the BSD 3-Clause License. Copyright 2021, 2022 and 2025 The Android
// Open Source Project (Jetpack Compose). Used under the Apache License 2.0. For both see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: RL is flutter: widgets/reorderable_list.dart, MR is reorderable_list.dart.

#pragma once

#include "motion/animationcontroller.h"
#include "motion/easings.h"
#include "spring/springcontroller.h"

#include <QtQuick/QQuickItem>
#include <QtGui/QColor>
#include <QtQml/qqmlregistration.h>

namespace Material3 {

// The shift of one row of a ReorderableListView along the list while another row is dragged, and
// nothing an app uses. It is one more transformation of the app's row, the outermost, so what
// the app has set on the row, a place that the list animates, a scale, stays the app's; the
// place the list knows of the row is the old one, as in the source (RL:1298, 1381-1385).
class ReorderShift : public QQuickTransform
{
    Q_OBJECT

public:
    explicit ReorderShift(QObject *parent = nullptr) : QQuickTransform(parent) { }

    static constexpr double duration = 250.0; // RL:1339

    void setHorizontal(bool horizontal);
    // The way to another place, from where the row is now, or there at once
    // (updateForGap(), RL:1333-1368)
    void moveTo(double target, bool animate);
    // In its own place at once (resetGap(), RL:1371-1379)
    void reset();
    double target() const { return m_target; }
    double value() const;
    bool isRunning() const { return m_way.running; }
    void advance(double milliseconds);

    void applyTo(QMatrix4x4 *matrix) const override;

private:
    AnimationController m_way { duration };
    double m_from = 0.0;
    double m_target = 0.0;
    bool m_horizontal = false;
};

// What is behind a dragged row at a moment, and nothing an app uses.
//
// Material 3 (MR:484-494): the elevation goes to 6 and back along easeInOut with the 250 ms in
// which the row is picked up and dropped. The source's Material does not show that value but
// moves to it itself, in 200 ms along fastOutSlowIn (material.dart:515-524,
// constants.dart:39), and starts anew at every frame, since every frame gives it another end; so
// the shadow is slow to come and is not gone when the row is dropped. That is kept: what each
// frame adds depends on how long it was, here as there.
//
// Material 3 Expressive: the container of a dragged ListItem of Compose, tertiaryContainer with
// corners of 16 and an elevation of 8 (tokens/ReorderListTokens.kt, tokens/ListTokens.kt:84). The
// color goes there by the spring DefaultEffects, the shape and the elevation by FastSpatial
// (ListItem.kt:1503-1505), and back when the row is let go.
class ReorderProxyMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal elevation READ elevation NOTIFY moved FINAL)
    // How far the container is on its way to the Expressive look, 0 with Material 3
    Q_PROPERTY(qreal colorShare READ colorShare NOTIFY moved FINAL)
    Q_PROPERTY(qreal shapeShare READ shapeShare NOTIFY moved FINAL)
    QML_ELEMENT
    QML_UNCREATABLE("the motion of a dragged row is its ReorderableListView's")

public:
    explicit ReorderProxyMotion(QObject *parent = nullptr);

    static constexpr double proxyElevation = 6.0; // MR:489
    static constexpr double elevationDuration = 200.0; // constants.dart:39
    static constexpr double expressiveElevation = 8.0; // tokens/ElevationTokens.kt:36-37

    qreal elevation() const;
    qreal colorShare() const { return m_color.value(); }
    qreal shapeShare() const { return m_shape.value(); }

    // A color between two, as the source's springs mix them
    Q_INVOKABLE static QColor mixed(const QColor &from, const QColor &to, qreal share);

    // The row is picked up, or let go; the level is that of the theme around the object, asked
    // when it is picked up. At once when nobody sees it.
    void lift(const QObject *themed, bool animate);
    void drop(bool animate);
    // At rest, with nothing behind the row
    void reset();
    // The time that passed, and then the value of the source's animation, from 0 to 1, that
    // belongs to it: the order of the source's frame, in which the tickers come before the build
    void advance(double milliseconds, double animation);
    bool isRunning() const;

signals:
    void moved();

private:
    double materialElevation() const;

    bool m_expressive = false;
    // Material's own way to the elevation it was given last
    double m_from = 0.0;
    double m_to = 0.0;
    double m_elapsed = elevationDuration;
    SpringController m_color;
    SpringController m_shape;
};

} // namespace Material3
