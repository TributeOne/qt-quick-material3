// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages) and the framework, see slidermotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "slidermotion.h"

#include "color/colormath.h"
#include "motion/easings.h"
#include "textfield/composedtext.h"

#include <QtCore/QPointer>
#include <QtCore/QSignalBlocker>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Material3 {

// flutter: animation/curves.dart:1735
static constexpr Cubic easeInOut { 0.42, 0.0, 0.58, 1.0 };
// Elevations of the thumb (slider_parts.dart:693-694)
static constexpr double restingElevation = 1.0;
static constexpr double pressedElevation = 6.0;
// What two positions may differ by and still be one
static constexpr double nearly = 1e-9;

double SliderMotion::snapped(double position, double division)
{
    position = std::clamp(position, 0.0, 1.0);
    if (division <= 0.0)
        return position;
    return std::clamp(std::round(position / division) * division, 0.0, 1.0);
}

int SliderMotion::tickCount(double division, double travel)
{
    // RoundSliderTickMarkShape: the radius is a quarter of the track's height of 4
    static constexpr double tickWidth = 2.0;
    if (division <= 0.0 || travel * division < 3.0 * tickWidth - nearly)
        return 0;
    return int(std::floor(1.0 / division + nearly)) + 1;
}

bool SliderMotion::tickIsActive(double tick, double shownPosition)
{
    return tick <= shownPosition + nearly;
}

double SliderMotion::stepped(double position, double division, double unit, int steps)
{
    const double step = division > 0.0 ? division : unit;
    return std::clamp(snapped(position, division) + steps * step, 0.0, 1.0);
}

double SliderMotion::curvedAt(double value)
{
    // Curves.fastOutSlowIn (flutter: animation/curves.dart:1867), the same curve
    return Easings::legacy.transform(value);
}

double SliderMotion::easedAt(double value)
{
    return easeInOut.transform(value);
}

double SliderMotion::indicatorShift(double boxWidth, double center, double windowWidth,
                                    double textScale)
{
    static constexpr double edgePadding = 8.0;
    const double overflowLeft = std::max(0.0, boxWidth / 2.0 - center + edgePadding);
    const double overflowRight =
            std::max(0.0, boxWidth / 2.0 - (windowWidth - center - edgePadding));
    if (boxWidth < windowWidth)
        return overflowLeft - overflowRight;
    // slider_parts.dart:893, 895
    if (overflowLeft - overflowRight > 0.0)
        return overflowLeft - edgePadding * textScale;
    return -overflowRight + edgePadding * textScale;
}

SliderMotion::SliderMotion(QObject *parent) : QObject(parent), m_input(this)
{
    m_enable.setValue(1.0);
}

void SliderMotion::componentComplete()
{
    m_complete = true;
    settle();
    // a value that comes before the events of the creation are worked off is no way
    QMetaObject::invokeMethod(this, [this] { m_ready = true; }, Qt::QueuedConnection);
}

void SliderMotion::setControl(QQuickItem *control)
{
    if (m_input.control() == control)
        return;
    if (m_input.control())
        m_input.control()->disconnect(this);
    m_input.setControl(control);
    // A C++ connection of a signal runs after all the handlers and bindings in QML (Qt 6.11.3:
    // doActivate() in qobject.cpp): what the app does at the end of a press is done by then
    if (control)
        connect(control, SIGNAL(pressedChanged()), this, SLOT(pressedChanged()));
    emit inputsChanged();
}

void SliderMotion::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    if (m_ready)
        m_enable.run(enabled); // slider.dart:1353-1369
    else
        m_enable.setValue(enabled ? 1.0 : 0.0);
    emit inputsChanged();
    updateHover();
    update();
}

void SliderMotion::setPosition(qreal position)
{
    if (m_position == position)
        return;
    m_position = position;
    if (m_interacting && !m_delivering && control()->property("pressed").toBool())
        m_overruled = true;
    emit inputsChanged();
    retarget();
}

void SliderMotion::setDivision(qreal division)
{
    if (m_division == division)
        return;
    m_division = division;
    emit inputsChanged();
    retarget();
}

void SliderMotion::setSnaps(bool snaps)
{
    if (m_snaps == snaps)
        return;
    m_snaps = snaps;
    emit inputsChanged();
    retarget();
}

