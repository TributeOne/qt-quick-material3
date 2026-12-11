// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its VisualDensity (theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtCore/QtAssert>
#include <QtCore/QtMinMax>

namespace Material3 {

// How compact the controls are, horizontally and vertically: the source's VisualDensity. A
// value. 0 is the size the Material specification gives; each step below makes a control
// four logical pixels smaller, each step above four larger. In QML it is what
// Theme.visualDensity gives, and a control computes its smallest size with it:
//
//     implicitHeight: Math.max(Theme.visualDensity.adjustedHeight(40), implicitContentHeight)
class VisualDensity
{
    Q_GADGET
    Q_PROPERTY(qreal horizontal READ horizontal FINAL)
    Q_PROPERTY(qreal vertical READ vertical FINAL)
    Q_PROPERTY(QPointF baseSizeAdjustment READ baseSizeAdjustment FINAL)
    QML_VALUE_TYPE(visualDensity)

public:
    static constexpr qreal minimumDensity = -4.0; // theme_data.dart:3317
    static constexpr qreal maximumDensity = 4.0; // theme_data.dart:3320

    // The standard density (theme_data.dart:3310)
    constexpr VisualDensity() = default;
    // Both between minimumDensity and maximumDensity (theme_data.dart:3311-3314)
    constexpr VisualDensity(qreal horizontal, qreal vertical)
        : m_horizontal(horizontal)
        , m_vertical(vertical)
    {
        Q_ASSERT(horizontal >= minimumDensity && horizontal <= maximumDensity);
        Q_ASSERT(vertical >= minimumDensity && vertical <= maximumDensity);
    }

    static constexpr VisualDensity standard() { return {}; } // theme_data.dart:3327
    // theme_data.dart:3337
    static constexpr VisualDensity comfortable() { return { -1.0, -1.0 }; }
    static constexpr VisualDensity compact() { return { -2.0, -2.0 }; } // theme_data.dart:3347

    constexpr qreal horizontal() const { return m_horizontal; }
    constexpr qreal vertical() const { return m_vertical; }

    // What the density adds to a size, in logical pixels: x to widths, y to heights
    // (theme_data.dart:3429-3436)
    constexpr QPointF baseSizeAdjustment() const
    {
        const qreal interval = 4.0; // theme_data.dart:3433
        return { m_horizontal * interval, m_vertical * interval };
    }

    // The smallest width and height of a control whose smallest size at the standard
    // density is the argument: the minWidth and minHeight of the source's
    // effectiveConstraints (theme_data.dart:3454-3468), never below 0. Its upper bound, the
    // constraints' own maximum, is left to the control: an item in Qt Quick has no
    // constraints to take it from.
    Q_INVOKABLE qreal adjustedWidth(qreal width) const
    {
        return qMax(0.0, width + baseSizeAdjustment().x());
    }
    Q_INVOKABLE qreal adjustedHeight(qreal height) const
    {
        return qMax(0.0, height + baseSizeAdjustment().y());
    }

    friend constexpr bool operator==(const VisualDensity &a, const VisualDensity &b)
    {
        return a.m_horizontal == b.m_horizontal && a.m_vertical == b.m_vertical;
    }
    friend constexpr bool operator!=(const VisualDensity &a, const VisualDensity &b)
    {
        return !(a == b);
    }

private:
    qreal m_horizontal = 0.0;
    qreal m_vertical = 0.0;
};

} // namespace Material3
