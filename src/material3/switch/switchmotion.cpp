// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and the Flutter framework, see switchmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which spring moves the thumb, from Material's library for
// Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Switch.kt), see switchmotion.h. Copyright 2022 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: as in switchmotion.h.

#include "switchmotion.h"

#include "color/colormath.h"
#include "motion/easings.h"
#include "spring/springs.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

// flutter: animation/curves.dart:1727, 1632, 1529
static constexpr Cubic easeOutBack { 0.175, 0.885, 0.32, 1.275 };
static constexpr Cubic easeOut { 0.0, 0.0, 0.58, 1.0 };
static constexpr Cubic easeIn { 0.42, 0.0, 1.0, 1.0 };
// The two parts of the thumb's size (switch.dart:1553-1566)
static constexpr Cubic stretchCurve { 0.31, 0.0, 0.56, 1.0 };
static constexpr Cubic shrinkCurve { 0.2, 0.0, 0.0, 1.0 };
// transitionalThumbSize (SD:217)
static constexpr QSizeF transitionalSize { 34.0, 22.0 };

// Curve.flipped (flutter: animation/curves.dart:1247)
static double flipped(const Cubic &curve, double t)
{
    return 1.0 - curve.transform(1.0 - t);
}

static double lerp(double a, double b, double t)
{
    return a + (b - a) * t;
}

static QSizeF lerp(const QSizeF &a, const QSizeF &b, double t)
{
    return { lerp(a.width(), b.width(), t), lerp(a.height(), b.height(), t) };
}

double SwitchMotion::positionAt(double value, bool reverseCurve, bool linear)
{
    if (linear)
        return value;
    return reverseCurve ? flipped(easeOutBack, value) : easeOutBack.transform(value);
}

double SwitchMotion::colorShareAt(double value, bool reverseCurve)
{
    return (reverseCurve ? easeIn : easeOut).transform(value);
}

QSizeF SwitchMotion::thumbSizeAt(double value, bool back, const QSizeF &off, const QSizeF &on)
{
    if (!back) {
        static constexpr double stretched = 11.0 / 100.0;
        static constexpr double arrived = 83.0 / 100.0;
        if (value < stretched)
            return lerp(off, transitionalSize, stretchCurve.transform(value / stretched));
        if (value < arrived) {
            const double t = (value - stretched) / (arrived - stretched);
            return lerp(transitionalSize, on, shrinkCurve.transform(t));
        }
        return on;
    }
    static constexpr double arrived = 17.0 / 100.0;
    static constexpr double stretched = 89.0 / 100.0;
    if (value < arrived)
        return off;
    if (value < stretched) {
        const double t = (value - arrived) / (stretched - arrived);
        return lerp(off, transitionalSize, flipped(shrinkCurve, t));
    }
    const double t = (value - stretched) / (1.0 - stretched);
    return lerp(transitionalSize, on, flipped(stretchCurve, t));
}

double SwitchMotion::reactionAt(double value)
{
    // Curves.fastOutSlowIn (flutter: animation/curves.dart:1867), the same curve
    return Easings::legacy.transform(value);
}

QColor SwitchMotion::mix(const QColor &a, const QColor &b, double share)
{
    return mixColors(a, b, share);
}

SwitchMotion::SwitchMotion(QObject *parent) : QObject(parent), m_input(this) { }

void SwitchMotion::componentComplete()
{
    m_complete = true;
    settle();
    QMetaObject::invokeMethod(this, [this] { m_ready = true; }, Qt::QueuedConnection);
}

void SwitchMotion::setControl(QQuickItem *control)
{
    if (m_input.control() == control)
        return;
    m_input.setControl(control);
    emit inputsChanged();
}

void SwitchMotion::setArea(QQuickItem *area)
{
    if (m_input.area() == area)
        return;
    m_input.setArea(area);
    emit inputsChanged();
}

void SwitchMotion::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    emit inputsChanged();
    update();
}

void SwitchMotion::setChecked(bool checked)
{
    if (m_checked == checked)
        return;
    m_checked = checked;
    emit inputsChanged();
    if (!m_ready) {
        m_position.setValue(m_checked ? 1.0 : 0.0);
        restSprings();
    } else {
        // didUpdateWidget (switch.dart:728-754): the curve of a drag goes where that makes
        // no jump
        const double position = curvedPosition();
        if (position == 0.0 || position == 1.0)
            m_linear = false;
        animateToValue();
    }
    update();
}

void SwitchMotion::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    m_input.setMirrored(mirrored);
    emit inputsChanged();
}

