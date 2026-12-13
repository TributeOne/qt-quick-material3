// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework and from Flutter's Material library, see togglemotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "togglemotion.h"

#include "color/colormath.h"

#include <QtCore/QAbstractAnimation>
#include <QtCore/QCoreApplication>
#include <QtCore/QEasingCurve>
#include <QtCore/QList>
#include <QtCore/QPointF>
#include <QtCore/QPointer>

namespace Material3 {

// The clock of all toggles that move. It belongs to the application, whose animations are over
// before it goes.
class ToggleClock : public QAbstractAnimation
{
public:
    static void add(ToggleMotion *motion)
    {
        static QPointer<ToggleClock> clock;
        if (!clock)
            clock = new ToggleClock(QCoreApplication::instance());
        clock->run(motion);
    }

    // until it is stopped
    int duration() const override { return -1; }

protected:
    void updateCurrentTime(int time) override
    {
        // what a toggle tells can end another one, or begin its way
        const QList<QPointer<ToggleMotion>> motions = m_motions;
        for (const QPointer<ToggleMotion> &motion : motions) {
            if (!motion || motion->m_time == time)
                continue;
            const int elapsed = time - motion->m_time;
            motion->m_time = time;
            motion->advance(elapsed);
        }
        m_motions.removeIf([](const QPointer<ToggleMotion> &motion) {
            return !motion || !motion->isRunning();
        });
        if (m_motions.isEmpty())
            stop();
    }

private:
    using QAbstractAnimation::QAbstractAnimation;

    void run(ToggleMotion *motion)
    {
        if (m_motions.contains(motion))
            return;
        motion->m_time = state() == Running ? currentTime() : 0;
        m_motions.append(motion);
        if (state() != Running)
            start();
    }

    QList<QPointer<ToggleMotion>> m_motions;
};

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
    m_reaction.run(m_pressed);
    m_hoverFade.setValue(m_hovered || m_focused ? 1.0 : 0.0);
    m_focusFade.setValue(m_hovered || m_focused ? 1.0 : 0.0);
    m_complete = true;
    if (isRunning())
        ToggleClock::add(this);
    update();
}

void ToggleMotion::changeInput()
{
    if (m_complete) {
        if (isRunning())
            ToggleClock::add(this);
        update();
    }
    emit inputsChanged();
}

// animateToValue (TG:189-206): to a value of null the controller starts again from 0
void ToggleMotion::setCheckState(Qt::CheckState checkState)
{
    if (m_checkState == checkState)
        return;
    m_checkState = checkState;
    if (m_complete) {
        if (checkState == Qt::PartiallyChecked)
            m_position.setValue(0.0);
        m_position.run(checkState != Qt::Unchecked);
    }
    changeInput();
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
    update();
}

bool ToggleMotion::isRunning() const
{
    return m_position.running || m_reaction.running || m_hoverFade.running
            || m_focusFade.running;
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
