// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Android views, material-components-android 1.14.0
// (https://github.com/material-components/material-components-android): the side sheet's
// tokens, sizes, scrim, motion and drag (lib/java/com/google/android/material/sidesheet/:
// SideSheetBehavior.java, RightSheetDelegate.java, SheetUtils.java, res/values/tokens.xml,
// res/values/dimens.xml, res/values/styles.xml, res/values/themes_base.xml,
// res/anim/m3_side_sheet_enter_from_right.xml, m3_side_sheet_exit_to_right.xml;
// motion/res/values/tokens.xml; dialog/res/values/tokens.xml,
// dialog/res/values/themes_overlay.xml).
// Copyright (C) 2022 The Android Open Source Project.
// From AndroidX customview 1.2.0 (https://developer.android.com/jetpack/androidx), the drag
// helper the behavior drags and slides with (androidx/customview/widget/ViewDragHelper.java).
// Copyright 2018 The Android Open Source Project.
// From the Android framework (https://android.googlesource.com/platform/frameworks/base) at
// 1cdfff555f4a, the defaults of the drag helper's velocities
// (core/java/android/view/ViewConfiguration.java, core/res/res/values/config.xml).
// Copyright (C) 2006 The Android Open Source Project. Copyright 2009, The Android Open Source
// Project.
// All three are used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md.
// From Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the space between a dialog's actions, which stands in
// for the space between the sheet's actions (dialog.dart). Copyright 2013 The Flutter Authors.
// Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// From the Material 3 specification (m3.material.io/components/side-sheets/specs,
// "Standard side sheet measurements" and "Modal side sheet measurements", read 2026-12-19):
// the layout inside the sheet, which the library leaves to the app; its numbers are cited as
// facts. The Qt integration and all changes are part of this project (BSD-3-Clause, see
// LICENSE).
//
// Short references (docs/decisions/0025): SS is mdc-android:
// lib/java/com/google/android/material/sidesheet, VDH androidx customview 1.2.0:
// androidx/customview/widget/ViewDragHelper.java, VC android frameworks/base 1cdfff555f4a:
// core/java/android/view/ViewConfiguration.java, SITE the specification's page above.

#pragma once

