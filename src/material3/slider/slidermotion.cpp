// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see slidermotion.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "slidermotion.h"

#include "color/colormath.h"

#include <QtCore/QPointer>
#include <QtCore/QSignalBlocker>

#include <algorithm>
#include <cmath>

namespace Material3 {

// Elevations of the thumb (slider_parts.dart:693-694)
static constexpr double restingElevation = 1.0;
static constexpr double pressedElevation = 6.0;
// What two positions may differ by and still be one
static constexpr double nearly = 1e-9;

double SliderMotion::stepped(double position, double division, double unit, int steps)
{
    const double step = division > 0.0 ? division : unit;
    return std::clamp(snapped(position, division) + steps * step, 0.0, 1.0);
}

SliderMotion::SliderMotion(QObject *parent) : SliderMotionBase(parent), m_input(this) { }

QList<QObject *> SliderMotion::nodes() const
{
    return { control() };
}

QObject *SliderMotion::activeNode() const
{
    return control();
}

void SliderMotion::setPosition(qreal position)
{
    if (m_position == position)
        return;
    m_position = position;
    if (m_interacting && !m_delivering && isPressed())
        m_overruled = true;
    emit inputsChanged();
    retarget();
}

// _updateForFocus (slider.dart:1437-1449)
void SliderMotion::setFocused(bool focused)
{
    if (m_focused == focused)
        return;
    m_focused = focused;
    m_overlay.run(focused);
    if (division() > 0.0)
        m_indicator.run(focused);
    emit inputsChanged();
    update();
}

void SliderMotion::retarget()
{
    const bool free = m_interacting && !snaps();
    m_place.go(m_interacting ? dragPosition() : snapped(m_position, division()),
               placesTakeTime() && !free);
    update();
}

void SliderMotion::restPlaces()
{
    m_place.rest(snapped(m_position, division()));
}

// hoveringThumb and _updateForHover (slider.dart:1415-1425, 1451-1461, 1701-1703). As in the
// source a thumb that moves away from under a pointer at rest changes nothing.
void SliderMotion::updateHover(bool)
{
    const bool onThumb = isEnabled() && isHovered()
            && std::abs(pointer().x() - m_thumbCenter) <= fullOverlayRadius
            && std::abs(pointer().y() - middle()) <= fullOverlayRadius;
    if (m_onThumb == onThumb)
        return;
    m_onThumb = onThumb;
    if (onThumb)
        m_overlay.run(true);
    else if (!m_interacting && !m_focused)
        m_overlay.run(false);
}

// The template leaves its position where the pointer was when the value does not change with
// it: with live false and a press that was taken away, or with a step and a snapMode other
// than SnapAlways (Qt 6.11.3: QQuickSliderPrivate::handleMove(), handleRelease()). Only a
// new value makes it compute the position again, so it gets another one, unheard, and the
// old one back.
void SliderMotion::agree()
{
    QQuickItem *slider = control();
    const double from = slider->property("from").toDouble();
    const double to = slider->property("to").toDouble();
    const double value = slider->property("value").toDouble();
    if (from == to)
        return;
    const double position = (value - from) / (to - from);
    if (std::abs(slider->property("position").toDouble() - position) < nearly)
        return;
    {
        const QSignalBlocker blocker(slider);
        slider->setProperty("value", position < 0.5 ? to : from);
    }
    slider->setProperty("value", value);
}

void SliderMotion::step(int steps, qreal unit)
{
    if (!isEnabled() || m_interacting || !control())
        return;
    const QPointer<SliderMotion> alive(this);
    if (write(control(), valueAt(stepped(m_position, division(), unit, steps))))
        QMetaObject::invokeMethod(control(), "moved");
    if (alive)
        endStep();
}

void SliderMotion::updatePlaces()
{
    const double thumbCenter = centerAt(m_place.shown);
    if (m_placeShown != m_place.shown || m_thumbCenter != thumbCenter) {
        m_placeShown = m_place.shown;
        m_thumbCenter = thumbCenter;
        emit placeChanged();
    }
}

// The overlay's color by state (slider.dart:2232-2244): dragged before hovered, which is a
// mouse anywhere over the slider, before focused. Without a state it is transparent, so after
// a finger the circle is gone at once.
void SliderMotion::updateOverlay(double radius, double share)
{
    double opacity = 0.0;
    if (isEnabled() && m_interacting)
        opacity = 0.1;
    else if (isEnabled() && isHovered())
        opacity = 0.08;
    else if (isEnabled() && m_focused)
        opacity = 0.1;
    const QColor color = withOpacity(scheme().primary(), opacity);
    const bool shown = radius > 0.0 && opacity > 0.0;
    const double elevation = restingElevation + (pressedElevation - restingElevation) * share;
    if (overlayRadius() == radius && overlayColor() == color && m_overlayShown == shown
        && m_elevation == elevation) {
        return;
    }
    setOverlay(radius, color);
    m_overlayShown = shown;
    m_elevation = elevation;
    emit overlayChanged();
}

SliderMotionBase::Colors SliderMotion::colorsAt(double enabled) const
{
    const QColor primary = scheme().primary();
    const QColor onSurface = scheme().onSurface();
    return {
        mixColors(withOpacity(onSurface, 0.38), primary, enabled),
        mixColors(withOpacity(onSurface, 0.12), scheme().surfaceContainerHighest(), enabled),
        mixColors(withOpacity(onSurface, 0.12), withOpacity(primary, 0.54), enabled),
        mixColors(withOpacity(onSurface, 0.38), withOpacity(scheme().onPrimary(), 0.38), enabled),
        mixColors(withOpacity(onSurface, 0.38), withOpacity(scheme().onSurfaceVariant(), 0.38),
                  enabled),
        mixColors(blendOver(withOpacity(onSurface, 0.38), scheme().surface()), primary, enabled),
    };
}

} // namespace Material3