void SliderMotion::setTravelStart(qreal start)
{
    if (m_travelStart == start)
        return;
    m_travelStart = start;
    emit inputsChanged();
    update();
}

void SliderMotion::setTravelLength(qreal length)
{
    length = std::max(0.0, length);
    if (m_travelLength == length)
        return;
    m_travelLength = length;
    emit inputsChanged();
    update();
}

void SliderMotion::setMiddle(qreal middle)
{
    if (m_middle == middle)
        return;
    m_middle = middle;
    emit inputsChanged();
}

void SliderMotion::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    emit inputsChanged();
    update();
}

void SliderMotion::pressedChanged()
{
    // the end of a delivery is the end too, and later
    if (!m_last && !control()->property("pressed").toBool())
        endPress();
}

void SliderMotion::setHovered(bool hovered)
{
    if (m_hovered == hovered)
        return;
    m_hovered = hovered;
    emit inputsChanged();
    updateHover();
    update();
}

void SliderMotion::setPointer(const QPointF &pointer)
{
    if (m_pointer == pointer)
        return;
    m_pointer = pointer;
    emit inputsChanged();
    updateHover();
    update();
}

void SliderMotion::trackPointer(const QPointF &place)
{
    // the same place may be on the thumb now
    m_pointer = place;
    updateHover();
}

// _updateForFocus (slider.dart:1437-1449)
void SliderMotion::setFocused(bool focused)
{
    if (m_focused == focused)
        return;
    m_focused = focused;
    m_overlay.run(focused);
    if (m_division > 0.0)
        m_indicator.run(focused);
    emit inputsChanged();
    update();
}

void SliderMotion::setColorScheme(const ColorScheme &colors)
{
    if (m_colors == colors)
        return;
    m_colors = colors;
    emit inputsChanged();
    update();
}

void SliderMotion::setClock(qreal milliseconds)
{
    // As InkFeatures::setClock(): whole milliseconds, and a value below the last one is a
    // new start of the animation
    milliseconds = std::round(milliseconds);
    if (m_clock == milliseconds)
        return;
    const double elapsed = milliseconds > m_clock ? milliseconds - m_clock : 0.0;
    m_clock = milliseconds;
    emit clockChanged();
    if (elapsed > 0.0)
        advance(elapsed);
}

// As the template's, with the handle and the paddings Slider.qml gives it
// (Qt 6.11.3: QQuickSliderPrivate::positionAt()); in the source _getValueFromGlobalPosition
// (slider.dart:1557-1571)
double SliderMotion::positionAt(qreal x) const
{
    if (m_travelLength <= 0.0)
        return 0.0;
    const double visual = std::clamp((x - m_travelStart) / m_travelLength, 0.0, 1.0);
    return m_mirrored ? 1.0 - visual : visual;
}

double SliderMotion::dragPosition() const
{
    return m_snaps ? snapped(m_drag, m_division) : m_drag;
}

// The setter of value (slider.dart:1249-1271)
void SliderMotion::retarget()
{
    const double target = m_interacting ? dragPosition() : snapped(m_position, m_division);
    const bool free = m_interacting && !m_snaps;
    if (m_division > 0.0 && m_ready && !free) {
        if (m_target != target || (m_onWay < 0.0 && m_shown != target)) {
            m_target = target;
            m_from = m_shown;
            m_onWay = m_from == target ? -1.0 : 0.0;
        }
    } else {
        m_target = target;
        m_shown = target;
        m_onWay = -1.0;
    }
    update();
}

// hoveringThumb and _updateForHover (slider.dart:1415-1425, 1451-1461, 1701-1703). As in the
// source a thumb that moves away from under a pointer at rest changes nothing.
void SliderMotion::updateHover()
{
    const bool onThumb = m_enabled && m_hovered
            && std::abs(m_pointer.x() - m_thumbCenter) <= fullOverlayRadius
            && std::abs(m_pointer.y() - m_middle) <= fullOverlayRadius;
    if (m_onThumb == onThumb)
        return;
    m_onThumb = onThumb;
    if (onThumb)
        m_overlay.run(true);
    else if (!m_interacting && !m_focused)
        m_overlay.run(false);
}

void SliderMotion::showIndicator()
{
    if (m_division <= 0.0)
        return;
    m_indicator.run(true);
    m_sinceIndicator = 0.0;
}

void SliderMotion::beginPress()
{
    m_pressTimer.start();
    update();
}

