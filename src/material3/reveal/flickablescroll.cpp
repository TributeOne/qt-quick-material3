// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// caretreveal.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "flickablescroll_p.h"
#include "reveal.h"
#include "motion/easings.h"

#include <QtQuick/QQuickItem>

#include <algorithm>
#include <cmath>

namespace Material3 {

// _caretAnimationDuration and _caretAnimationCurve, Curves.fastOutSlowIn (flutter:
// widgets/editable_text.dart:4558-4559, animation/curves.dart:1867)
static constexpr int duration = 100;
static constexpr Cubic fastOutSlowIn { 0.4, 0.0, 0.2, 1.0 };

FlickableScroll::FlickableScroll(QQuickItem *flickable) : m_flickable(flickable)
{
    m_animation.setDuration(duration);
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

bool FlickableScroll::scrollTo(qreal contentY, bool animated)
{
    // a drag goes on from where the finger is, whatever is written meanwhile
    if (!m_flickable || m_flickable->property("dragging").toBool())
        return false;
    stop();
    if (!animated) {
        write(contentY);
        return true;
    }
    m_from = m_written = m_flickable->property("contentY").toReal();
    m_to = contentY;
    connect(m_flickable, SIGNAL(movementStarted()), this, SLOT(stop()));
    connect(m_flickable, SIGNAL(contentYChanged()), this, SLOT(contentYMoved()));
    m_animation.start();
    return true;
}

// The animation begins by writing where contentY is already, and nobody hears of that. A
// scroller of the app's that flings the page would write again before the next step, and be
// taken for the one that wins. So there is a first move at once, much too small to be seen. Not
// to a whole number: so close by, that looks like a Flickable's rounding (contentYMoved()).
void FlickableScroll::takeOver()
{
    if (!m_flickable || m_animation.state() != QAbstractAnimation::Running)
        return;
    // one that was on its way before has moved
    if (m_flickable->property("contentY").toReal() != m_from)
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
    if (m_flickable)
        disconnect(m_flickable, nullptr, this, nullptr);
}

void FlickableScroll::step(qreal progress)
{
    if (!m_flickable) {
        stop();
        return;
    }
    write(m_from + (m_to - m_from) * fastOutSlowIn.transform(progress));
}

void FlickableScroll::write(qreal contentY)
{
    m_writing = true;
    m_flickable->setProperty("contentY", contentY);
    m_writing = false;
    if (m_flickable)
        m_written = m_flickable->property("contentY").toReal();
}

void FlickableScroll::contentYMoved()
{
    if (m_writing)
        return;
    // Somebody else moves it: the user, through a scroller of the app's. But a Flickable
    // also puts contentY on a whole pixel when its height, its content's or a margin
    // changes (Qt 6.11.3: QQuickFlickablePrivate::fixup() in qquickflickable.cpp).
    const qreal contentY = m_flickable->property("contentY").toReal();
    if (std::abs(contentY - m_written) < 1 && contentY == std::round(contentY))
        return;
    if (!springsBack(contentY))
        stop();
}

// Whether the page was past an end of its content and now is nearer to it. A scroller of the
// app's that has heard of our write lets go of the page, and a page past its end springs back
// by itself, at its last step maybe a little too far. That is nobody who wants to be elsewhere,
// and the next step goes on from ours. The source has no spring beside its animation
// (flutter 3.47.9: widgets/scroll_position.dart:1012-1029).
bool FlickableScroll::springsBack(qreal contentY) const
{
    const auto [first, last] = Reveal::ends(m_flickable);
    if (m_written < first)
        return contentY > m_written && contentY <= first + 1;
    return m_written > last && contentY < m_written && contentY >= last - 1;
}

} // namespace Material3
