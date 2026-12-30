// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// caretreveal.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// A scroll by a spring, for Material 3 Expressive: what such a scroll begins with and where
// it is kept in range, from Compose Foundation 1.12.0
// (https://developer.android.com/jetpack/androidx/releases/compose-foundation,
// commonMain/androidx/compose/foundation/Scroll.kt and gestures/ScrollExtensions.kt).
// Copyright 2019 The Android Open Source Project. Copyright 2021 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "motion/easings.h"
#include "spring/springsimulation.h"

#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QVariantAnimation>

#include <optional>

QT_BEGIN_NAMESPACE
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// One Flickable that is scrolled for an item in it, up and down or sideways, at once or in
// the given time along the given curve. The inside of CaretReveal and of the TabBar.
// Flickable is used by its properties and signals, since its class is private in Qt.
//
// It is connected to the Flickable only while it scrolls it.
class FlickableScroll : public QObject
{
    Q_OBJECT

public:
    FlickableScroll(QQuickItem *flickable, Qt::Orientation orientation, int milliseconds,
                    const Cubic &curve);

    // Whether the item is a Flickable, or of a type made of one, and has the other item in
    // what it scrolls
    static bool scrolls(const QQuickItem *flickable, const QQuickItem *item);

    QQuickItem *flickable() const { return m_flickable; }
    // The place is a contentY, or a contentX sideways. Returns whether it does: the user's
    // finger may have it
    bool scrollTo(qreal place, bool animated);
    // The same by a spring in the place of the time and the curve, for a bar of Material 3
    // Expressive (tabs/tabstrip.h), as Compose's animateScrollTo() does it: from where the
    // Flickable is and from rest, also when a spring has it on its way, since each scroll of
    // Compose ends the one before and begins anew (compose foundation 1.12.0: Scroll.kt:203-205,
    // gestures/ScrollExtensions.kt:35-46); to the place itself; and never beyond the ends of
    // the Flickable, as its scroll state takes no more than it has and goes on when the
    // spring comes back (Scroll.kt:148, gestures/ScrollExtensions.kt:42). With a velocity, in
    // units a second, it goes on with that one, a finger's say, instead of from rest
    bool scrollTo(qreal place, const SpringDescription &spring, qreal velocity = 0.0);
    // Has a scroller of the app's hear that the place is written by somebody else now. After
    // an animated scrollTo(), once no place is told from this Flickable any more
    void takeOver();
    // Whether the content is on its way still, and nobody else has moved it since
    bool isRunning() const { return m_animation.state() == QAbstractAnimation::Running; }

    // The height and the bottom margin last seen (CaretReveal)
    qreal height = 0;
    qreal bottomMargin = 0;

public slots:
    void stop();

private slots:
    void moved();

private:
    qreal place() const;
    void listen();
    void write(qreal place);
    void step(qreal progress);
    bool springsBack(qreal place) const;

    QPointer<QQuickItem> m_flickable;
    Qt::Orientation m_orientation;
    Cubic m_curve;
    QVariantAnimation m_animation;
    int m_milliseconds;
    // While a spring scrolls it
    std::optional<SpringSimulation> m_spring;
    qreal m_from = 0;
    qreal m_to = 0;
    // What the place was after the last write, and whether one is going on
    qreal m_written = 0;
    bool m_writing = false;
};

} // namespace Material3
