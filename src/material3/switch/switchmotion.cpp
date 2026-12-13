// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and the Flutter framework, see switchmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "switchmotion.h"

#include "motion/easings.h"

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

// Color.withOpacity keeps 8 bits of the opacity (flutter 3.47.9:
// engine/src/flutter/lib/ui/painting.dart:345-348)
static QColor withOpacity(QColor color, double opacity)
{
    color.setAlpha(int(std::round(255.0 * opacity)));
    return color;
}

// Color.alphaBlend over an opaque background (flutter 3.47.9:
// engine/src/flutter/lib/ui/painting.dart:468-484)
static QColor blendOver(const QColor &color, const QColor &background)
{
    if (color.alpha() == 255)
        return color;
    const float alpha = color.alphaF();
    const auto channel = [alpha](float a, float b) { return alpha * a + (1.0f - alpha) * b; };
    return QColor::fromRgbF(channel(color.redF(), background.redF()),
                            channel(color.greenF(), background.greenF()),
                            channel(color.blueF(), background.blueF()));
}

void SwitchController::run(bool forward)
{
    m_forward = forward;
    const double target = forward ? 1.0 : 0.0;
    m_left = duration * std::abs(target - value);
    running = m_left > 0.0;
    if (running)
        setStatus(forward ? Forward : Reverse);
    else
        setStatus(forward ? Completed : Dismissed);
}

void SwitchController::setValue(double newValue)
{
    running = false;
    value = std::clamp(newValue, 0.0, 1.0);
    if (value == 0.0)
        setStatus(Dismissed);
    else if (value == 1.0)
        setStatus(Completed);
    else
        setStatus(m_forward ? Forward : Reverse);
}

void SwitchController::advance(double milliseconds)
{
    if (!running)
        return;
    m_left -= milliseconds;
    // a share of the duration is not exactly whole
    if (m_left < 1e-6) {
        running = false;
        value = m_forward ? 1.0 : 0.0;
        setStatus(m_forward ? Completed : Dismissed);
        return;
    }
    const double left = m_left / duration;
    value = m_forward ? 1.0 - left : left;
}

void SwitchController::setStatus(Status newStatus)
{
    status = newStatus;
    if (status == Dismissed || status == Completed)
        m_curve = Dismissed;
    else if (m_curve == Dismissed)
        m_curve = status;
}

bool SwitchController::usesReverseCurve() const
{
    return m_curve == Reverse;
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
    if (share == 0.0)
        return a;
    if (share == 1.0)
        return b;
    const auto channel = [share](float from, float to) {
        return float(std::clamp(lerp(from, to, share), 0.0, 1.0));
    };
    return QColor::fromRgbF(channel(a.redF(), b.redF()), channel(a.greenF(), b.greenF()),
                            channel(a.blueF(), b.blueF()), channel(a.alphaF(), b.alphaF()));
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
        m_sincePress = 0.0;
    update();
}

void SwitchMotion::endPress()
{
    m_sincePress = -1.0;
    m_reaction.run(false);
    setPress(m_pressOnSwitch, false, false);
    update();
}

void SwitchMotion::loseTap()
{
    m_sincePress = -1.0;
    m_reaction.run(false);
    setPress(m_pressOnSwitch, false, true);
    update();
}

void SwitchMotion::beginDrag()
{
    m_sincePress = -1.0;
    m_reaction.run(true);
    setPress(m_pressOnSwitch, false, true);
    update();
}

void SwitchMotion::moveDrag(double pixels)
{
    m_linear = true;
    m_position.setValue(m_position.value + pixels / trackLength);
    update();
}

bool SwitchMotion::endDrag()
{
    const bool changes = (curvedPosition() >= 0.5) != m_checked;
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
    m_sincePress = -1.0;
    m_reaction.run(false);
    setPress(m_pressOnSwitch, false, true);
    if (m_position.value != (m_checked ? 1.0 : 0.0))
        animateToValue();
    update();
}

void SwitchMotion::settle()
{
    m_input.abort();
    m_dragSettles = false;
    m_linear = false;
    m_sincePress = -1.0;
    m_position.setValue(m_checked ? 1.0 : 0.0);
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

// animateToValue (TG:189-206)
void SwitchMotion::animateToValue()
{
    m_dragSettles = false;
    m_position.run(m_checked);
}

void SwitchMotion::advance(double elapsed)
{
    if (m_dragSettles)
        animateToValue();
    m_position.advance(elapsed);
    m_reaction.advance(elapsed);
    m_hoverFade.advance(elapsed);
    m_focusFade.advance(elapsed);
    if (m_sincePress >= 0.0) {
        m_sincePress += elapsed;
        if (m_sincePress >= pressTimeout) {
            m_reaction.run(true);
            m_reaction.advance(m_sincePress - pressTimeout);
            m_sincePress = -1.0;
            setPress(m_pressOnSwitch, true, false);
        }
    }
    update();
}

void SwitchMotion::update()
{
    if (!m_complete)
        return;

    const double position = curvedPosition();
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
    const QSizeF thumbSize = m_reaction.status == SwitchController::Completed
            ? QSizeF(2.0 * pressedRadius, 2.0 * pressedRadius)
            : thumbSizeAt(m_position.value, back, { 2.0 * m_offRadius, 2.0 * m_offRadius },
                          { 2.0 * m_onRadius, 2.0 * m_onRadius });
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

    const bool animating = m_position.running || m_reaction.running || m_hoverFade.running
            || m_focusFade.running || m_dragSettles || m_sincePress >= 0.0;
    if (m_animating != animating) {
        m_animating = animating;
        emit animatingChanged();
    }
}

} // namespace Material3
