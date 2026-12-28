// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the way in which the search view of its SearchAnchor
// opens and closes, and where it lies (search_anchor.dart, _SearchViewRoute and _ViewContent),
// with the framework's CurvedAnimation, Interval and FlippedCurve (Flutter 3.47.9,
// https://github.com/flutter/flutter, animation/animations.dart, animation/curves.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QRectF>
#include <QtCore/QSizeF>

namespace Material3 {

// The singleton SearchViewMotion: the motion and the place of a search view as numbers. It is
// the inside of SearchAnchor and not an interface for apps; it may change with it at any time.
//
// Functions of their arguments alone. The view has one number that runs, its progress: the
// value of the source's route animation, from 0 to 1 in openDuration while the view opens and
// back while it closes, linearly. What is drawn follows from it:
// - viewOpacity() of the progress fades the whole view (search_anchor.dart:44, 918-924)
// - curved() is the progress along easeInOutCubicEmphasized (search_anchor.dart:907-911), by
//   which the view's rectangle goes from the anchor's to its own and the room for the safe area
//   above the header grows (:913-916)
// - iconsOpacity(), dividerOpacity() and listOpacity() of that curved value fade what is in the
//   view, the line below the header and the list (:45-50, 1106-1122)
//
// backwards says which of the two curves of the source's CurvedAnimation is in use: the one of
// the way back is the first turned round (FlippedCurve). The direction is that in which the way
// began at one of its ends, and stays when the view turns round half way (flutter 3.47.9:
// animation/animations.dart:428-446), so that nothing jumps there.
class SearchViewMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int openDuration MEMBER openDuration CONSTANT FINAL)
    Q_PROPERTY(int anchorFadeDuration MEMBER anchorFadeDuration CONSTANT FINAL)
    Q_PROPERTY(qreal disabledOpacity MEMBER disabledOpacity CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    static constexpr int openDuration = 600; // search_anchor.dart:41-42
    static constexpr int anchorFadeDuration = 150; // search_anchor.dart:43
    static constexpr qreal disabledOpacity = 0.38; // search_anchor.dart:51

    explicit SearchViewMotion(QObject *parent = nullptr);

    Q_INVOKABLE static qreal curved(qreal progress, bool backwards);
    Q_INVOKABLE static qreal viewOpacity(qreal progress, bool backwards);
    Q_INVOKABLE static qreal iconsOpacity(qreal curved, bool backwards);
    Q_INVOKABLE static qreal dividerOpacity(qreal curved, bool backwards);
    Q_INVOKABLE static qreal listOpacity(qreal curved, bool backwards);

    // The rectangle of a docked view in a window: at the upper corner of the anchor where the
    // layout begins, as wide as the anchor and as high as heightShare of the window, both within
    // the limits; moved back into the window where it does not fit, and there as large as it is
    // (search_anchor.dart:841-893)
    Q_INVOKABLE static QRectF dockedRect(const QRectF &anchor, const QSizeF &window,
                                         const QSizeF &minimum, const QSizeF &maximum,
                                         qreal heightShare, bool mirrored);
    // RectTween (flutter 3.47.9: animation/tween.dart, Rect.lerp)
    Q_INVOKABLE static QRectF between(const QRectF &from, const QRectF &to, qreal share);
};

} // namespace Material3
