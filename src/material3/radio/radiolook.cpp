// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see radiolook.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: what of a radio button its springs move and where the dot is
// kept in range, from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/RadioButton.kt), see radiolook.h. Copyright 2021 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "radiolook.h"

#include "color/colormath.h"
#include "ink/moduleitem_p.h"

#include <algorithm>

namespace Material3 {

RadioLook::RadioLook(QQuickItem *parent) : QQuickItem(parent), m_motion(this)
{
    m_motion.kind = ToggleMotion::Radio;
    // with Material 3 Expressive the springs' numbers are drawn (toggle/togglemotion.h)
    connect(&m_motion, &ToggleMotion::springsChanged, this, [this] {
        showColor();
        showDot();
    });
    connect(&m_motion, &ToggleMotion::positionChanged, this, [this] {
        showColor();
        showDot();
        emit positionChanged();
    });
    connect(&m_motion, &ToggleMotion::reactionChanged, this, &RadioLook::showReaction);
}

RadioLook::~RadioLook() = default;

QColor RadioLook::fillColor(const ColorScheme &colors, bool enabled, bool checked, bool hovered,
                            bool focused)
{
    if (!enabled)
        return withOpacity(colors.onSurface(), 0.38); // RDD:22, 36
    if (checked)
        return colors.primary(); // RDD:25-33
    return hovered || focused ? colors.onSurface() : colors.onSurfaceVariant(); // RDD:42-47
}

void RadioLook::setChecked(bool checked)
{
    if (isChecked() == checked)
        return;
    m_motion.setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    emit inputsChanged();
}

void RadioLook::setHovered(bool hovered)
{
    if (isHovered() == hovered)
        return;
    m_motion.setHovered(hovered);
    showColor();
    emit inputsChanged();
}

void RadioLook::setFocused(bool focused)
{
    if (isFocused() == focused)
        return;
    m_motion.setFocused(focused);
    showColor();
    emit inputsChanged();
}

void RadioLook::setPressed(bool pressed)
{
    if (isPressed() == pressed)
        return;
    m_motion.setPressed(pressed);
    emit inputsChanged();
}

void RadioLook::setColorScheme(const ColorScheme &colors)
{
    if (colorScheme() == colors)
        return;
    m_motion.setColorScheme(colors);
    showColor();
    emit inputsChanged();
}

void RadioLook::componentComplete()
{
    QQuickItem::componentComplete();
    m_motion.componentComplete();
    showColor();
    showDot();
}

void RadioLook::itemChange(ItemChange change, const ItemChangeData &value)
{
    if (change == ItemEnabledHasChanged) {
        // at once, in both directions (compose material3: RadioButton.kt:112-121)
        m_motion.settleColors();
        showColor();
    }
    QQuickItem::itemChange(change, value);
}

void RadioLook::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    showDot();
    showReaction();
}

// RD:641-661, 725-741, 840-851
void RadioLook::showColor()
{
    if (!isComponentComplete())
        return;
    const auto fill = [this](bool checked) {
        return fillColor(colorScheme(), isEnabled(), checked, isHovered(), isFocused());
    };
    // With Material 3 Expressive by the color's spring, and at once while the button is
    // disabled (compose material3: RadioButton.kt:112-121)
    const double share = !m_motion.usesSprings() ? dotPosition()
            : isEnabled() ? m_motion.boxValue() : (isChecked() ? 1.0 : 0.0);
    const QColor color = mixColors(fill(false), fill(true), share);
    if (m_color == color)
        return;
    m_color = color;
    if (m_dot)
        m_dot->setProperty("color", color);
    emit colorChanged();
}

// RD:844-851
void RadioLook::showDot()
{
    if (!isComponentComplete())
        return;
    // With Material 3 Expressive the share of the dot's spring, which goes beyond 1 and is no
    // dot below 0 (compose material3: RadioButton.kt:105-110, 156-158)
    const double share = m_motion.usesSprings() ? std::max(0.0, m_motion.markValue())
                                                : dotPosition();
    draw(m_dot, dotRadius * share, m_color);
}

// paintRadialReaction (TG:620-647), below the ring (RD:825)
void RadioLook::showReaction()
{
    if (!isComponentComplete())
        return;
    const bool made = m_reaction;
    draw(m_reaction, m_motion.isReactionShown() ? m_motion.reactionRadius() : 0.0,
         m_motion.reactionColor());
    if (!made && m_reaction && childItems().constFirst() != m_reaction)
        m_reaction->stackBefore(childItems().constFirst());
}

// A circle around the middle of the item; one that has not been seen yet is not made for a
// radius of 0
void RadioLook::draw(QPointer<QQuickItem> &circle, double radius, const QColor &color)
{
    if (!circle) {
        if (radius <= 0.0)
            return;
        circle = createModuleItem("ToggleCircle", this, {});
        if (!circle)
            return;
        circle->setParentItem(this);
        emit partsChanged();
    }
    circle->setVisible(radius > 0.0);
    circle->setSize({ 2.0 * radius, 2.0 * radius });
    circle->setPosition({ width() / 2.0 - radius, height() / 2.0 - radius });
    circle->setProperty("radius", radius);
    circle->setProperty("color", color);
}

} // namespace Material3
