// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework and from Flutter's Material library, see togglemotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which springs move a check box and a radio button, from
// Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Checkbox.kt and RadioButton.kt), see togglemotion.h.
// Copyright 2021 The Android Open Source Project. Used under the Apache License, Version 2.0,
// see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: as in togglemotion.h.

#include "togglemotion.h"

#include "color/colormath.h"
#include "spring/springs.h"

#include <QtCore/QEasingCurve>
#include <QtCore/QPointF>

#include <algorithm>

namespace Material3 {

static QEasingCurve cubic(double a, double b, double c, double d)
{
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment({ a, b }, { c, d }, { 1.0, 1.0 });
    return curve;
}

double ToggleMotion::positionAt(double value, bool reverseCurve)
{
    // Curves.easeIn and Curves.easeOut (flutter: animation/curves.dart:1529, 1632)
    static const QEasingCurve easeIn = cubic(0.42, 0.0, 1.0, 1.0);
    static const QEasingCurve easeOut = cubic(0.0, 0.0, 0.58, 1.0);
    return (reverseCurve ? easeOut : easeIn).valueForProgress(value);
}

double ToggleMotion::reactionAt(double value)
{
    // Curves.fastOutSlowIn (flutter: animation/curves.dart:1867)
    static const QEasingCurve fastOutSlowIn = cubic(0.4, 0.0, 0.2, 1.0);
    return fastOutSlowIn.valueForProgress(value);
}

QColor ToggleMotion::overlayColor(const ColorScheme &colors, bool selected, bool hovered,
                                  bool focused, bool pressed, bool error)
{
    if (!pressed && !hovered && !focused)
        return QColor(0, 0, 0, 0); // CBD:108, 119; RDD:64, 75
    // of the states pressed comes first, then hovered; a press has the color of the other value
    const double opacity = !pressed && hovered ? 0.08 : 0.1;
    if (error)
        return withOpacity(colors.error(), opacity); // CBD:87-97
    const bool primary = pressed ? !selected : selected; // CBD:98-118; RDD:54-74
    return withOpacity(primary ? colors.primary() : colors.onSurface(), opacity);
}

ToggleMotion::ToggleMotion(QObject *parent) : QObject(parent) { }

ToggleMotion::~ToggleMotion() = default;

void ToggleMotion::componentComplete()
{
    m_position.setValue(m_checkState == Qt::Unchecked ? 0.0 : 1.0);
    m_previous = m_checkState;
    m_reaction.run(m_pressed);
    m_hoverFade.setValue(m_hovered || m_focused ? 1.0 : 0.0);
    m_focusFade.setValue(m_hovered || m_focused ? 1.0 : 0.0);
    m_complete = true;
    if (isRunning())
        MotionClock::run(this);
    update();
}

void ToggleMotion::changeInput()
{
    if (m_complete) {
        if (isRunning())
            MotionClock::run(this);
        update();
    }
    emit inputsChanged();
}

// animateToValue (TG:189-206): to a value of null the controller starts again from 0
void ToggleMotion::setCheckState(Qt::CheckState checkState)
{
    if (m_checkState == checkState)
        return;
    const Qt::CheckState before = m_checkState;
    m_checkState = checkState;
    if (m_complete) {
        // from what is shown, so before the position is sent on its way
        springTo(before);
        if (checkState == Qt::PartiallyChecked)
            m_position.setValue(0.0);
        m_position.run(checkState != Qt::Unchecked);
    }
    m_previous = before;
    changeInput();
    if (m_springs)
        emit springsChanged();
}

// Asks the level of the theme: with Material 3 Expressive the springs are there, made from
// what is shown, and go to the new value with the springs of the theme's scheme; with
// Material 3 there is none
void ToggleMotion::springTo(Qt::CheckState before)
{
    auto scheme = Springs::expressiveScheme(this);
    if (!scheme) {
        // A way that began with springs ends with them, under the scheme it began with: the
        // level of Material 3 takes the toggle when the springs and the position rest, where
        // both levels show the same
        if (m_springs && (m_springs->isRunning() || m_position.running)) {
            scheme = m_springs->scheme;
        } else {
            if (m_springs) {
                m_springs.reset();
                emit springsChanged();
            }
            return;
        }
    }
    if (!m_springs) {
        // What the toggle of the other level shows at the position t, also on its way, as
        // the numbers of this one
        const double t = m_shownPosition;
        double mark = t;
        double morph = 0.0;
        double box = t;
        double side = t;
        double check = t;
        if (kind == CheckBox) {
            const bool fromOrToOff = m_previous == Qt::Unchecked || before == Qt::Unchecked;
            // the fill over the first quarter, the side over the first half (CB:772-776,
            // 885-889), the mark's color that of the value (CB:639-643)
            box = fromOrToOff ? std::min(1.0, 4.0 * t) : 1.0;
            side = fromOrToOff ? (t <= 0.5 ? t : 1.0) : 1.0;
            check = before != Qt::Unchecked ? 1.0 : 0.0;
            if (fromOrToOff) {
                // drawn over the second half (CB:888-895)
                mark = t > 0.5 ? (t - 0.5) * 2.0 : 0.0;
                morph = m_previous == Qt::PartiallyChecked || before == Qt::PartiallyChecked
                        ? 1.0 : 0.0;
            } else {
                // the one mark gives way to the other over the two halves (CB:897-918)
                mark = 1.0;
                morph = before == Qt::PartiallyChecked ? t : 1.0 - t;
            }
        }
        const SpringDescription none;
        m_springs.reset(new ToggleSprings { SpringController(none, mark),
                                            SpringController(none, morph),
                                            SpringController(none, box),
                                            SpringController(none, side),
                                            SpringController(none, check) });
        for (SpringController *spring : { &m_springs->mark, &m_springs->morph, &m_springs->box,
                                          &m_springs->side, &m_springs->check }) {
            spring->snapToEnd = true;
        }
    }
    ToggleSprings &springs = *m_springs;
    springs.scheme = *scheme;
    const bool on = m_checkState != Qt::Unchecked;
    const double end = on ? 1.0 : 0.0;
    if (kind == Radio) {
        springs.mark.spring = Springs::spring(*scheme, Springs::FastSpatial); // CR:109
        springs.mark.animateTo(end);
        springs.box.spring = Springs::spring(*scheme, Springs::DefaultEffects); // CR:115
        springs.box.animateTo(end);
        return;
    }
    // colorAnimationSpecForState (CC:976-983): the box out is the faster one
    const SpringDescription effects =
            Springs::spring(*scheme, on ? Springs::DefaultEffects : Springs::FastEffects);
    for (SpringController *color : { &springs.box, &springs.side, &springs.check }) {
        color->spring = effects;
        color->animateTo(end); // CC:568-585
    }
    if (!on) {
        // snap(delayMillis = SnapAnimationDelay) of both (CC:538, 556): what is drawn of the
        // mark stays for that time
        springs.mark.stop();
        springs.morph.stop();
        springs.hold = markHold;
        return;
    }
    springs.hold = -1.0;
    const SpringDescription spatial = Springs::spring(*scheme, Springs::DefaultSpatial); // CC:531
    const double morph = m_checkState == Qt::PartiallyChecked ? 1.0 : 0.0; // CC:559-565
    if (before == Qt::Unchecked) {
        springs.morph.setValue(morph); // snap() (CC:555)
    } else {
        springs.morph.spring = spatial; // CC:557
        springs.morph.animateTo(morph);
    }
    springs.mark.spring = spatial; // CC:537, 539
    springs.mark.animateTo(1.0); // CC:543-547
}

void ToggleMotion::settleColors()
{
    if (!m_springs)
        return;
    m_springs->box.setValue(m_springs->box.target());
    m_springs->side.setValue(m_springs->side.target());
    emit springsChanged();
}

qreal ToggleMotion::markValue() const
{
    return m_springs ? m_springs->mark.value() : (m_checkState != Qt::Unchecked ? 1.0 : 0.0);
}

qreal ToggleMotion::morphValue() const
{
    if (!m_springs)
        return m_checkState == Qt::PartiallyChecked ? 1.0 : 0.0;
    return std::clamp(m_springs->morph.value(), 0.0, 1.0);
}

qreal ToggleMotion::boxValue() const
{
    if (!m_springs)
        return m_checkState != Qt::Unchecked ? 1.0 : 0.0;
    return std::clamp(m_springs->box.value(), 0.0, 1.0);
}

qreal ToggleMotion::sideValue() const
{
    if (!m_springs)
        return m_checkState != Qt::Unchecked ? 1.0 : 0.0;
    return std::clamp(m_springs->side.value(), 0.0, 1.0);
}

qreal ToggleMotion::checkValue() const
{
    if (!m_springs)
        return m_checkState != Qt::Unchecked ? 1.0 : 0.0;
    return std::clamp(m_springs->check.value(), 0.0, 1.0);
}

// _handleHoverChanged and _handleFocusHighlightChanged (TG:261-287)
void ToggleMotion::setHovered(bool hovered)
{
    if (m_hovered == hovered)
        return;
    m_hovered = hovered;
    if (m_complete)
        m_hoverFade.run(hovered);
    changeInput();
}

void ToggleMotion::setFocused(bool focused)
{
    if (m_focused == focused)
        return;
    m_focused = focused;
    if (m_complete)
        m_focusFade.run(focused);
    changeInput();
}

// _handleTapDown and _handleTapEnd (TG:228-235, 252-259)
void ToggleMotion::setPressed(bool pressed)
{
    if (m_pressed == pressed)
        return;
    m_pressed = pressed;
    if (m_complete)
        m_reaction.run(pressed);
    changeInput();
}

void ToggleMotion::setError(bool error)
{
    if (m_error == error)
        return;
    m_error = error;
    changeInput();
}

void ToggleMotion::setColorScheme(const ColorScheme &colors)
{
    if (m_colors == colors)
        return;
    m_colors = colors;
    changeInput();
}

void ToggleMotion::advance(double milliseconds)
{
    m_position.advance(milliseconds);
    m_reaction.advance(milliseconds);
    m_hoverFade.advance(milliseconds);
    m_focusFade.advance(milliseconds);
    if (m_springs && m_springs->isRunning()) {
        ToggleSprings &springs = *m_springs;
        springs.mark.advance(milliseconds);
        springs.morph.advance(milliseconds);
        springs.box.advance(milliseconds);
        springs.side.advance(milliseconds);
        springs.check.advance(milliseconds);
        if (springs.hold >= 0.0) {
            springs.hold -= milliseconds;
            // the value of the end from the delay on (CC:538, 556)
            if (springs.hold <= 0.0) {
                springs.hold = -1.0;
                springs.mark.setValue(0.0);
                springs.morph.setValue(0.0);
            }
        }
        update();
        emit springsChanged();
        return;
    }
    update();
}

bool ToggleMotion::isRunning() const
{
    return m_position.running || m_reaction.running || m_hoverFade.running
            || m_focusFade.running || (m_springs && m_springs->isRunning());
}

void ToggleMotion::update()
{
    const double position = positionAt(m_position.value, m_position.usesReverseCurve());

    // paintRadialReaction (TG:620-647)
    const bool shown = m_reaction.status != AnimationController::Dismissed
            || m_hoverFade.status != AnimationController::Dismissed
            || m_focusFade.status != AnimationController::Dismissed;
    const double radius = m_hovered || m_focused
            ? splashRadius
            : splashRadius * reactionAt(m_reaction.value);
    QColor color;
    if (shown) {
        // CB:596-637; RD:665-704: the press's color is that of both values by the position,
        // the hover's and the focus's that of the value now, with the press's in their place
        // while one is down
        const bool selected = m_checkState != Qt::Unchecked;
        const auto overlay = [this, selected](bool hovered, bool focused) {
            return overlayColor(m_colors, selected, hovered, focused, m_pressed, m_error);
        };
        const QColor off = overlayColor(m_colors, false, false, false, true, m_error);
        const QColor on = overlayColor(m_colors, true, false, false, true, m_error);
        color = mixColors(mixColors(mixColors(off, on, position), overlay(true, m_focused),
                                    reactionAt(m_hoverFade.value)),
                          overlay(m_hovered, true), reactionAt(m_focusFade.value));
    }

    const bool moved = m_shownPosition != position;
    const bool reacted = m_reactionShown != shown || m_reactionRadius != radius
            || m_reactionColor != color;
    m_shownPosition = position;
    m_reactionShown = shown;
    m_reactionRadius = radius;
    m_reactionColor = color;
    // told when both are right: a handler may read either
    if (moved)
        emit positionChanged();
    if (reacted)
        emit reactionChanged();
}

} // namespace Material3
