// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9, material_ui 1.14.0 and Jetpack Compose Material 3
// 1.5.0, see reordermotion.h.
// Copyright 2014 The Flutter Authors (the framework), Copyright 2013 The Flutter Authors
// (material_ui). Used under the BSD 3-Clause License. Copyright 2021, 2022 and 2025 The Android
// Open Source Project (Jetpack Compose). Used under the Apache License 2.0. For both see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "reordermotion.h"

#include "color/colormath.h"
#include "spring/springs.h"

#include <QtGui/QMatrix4x4>

#include <algorithm>

namespace Material3 {

// Curves.easeInOut (flutter: animation/curves.dart:1735)
static constexpr Cubic easeInOut { 0.42, 0.0, 0.58, 1.0 };

void ReorderShift::setHorizontal(bool horizontal)
{
    if (m_horizontal == horizontal)
        return;
    m_horizontal = horizontal;
    update();
}

void ReorderShift::moveTo(double target, bool animate)
{
    if (target == m_target)
        return;
    m_from = animate ? value() : target;
    m_target = target;
    m_way.setValue(0.0);
    if (animate)
        m_way.run(true);
    update();
}

void ReorderShift::reset()
{
    if (m_target == 0.0 && !m_way.running)
        return;
    m_target = 0.0;
    m_way.setValue(0.0);
    update();
}

double ReorderShift::value() const
{
    return m_way.running ? m_from + (m_target - m_from) * easeInOut.transform(m_way.value)
                         : m_target;
}

void ReorderShift::advance(double milliseconds)
{
    if (!m_way.running)
        return;
    m_way.advance(milliseconds);
    update();
}

void ReorderShift::applyTo(QMatrix4x4 *matrix) const
{
    const float way = float(value());
    if (way != 0.0F)
        matrix->translate(m_horizontal ? way : 0.0F, m_horizontal ? 0.0F : way);
}

ReorderProxyMotion::ReorderProxyMotion(QObject *parent)
    : QObject(parent)
    , m_color(SpringDescription())
    , m_shape(SpringDescription())
{
    m_color.snapToEnd = true;
    m_shape.snapToEnd = true;
}

QColor ReorderProxyMotion::mixed(const QColor &from, const QColor &to, qreal share)
{
    return mixColors(from, to, share);
}

double ReorderProxyMotion::materialElevation() const
{
    if (m_elapsed >= elevationDuration)
        return m_to;
    return m_from + (m_to - m_from) * Easings::legacy.transform(m_elapsed / elevationDuration);
}

qreal ReorderProxyMotion::elevation() const
{
    // a spring may pass its end, and there is no elevation below 0
    return m_expressive ? std::max(0.0, expressiveElevation * m_shape.value())
                        : materialElevation();
}

void ReorderProxyMotion::lift(const QObject *themed, bool animate)
{
    reset();
    const auto color = Springs::expressiveSpring(themed, Springs::DefaultEffects);
    const auto shape = Springs::expressiveSpring(themed, Springs::FastSpatial);
    m_expressive = color && shape;
    if (m_expressive) {
        m_color.spring = *color;
        m_shape.spring = *shape;
        if (animate) {
            m_color.animateTo(1.0);
            m_shape.animateTo(1.0);
        } else {
            m_color.setValue(1.0);
            m_shape.setValue(1.0);
        }
    } else if (!animate) {
        m_from = m_to = proxyElevation;
    }
    emit moved();
}

void ReorderProxyMotion::drop(bool animate)
{
    if (!animate) {
        reset();
        return;
    }
    if (m_expressive) {
        m_color.animateTo(0.0);
        m_shape.animateTo(0.0);
    }
}

void ReorderProxyMotion::reset()
{
    m_expressive = false;
    m_from = m_to = 0.0;
    m_elapsed = elevationDuration;
    m_color.setValue(0.0);
    m_shape.setValue(0.0);
    emit moved();
}

void ReorderProxyMotion::advance(double milliseconds, double animation)
{
    if (m_expressive) {
        m_color.advance(milliseconds);
        m_shape.advance(milliseconds);
    } else {
        m_elapsed = std::min(elevationDuration, m_elapsed + milliseconds);
        const double end = proxyElevation * easeInOut.transform(animation);
        if (end != m_to) {
            m_from = materialElevation();
            m_to = end;
            m_elapsed = 0.0;
        }
    }
    emit moved();
}

bool ReorderProxyMotion::isRunning() const
{
    return m_color.isRunning() || m_shape.isRunning() || m_elapsed < elevationDuration;
}

} // namespace Material3
