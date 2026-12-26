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
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: LIL is mdc-android: lib/java/com/google/android/material/listitem/
// ListItemLayout.java, RL the ListItemRevealLayout.java beside it, VDH androidx customview
// 1.2.0: androidx/customview/widget/ViewDragHelper.java, VC android frameworks/base
// 1cdfff555f4a: core/java/android/view/ViewConfiguration.java.

#pragma once

#include "gesture/pointervelocity.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>

namespace Material3 {

// The tracker of the row's release velocity (gesture/pointervelocity.h)
using SwipeVelocity = PointerVelocity;

// The singleton SwipeMotion: what a SwipeableListItem does, as numbers. It is the inside of
// SwipeableListItem and ListItemRevealLayout and not an interface for apps; it may change
// with them at any time.
//
// Functions of their arguments alone. Offsets are distances from the closed position toward
// the side being revealed, never negative; a velocity is toward opening that side, in logical
// pixels a second. Android's margins are not there: a Qt item has none, so the content's and
// the reveal layouts' margins of the original are 0 here (docs/components.md, "Swipeable list
// item"). The states and modes are the numbers of SwipeableListItem.SwipeState and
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
    // 245), that ViewDragHelper clamps a velocity to (VDH:1556-1564), PointerVelocity's. These are
    // dp: ViewDragHelper reads them scaled to pixels (getScaledMinimumFlingVelocity and
    // getScaledMaximumFlingVelocity, VDH:406-407), unlike the threshold above.
    static constexpr double minFlingVelocity = PointerVelocity::minFlingVelocity;
    static constexpr double maxFlingVelocity = PointerVelocity::maxFlingVelocity;

    explicit SwipeMotion(QObject *parent = nullptr);

    static QList<qreal> settlingCurve();

    // A velocity as ViewDragHelper reports it: 0 below the minimum, at most the maximum
    // (clampMag, VDH:1556-1564; PointerVelocity::fling())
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
    // action's child, fullWidth the content's width, devicePixelRatio that of the layout's
    // screen.
    // - Up to the intrinsic width plus the overshoot, or always with the mode Disabled, or
    //   when the content is not wider than the intrinsic width, every child keeps its share:
    //   max(6, width * revealed / intrinsic) (RL:328-341). Margins and paddings scale by the
    //   same share, at most 1 (RL:140-173, 330-331, 343-345). The icons are 0 up to a quarter
    //   of the intrinsic width, 1 from a half, linear between (RL:315-321, mdc-android:
    //   lib/java/com/google/android/material/animation/AnimationUtils.java:62-72).
    // - Beyond, from E = intrinsic + overshoot (RL:129-132), with progress = (revealed - E) /
    //   (fullWidth - E) in [0, 1] (1 where the content is not wider than E), every child goes
    //   linearly from its width at E, as the share lays it out there (the last child to the
    //   content less the room after it), to the full swipe's: the others to 6, their icons
    //   from 1 to 0 (RL:275-286), the primary child to the rest of the full width
    //   (RL:289-309); margins and paddings at their own size. The original's progress is
    //   (revealed - intrinsic) / (fullWidth - intrinsic) from the children's own widths
    //   (RL:250-312, 255-261, 420-427), so its places jump at E; the full swipe is the same
    //   (docs/components.md, "Full swipe from the zone's end").
    // The places are on whole device pixels of the layout's screen, laid out at the content's
    // place rounded to them. A child's left edge is where the original's sizes put it,
    // rounded; the room before it, a padding or a gap of two margins, is its own size, rounded,
    // at the share at which that edge is there, so that it grows only where the edge does and
    // by a device pixel at most; the child before it ends there. The last child ends before
    // the room after it, its own size at the content's place, rounded, so the strip ends at the
    // content; where the children are at their smallest (6) no child ends before the
    // original's right edge, rounded, as the original's strip is then wider than the content.
    // The original floors each child, margin and gap to device pixels (ints of Android pixels,
    // RL:141, 166-173, 330-345) and leaves the remainder between the last child and the
    // content (docs/components.md, "Swipeable list item"). Here no edge, no gap and no room at an
    // end goes back while the content moves on, up to the open place and its overshoot nothing
    // steps by more than a device pixel while the content moves by one, and beyond, across E too,
    // by more than its rate toward the full swipe's place plus one. At rest (closed, open, the full
    // swipe) with sizes in whole logical pixels both give the same places.
    Q_INVOKABLE static QList<qreal> childPlaces(const QList<qreal> &widths,
                                                const QList<qreal> &leftMargins,
                                                const QList<qreal> &rightMargins,
                                                qreal leftPadding, qreal rightPadding,
                                                int primaryIndex, qreal revealed,
                                                qreal fullWidth, int mode,
                                                qreal devicePixelRatio = 1.0);
};

} // namespace Material3