void SwitchMotion::setPressed(bool pressed)
{
    if (m_pressed == pressed)
        return;
    m_pressed = pressed;
    emit inputsChanged();
    if (pressed) {
        // a key or click() of the control: no pointer and no feedback of the switch, as for
        // the source's ActivateIntent (TG:117)
        if (!m_input.isBusy())
            setPress(false, false, false);
    } else if (m_input.isBusy()) {
        m_input.abort();
        abortPress();
    }
}

void SwitchMotion::setHovered(bool hovered)
{
    if (m_hovered == hovered)
        return;
    m_hovered = hovered;
    m_hoverFade.run(hovered); // TG:276-287
    emit inputsChanged();
    update();
}

void SwitchMotion::setFocused(bool focused)
{
    if (m_focused == focused)
        return;
    m_focused = focused;
    m_focusFade.run(focused); // TG:262-273
    emit inputsChanged();
    update();
}

void SwitchMotion::setColorScheme(const ColorScheme &colors)
{
    if (m_colors == colors)
        return;
    m_colors = colors;
    emit inputsChanged();
    update();
}

void SwitchMotion::setClock(qreal milliseconds)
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

void SwitchMotion::setPress(bool onSwitch, bool down, bool lost)
{
    if (m_pressOnSwitch == onSwitch && m_tapDown == down && m_tapLost == lost)
        return;
    m_pressOnSwitch = onSwitch;
    m_tapDown = down;
    m_tapLost = lost;
    emit pressChanged();
}

void SwitchMotion::beginPress(bool onSwitch)
{
    setPress(onSwitch, false, false);
    if (onSwitch)
        m_pressTimer.start();
    update();
}

void SwitchMotion::endPress()
{
    m_pressTimer.stop();
    m_reaction.run(false);
    setPress(m_pressOnSwitch, false, false);
    update();
}

void SwitchMotion::loseTap()
{
    m_pressTimer.stop();
    m_reaction.run(false);
    setPress(m_pressOnSwitch, false, true);
    update();
}

void SwitchMotion::beginDrag()
{
    // a drag is a way too: the thumb of Material 3 Expressive has its springs' place and size
    // while it is held
    prepareSprings();
    m_pressTimer.stop();
    m_reaction.run(true);
    setPress(m_pressOnSwitch, false, true);
    update();
}

void SwitchMotion::moveDrag(double pixels)
{
    // The finger takes the thumb where its spring has it, between the ends, and the colors
    // where their controller has them: each goes by the way of the finger from there, so
    // neither steps when a drag takes a thumb on its way
    if (m_springs) {
        const double held = std::clamp(m_springs->place.value(), 0.0, 1.0);
        m_springs->place.setValue(std::clamp(held + pixels / trackLength, 0.0, 1.0));
    }
    m_linear = true;
    m_position.setValue(m_position.value + pixels / trackLength);
    update();
}

bool SwitchMotion::endDrag()
{
    const bool changes = (shownPosition() >= 0.5) != m_checked;
    m_reaction.run(false);
    // The value changes after this, or not, when the control is in a group that keeps it
    if (changes)
        m_dragSettles = true;
    else
        animateToValue();
    update();
    return changes;
}

void SwitchMotion::abortPress()
{
    m_pressTimer.stop();
    m_reaction.run(false);
    setPress(m_pressOnSwitch, false, true);
    if (m_position.value != (m_checked ? 1.0 : 0.0)
        || (m_springs && m_springs->place.value() != (m_checked ? 1.0 : 0.0)))
        animateToValue();
    update();
}

void SwitchMotion::settle()
{
    m_input.abort();
    m_dragSettles = false;
    m_linear = false;
    m_pressTimer.stop();
    m_position.setValue(m_checked ? 1.0 : 0.0);
    restSprings();
    m_reaction.setValue(0.0);
    m_hoverFade.setValue(m_hovered ? 1.0 : 0.0);
    m_focusFade.setValue(m_focused ? 1.0 : 0.0);
    setPress(m_pressOnSwitch, false, m_tapLost);
    update();
}

double SwitchMotion::curvedPosition() const
{
    return positionAt(m_position.value, m_position.usesReverseCurve(), m_linear);
}

double SwitchMotion::shownPosition() const
{
    return m_springs ? m_springs->place.value() : curvedPosition();
}

// The springs at the value of the moment, at rest
void SwitchMotion::restSprings()
{
    if (!m_springs)
        return;
    m_springs->place.setValue(m_position.value);
    m_springs->size.setValue(2.0 * (m_checked ? onRadius : offRadius));
}

