// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages) and the framework, see slidermotionbase.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "slidermotionbase.h"

#include "motion/easings.h"
#include "textfield/composedtext.h"

#include <QtCore/QPointer>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Material3 {

// flutter: animation/curves.dart:1735
static constexpr Cubic easeInOut { 0.42, 0.0, 0.58, 1.0 };
// What two positions may differ by and still be one
static constexpr double nearly = 1e-9;

double SliderMotionBase::snapped(double position, double division)
{
    position = std::clamp(position, 0.0, 1.0);
    if (division <= 0.0)
        return position;
    return std::clamp(std::round(position / division) * division, 0.0, 1.0);
}

int SliderMotionBase::tickCount(double division, double travel)
{
    // RoundSliderTickMarkShape: the radius is a quarter of the track's height of 4
    static constexpr double tickWidth = 2.0;
    if (division <= 0.0 || travel * division < 3.0 * tickWidth - nearly)
        return 0;
    return int(std::floor(1.0 / division + nearly)) + 1;
}

bool SliderMotionBase::tickIsActive(double tick, double shownPosition)
{
    return tick <= shownPosition + nearly;
}

double SliderMotionBase::curvedAt(double value)
{
    // Curves.fastOutSlowIn (flutter: animation/curves.dart:1867), the same curve
    return Easings::legacy.transform(value);
}

double SliderMotionBase::easedAt(double value)
{
    return easeInOut.transform(value);
}

double SliderMotionBase::indicatorShift(double boxWidth, double center, double windowWidth,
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

void SliderMotionBase::Place::go(double to, bool moves)
{
    if (!moves) {
        rest(to);
    } else if (target != to || (onWay < 0.0 && shown != to)) {
        target = to;
        from = shown;
        onWay = from == to ? -1.0 : 0.0;
    }
}

void SliderMotionBase::Place::rest(double at)
{
    target = at;
    shown = at;
    onWay = -1.0;
}

void SliderMotionBase::Place::advance(double elapsed)
{
    if (onWay < 0.0)
        return;
    onWay += elapsed;
    if (onWay >= placeDuration)
        rest(target);
    else
        shown = from + (target - from) * easedAt(onWay / placeDuration);
}

SliderMotionBase::SliderMotionBase(QObject *parent) : QObject(parent)
{
    m_enable.setValue(1.0);
}

void SliderMotionBase::componentComplete()
{
    m_complete = true;
    settle();
    // a value that comes before the events of the creation are worked off is no way
    QMetaObject::invokeMethod(this, [this] { m_ready = true; }, Qt::QueuedConnection);
}

void SliderMotionBase::setControl(QQuickItem *control)
{
    if (input().control() == control)
        return;
    if (input().control()) {
        for (QObject *node : nodes())
            node->disconnect(this);
    }
    input().setControl(control);
    // A C++ connection of a signal runs after all the handlers and bindings in QML (Qt 6.11.3:
    // doActivate() in qobject.cpp): what the app does at the end of a press is done by then
    if (control) {
        for (QObject *node : nodes())
            connect(node, SIGNAL(pressedChanged()), this, SLOT(pressedChanged()));
    }
    emit inputsChanged();
}

void SliderMotionBase::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    if (m_ready)
        m_enable.run(enabled); // slider.dart:1353-1369, range_slider.dart:583-590
    else
        m_enable.setValue(enabled ? 1.0 : 0.0);
    emit inputsChanged();
    updateHover(false);
    update();
}

void SliderMotionBase::setDivision(qreal division)
{
    if (m_division == division)
        return;
    m_division = division;
    emit inputsChanged();
    retarget();
}

void SliderMotionBase::setSnaps(bool snaps)
{
    if (m_snaps == snaps)
        return;
    m_snaps = snaps;
    emit inputsChanged();
    retarget();
}

void SliderMotionBase::setTravelStart(qreal start)
{
    if (m_travelStart == start)
        return;
    m_travelStart = start;
    emit inputsChanged();
    update();
}

void SliderMotionBase::setTravelLength(qreal length)
{
    length = std::max(0.0, length);
    if (m_travelLength == length)
        return;
    m_travelLength = length;
    emit inputsChanged();
    update();
}

void SliderMotionBase::setMiddle(qreal middle)
{
    if (m_middle == middle)
        return;
    m_middle = middle;
    emit inputsChanged();
}

void SliderMotionBase::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    emit inputsChanged();
    update();
}

bool SliderMotionBase::isPressed() const
{
    const QList<QObject *> all = nodes();
    return std::any_of(all.begin(), all.end(), [](const QObject *node) {
        return node->property("pressed").toBool();
    });
}

void SliderMotionBase::pressedChanged()
{
    // the end of a delivery is the end too, and later
    if (!m_last && !isPressed())
        endPress();
}

void SliderMotionBase::setHovered(bool hovered)
{
    if (m_hovered == hovered)
        return;
    m_hovered = hovered;
    emit inputsChanged();
    updateHover(false);
    update();
}

void SliderMotionBase::setPointer(const QPointF &pointer)
{
    if (m_pointer == pointer)
        return;
    m_pointer = pointer;
    emit inputsChanged();
    updateHover(m_hovered);
    update();
}

void SliderMotionBase::trackPointer(const QPointF &place)
{
    // the same place may be on the thumb now
    m_pointer = place;
    updateHover(true);
}

void SliderMotionBase::setColorScheme(const ColorScheme &scheme)
{
    if (m_scheme == scheme)
        return;
    m_scheme = scheme;
    emit inputsChanged();
    update();
}

void SliderMotionBase::setClock(qreal milliseconds)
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

