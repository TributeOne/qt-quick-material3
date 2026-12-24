// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the
// numbers of its DraggableScrollableSheet (widgets/draggable_scrollable_sheet.dart:
// _DraggableSheetExtent, _impliedSnapSizes, _DraggableScrollableSheetScrollPosition and
// _SnappingSimulation), with the tolerance of its ScrollPhysics
// (widgets/scroll_physics.dart) and the velocity its drag recognizer reports at a release
// (gestures/monodrag.dart, gestures/constants.dart) within the fling limits that the
// Scrollable takes from the scroll physics of the platform (widgets/scrollable.dart,
// widgets/scroll_configuration.dart, widgets/scroll_physics.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "theme/theme.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>

namespace Material3 {

// The singleton DraggableSheetExtent: the numbers of the DraggableScrollableSheet. It is
// the inside of that type and not an interface for apps; it may change with it at any
// time.
//
// Functions of their arguments alone. References without a file mean flutter:
// widgets/draggable_scrollable_sheet.dart.
//
// A sheet has a size, the share of its room's height that it takes, between its smallest
// and its largest size. The source counts drags in pixels of a way that is availablePixels
// long at the largest size (:607-613, 715). A velocity is in pixels per second.
class DraggableSheetExtent : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // The speed a snap has at least, in pixels per second (_SnappingSimulation.minimumSpeed,
    // :1156)
    static constexpr qreal minimumSpeed = 1600.0;

    explicit DraggableSheetExtent(QObject *parent = nullptr);

    // The sizes a sheet snaps to: the given ones with the smallest and the largest size
    // around them, unless those are their ends already (_impliedSnapSizes, :680-688)
    Q_INVOKABLE static QList<qreal> impliedSnapSizes(const QList<qreal> &snapSizes, qreal minSize,
                                                     qreal maxSize);

    // maxChildSize * the height of the room (:715)
    Q_INVOKABLE static qreal availablePixels(qreal maxSize, qreal roomHeight);
    // :607-613. Without pixels or without a largest size there is nothing to divide by: 0,
    // where the source does not ask (:580-582)
    Q_INVOKABLE static qreal pixelsToSize(qreal pixels, qreal availablePixels, qreal maxSize);
    Q_INVOKABLE static qreal sizeToPixels(qreal size, qreal availablePixels, qreal maxSize);
    // updateSize (:592)
    Q_INVOKABLE static qreal clampedSize(qreal size, qreal minSize, qreal maxSize);
    // The size after one of the sheet's properties changed (copyWith, :636-640): the initial
    // size as long as the sheet has not changed, else its size within the new ends
    Q_INVOKABLE static qreal replacedSize(qreal size, bool hasChanged, qreal initialSize,
                                          qreal minSize, qreal maxSize);

    // Whether a move of the pointer by delta, downward positive, moves the sheet
    // (applyUserOffset, :905-914, for a list at its top): between its ends always, at the
    // smallest size only upward and at the largest only downward
    Q_INVOKABLE static bool takesUserOffset(qreal size, qreal minSize, qreal maxSize, qreal delta);

    // The tolerance of the scroll physics for a device pixel ratio
    // (flutter: widgets/scroll_physics.dart:439-445)
    Q_INVOKABLE static qreal toleranceVelocity(qreal devicePixelRatio);
    Q_INVOKABLE static qreal toleranceDistance(qreal devicePixelRatio);

    // The velocity of a release as the vertical drag reports it, from the velocity of the
    // pointer (considerFling, flutter: gestures/monodrag.dart:942-960): none up to the
    // smallest fling velocity and at most the largest. The Scrollable sets both from its
    // scroll physics (flutter: widgets/scrollable.dart:800-802), which are the platform's
    // (flutter: widgets/scroll_configuration.dart:243-256), here Theme.platform:
    // - Android, Fuchsia, Linux and Windows, ClampingScrollPhysics: kMinFlingVelocity, 50
    //   px/s, and kMaxFlingVelocity, 8000 px/s (flutter: widgets/scroll_physics.dart:469-472,
    //   gestures/constants.dart:90, 95);
    // - iOS, BouncingScrollPhysics: twice the smallest, 100 px/s (flutter:
    //   widgets/scroll_physics.dart:780), and 8000 px/s;
    // - macOS, the same with the fast deceleration (flutter: widgets/scroll_configuration.dart:
    //   230-233): 100 px/s, and eight times the largest, 64000 px/s (flutter:
    //   widgets/scroll_physics.dart:807-810).
    // The source also wants the pointer to have gone farther than the slop within the moves
    // the velocity is taken from; that is not asked.
    Q_INVOKABLE static qreal flingVelocity(qreal velocity, Material3::Theme::Platform platform);

    // The first snap size from which the size is no farther than the tolerance, itself a
    // size (_getCurrentSnapSize, :918-923); NaN when there is none
    Q_INVOKABLE static qreal currentSnapSize(qreal size, const QList<qreal> &snapSizes,
                                             qreal toleranceSize);
    // Whether the sheet moves after a release with the velocity, upward positive as in the
    // source (goBallistic, :940-945, for a list at its top). shouldSnap is _shouldSnap()
    // (:927).
    Q_INVOKABLE static bool settlesOnRelease(qreal velocity, bool shouldSnap, bool atMax);

    // _SnappingSimulation (:1129-1212), in pixels, the velocity upward positive.
    // Where the snap goes (_getSnapSize, :1187-1211): to the nearer of the two snap sizes
    // around the position when the velocity is within the tolerance, else to the one in
    // its direction; a position that is a snap size stays
    Q_INVOKABLE static qreal snapTarget(qreal position, qreal velocity,
                                        const QList<qreal> &pixelSnapSizes,
                                        qreal toleranceVelocity);
    // The velocity of the snap (:1139-1148): the way in snapAnimationDuration milliseconds
    // when that is above 0, else the release's velocity, at least minimumSpeed toward the
    // target
    Q_INVOKABLE static qreal snapVelocity(qreal position, qreal target, qreal velocity,
                                          int snapAnimationDuration);
    // Where the snap is after the time in seconds (x(), :1174-1182)
    Q_INVOKABLE static qreal snapPosition(qreal position, qreal target, qreal velocity,
                                          qreal seconds);
    // The whole milliseconds after which the snap is at its target (isDone, :1169-1171), a
    // begun one counted in full
    Q_INVOKABLE static int snapMilliseconds(qreal position, qreal target, qreal velocity);
};

} // namespace Material3