// animateToValue (TG:189-206). With Material 3 Expressive the spring takes the thumb from
// where it is shown (CS:188, 315); the controller runs beside it for the colors.
void SwitchMotion::animateToValue()
{
    m_dragSettles = false;
    if (prepareSprings()) {
        m_springs->place.animateTo(m_checked ? 1.0 : 0.0); // CS:299-305, 315
        m_springs->size.animateTo(2.0 * (m_checked ? onRadius : offRadius)); // CS:286-291, 309
    }
    m_position.run(m_checked);
}

// Asks the level of the theme: with Material 3 Expressive the springs are there, made from
// what is shown, with the spring of the theme's scheme (CS:188); with Material 3 there is
// none
bool SwitchMotion::prepareSprings()
{
    const auto spring = Springs::expressiveSpring(this, Springs::FastSpatial);
    if (!spring) {
        // A way that began with springs ends with them, with the spring they have: the level
        // of Material 3 takes the thumb at rest, where both levels show the same
        if (m_springs && (m_springs->place.isRunning() || m_springs->size.isRunning()))
            return true;
        m_springs.reset();
        return false;
    }
    if (!m_springs) {
        m_springs.reset(new ThumbSprings { SpringController(*spring, curvedPosition()),
                                           SpringController(*spring, m_thumbSize.width()) });
        m_springs->place.snapToEnd = true;
        m_springs->size.snapToEnd = true;
    }
    m_springs->place.spring = *spring;
    m_springs->size.spring = *spring;
    return true;
}

void SwitchMotion::advance(double elapsed)
{
    if (m_dragSettles)
        animateToValue();
    m_position.advance(elapsed);
    if (m_springs) {
        m_springs->place.advance(elapsed);
        m_springs->size.advance(elapsed);
    }
    m_reaction.advance(elapsed);
    m_hoverFade.advance(elapsed);
    m_focusFade.advance(elapsed);
    double excess = 0.0;
    if (m_pressTimer.advance(elapsed, &excess)) {
        m_reaction.run(true);
        m_reaction.advance(excess);
        setPress(m_pressOnSwitch, true, false);
    }
    update();
}

