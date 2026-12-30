// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages) and Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): see
// datepickercell.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License. Copyright 2022 The
// Android Open Source Project. Used under the Apache License, Version 2.0. See
// THIRD_PARTY_NOTICES.md for both. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "datepickercell.h"

#include "color/colormath.h"
#include "motion/itemseen.h"
#include "motion/motionclock.h"
#include "spring/springcontroller.h"
#include "spring/springs.h"

#include <algorithm>
#include <optional>

namespace Material3 {

// One way of the two colors, on the one clock of the small motions
class DatePickerCell::Fade : public MotionClock::Client
{
public:
    Fade(DatePickerCell *cell, const SpringDescription &spring)
        : share(spring), fill(cell->m_shownFill), foreground(cell->m_shownForeground), m_cell(cell)
    {
        share.snapToEnd = true;
        share.animateTo(1.0);
    }

    SpringController share;
    QColor fill;
    QColor foreground;

private:
    void advance(double milliseconds) override
    {
        share.advance(milliseconds);
        m_cell->showFade();
    }
    bool isRunning() const override { return share.isRunning(); }

    DatePickerCell *m_cell;
};

DatePickerCell::DatePickerCell(QQuickItem *parent) : QQuickItem(parent)
{
    m_ink.setPlace("DatePickerInk", this);
    connect(&m_ink, &InkOnNeed::controlChanged, this, &DatePickerCell::controlChanged);
    connect(&m_ink, &InkOnNeed::hoveredChanged, this, &DatePickerCell::hoveredChanged);
    connect(&m_ink, &InkOnNeed::colorsChanged, this, &DatePickerCell::overlayColorChanged);
    connect(&m_ink, &InkOnNeed::begunChanged, this, &DatePickerCell::inkChanged);
}

DatePickerCell::~DatePickerCell() = default;

void DatePickerCell::setControl(QQuickItem *control)
{
    m_ink.setControl(control);
}

void DatePickerCell::setHovered(bool hovered)
{
    m_ink.setHovered(hovered);
}

void DatePickerCell::setOverlayColor(const QColor &color)
{
    m_ink.setColors(color, color);
}

void DatePickerCell::setSelected(bool selected)
{
    if (m_selected == selected)
        return;
    m_selected = selected;
    m_otherState = true;
    change();
    emit stateChanged();
}

void DatePickerCell::setDisabled(bool disabled)
{
    if (m_disabled == disabled)
        return;
    m_disabled = disabled;
    m_otherState = true;
    change();
    emit stateChanged();
}

void DatePickerCell::setFill(const QColor &color)
{
    if (m_fill == color)
        return;
    m_fill = color;
    change();
    emit colorsChanged();
}

void DatePickerCell::setForeground(const QColor &color)
{
    if (m_foreground == color)
        return;
    m_foreground = color;
    change();
    emit colorsChanged();
}

void DatePickerCell::componentComplete()
{
    QQuickItem::componentComplete();
    settle();
    change();
}

void DatePickerCell::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    // nobody sees the rest of the way
    if (change == ItemVisibleHasChanged && !value.boolValue && isComponentComplete()) {
        settle();
        m_drawn = false;
    } else if (change == ItemVisibleHasChanged) {
        polish();
    }
}

// The state and the colors change one after the other: what they are to be is known when the next
// frame is prepared
void DatePickerCell::change()
{
    if (!isComponentComplete())
        return;
    if (Springs::expressiveSpring(this, Springs::DefaultEffects))
        polish();
    else
        settle();
}

void DatePickerCell::updatePolish()
{
    QQuickItem::updatePolish();
    const bool other = m_otherState && m_drawn;
    m_otherState = false;
    m_drawn = true;
    if (other && isInSight(this)) {
        if (const std::optional<SpringDescription> spring =
                    Springs::expressiveSpring(this, Springs::DefaultEffects)) {
            m_fade = std::make_unique<Fade>(this, *spring);
            MotionClock::run(m_fade.get());
            return;
        }
    }
    if (!m_fade || other)
        settle();
}

void DatePickerCell::settle()
{
    m_fade.reset();
    m_otherState = false;
    show(m_fill, m_foreground);
}

void DatePickerCell::show(const QColor &fill, const QColor &foreground)
{
    if (m_shownFill == fill && m_shownForeground == foreground)
        return;
    m_shownFill = fill;
    m_shownForeground = foreground;
    emit shownChanged();
}

void DatePickerCell::showFade()
{
    if (!m_fade->share.isRunning()) {
        // the clock lets go of what it moves when that goes
        settle();
        return;
    }
    const double share = std::clamp(m_fade->share.value(), 0.0, 1.0);
    show(mixColors(m_fade->fill, m_fill, share),
         mixColors(m_fade->foreground, m_foreground, share));
}

} // namespace Material3
