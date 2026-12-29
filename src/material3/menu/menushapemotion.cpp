// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, see
// menushapemotion.h. Copyright 2022 The Android Open Source Project. Used under the Apache
// License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part
// of this project (BSD-3-Clause, see LICENSE).

#include "menushapemotion.h"

#include "motion/itemseen.h"
#include "spring/springs.h"

#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

namespace Material3 {

MenuShapeMotion::MenuShapeMotion(QObject *parent)
    : QObject(parent)
    , m_corners(CornerShape::all(CornerSize::dp(0.0)))
    , m_fill(SpringDescription())
    , m_iconShare(SpringDescription())
    , m_iconOpacity(SpringDescription())
{
    m_fill.snapToEnd = true;
    m_iconShare.snapToEnd = true;
    m_iconOpacity.snapToEnd = true;
}

MenuShapeMotion::~MenuShapeMotion() = default;

void MenuShapeMotion::componentComplete()
{
    m_corners.jumpTo(shape());
    m_fill.setValue(m_filled ? 1.0 : 0.0);
    m_iconShare.setValue(m_other ? 1.0 : 0.0);
    m_iconOpacity.setValue(m_other ? 1.0 : 0.0);
    m_complete = true;
    emit iconChanged();
    emit shownChanged();
}

CornerShape MenuShapeMotion::shape() const
{
    if (m_other)
        return CornerShape::all(CornerSize::dp(m_otherRadius));
    const CornerSize top = CornerSize::dp(m_restTop);
    const CornerSize bottom = CornerSize::dp(m_restBottom);
    return CornerShape { top, top, bottom, bottom };
}

bool MenuShapeMotion::moves() const
{
    const auto *item = qobject_cast<const QQuickItem *>(parent());
    return m_complete && (!item || isSeen(item));
}

// Another shape at rest or another selected one: no way leads there (M:2278, 2304)
void MenuShapeMotion::place()
{
    emit inputChanged();
    if (!m_complete || shape() == m_corners.target())
        return;
    m_corners.jumpTo(shape());
    emit shownChanged();
}

void MenuShapeMotion::aim(SpringController &controller, double target, int role)
{
    if (!moves()) {
        controller.setValue(target);
        return;
    }
    controller.spring = Springs::spring(Springs::motionScheme(this), Springs::Role(role));
    controller.animateTo(target);
}

void MenuShapeMotion::setRestTop(qreal radius)
{
    if (m_restTop == radius)
        return;
    m_restTop = radius;
    place();
}

void MenuShapeMotion::setRestBottom(qreal radius)
{
    if (m_restBottom == radius)
        return;
    m_restBottom = radius;
    place();
}

void MenuShapeMotion::setOtherRadius(qreal radius)
{
    if (m_otherRadius == radius)
        return;
    m_otherRadius = radius;
    place();
}

void MenuShapeMotion::setOther(bool other)
{
    if (m_other == other)
        return;
    m_other = other;
    emit inputChanged();
    if (!m_complete)
        return;
    if (moves()) {
        // MotionSchemeKeyTokens.FastSpatial (M:294, 2015)
        m_corners.animateTo(shape(),
                            Springs::spring(Springs::motionScheme(this), Springs::FastSpatial));
    } else {
        m_corners.jumpTo(shape());
    }
    aim(m_iconShare, other ? 1.0 : 0.0, Springs::FastSpatial); // M:2013
    aim(m_iconOpacity, other ? 1.0 : 0.0, Springs::FastEffects); // M:2014
    if (isRunning())
        MotionClock::run(this);
    emit iconChanged();
    emit shownChanged();
}

void MenuShapeMotion::setFilled(bool filled)
{
    if (m_filled == filled)
        return;
    m_filled = filled;
    emit inputChanged();
    if (!m_complete)
        return;
    aim(m_fill, filled ? 1.0 : 0.0, Springs::FastEffects); // M:2016-2019
    if (isRunning())
        MotionClock::run(this);
    emit shownChanged();
}

void MenuShapeMotion::setWidth(qreal width)
{
    if (m_width == width)
        return;
    m_width = width;
    emit shownChanged();
}

void MenuShapeMotion::setHeight(qreal height)
{
    if (m_height == height)
        return;
    m_height = height;
    emit shownChanged();
}

void MenuShapeMotion::advance(double milliseconds)
{
    m_corners.advance(milliseconds);
    m_fill.advance(milliseconds);
    m_iconShare.advance(milliseconds);
    m_iconOpacity.advance(milliseconds);
    // the signals last: a handler may destroy this object (motion/motionclock.h)
    const QPointer<MenuShapeMotion> self(this);
    emit iconChanged();
    if (self)
        emit shownChanged();
}

bool MenuShapeMotion::isRunning() const
{
    return m_corners.isRunning() || m_fill.isRunning() || m_iconShare.isRunning()
            || m_iconOpacity.isRunning();
}

} // namespace Material3