void SwitchMotion::update()
{
    if (!m_complete)
        return;

    const double position = shownPosition();
    const double reaction = reactionAt(m_reaction.value);

    // The radii at the ends follow the reaction while the thumb rests at an end, and stay
    // when it leaves it: a thumb that was pressed starts its way from 28
    // (switch.dart:1501-1534). The source renews them only in every second frame while the
    // reaction runs back (:1495-1499), here in each.
    if (m_reaction.status == SwitchController::Completed) {
        m_offRadius = pressedRadius;
        m_onRadius = pressedRadius;
    }
    if (position == 0.0) {
        m_offRadius = lerp(offRadius, pressedRadius, reaction);
        m_onRadius = onRadius;
    } else if (position == 1.0) {
        m_onRadius = lerp(onRadius, pressedRadius, reaction);
        m_offRadius = offRadius;
    }
    const bool back = m_position.status == SwitchController::Reverse
            || m_position.status == SwitchController::Completed;
    // switch.dart:1607-1616
    const QSizeF offSize(2.0 * m_offRadius, 2.0 * m_offRadius);
    const QSizeF onSize(2.0 * m_onRadius, 2.0 * m_onRadius);
    QSizeF thumbSize;
    if (m_reaction.status == SwitchController::Completed) {
        thumbSize = QSizeF(2.0 * pressedRadius, 2.0 * pressedRadius);
        // the size's spring is put on the pressed size, where it is on its way or not
        // (CS:307-311)
        if (m_springs) {
            m_springs->size.setValue(thumbSize.width());
            m_sizeHeld = true;
        }
    } else if (!m_springs) {
        thumbSize = thumbSizeAt(m_position.value, back, offSize, onSize);
    } else if (m_springs->size.isRunning() || (position != 0.0 && position != 1.0)) {
        // on its way the size is its spring's (CS:286-309), and a thumb that is held between
        // the ends keeps the one it has
        thumbSize = QSizeF(m_springs->size.value(), m_springs->size.value());
    } else {
        thumbSize = position == 0.0 ? offSize : onSize;
    }
    if (m_springs && !m_springs->size.isRunning()) {
        // the next way of the size begins with what is shown
        m_springs->size.setValue(thumbSize.width());
        // The press that held the size is over while the thumb is not at rest at an end:
        // the size goes from the pressed one to that of the thumb's end (CS:286-291, 309)
        if (m_sizeHeld && m_reaction.status != SwitchController::Completed
            && (m_springs->place.isRunning() || (position != 0.0 && position != 1.0))) {
            m_springs->size.animateTo(2.0 * (m_checked ? onRadius : offRadius));
        }
    }
    if (m_reaction.status != SwitchController::Completed)
        m_sizeHeld = false;
    if (m_shownPosition != position || m_thumbSize != thumbSize) {
        m_shownPosition = position;
        m_thumbSize = thumbSize;
        emit shapeChanged();
    }

    // The colors by state (SD:17-95). Pressed, hovered and focused give the same color.
    const QColor onSurface = m_colors.onSurface();
    const bool lit = m_hovered || m_focused;
    QColor offTrack = m_colors.surfaceContainerHighest(); // SD:80
    QColor onTrack = m_colors.primary(); // SD:69
    QColor offOutline = m_colors.outline(); // SD:93
    QColor offThumb = lit ? m_colors.onSurfaceVariant() : m_colors.outline(); // SD:38-46
    QColor onThumb = lit ? m_colors.primaryContainer() : m_colors.onPrimary(); // SD:26-35
    QColor offPressed = m_colors.onSurfaceVariant();
    QColor onPressed = m_colors.primaryContainer();
    if (!m_enabled) {
        offTrack = withOpacity(offTrack, 0.12); // SD:57
        onTrack = withOpacity(onSurface, 0.12); // SD:55
        offOutline = withOpacity(onSurface, 0.12); // SD:91
        offThumb = offPressed = withOpacity(onSurface, 0.38); // SD:23
        onThumb = onPressed = m_colors.surface(); // SD:21
    }
    const double share = colorShareAt(m_position.value, m_position.usesReverseCurve());
    const QColor trackColor = mix(offTrack, onTrack, share); // switch.dart:1624
    // Colors.transparent for a switch that is on (SD:88), which is black
    const QColor outlineColor = mix(offOutline, QColor(0, 0, 0, 0), share);
    // switch.dart:1634-1643
    const bool reacts = m_reaction.status != SwitchController::Dismissed;
    if (reacts || m_position.status == SwitchController::Forward)
        offThumb = offPressed;
    if (reacts || m_position.status == SwitchController::Reverse)
        onThumb = onPressed;
    // blended over the surface, so that the track does not show through (switch.dart:1645-1648)
    const QColor thumbColor = blendOver(mix(offThumb, onThumb, share), m_colors.surface());
    if (m_trackColor != trackColor || m_outlineColor != outlineColor
        || m_thumbColor != thumbColor) {
        m_trackColor = trackColor;
        m_outlineColor = outlineColor;
        m_thumbColor = thumbColor;
        emit colorsChanged();
    }

    // paintRadialReaction (TG:620-647). Nothing is shown around a disabled switch.
    const double radius = lit ? splashRadius : splashRadius * reaction;
    const bool reactionShown = m_enabled && radius > 0.0
            && (reacts || m_hoverFade.status != SwitchController::Dismissed
                || m_focusFade.status != SwitchController::Dismissed);
    QColor reactionColor;
    if (reactionShown) {
        // SD:98-123; of the states a switch has, hovered comes before focused
        const QColor base = m_checked ? m_colors.primary() : onSurface;
        const QColor press = mix(withOpacity(onSurface, 0.1),
                                 withOpacity(m_colors.primary(), 0.1), position);
        const QColor hover = withOpacity(base, 0.08);
        const QColor focus = withOpacity(base, m_hovered ? 0.08 : 0.1);
        reactionColor = mix(mix(press, hover, reactionAt(m_hoverFade.value)), focus,
                            reactionAt(m_focusFade.value));
    }
    if (m_reactionShown != reactionShown || m_reactionRadius != radius
        || m_reactionColor != reactionColor) {
        m_reactionShown = reactionShown;
        m_reactionRadius = radius;
        m_reactionColor = reactionColor;
        emit reactionChanged();
    }

    const bool animating = m_position.running
            || (m_springs && (m_springs->place.isRunning() || m_springs->size.isRunning()))
            || m_reaction.running || m_hoverFade.running || m_focusFade.running || m_dragSettles
            || m_pressTimer.isRunning();
    if (m_animating != animating) {
        m_animating = animating;
        emit animatingChanged();
    }
}

} // namespace Material3
