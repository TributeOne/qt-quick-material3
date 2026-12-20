// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Android views, material-components-android 1.14.0
// (https://github.com/material-components/material-components-android): the thresholds, the
// snap offsets, the settling and the reveal of its swipeable list item (ListItemLayout and
// ListItemRevealLayout), with the default slide of AndroidX customview 1.2.0
// (ViewDragHelper) and the fling limits of the Android framework (ViewConfiguration) that the
// library inherits.
// The copyright lines of the files it is derived from:
// Copyright 2025 The Android Open Source Project (mdc-android: listitem/ListItemLayout.java,
//     ListItemRevealLayout.java, ListItemCardView.java, SwipeableListItem.java,
//     RevealableListItem.java, res/values/dimens.xml)
// Copyright (C) 2025 The Android Open Source Project (mdc-android: listitem/res/values/styles.xml)
// Copyright 2017 The Android Open Source Project (mdc-android: button/res/values/styles.xml,
//     button/res/values/dimens.xml)
// Copyright (C) 2015 The Android Open Source Project (mdc-android: animation/AnimationUtils.java)
// Copyright 2018 The Android Open Source Project (androidx customview: ViewDragHelper.java)
// Copyright (C) 2006 The Android Open Source Project (android frameworks/base:
//     ViewConfiguration.java, VelocityTracker.java)
// Copyright (C) 2012 The Android Open Source Project (android frameworks/native:
//     VelocityTracker.cpp, VelocityTracker.h)
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: LIL is mdc-android: lib/java/com/google/android/material/listitem/
// ListItemLayout.java, RL the ListItemRevealLayout.java beside it, VDH androidx customview
// 1.2.0: androidx/customview/widget/ViewDragHelper.java, VC android frameworks/base
// 1cdfff555f4a: core/java/android/view/ViewConfiguration.java, VT android frameworks/native
// android-16.0.0_r1: libs/input/VelocityTracker.cpp, VTH the same tag's
// include/input/VelocityTracker.h.

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>

#include <optional>

namespace Material3 {

// The velocity of a drag at its release, as ViewDragHelper takes it from Android's
// VelocityTracker: every event of the press goes to the tracker (VDH:1089, 1223), and at the
// lift computeCurrentVelocity(1000, max) gives the velocity in positions a second
// (VDH:1557-1559), which SwipeMotion::flingVelocity() then clamps as clampMag does. It is the
// tracker's default strategy for a position, LSQ2 (VT:68-71), from the times of the events,
// not from the clock: a drag that QTest or the stepped clock times has the velocity of its
// times. Positions here are logical pixels, the tracker's are device pixels; the velocity is in
// logical pixels a second, as SwipeMotion's threshold (significantVelocity) is.
// - A press begins anew (ACTION_DOWN clears the tracker, VT:284-288) with its position; a move
//   adds one (VT:298-300). A move more than 40 ms after the last one, ASSUME_POINTER_STOPPED_TIME
//   (VT:83), drops what came before (VT:249-257) and begins with itself. A move at the time of
//   the last one replaces it (VT:400-408).
// - Of the samples only the last 20 (HISTORY_SIZE, VTH:176) within 100 ms of the newest one
//   (HORIZON, VTH:221; dropped at each addition, VT:415-419) count.
// - The velocity is the slope at the newest sample of the least-squares fit of a polynomial of
//   degree 2 to the positions over their age, unweighted (Weighting NONE, VT:177-179), solved as
//   the tracker's optimized fit does (VT:603-646); with two samples the degree falls to 1, the
//   least-squares line (VT:661-667, solveLeastSquares VT:482-596, which here is the plain slope);
//   with one there is none (VT:661-667). The tracker computes in float, this in double.
// - A lift adds no movement and keeps the velocity, unless it came more than 40 ms after the
//   last move: then the pointer counts as stopped, and there is none (VT:309-330). No velocity
//   counts as 0, as ViewDragHelper reads it then.
class SwipeVelocity
{
public:
    // Positions at times in whole milliseconds of the events (Qt's events have no finer
    // times; the tracker fits nanoseconds). A time that wraps (QEventPoint::timestamp() is an
    // unsigned long, 32 bits on some platforms, about 49.7 days) gives one wrong velocity.
    void press(qint64 milliseconds, double position);
    void move(qint64 milliseconds, double position);
    // The velocity at a lift at the time, in positions a second; 0 without one
    double release(qint64 milliseconds) const;