// As the template's, with the handle and the paddings the control gives it
// (Qt 6.11.3: QQuickSliderPrivate::positionAt(), positionAt() in qquickrangeslider.cpp); in the
// source _getValueFromGlobalPosition (slider.dart:1557-1571, range_slider.dart:1490-1507)
double SliderMotionBase::positionAt(qreal x) const
{
    if (m_travelLength <= 0.0)
        return 0.0;
    const double visual = std::clamp((x - m_travelStart) / m_travelLength, 0.0, 1.0);
    return m_mirrored ? 1.0 - visual : visual;
}

double SliderMotionBase::centerAt(double position) const
{
    return m_travelStart + (m_mirrored ? 1.0 - position : position) * m_travelLength;
}

double SliderMotionBase::dragPosition() const
{
    return m_snaps ? snapped(m_drag, m_division) : m_drag;
}

bool SliderMotionBase::placesTakeTime() const
{
    return m_division > 0.0 && m_ready;
}

void SliderMotionBase::beginPress()
{
    m_pressTimer.start();
    update();
}

void SliderMotionBase::losePress()
{
    m_pressTimer.stop();
    update();
}

void SliderMotionBase::endUnused()
{
    losePress();
}

void SliderMotionBase::beginInteraction(qreal x, bool keepIndicator)
{
    m_pressTimer.stop();
    m_interacting = true;
    m_last = false;
    m_overruled = false;
    m_drag = positionAt(x);
    m_overlay.run(true);
    if (m_division > 0.0) {
        m_indicator.run(true);
        if (keepIndicator)
            m_sinceIndicator = 0.0;
    }
    retarget();
}

// _handleDragUpdate (slider.dart:1642-1669, range_slider.dart:1573-1622)
void SliderMotionBase::beginDelivery(qreal x, bool last)
{
    m_delivering = true;
    m_last = last;
    m_overruled = false;
    m_drag = positionAt(x);
    retarget();
}

void SliderMotionBase::endDelivery()
{
    m_delivering = false;
    if (m_last)
        endPress();
}

// _endInteraction (slider.dart:1622-1636, range_slider.dart:1624-1639), which also follows when
// the gesture is taken away (onCancel, slider.dart:1161, range_slider.dart:1062, 1649-1651): the
// value the user saw last counts
void SliderMotionBase::endPress()
{
    input().abort();
    const bool last = std::exchange(m_last, false);
    if (!m_interacting) {
        endUnused();
        return;
    }
    const QPointer<SliderMotionBase> alive(this);
    if (!last && (m_overruled || !control()->property("live").toBool())) {
        // without moved(), which a pointer never causes when the control is not pressed
        write(activeNode(), valueAt(dragPosition()));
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
void SliderMotionBase::endStep()
{
    const QPointer<SliderMotionBase> alive(this);
    ComposedText::commit();
    if (alive)
        emit ended();
}

double SliderMotionBase::valueAt(double position) const
{
    double value = 0.0;
    QMetaObject::invokeMethod(control(), "valueAt", Q_RETURN_ARG(double, value),
                              Q_ARG(double, position));
    return value;
}

bool SliderMotionBase::write(QObject *node, double value)
{
    const double before = node->property("value").toDouble();
    const QPointer<QObject> alive(node);
    node->setProperty("value", value);
    return alive && node->property("value").toDouble() != before;
}

void SliderMotionBase::settle()
{
    input().abort();
    m_pressTimer.stop();
    m_sinceIndicator = -1.0;
    m_interacting = false;
    m_overlay.setValue(overlayRests() ? 1.0 : 0.0);
    m_indicator.setValue(indicatorRests() ? 1.0 : 0.0);
    m_enable.setValue(m_enabled ? 1.0 : 0.0);
    restPlaces();
    update();
}

void SliderMotionBase::advance(double elapsed)
{
    m_overlay.advance(elapsed);
    m_indicator.advance(elapsed);
    m_enable.advance(elapsed);
    advancePlaces(elapsed);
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
        // _handleTapDown (slider.dart:1675-1677, range_slider.dart:1653-1655)
        const QPointer<SliderMotionBase> alive(this);
        input().hold();
        if (!alive)
            return;
        m_overlay.advance(excess);
        m_indicator.advance(excess);
        if (m_sinceIndicator >= 0.0)
            m_sinceIndicator += excess;
        advancePlaces(excess);
    }
    update();
}

void SliderMotionBase::setOverlay(double radius, const QColor &color)
{
    m_overlayRadius = radius;
    m_overlayColor = color;
}

void SliderMotionBase::update()
{
    if (!m_complete)
        return;

    updatePlaces();
    const double overlay = curvedAt(m_overlay.value);
    updateOverlay(fullOverlayRadius * overlay, overlay);

    // slider.dart:1846-1849, range_slider.dart:1908-1912
    const bool indicatorShown = m_enabled && m_division > 0.0
            && m_indicator.status != AnimationController::Dismissed;
    const double indicatorScale = curvedAt(m_indicator.value);
    if (m_indicatorShown != indicatorShown || m_indicatorScale != indicatorScale) {
        m_indicatorShown = indicatorShown;
        m_indicatorScale = indicatorScale;
        emit indicatorChanged();
    }

    const Colors colors = colorsAt(easedAt(m_enable.value));
    if (!(m_colors == colors)) {
        m_colors = colors;
        emit colorsChanged();
    }

    const bool animating = m_overlay.running || m_indicator.running || m_enable.running
            || placesMove() || m_pressTimer.isRunning() || m_sinceIndicator >= 0.0;
    if (m_animating != animating) {
        m_animating = animating;
        emit animatingChanged();
    }
}

} // namespace Material3
