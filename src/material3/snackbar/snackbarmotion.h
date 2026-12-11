// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the entrance and exit animation of its SnackBar
// (snack_bar.dart, _SnackBarState), with the framework's curves and its CurvedAnimation
// (Flutter 3.41.7, https://github.com/flutter/flutter, animation/curves.dart and
// animation/animations.dart; the pinned 3.47.9 was not at hand).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "motion/easings.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton SnackBarMotion: the snack bar's animation as numbers. It is the inside of
// SnackBar and not an interface for apps; it may change with it at any time.
//
// Functions of their arguments alone. The bar has one number that runs, its progress: from
// 0 to 1 over the duration while it enters, back to 0 while it leaves, linearly
// (snack_bar.dart:519-530). What is drawn follows from it, differently for the two
// behaviors of the Material 3 bar (snack_bar.dart:877-896):
// - The fixed bar is the child of a box that has the share heightFactor() of the bar's
//   height and is aligned to its top: the bar rises. The curve is fastOutSlowIn in both
//   directions, and the bar does not fade.
// - The floating bar is the child of a box that has the share heightFactor() of its height
//   with its margins and is aligned to its bottom: the bar stands still and is uncovered
//   from below. The curve is easeInOutQuart while it enters; while it leaves the box
//   keeps its full height (Threshold(0), snack_bar.dart:605-609). The bar fades in over
//   Interval(0.4, 0.6, easeInCirc) and out along the same curve run backwards.
// The curves of Material 2 (snack_bar.dart:35, 37) are not here.
class SnackBarMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int transitionDuration MEMBER transitionDuration CONSTANT FINAL)
    Q_PROPERTY(int displayDuration MEMBER displayDuration CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    // The length of the entrance in milliseconds (_snackBarTransitionDuration,
    // snack_bar.dart:30, 525). The exit takes as long: the controller has no
    // reverseDuration (scaffold.dart:367-370).
    static constexpr int transitionDuration = 250;
    // How long a bar stays by default (_snackBarDisplayDuration, snack_bar.dart:31)
    static constexpr int displayDuration = 4000;

    // _snackBarHeightCurve (snack_bar.dart:32): Curves.fastOutSlowIn
    // (flutter 3.41.7: animation/curves.dart:1858)
    static constexpr Cubic heightCurve { 0.4, 0.0, 0.2, 1.0 };
    // _snackBarM3HeightCurve (snack_bar.dart:33): Curves.easeInOutQuart
    // (flutter 3.41.7: animation/curves.dart:1792)
    static constexpr Cubic floatingHeightCurve { 0.77, 0.0, 0.175, 1.0 };
    // _snackBarM3FadeInCurve (snack_bar.dart:36): Interval(0.4, 0.6) with
    // Curves.easeInCirc (flutter 3.41.7: animation/curves.dart:1606)
    static constexpr qreal fadeBegin = 0.4;
    static constexpr qreal fadeEnd = 0.6;
    static constexpr Cubic fadeCurve { 0.6, 0.04, 0.98, 0.335 };

    explicit SnackBarMotion(QObject *parent = nullptr);

    // The share of its height the box around the bar has, for a progress of 0..1.
    // reverseCurve says that the bar leaves and began to leave when it had fully entered:
    // only then the source takes the curve of the other direction; a bar that is closed
    // while it enters runs back on the curve it came on (flutter 3.41.7:
    // animation/animations.dart:396-399, 419-425).
    Q_INVOKABLE static qreal heightFactor(qreal progress, bool floating, bool reverseCurve);
    // The opacity of the bar with its shadow and its content
    Q_INVOKABLE static qreal opacity(qreal progress, bool floating);
};

} // namespace Material3