    // ASSUME_POINTER_STOPPED_TIME (VT:83), HISTORY_SIZE (VTH:176), HORIZON (VTH:221)
    static constexpr qint64 stoppedTime = 40;
    static constexpr int historySize = 20;
    static constexpr qint64 horizon = 100;

private:
    struct Movement
    {
        qint64 time;
        double position;
    };
    void add(qint64 milliseconds, double position);
    std::optional<double> velocity() const;

    QList<Movement> m_movements;
    // the time of the last event that added a movement (mLastEventTime, VT:257)
    std::optional<qint64> m_last;
};

// The singleton SwipeMotion: what a SwipeableListItem does, as numbers. It is the inside of
// SwipeableListItem and ListItemRevealLayout and not an interface for apps; it may change
// with them at any time.
//
// Functions of their arguments alone. Offsets are distances from the closed position toward
// the side being revealed, never negative; a velocity is toward opening that side, in logical
// pixels a second. Android's margins are not there: a Qt item has none, so the content's and
// the reveal layouts' margins of the original are 0 here (README, "Swipeable list item").
// The states and modes are the numbers of SwipeableListItem.SwipeState and
// ListItemRevealLayout.PrimaryActionSwipeMode, which are those of the original.
class SwipeMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int settlingDuration MEMBER settlingDuration CONSTANT FINAL)
    Q_PROPERTY(QList<qreal> settlingCurve READ settlingCurve CONSTANT FINAL)
    Q_PROPERTY(qreal maxSwipeOvershoot MEMBER maxSwipeOvershoot CONSTANT FINAL)
    Q_PROPERTY(qreal minChildWidth MEMBER minChildWidth CONSTANT FINAL)
    Q_PROPERTY(qreal childInset MEMBER childInset CONSTANT FINAL)
    Q_PROPERTY(qreal childIconSize MEMBER childIconSize CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    // SwipeableListItem.java:33-53 (mdc-android: lib/java/com/google/android/material/
    // listitem/)
    enum SwipeState {
        Dragging = 1,
        Settling = 2,
        Closed = 3,
        Open = 4,
        SwipePrimaryAction = 5,
    };
    // RevealableListItem.java:42-53 (the same directory)
    enum PrimaryActionSwipeMode {
        Disabled = 0,
        Indirect = 1,
        Direct = 2,
    };

    // SETTLING_DURATION (LIL:90): the slide to the open state
    static constexpr int settlingDuration = 350;
    // PathInterpolator(0.42, 1.67, 0.21, 0.9) (LIL:131-132): the curve of that slide, which
    // goes beyond the open position on the way, as a Bezier spline easing of Qt
    static constexpr double settlingCurveX1 = 0.42;
    static constexpr double settlingCurveY1 = 1.67;
    static constexpr double settlingCurveX2 = 0.21;
    static constexpr double settlingCurveY2 = 0.9;
    // m3_list_max_swipe_overshoot (mdc-android: lib/java/com/google/android/material/
    // listitem/res/values/dimens.xml:19, read at ListItemCardView.java:94): how far a drag goes
    // past the open state or past the full swipe
    static constexpr double maxSwipeOvershoot = 16.0;
    // m3_list_reveal_min_child_width (the same dimens.xml:20, RL:88-91)
    static constexpr double minChildWidth = 6.0;
    // The insets of a reveal layout's icon buttons at the top and the bottom: its theme overlay
    // gives them styles that zero only the insets at the sides (mdc-android: lib/java/com/
    // google/android/material/listitem/res/values/styles.xml:56-60, 70-91), so they keep
    // those of Widget.Material3.Button.TextButton, m3_btn_inset (lib/java/com/google/android/
    // material/button/res/values/styles.xml:694-695, the parent of
    // Widget.Material3.Button.IconButton at :785; Widget.Material3.Button has the same at
    // :642-643), 4 (button/res/values/dimens.xml:57)
    static constexpr double childInset = 4.0;
    // The icon size of Widget.Material3.Button.IconButton (button/res/values/styles.xml:793),
    // m3_btn_icon_only_default_size (button/res/values/dimens.xml:79)
    static constexpr double childIconSize = 20.0;
    // DEFAULT_SIGNIFICANT_VEL_THRESHOLD (LIL:91), 500. The library compares it with
    // ViewDragHelper's xvel, VelocityTracker.computeCurrentVelocity(1000, ...) (VDH:1557-1559):
    // device pixels a second, not scaled by the density. Taken at the density of the reference
    // the port was compared with, the emulator at 1080x2400 and 480 dpi (density 3.0): 500 / 3,
    // about 167 logical pixels a second. On other densities the original's threshold in dp
    // differs; this one is fixed.
    static constexpr double significantVelocity = 500.0 / 3.0;
    // BASE_SETTLE_DURATION and MAX_SETTLE_DURATION (VDH:112-113)
    static constexpr int baseSettleDuration = 256;
    static constexpr int maxSettleDuration = 600;
    // The framework's minimum and maximum fling velocities, 50 and 8000 dp a second (VC:240,
    // 245), that ViewDragHelper clamps a velocity to (VDH:1558-1563). These are dp: ViewDragHelper
    // reads them scaled to pixels (getScaledMinimumFlingVelocity and
    // getScaledMaximumFlingVelocity, VDH:406-407), unlike the threshold above.
    static constexpr double minFlingVelocity = 50.0;
    static constexpr double maxFlingVelocity = 8000.0;

    explicit SwipeMotion(QObject *parent = nullptr);

    static QList<qreal> settlingCurve();

    // A velocity as ViewDragHelper reports it: 0 below the minimum, at most the maximum
    // (clampMag, VDH:1558-1563)
    Q_INVOKABLE static qreal flingVelocity(qreal velocity);

    // The state a released drag goes to (LIL:504-543): the offset and the velocity toward
    // the side, the open and the primary offsets of that side, its mode and the last stable
    // state. A release exactly at the closed position does not come here (LIL:451-453).
    Q_INVOKABLE static int releaseState(qreal offset, qreal velocity, qreal openOffset,
                                        qreal primaryOffset, int mode, int lastStableState);

    // The milliseconds of ViewDragHelper's slide over the distance without a velocity
    // (smoothSlideViewTo, VDH:591-603, 669-690, 727-768): (distance / dragRange + 1) * 256,
    // at most 600, in whole milliseconds as the library's int arithmetic gives them. The drag
    // range is the sum over the sides that have a layout of its intrinsic width plus the
    // overshoot (LIL:412-428). Without a drag range the share is infinite in the original's
    // float arithmetic, and the int it is cast to gives the 600. The curve of that slide is
    // sQuinticInterpolator, t -= 1; t^5 + 1 (VDH:341-346), Qt's Easing.OutQuint, which
    // SwipeableListItem.qml animates with.
    Q_INVOKABLE static int settleDuration(qreal distance, qreal dragRange);

    // The content's opacity at the offset (LIL:757-782): from the middle between the open
    // and the primary offsets (between closed and primary when they are equal) it goes
    // linearly from 1 to 0 at the primary offset. Not clamped, as in the library; Qt clamps
    // an item's opacity to [0, 1] as Android clamps a view's alpha.
    Q_INVOKABLE static qreal contentOpacity(qreal offset, qreal openOffset, qreal primaryOffset);

    // The intrinsic width of a reveal layout: its children's widths with their margins and
    // its paddings (RL:197-243)
    Q_INVOKABLE static qreal intrinsicWidth(const QList<qreal> &widths,
                                            const QList<qreal> &leftMargins,
                                            const QList<qreal> &rightMargins,
                                            qreal leftPadding, qreal rightPadding);

    // Where the children of a reveal layout are at the revealed width, three numbers for
    // each, in its order: x in the layout from its left edge, the width and the opacity of
    // its icon (RL:120-341). widths are the children's own widths, primaryIndex the primary
    // action's child, fullWidth the content's width.
    // - Up to the intrinsic width plus the overshoot, or always with the mode Disabled, or
    //   when the content is not wider than the intrinsic width, every child keeps its share:
    //   max(6, floor(width * revealed / intrinsic)) (RL:328-341). Margins and paddings scale
    //   by the same share, at most 1 (RL:140-173, 330-331, 343-345). The icons are 0 up to a
    //   quarter of the intrinsic width, 1 from a half, linear between (RL:315-321,
    //   mdc-android: lib/java/com/google/android/material/animation/AnimationUtils.java:
    //   62-72).
    // - Beyond, with progress = (revealed - intrinsic) / (fullWidth - intrinsic) in [0, 1]
    //   (RL:129-132, 255-261, 420-427), the other children go linearly from their width (6
    //   at least) to 6 and their icons from 1 to 0 (RL:275-286), and the primary child gets
    //   the rest of the full width (RL:289-309).
    Q_INVOKABLE static QList<qreal> childPlaces(const QList<qreal> &widths,
                                                const QList<qreal> &leftMargins,
                                                const QList<qreal> &rightMargins,
                                                qreal leftPadding, qreal rightPadding,
                                                int primaryIndex, qreal revealed,
                                                qreal fullWidth, int mode);
};

} // namespace Material3