#include "gesture/pointervelocity.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton SideSheetMotion: the side sheet's numbers and rules. It is the inside of
// SideSheet and not an interface for apps; it may change with it at any time.
//
// The sheet has one number that moves, its progress: the share of its way between hidden
// (0) and expanded (1). The way is the sheet's width and its margin at the edge
// (SS/SideSheetBehavior.java:765-772, 845-848). Everything else follows from it: the place of
// the sheet, the coplanar sibling's margin (SS/RightSheetDelegate.java:95-104) and the scrim
// of the modal sheet. The scrim's fade is given by neither origin (Android's window manager
// dims the window): here it is the progress itself, as the bottom sheet's scrim follows the
// value of its route.
//
// Lengths are logical pixels, an Android dp (docs/decisions/0025). Velocities are logical
// pixels a second, from the events' times by Android's tracker (ReleaseVelocity,
// gesture/pointervelocity.h).
class SideSheetMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal sheetWidth MEMBER sheetWidth CONSTANT FINAL)
    Q_PROPERTY(qreal detachedMargin MEMBER detachedMargin CONSTANT FINAL)
    Q_PROPERTY(qreal cornerSize MEMBER cornerSize CONSTANT FINAL)
    Q_PROPERTY(qreal standardElevation MEMBER standardElevation CONSTANT FINAL)
    Q_PROPERTY(qreal modalElevation MEMBER modalElevation CONSTANT FINAL)
    Q_PROPERTY(qreal scrimOpacity MEMBER scrimOpacity CONSTANT FINAL)
    Q_PROPERTY(int modalDuration MEMBER modalDuration CONSTANT FINAL)
    Q_PROPERTY(qreal contentPadding MEMBER contentPadding CONSTANT FINAL)
    Q_PROPERTY(qreal iconPadding MEMBER iconPadding CONSTANT FINAL)
    Q_PROPERTY(qreal topSpacing MEMBER topSpacing CONSTANT FINAL)
    Q_PROPERTY(qreal actionsHeight MEMBER actionsHeight CONSTANT FINAL)
    Q_PROPERTY(qreal actionsTopPadding MEMBER actionsTopPadding CONSTANT FINAL)
    Q_PROPERTY(qreal actionsBottomPadding MEMBER actionsBottomPadding CONSTANT FINAL)
    Q_PROPERTY(qreal actionsSpacing MEMBER actionsSpacing CONSTANT FINAL)
    Q_PROPERTY(qreal maxWidth MEMBER maxWidth CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    // The curves of a slide
    enum Curve {
        // The drag helper's scroller: quintic ease-out (VDH:341-346)
        SlideCurve,
        // motionEasingEmphasizedInterpolator of the modal sheet's window animations
        // (SS/res/anim/m3_side_sheet_enter_from_right.xml:18-23,
        // m3_side_sheet_exit_to_right.xml:18-23)
        EmphasizedCurve
    };
    Q_ENUM(Curve)

    // m3_comp_sheet_side_docked_container_width (SS/res/values/tokens.xml:30;
    // SS/res/values/dimens.xml:18 m3_side_sheet_width)
    static constexpr qreal sheetWidth = 256.0;
    // m3_side_sheet_margin_detached (SS/res/values/dimens.xml:19; SS/res/values/styles.xml:37,
    // 55), on every side of a detached sheet
    static constexpr qreal detachedMargin = 16.0;
    // shapeAppearanceCornerLarge of the modal and the detached sheet (SS/res/values/tokens.xml:
    // 29, 31-33), 16 (SITE, "Tokens & specs"); the docked standard sheet is square (:28)
    static constexpr qreal cornerSize = 16.0;
    // The elevations of the standard and the modal sheet (SS/res/values/tokens.xml:27, 26)
    static constexpr qreal standardElevation = 0.0;
    static constexpr qreal modalElevation = 1.0;
    // backgroundDimAmount of the modal sheet's dialog theme (SS/res/values/themes_base.xml:32;
    // mdc-android: lib/java/com/google/android/material/dialog/res/values/themes_overlay.xml:74):
    // m3_comp_scrim_container_opacity (mdc-android:
    // lib/java/com/google/android/material/dialog/res/values/tokens.xml:34)
    static constexpr qreal scrimOpacity = 0.32;
    // The modal sheet's window animations, in and out, in milliseconds
    // (SS/res/anim/m3_side_sheet_enter_from_right.xml:18-23, m3_side_sheet_exit_to_right.xml:
    // 18-23)
    static constexpr int modalDuration = 275;

    // SIGNIFICANT_VEL_THRESHOLD (SS/SideSheetBehavior.java:87), 500. The behavior compares it
    // with the drag helper's x velocity (SS/RightSheetDelegate.java:70-73, SS/SheetUtils.java:
    // 32-34), VelocityTracker.computeCurrentVelocity(1000, ...) (VDH:1556-1564): device pixels a
    // second, not scaled by the density. Taken at the density 3.0 of the reference, as the
    // swipeable list item's threshold (swipemotion.h, docs/decisions/0025): 500 / 3, about 167
    // logical pixels a second. On other densities the original's threshold in dp differs; this
    // one is fixed.
    static constexpr qreal significantVelocity = 500.0 / 3.0;
    // HIDE_THRESHOLD and HIDE_FRICTION (SS/SideSheetBehavior.java:89, 91). shouldHide compares
    // the threshold with a place in pixels (SS/RightSheetDelegate.java:76-79), 0.5 device pixels;
    // kept as 0.5 logical pixels: the sheet's inner side lies a sheet's width from the far side,
    // so the test passes whatever the unit
    static constexpr qreal hideThreshold = 0.5;
    static constexpr qreal hideFriction = 0.1;
    // The drag helper's velocities are clamped to the framework's fling velocities
    // (VDH:1556-1564): MINIMUM_FLING_VELOCITY and MAXIMUM_FLING_VELOCITY, dp a second
    // (VC:240, 245), which the drag helper scales to pixels (VDH:406-407): logical pixels a
    // second here (gesture/pointervelocity.h)
    static constexpr qreal minFlingVelocity = PointerVelocity::minFlingVelocity;
    static constexpr qreal maxFlingVelocity = PointerVelocity::maxFlingVelocity;
    // BASE_SETTLE_DURATION and MAX_SETTLE_DURATION (VDH:112, 113)
    static constexpr int baseSettleDuration = 256;
    static constexpr int maxSettleDuration = 600;

    // The layout inside the sheet (SITE): start and end padding 24, the start padding 16
    // with a leading icon, 12 between the elements at the top, the bottom actions 72 high
    // with 16 above and 24 below them, the sheet at most 400 wide
    static constexpr qreal contentPadding = 24.0;
    static constexpr qreal iconPadding = 16.0;
    static constexpr qreal topSpacing = 12.0;
    static constexpr qreal actionsHeight = 72.0;
    static constexpr qreal actionsTopPadding = 16.0;
    static constexpr qreal actionsBottomPadding = 24.0;
    static constexpr qreal maxWidth = 400.0;
    // The space between the bottom actions is given by neither origin; it is the nearest part
    // of the pinned source, the space between a dialog's actions (dialog.dart:887,
    // DialogButtonBox.qml)
    static constexpr qreal actionsSpacing = 8.0;

    explicit SideSheetMotion(QObject *parent = nullptr);

    // A velocity as the drag helper hands it on: 0 below the minimum fling velocity, at most
    // the maximum (VDH:1556-1564, clampMag; PointerVelocity::fling())
    Q_INVOKABLE static qreal clampVelocity(qreal velocity);

    // Whether a sheet released at the progress goes on to expanded, or else to hidden
    // (SS/SideSheetBehavior.java:855-885; SS/RightSheetDelegate.java:62-79, 138-140), given
    // as for a sheet at the right edge:
    // - hideVelocity: the clamped horizontal velocity toward the sheet's edge, the drag
    //   helper's x velocity for a right sheet
    // - verticalVelocity: the clamped vertical velocity
    // - edgeDistance: the distance of the sheet's inner side from the far side of the
    //   parent, the sheet's right for a right sheet, which the behavior adds a tenth of the
    //   velocity to before it compares with HIDE_THRESHOLD
    // A sheet at the left edge is the mirror image (see SideSheet.qml).
    Q_INVOKABLE static bool expandsOnRelease(qreal progress, qreal hideVelocity,
                                             qreal verticalVelocity, qreal edgeDistance);

    // The milliseconds of the drag helper's slide without a velocity over the distance, of a
    // sheet whose way is range long: smoothSlideViewTo (VDH:591-603, 669-690, 748-768), what
    // the behavior does when it is told to expand or to hide (SS/SideSheetBehavior.java:
    // 765-772)
    Q_INVOKABLE static int slideDuration(qreal distance, qreal range);
    // The same after a release, over the distance to the target, with the velocities of the
    // release in logical pixels a second (the tracker's, ReleaseVelocity in
    // gesture/pointervelocity.h), as the behavior hands them to settleCapturedViewAt
    // (SS/SideSheetBehavior.java:765-771; VDH:649-658, 669-690, 727-768, 780-785, 804-808): cut
    // to whole pixels a second and clamped as clampVelocity() does; with an x velocity
    // 4 x round(1000 x distance' / |vx|), where distance' = h + h x sin((min(1, distance / W) -
    // 0.5) x 0.3 x pi / 2), W the parent's width and h its half in whole pixels; without one
    // the slide's; at most 600 ms; then times |vx| / (|vx| + |vy|), so that a vertical velocity
    // shortens it. The sheet does not move vertically, so the y axis adds no time. Distance
    // over velocity is the same in device and in logical pixels, so the time is the
    // original's at any density, but for the whole pixels it is cut to.
    Q_INVOKABLE static int settleDuration(qreal distance, qreal range, qreal parentWidth,
                                          qreal velocityX, qreal velocityY);

    // The value of a curve (Curve) at the share t of a slide's time, t clamped to 0..1
    Q_INVOKABLE static qreal curveValue(int curve, qreal t);
};

} // namespace Material3
