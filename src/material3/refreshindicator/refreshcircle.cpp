// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): see refreshcircle.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "refreshcircle.h"

#include <QtCore/qmath.h>

#include <algorithm>
#include <cmath>

namespace Material3 {
namespace RefreshCircle {

// Interval(0.1, _strokeHeadInterval) (:1391-1393, 1460-1462)
static double grown(double value)
{
    return std::clamp((value - headBegin) / (headEnd - headBegin), 0.0, 1.0);
}

// _additionalRotationTween (:1395-1410), in turns of 180 degrees
static double additionalRotation(double value)
{
    if (value < headEnd)
        return -0.1 + (-0.2 + 0.1) * value / headEnd;
    return -0.2 + (1.35 + 0.2) * (value - headEnd) / (1.0 - headEnd);
}

// The first half of the arc's cycle is its growing (:1427-1429)
static double timeOf(double value)
{
    return grown(value) * ProgressMotion::circularPathCycle / 2.0;
}

static ProgressMotion::Arc arcAt(double milliseconds, double value)
{
    ProgressMotion::CircularPhase phase = ProgressMotion::circularPhase(milliseconds);
    phase.head *= 1.05; // "Lengthen the arc a little" (:1441-1442)
    ProgressMotion::Arc arc = ProgressMotion::circularArc(phase);
    arc.start += M_PI * additionalRotation(value); // Transform.rotate (:1468, 1504)
    return arc;
}

Look pulled(double value)
{
    value = std::clamp(value, 0.0, 1.0);
    return { arcAt(timeOf(value), value), grown(value) };
}

Look turning(double value, double milliseconds)
{
    value = std::clamp(value, 0.0, 1.0);
    return { arcAt(timeOf(value) + milliseconds, value), 0.0 };
}

QPolygonF arrowHead(const Look &look, double radius, double strokeWidth)
{
    if (look.head <= 0.0)
        return {};
    const double end = look.arc.start + look.arc.sweep;
    const QPointF out(std::cos(end), std::sin(end));
    const QPointF ahead(-out.y(), out.x());
    const double size = strokeWidth * 2.0 * look.head;
    const QPointF inner = out * (radius - size);
    return QPolygonF({ inner, out * (radius + size), out * radius + ahead * size, inner });
}

} // namespace RefreshCircle

RefreshCircleMotion::RefreshCircleMotion(QObject *parent)
    : QObject(parent), m_look(RefreshCircle::pulled(0.0))
{
}

void RefreshCircleMotion::setIndeterminate(bool indeterminate)
{
    if (m_indeterminate == indeterminate)
        return;
    m_indeterminate = indeterminate;
    update();
}

void RefreshCircleMotion::setPosition(qreal position)
{
    if (m_position == position)
        return;
    m_position = position;
    update();
}

void RefreshCircleMotion::setClock(qreal milliseconds)
{
    if (m_clock == milliseconds)
        return;
    m_clock = milliseconds;
    update();
}

void RefreshCircleMotion::setSize(qreal size)
{
    if (m_size == size)
        return;
    m_size = size;
    update();
}

void RefreshCircleMotion::setStrokeWidth(qreal width)
{
    if (m_strokeWidth == width)
        return;
    m_strokeWidth = width;
    update();
}

qreal RefreshCircleMotion::startAngle() const
{
    return qRadiansToDegrees(m_look.arc.start);
}

qreal RefreshCircleMotion::sweepAngle() const
{
    return qRadiansToDegrees(m_look.arc.sweep);
}

QList<QPointF> RefreshCircleMotion::arrowHead() const
{
    return RefreshCircle::arrowHead(m_look, radius(), m_strokeWidth)
            .translated(m_size / 2.0, m_size / 2.0);
}

void RefreshCircleMotion::update()
{
    if (!m_indeterminate)
        m_pulled = m_position;
    m_look = m_indeterminate ? RefreshCircle::turning(m_pulled, m_clock)
                             : RefreshCircle::pulled(m_position);
    emit inputsChanged();
    emit lookChanged();
}

} // namespace Material3