void SliderMotion::losePress()
{
    m_pressTimer.stop();
    update();
}

void SliderMotion::beginInteraction(qreal x)
{
    m_pressTimer.stop();
    m_interacting = true;
    m_last = false;
    m_overruled = false;
    m_drag = positionAt(x);
    m_overlay.run(true);
    showIndicator();
    retarget();
}

// _handleDragUpdate (slider.dart:1642-1669)
void SliderMotion::beginDelivery(qreal x, bool last)
{
    m_delivering = true;
    m_last = last;
    m_overruled = false;
    m_drag = positionAt(x);
    retarget();
}

void SliderMotion::endDelivery()
{
    m_delivering = false;
    if (m_last)
        endPress();
}

// _endInteraction (slider.dart:1622-1636), which also follows when the gesture is taken away
// (onCancel, :1161): the value the user saw last counts
void SliderMotion::endPress()
{
    m_input.abort();
    const bool last = std::exchange(m_last, false);
    if (!m_interacting) {
        losePress();
        return;
    }
    const QPointer<SliderMotion> alive(this);
    if (!last && (m_overruled || !control()->property("live").toBool())) {
        double value = 0.0;
        QMetaObject::invokeMethod(control(), "valueAt", Q_RETURN_ARG(double, value),
                                  Q_ARG(double, dragPosition()));
        // without moved(), which a pointer never causes when the control is not pressed
        write(value);
    }
    if (alive)
        agree();
    if (!alive)
        return;
    m_overlay.run(false);
    if (m_division > 0.0 && m_sinceIndicator < 0.0)
        m_indicator.run(false);
    // The thumb is the pointer's until the app has heard of the end: an app that binds its
    // own value while the slider is not pressed has written the old one by now
    endStep();
    if (!alive)
        return;
    m_interacting = false;
    retarget();
}

// Tells the app of the end of a change, with a word that is still being composed in a text
// field in that field's text (textfield/composedtext.h)
void SliderMotion::endStep()
{
    const QPointer<SliderMotion> alive(this);
    ComposedText::commit();
    if (alive)
        emit ended();
}

// Gives the control a value as the user's, which leaves a binding of value in place; whether
// it is a new one
bool SliderMotion::write(double value)
{
    QQuickItem *slider = control();
    const double before = slider->property("value").toDouble();
    const QPointer<QQuickItem> alive(slider);
    slider->setProperty("value", value);
    return alive && slider->property("value").toDouble() != before;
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
    if (!m_enabled || m_interacting || !control())
        return;
    const QPointer<SliderMotion> alive(this);
    double value = 0.0;
    QMetaObject::invokeMethod(control(), "valueAt", Q_RETURN_ARG(double, value),
                              Q_ARG(double, stepped(m_position, m_division, unit, steps)));
    if (write(value))
        QMetaObject::invokeMethod(control(), "moved");
    if (alive)
        endStep();
}

void SliderMotion::settle()
{
    m_input.abort();
    m_pressTimer.stop();
    m_sinceIndicator = -1.0;
    m_interacting = false;
    m_overlay.setValue(m_focused || m_onThumb ? 1.0 : 0.0);
    m_indicator.setValue(m_focused && m_division > 0.0 ? 1.0 : 0.0);
    m_enable.setValue(m_enabled ? 1.0 : 0.0);
    m_target = snapped(m_position, m_division);
    m_shown = m_target;
    m_onWay = -1.0;
    update();
}

void SliderMotion::advancePlace(double elapsed)
{
    if (m_onWay < 0.0)
        return;
    m_onWay += elapsed;
    if (m_onWay >= placeDuration) {
        m_shown = m_target;
        m_onWay = -1.0;
    } else {
        m_shown = m_from + (m_target - m_from) * easedAt(m_onWay / placeDuration);
    }
}

void SliderMotion::advance(double elapsed)
{
    m_overlay.advance(elapsed);
    m_indicator.advance(elapsed);
    m_enable.advance(elapsed);
    advancePlace(elapsed);
    if (m_sinceIndicator >= 0.0) {
        m_sinceIndicator += elapsed;
        if (m_sinceIndicator >= leastIndicatorTime) {
            if (!m_interacting
                && m_indicator.status == AnimationController::Completed) {
                m_indicator.run(false);
                m_indicator.advance(m_sinceIndicator - leastIndicatorTime);
            }
            m_sinceIndicator = -1.0;
        }
    }
    double excess = 0.0;
    if (m_pressTimer.advance(elapsed, &excess)) {
        // _handleTapDown (slider.dart:1675-1677)
        const QPointer<SliderMotion> alive(this);
        m_input.hold();
        if (!alive)
            return;
        m_overlay.advance(excess);
        m_indicator.advance(excess);
        if (m_sinceIndicator >= 0.0)
            m_sinceIndicator += excess;
        advancePlace(excess);
    }
    update();
}

