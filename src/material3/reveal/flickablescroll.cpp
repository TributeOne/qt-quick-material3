// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// caretreveal.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// A scroll by a spring, for Material 3 Expressive: from Compose Foundation 1.12.0
// (https://developer.android.com/jetpack/androidx/releases/compose-foundation,
// commonMain/androidx/compose/foundation/Scroll.kt and gestures/ScrollExtensions.kt), see
// flickablescroll_p.h. Copyright 2019 The Android Open Source Project. Copyright 2021 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "flickablescroll_p.h"
#include "reveal.h"
#include "spring/springmotion.h"

#include <QtQuick/QQuickItem>

#include <algorithm>
#include <cmath>

namespace Material3 {

FlickableScroll::FlickableScroll(QQuickItem *flickable, Qt::Orientation orientation,
                                 int milliseconds, const Cubic &curve)
    : m_flickable(flickable), m_orientation(orientation), m_curve(curve)
    , m_milliseconds(milliseconds)
{
    m_animation.setDuration(milliseconds);
    m_animation.setStartValue(0.0);
    m_animation.setEndValue(1.0);
    connect(&m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        // the value is also told when the animation is set up or rewound
        if (m_animation.state() == QAbstractAnimation::Running)
            step(value.toReal());
    });
    connect(&m_animation, &QVariantAnimation::finished, this, &FlickableScroll::stop);
}

bool FlickableScroll::scrolls(const QQuickItem *flickable, const QQuickItem *item)
{
    if (!flickable->inherits("QQuickFlickable"))
        return false;
    const auto *content = flickable->property("contentItem").value<QQuickItem *>();
    return content && content->isAncestorOf(item);
}

qreal FlickableScroll::place() const
{
    return m_flickable->property(m_orientation == Qt::Vertical ? "contentY" : "contentX").toReal();
}

bool FlickableScroll::scrollTo(qreal place, bool animated)
{
    // a drag goes on from where the finger is, whatever is written meanwhile
    if (!m_flickable || m_flickable->property("dragging").toBool())
        return false;
    stop();
    if (!animated) {
        write(place);
        return true;
    }
    m_from = m_written = this->place();
    m_to = place;
    m_animation.setDuration(m_milliseconds);
    listen();
    m_animation.start();
    return true;
}

bool FlickableScroll::scrollTo(qreal place, const SpringDescription &spring, qreal velocity)
{
    if (!m_flickable || m_flickable->property("dragging").toBool())
        return false;
    stop();
    m_from = m_written = this->place();
    m_to = place;
    // This animation ends by a time that is fixed when it begins: the spring's own
    const int rest = SpringMotion::restTime(spring, m_from, m_to, velocity);
    if (rest <= 0) {
        write(m_to);
        return true;
    }
    m_spring.emplace(spring, m_from, m_to, velocity, true);
    m_animation.setDuration(rest);
    listen();
    m_animation.start();
    return true;
}

void FlickableScroll::listen()
{
    connect(m_flickable, SIGNAL(movementStarted()), this, SLOT(stop()));
    if (m_orientation == Qt::Vertical)
        connect(m_flickable, SIGNAL(contentYChanged()), this, SLOT(moved()));
    else
        connect(m_flickable, SIGNAL(contentXChanged()), this, SLOT(moved()));
}

// The animation begins by writing where the content is already, and nobody hears of that. A
// scroller of the app's that flings the page would write again before the next step, and be
// taken for the one that wins. So there is a first move at once, much too small to be seen. Not
// to a whole number: so close by, that looks like a Flickable's rounding (moved()).
void FlickableScroll::takeOver()
{
    if (!m_flickable || m_animation.state() != QAbstractAnimation::Running)
        return;
    // one that was on its way before has moved
    if (place() != m_from)
        return;
    const qreal way = m_to - m_from;
    qreal move = std::copysign(std::min(1.0 / 128, std::abs(way)), way);
    if (m_from + move == std::round(m_from + move))
        move /= 2;
    write(m_from + move);
}

void FlickableScroll::stop()
{
    m_animation.stop();
    m_spring.reset();
    if (m_flickable)
        disconnect(m_flickable, nullptr, this, nullptr);
}

void FlickableScroll::step(qreal progress)
{
    if (!m_flickable) {
        stop();
        return;
    }
    if (m_spring) {
        // between the ends, and the two places of the way where one lies beyond them
        const auto [first, last] = Reveal::ends(m_flickable, m_orientation);
        const qreal least = std::min({ first, m_from, m_to });
        const qreal most = std::max({ last, m_from, m_to });
        write(std::clamp(m_spring->x(m_animation.currentTime() / 1000.0), least, most));
        return;
    }
    write(m_from + (m_to - m_from) * m_curve.transform(progress));
}

void FlickableScroll::write(qreal place)
{
    m_writing = true;
    m_flickable->setProperty(m_orientation == Qt::Vertical ? "contentY" : "contentX", place);
    m_writing = false;
    if (m_flickable)
        m_written = this->place();
}

void FlickableScroll::moved()
{
    if (m_writing)
        return;
    // Somebody else moves it: the user, through a scroller of the app's. But a Flickable
    // also puts its content on a whole pixel when its size, its content's or a margin
    // changes (Qt 6.11.3: QQuickFlickablePrivate::fixup() in qquickflickable.cpp).
    // And whoever hears of that may put it back.
    const qreal now = place();
    if (now == m_written || (std::abs(now - m_written) < 1 && now == std::round(now)))
        return;
    if (!springsBack(now))
        stop();
}

// Whether the page was past an end of its content and now is nearer to it. A scroller of the
// app's that has heard of our write lets go of the page, and a page past its end springs back
// by itself, at its last step maybe a little too far. That is nobody who wants to be elsewhere,
// and the next step goes on from ours. The source has no spring beside its animation
// (flutter 3.47.9: widgets/scroll_position.dart:1012-1029).
bool FlickableScroll::springsBack(qreal place) const
{
    const auto [first, last] = Reveal::ends(m_flickable, m_orientation);
    if (m_written < first)
        return place > m_written && place <= first + 1;
    return m_written > last && place < m_written && place >= last - 1;
}

} // namespace Material3
