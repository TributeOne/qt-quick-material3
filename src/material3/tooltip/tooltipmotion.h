// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the defaults of its Tooltip (tooltip.dart), and from
// the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the times and the
// fade of its RawTooltip (widgets/raw_tooltip.dart), the rule of the tooltip's place
// (painting/geometry.dart) and the constants of its gestures (gestures/constants.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "motion/easings.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtCore/QSizeF>

namespace Material3 {

// The singleton TooltipMotion: the tooltip's times, its fade and the rule of its place as
// numbers. It is the inside of Tooltip and not an interface for apps; it may change with
// it at any time.
//
// The tooltip has one number that runs, its progress: from 0 to 1 while it fades in, back
// to 0 while it fades out, linearly, each in the share of its duration that is left of the
// way (flutter 3.47.9: animation/animation_controller.dart:660-665). The opacity follows
// from it by Curves.fastOutSlowIn in both directions, since the source's CurvedAnimation
// has no reverse curve (raw_tooltip.dart:27, 552-556; flutter 3.47.9:
// animation/animations.dart:433-435).
class TooltipMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int fadeInDuration MEMBER fadeInDuration CONSTANT FINAL)
    Q_PROPERTY(int fadeOutDuration MEMBER fadeOutDuration CONSTANT FINAL)
    Q_PROPERTY(int waitDuration MEMBER waitDuration CONSTANT FINAL)
    Q_PROPERTY(int showDuration MEMBER showDuration CONSTANT FINAL)
    Q_PROPERTY(int exitDuration MEMBER exitDuration CONSTANT FINAL)
    Q_PROPERTY(int longPressTimeout MEMBER longPressTimeout CONSTANT FINAL)
    Q_PROPERTY(qreal touchSlop MEMBER touchSlop CONSTANT FINAL)
    Q_PROPERTY(qreal verticalOffset MEMBER verticalOffset CONSTANT FINAL)
    Q_PROPERTY(qreal screenMargin MEMBER screenMargin CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    // The fade in and the fade out, in milliseconds (_kDefaultAnimationStyle,
    // flutter 3.47.9: widgets/raw_tooltip.dart:28-29)
    static constexpr int fadeInDuration = 150;
    static constexpr int fadeOutDuration = 75;
    // Curves.fastOutSlowIn (raw_tooltip.dart:27; flutter 3.47.9: animation/curves.dart:1867)
    static constexpr Cubic curve { 0.4, 0.0, 0.2, 1.0 };

    // The defaults of Tooltip, in milliseconds: how long a mouse waits before it shows the
    // tooltip (_defaultWaitDuration, tooltip.dart:431), how long it stays after a long
    // press or a tap is released (_defaultShowDuration, tooltip.dart:429), and after the
    // mouse left (_defaultExitDuration, tooltip.dart:430)
    static constexpr int waitDuration = 0;
    static constexpr int showDuration = 1500;
    static constexpr int exitDuration = 100;

    // How long a finger is held before a long press is recognized (kLongPressTimeout,
    // flutter 3.47.9: gestures/constants.dart:29), and how far it may move before that, as
    // a tap may (kTouchSlop, gestures/constants.dart:65; gestures/recognizer.dart:721-737)
    static constexpr int longPressTimeout = 500;
    static constexpr qreal touchSlop = 18.0;

    // The distance of the tooltip's near edge to the center of its target
    // (_defaultVerticalOffset, tooltip.dart:426), and the least distance to the window's
    // edges (positionDependentBox's margin, flutter 3.47.9: painting/geometry.dart:47)
    static constexpr qreal verticalOffset = 24.0;
    static constexpr qreal screenMargin = 10.0;

    explicit TooltipMotion(QObject *parent = nullptr);

    // The opacity of the tooltip for a progress of 0..1
    Q_INVOKABLE static qreal opacity(qreal progress);

    // The top left corner of a tooltip of childSize in a window of size, for the target's
    // center (positionDependentBox, flutter 3.47.9: painting/geometry.dart:41-67): below
    // the center by verticalOffset where it fits, at least screenMargin from the bottom,
    // else above where it fits there, and preferBelow decides where it fits on both sides
    // or on neither; vertically clamped to the margin on the side it is on. Centered on
    // the target and clamped to the margin from the left and right edges; centered in the
    // window when it leaves less than the two margins.
    Q_INVOKABLE static QPointF position(QSizeF size, QSizeF childSize, QPointF target,
                                        qreal verticalOffset, bool preferBelow);

    // Whether an item does something with every item that becomes its child, so that a
    // child that is there for the tooltip only would change what is seen: a layout gives it
    // a cell, a container with this content counts it as an entry, a pane is as large as
    // the only child of its content. Qt has no public way to tell them that a child is none
    // of theirs (QQuickItemPrivate::setTransparentForPositioner()). A type made of one of
    // Qt's is known as well; a layout an app wrote itself is not.
    Q_INVOKABLE static bool usesChildren(QQuickItem *item);
};

} // namespace Material3