void SliderMotion::update()
{
    if (!m_complete)
        return;

    const double visual = m_mirrored ? 1.0 - m_shown : m_shown;
    const double thumbCenter = m_travelStart + visual * m_travelLength;
    if (m_placeShown != m_shown || m_thumbCenter != thumbCenter) {
        m_placeShown = m_shown;
        m_thumbCenter = thumbCenter;
        emit placeChanged();
    }

    // The overlay's color by state (slider.dart:2232-2244): dragged before hovered, which is
    // a mouse anywhere over the slider, before focused. Without a state it is transparent, so
    // after a finger the circle is gone at once.
    const QColor primary = m_colors.primary();
    const double overlay = curvedAt(m_overlay.value);
    const double radius = fullOverlayRadius * overlay;
    double opacity = 0.0;
    if (m_enabled && m_interacting)
        opacity = 0.1;
    else if (m_enabled && m_hovered)
        opacity = 0.08;
    else if (m_enabled && m_focused)
        opacity = 0.1;
    const QColor overlayColor = withOpacity(primary, opacity);
    const bool overlayShown = radius > 0.0 && opacity > 0.0;
    const double elevation = restingElevation + (pressedElevation - restingElevation) * overlay;
    if (m_overlayRadius != radius || m_overlayColor != overlayColor
        || m_overlayShown != overlayShown || m_elevation != elevation) {
        m_overlayRadius = radius;
        m_overlayColor = overlayColor;
        m_overlayShown = overlayShown;
        m_elevation = elevation;
        emit overlayChanged();
    }

    // slider.dart:1846-1849
    const bool indicatorShown = m_enabled && m_division > 0.0
            && m_indicator.status != AnimationController::Dismissed;
    const double indicatorScale = curvedAt(m_indicator.value);
    if (m_indicatorShown != indicatorShown || m_indicatorScale != indicatorScale) {
        m_indicatorShown = indicatorShown;
        m_indicatorScale = indicatorScale;
        emit indicatorChanged();
    }

    const double enabled = easedAt(m_enable.value);
    const QColor onSurface = m_colors.onSurface();
    const QColor activeTrack = mixColors(withOpacity(onSurface, 0.38), primary, enabled);
    const QColor inactiveTrack = mixColors(withOpacity(onSurface, 0.12),
                                           m_colors.surfaceContainerHighest(), enabled);
    const QColor secondaryTrack = mixColors(withOpacity(onSurface, 0.12),
                                            withOpacity(primary, 0.54), enabled);
    const QColor activeTick = mixColors(withOpacity(onSurface, 0.38),
                                        withOpacity(m_colors.onPrimary(), 0.38), enabled);
    const QColor inactiveTick = mixColors(withOpacity(onSurface, 0.38),
                                          withOpacity(m_colors.onSurfaceVariant(), 0.38),
                                          enabled);
    const QColor thumb = mixColors(blendOver(withOpacity(onSurface, 0.38), m_colors.surface()),
                                   primary, enabled);
    if (m_activeTrackColor != activeTrack || m_inactiveTrackColor != inactiveTrack
        || m_secondaryTrackColor != secondaryTrack || m_activeTickColor != activeTick
        || m_inactiveTickColor != inactiveTick || m_thumbColor != thumb) {
        m_activeTrackColor = activeTrack;
        m_inactiveTrackColor = inactiveTrack;
        m_secondaryTrackColor = secondaryTrack;
        m_activeTickColor = activeTick;
        m_inactiveTickColor = inactiveTick;
        m_thumbColor = thumb;
        emit colorsChanged();
    }

    const bool animating = m_overlay.running || m_indicator.running || m_enable.running
            || m_onWay >= 0.0 || m_pressTimer.isRunning() || m_sinceIndicator >= 0.0;
    if (m_animating != animating) {
        m_animating = animating;
        emit animatingChanged();
    }
}

} // namespace Material3
