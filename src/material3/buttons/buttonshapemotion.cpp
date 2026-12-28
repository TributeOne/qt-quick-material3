// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see
// buttonshapemotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: as in buttonshapemotion.h.

// No multiplication and addition of this file may become one fused operation: the radii are
// compared with the original's number by number (tests/auto/buttons/tst_buttonshapemotion.cpp),
// and the source runs on the Dart VM, which rounds after each operation. The part names this
// file as NO_FP_CONTRACT_SOURCES (part.cmake); the pragmas say the same for another build, see
// spring/springsimulation.cpp.
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "buttonshapemotion.h"

#include "motion/easings.h"
#include "shape/shapes.h"

namespace Material3 {

ButtonShape ButtonShape::fromRadius(double radius)
{
    if (radius >= Shapes::full)
        return { Stadium, 0.0, 0.0 };
    return { RoundedRectangle, radius, 1.0 };
}

ButtonShape ButtonShape::lerp(const ButtonShape &a, const ButtonShape &b, double t)
{
    switch (b.kind) {
    case Stadium:
        switch (a.kind) {
        case Stadium:
            return b; // SB:38-40
        case RoundedRectangle:
            return { Between, a.radius, 1.0 - t }; // SB:48-54
        case Between:
            break;
        }
        return { Between, a.radius, a.rectilinearity * (1.0 - t) }; // SB:349-355
    case RoundedRectangle:
        switch (a.kind) {
        case Stadium:
            return { Between, b.radius, t }; // SB:70-76
        case RoundedRectangle:
            // BorderRadiusGeometry.lerp: a.add((b.subtract(a)) * t) (RR:53-57, BR:203-210)
            return { RoundedRectangle, a.radius + (b.radius - a.radius) * t, 1.0 };
        case Between:
            break;
        }
        {
            const double rectilinearity = a.rectilinearity + (1.0 - a.rectilinearity) * t;
            if (a.radius == b.radius)
                return { Between, a.radius, rectilinearity }; // SB:357-362
            // Not the source's, which keeps a.radius (docs/decisions/0034): the radius that
            // puts radiusIn() on the straight line from a to b, whatever the box. That line is
            // (1 - t) * (a.radius * r + half * (1 - r)) + t * b.radius with r the
            // rectilinearity of a, and its part with half is the one the source's
            // rectilinearity gives already.
            const double radius = ((1.0 - t) * a.rectilinearity * a.radius + t * b.radius)
                    / rectilinearity;
            return { Between, radius, rectilinearity };
        }
    case Between:
        break;
    }
    // no button is given a shape between two as the one to go to; the source has a rule for
    // it (SB:364-370), which is not needed here
    return b;
}

double ButtonShape::radiusIn(double shortestSide) const
{
    switch (kind) {
    case Stadium:
        return shortestSide / 2.0; // SB:87-96
    case RoundedRectangle:
        return radius;
    case Between:
        break;
    }
    // BorderRadiusGeometry.lerp(borderRadius, all(shortestSide / 2), 1 - rectilinearity)
    // (SB:374-380, BR:203-210)
    return radius + (shortestSide / 2.0 - radius) * (1.0 - rectilinearity);
}

ButtonShapeMotion::ButtonShapeMotion(QObject *parent) : QObject(parent), m_shape(Shapes::full) { }

ButtonShapeMotion::~ButtonShapeMotion() = default;

ButtonShape ButtonShapeMotion::shapeAt(const ButtonShape &begin, const ButtonShape &end,
                                       double milliseconds)
{
    // Tween.transform (TW:362-368): the ends themselves
    if (milliseconds <= 0.0)
        return begin;
    if (milliseconds >= duration)
        return end;
    // identical shapes are not interpolated (BO:515-517)
    if (begin == end)
        return end;
    return ButtonShape::lerp(begin, end, Easings::legacy.transform(milliseconds / duration));
}

// didUpdateWidget of an implicitly animated widget (IA:386-407): from what is shown to the
// new shape, the time from 0
void ButtonShapeMotion::setShape(qreal shape)
{
    if (m_shape == shape)
        return;
    m_shape = shape;
    if (!m_complete) {
        m_begin = m_end = ButtonShape::fromRadius(shape);
        m_elapsed = duration;
    } else {
        m_begin = shown();
        m_end = ButtonShape::fromRadius(shape);
        m_elapsed = 0.0;
        MotionClock::run(this);
    }
    emit shapeChanged();
    emit radiusChanged();
}

void ButtonShapeMotion::setShortestSide(qreal shortestSide)
{
    if (m_shortestSide == shortestSide)
        return;
    m_shortestSide = shortestSide;
    emit shortestSideChanged();
    emit radiusChanged();
}

qreal ButtonShapeMotion::radius() const
{
    const ButtonShape shape = shown();
    return shape.kind == ButtonShape::Stadium ? Shapes::full : shape.radiusIn(m_shortestSide);
}

void ButtonShapeMotion::advance(double milliseconds)
{
    m_elapsed += milliseconds;
    emit radiusChanged();
}

bool ButtonShapeMotion::isRunning() const
{
    return m_elapsed < duration;
}

} // namespace Material3
