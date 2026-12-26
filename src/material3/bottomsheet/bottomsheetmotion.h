// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the motion of its modal bottom sheet
// (bottom_sheet.dart, BottomSheet, _ModalBottomSheet and ModalBottomSheetRoute), with the
// framework's curve Split, its CurvedAnimation, its AnimationController and the barrier
// curve of its ModalRoute (Flutter 3.47.9, https://github.com/flutter/flutter,
// animation/curves.dart, animation/animations.dart, animation/animation_controller.dart,
// widgets/routes.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "motion/easings.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton BottomSheetMotion: the modal bottom sheet's motion as numbers. It is the
// inside of BottomSheet and not an interface for apps; it may change with it at any time.
//
// Functions of their arguments alone. The sheet has one number that runs, its progress:
// the value of the source's route animation, from 0 to 1 while the sheet opens, back to 0
// while it closes, linearly, and set by a drag while the sheet is dragged
// (bottom_sheet.dart:314). What is drawn follows from it:
// - the sheet's top lies at the height of the sheet times value() above the bottom edge
//   (bottom_sheet.dart:653-655, 849-860)
// - the barrier has barrierShare() of its color's opacity (bottom_sheet.dart:1264-1270)
//
// value() bends the progress by a Split, which stands for the three curves the source
// puts between its route animation and the sheet (bottom_sheet.dart:711-797):
// - split 0: before any drag, legacyDecelerate in both directions (bottom_sheet.dart:31,
//   721-725); Split(0) is that curve itself
// - split 1: during a drag, the route animation itself (bottom_sheet.dart:764-773);
//   Split(1) is linear
// - split p: after a drag that ended with the sheet going back up at the progress p,
//   Split(p, endCurve: legacyDecelerate) (bottom_sheet.dart:775-797, 799-807). A drag that
//   closes the sheet keeps the route animation: the source rebinds it to
//   Split(p) only after the route has begun to run back from p (bottom_sheet.dart:
//   809-823), and Split(p) is linear below p, so it stays split 1.
// The curve and the reverse curve are the same in all three, so the direction the source's
// CurvedAnimation locks (flutter 3.47.9: animation/animations.dart:428-434) does not
// matter.
class BottomSheetMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int enterDuration MEMBER enterDuration CONSTANT FINAL)
    Q_PROPERTY(int exitDuration MEMBER exitDuration CONSTANT FINAL)
    Q_PROPERTY(qreal minFlingVelocity MEMBER minFlingVelocity CONSTANT FINAL)
    Q_PROPERTY(qreal closeProgressThreshold MEMBER closeProgressThreshold CONSTANT FINAL)
    Q_PROPERTY(qreal scrollControlDisabledMaxHeightRatio MEMBER
                       scrollControlDisabledMaxHeightRatio CONSTANT FINAL)
    Q_PROPERTY(qreal maxWidth MEMBER maxWidth CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    // The durations of the route's controller in milliseconds: forward and reverse
    // (_kBottomSheetEnterDuration, _kBottomSheetExitDuration, bottom_sheet.dart:29-30,
    // 277-281, 1164-1175)
    static constexpr int enterDuration = 250;
    static constexpr int exitDuration = 200;
    // A downward velocity above this, in pixels per second, closes the sheet at the end of a
    // drag (_kMinFlingVelocity, bottom_sheet.dart:32, 330)
    static constexpr qreal minFlingVelocity = 700.0;
    // A progress below this closes the sheet at the end of a slower drag
    // (_kCloseProgressThreshold, bottom_sheet.dart:33, 338)
    static constexpr qreal closeProgressThreshold = 0.5;
    // The share of the room's height a sheet without isScrollControlled has at most
    // (_kDefaultScrollControlDisabledMaxHeightRatio, bottom_sheet.dart:34, 643-651)
    static constexpr qreal scrollControlDisabledMaxHeightRatio = 9.0 / 16.0;
    // constraints (bottom_sheet_defaults_m3.g.dart:18, 43)
    static constexpr qreal maxWidth = 640.0;

    // _kModalBottomSheetCurve (bottom_sheet.dart:31): Easing.legacyDecelerate
    static constexpr Cubic curve = Easings::legacyDecelerate;
    // ModalRoute.barrierCurve (flutter 3.47.9: widgets/routes.dart:1869): Curves.ease
    // (flutter 3.47.9: animation/curves.dart:1522)
    static constexpr Cubic barrierCurve { 0.25, 0.1, 0.25, 1.0 };

    explicit BottomSheetMotion(QObject *parent = nullptr);

    // The share of the sheet's height that is above the bottom edge, for a progress of 0..1
    // and the split of the moment (see above)
    Q_INVOKABLE static qreal value(qreal progress, qreal split);
    // The share of the barrier color's opacity that is shown
    Q_INVOKABLE static qreal barrierShare(qreal progress);
    // Whether the end of a drag at the progress, with the vertical velocity in pixels per
    // second (downward positive), closes the sheet (bottom_sheet.dart:330-345)
    Q_INVOKABLE static bool closesOnRelease(qreal progress, qreal velocity);
    // The milliseconds the controller takes from the progress to 1 and to 0: the share of
    // its duration that is left of the way (flutter 3.47.9:
    // animation/animation_controller.dart:652-666), in whole milliseconds
    Q_INVOKABLE static int forwardDuration(qreal progress);
    Q_INVOKABLE static int reverseDuration(qreal progress);
};

} // namespace Material3
