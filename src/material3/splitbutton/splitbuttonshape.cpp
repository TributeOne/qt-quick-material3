// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, see
// splitbuttonshape.h.
// Copyright 2024 The Android Open Source Project. Used under the Apache License, Version
// 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this
// project (BSD-3-Clause, see LICENSE).
//
// Short references: as in splitbuttonshape.h.

#include "splitbuttonshape.h"

#include "splitbuttondefaults.h"

#include "motion/itemseen.h"
#include "spring/springs.h"

#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

#include <algorithm>

namespace Material3 {

CornerShape SplitButtonShape::shapeOf(bool trailing, double innerCorner,
                                      double pressedInnerCorner, bool pressed, bool checked)
{
    // SB:1323-1328: the pressed shape, then the checked one, which only the trailing button
    // has (SB:462, 501), then the shape at rest
    if (!pressed && checked && trailing)
        return CornerShape::all(CornerSize::full()); // TrailingCheckedShape, SB:427
    const CornerSize inner = CornerSize::dp(pressed ? pressedInnerCorner : innerCorner);
    const CornerSize outer = CornerSize::full(); // OuterCornerSize, SB:279
    // RoundedCornerShape(topStart, topEnd, bottomEnd, bottomStart) (SB:424-425, 466-467)
    return trailing ? CornerShape { inner, outer, outer, inner }
                    : CornerShape { outer, inner, inner, outer };
}

double SplitButtonShape::opticalOffsetOf(const CornerShape &shape, double width, double height)
{
    // AS:140-151: each corner in the box, no more than half the height
    const double shortest = std::max(0.0, std::min(width, height));
    const double most = std::max(0.0, height / 2.0);
    const auto corner = [&](const CornerSize &size) {
        return std::clamp(size.in(shortest), 0.0, most);
    };
    return SplitButtonDefaults::centerOpticallyCoefficient
            * ((corner(shape.topStart) + corner(shape.bottomStart)) / 2.0
               - (corner(shape.topEnd) + corner(shape.bottomEnd)) / 2.0);
}

SplitButtonShape::SplitButtonShape(QObject *parent)
    : QObject(parent)
    , m_motion(shapeOf(false, 0.0, 0.0, false, false))
{
}

SplitButtonShape::~SplitButtonShape() = default;

void SplitButtonShape::componentComplete()
{
    m_complete = true;
    follow();
}

// The shape of the state: at once while this is made and where nobody sees it, else on the
// way there
void SplitButtonShape::follow()
{
    const CornerShape shape =
            shapeOf(m_trailing, m_innerCorner, m_pressedInnerCorner, m_pressed, m_checked);
    if (shape == m_motion.target())
        return;
    const auto *item = qobject_cast<const QQuickItem *>(parent());
    if (!m_complete || (item && !isSeen(item))) {
        m_motion.jumpTo(shape);
    } else {
        // MotionSchemeKeyTokens.DefaultEffects (SB:697, 777, 889)
        m_motion.animateTo(shape,
                           Springs::spring(Springs::motionScheme(this), Springs::DefaultEffects));
        if (m_motion.isRunning())
            MotionClock::run(this);
    }
    emit shownChanged();
    if (m_wasRunning != m_motion.isRunning()) {
        m_wasRunning = m_motion.isRunning();
        emit runningChanged();
    }
}

void SplitButtonShape::setTrailing(bool trailing)
{
    if (m_trailing == trailing)
        return;
    m_trailing = trailing;
    emit inputChanged();
    follow();
}

void SplitButtonShape::setInnerCorner(qreal corner)
{
    if (m_innerCorner == corner)
        return;
    m_innerCorner = corner;
    emit inputChanged();
    follow();
}

void SplitButtonShape::setPressedInnerCorner(qreal corner)
{
    if (m_pressedInnerCorner == corner)
        return;
    m_pressedInnerCorner = corner;
    emit inputChanged();
    follow();
}

void SplitButtonShape::setPressed(bool pressed)
{
    if (m_pressed == pressed)
        return;
    m_pressed = pressed;
    emit inputChanged();
    follow();
}

void SplitButtonShape::setChecked(bool checked)
{
    if (m_checked == checked)
        return;
    m_checked = checked;
    emit inputChanged();
    follow();
}

void SplitButtonShape::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    emit shownChanged();
}

void SplitButtonShape::setWidth(qreal width)
{
    if (m_width == width)
        return;
    m_width = width;
    emit shownChanged();
}

void SplitButtonShape::setHeight(qreal height)
{
    if (m_height == height)
        return;
    m_height = height;
    emit shownChanged();
}

qreal SplitButtonShape::radius(int corner) const
{
    return m_motion.shown().radiiIn(m_width, m_height)[size_t(corner)];
}

qreal SplitButtonShape::opticalOffset() const
{
    return opticalOffsetOf(m_motion.shown(), m_width, m_height);
}

void SplitButtonShape::advance(double milliseconds)
{
    m_motion.advance(milliseconds);
    // the signal last: a handler may destroy this object (motion/motionclock.h)
    const bool running = m_motion.isRunning();
    const bool tells = m_wasRunning != running;
    m_wasRunning = running;
    const QPointer<SplitButtonShape> alive(this);
    emit shownChanged();
    if (alive && tells)
        emit runningChanged();
}

bool SplitButtonShape::isRunning() const
{
    return m_motion.isRunning();
}

} // namespace Material3
