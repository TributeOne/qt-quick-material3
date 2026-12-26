// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see listtiletexts.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which spring of the motion scheme fades the colors, from
// Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/ListItem.kt), see listtiletexts.h. Copyright 2022 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "listtiletexts.h"

#include "color/colormath.h"
#include "listtilelabel_p.h"
#include "motion/itemseen.h"
#include "motion/motionclock.h"
#include "spring/springcontroller.h"
#include "spring/springs.h"

#include <algorithm>
#include <optional>
#include <utility>

namespace Material3 {

class ListTileTexts::Fade : public MotionClock::Client
{
public:
    Fade(ListTileTexts *texts, const Colors &from, const Colors &to)
        : from(from), to(to), m_texts(texts)
    {
    }

    const Colors from;
    const Colors to;
    double elapsed = 0.0;
    // With Material 3 Expressive: the share of the way, from 0 to 1, in the place of the
    // time (compose material3: ListItem.kt:1503, 1518-1536)
    std::optional<SpringController> spring;

private:
    void advance(double milliseconds) override
    {
        elapsed += milliseconds;
        if (spring)
            spring->advance(milliseconds);
        // the end of this object when it was the last step
        m_texts->showFade();
    }
    bool isRunning() const override { return true; }

    ListTileTexts *m_texts;
};

ListTileTexts::ListTileTexts(QQuickItem *parent) : QQuickItem(parent) { }

ListTileTexts::~ListTileTexts() = default;

void ListTileTexts::setTitle(const QString &title)
{
    if (m_title == title)
        return;
    m_title = title;
    beginAnew();
    emit titleChanged();
    emit toldChanged();
}

void ListTileTexts::setSubtitle(const QString &subtitle)
{
    if (m_subtitle == subtitle)
        return;
    m_subtitle = subtitle;
    beginAnew();
    emit subtitleChanged();
    emit toldChanged();
}

QString ListTileTexts::toldName() const
{
    if (!m_toldAsOnIos || m_subtitle.isEmpty())
        return m_title;
    // a line each, as the source joins them (flutter:
    // semantics/semantics.dart:6999)
    return m_title.isEmpty() ? m_subtitle : m_title + QLatin1Char('\n') + m_subtitle;
}

void ListTileTexts::setToldAsOnIos(bool told)
{
    if (m_toldAsOnIos == told)
        return;
    m_toldAsOnIos = told;
    emit toldChanged();
}

void ListTileTexts::setSelected(bool selected)
{
    if (m_selected == selected)
        return;
    m_selected = selected;
    changeState();
    updateIconColor();
    emit selectedChanged();
}

void ListTileTexts::setDimmed(bool dimmed)
{
    if (m_dimmed == dimmed)
        return;
    m_dimmed = dimmed;
    changeState();
    updateIconColor();
    emit dimmedChanged();
}

void ListTileTexts::setLeadingAndTrailingStyle(const TextStyle &style)
{
    if (m_leadingAndTrailingStyle == style)
        return;
    m_leadingAndTrailingStyle = style;
    emit leadingAndTrailingStyleChanged();
}

void ListTileTexts::styleLabels(QQuickItem *leading, QQuickItem *trailing)
{
    // not while the tile is made: the Label's own look may still come
    if (!isComponentComplete())
        return;
    const auto gone = [&](const auto &label) {
        return !label->item() || (label->item() != leading && label->item() != trailing);
    };
    m_labels.erase(std::remove_if(m_labels.begin(), m_labels.end(), gone), m_labels.end());
    for (QQuickItem *item : { leading, trailing }) {
        const bool known = std::any_of(m_labels.begin(), m_labels.end(),
                                       [&](const auto &label) { return label->item() == item; });
        // the class is private
        if (item && !known && item->inherits("QQuickLabel"))
            m_labels.push_back(std::make_unique<ListTileLabel>(item, this));
    }
}

void ListTileTexts::setColor(QColor &color, const QColor &newColor)
{
    if (color == newColor)
        return;
    color = newColor;
    // together with a change of the state it is the color that one fades to
    if (!m_stateChanged)
        settle();
    emit colorsChanged();
    updateIconColor();
}

void ListTileTexts::setIconColor(const QColor &color)
{
    if (m_iconColor == color)
        return;
    m_iconColor = color;
    emit iconColorChanged();
    updateIconColor();
}

void ListTileTexts::updateIconColor()
{
    const QColor &color = !isEnabled() || m_dimmed ? m_disabledColor
            : m_selected                           ? m_selectedColor
                                                   : m_iconColor;
    if (m_effectiveIconColor == color)
        return;
    m_effectiveIconColor = color;
    for (const QPointer<QQuickItem> &icon : m_icons) {
        if (icon)
            icon->setProperty("themeColor", color);
    }
    emit effectiveIconColorChanged();
}

void ListTileTexts::tintIcons(QQuickItem *leading, QQuickItem *trailing, QQuickItem *title,
                              QQuickItem *subtitle)
{
    const std::vector<QPointer<QQuickItem>> before = std::exchange(m_icons, {});
    for (QQuickItem *icon : { leading, trailing, title, subtitle }) {
        if (!icon)
            continue;
        m_icons.push_back(icon);
        icon->setProperty("themeColor", m_effectiveIconColor);
    }
    for (const QPointer<QQuickItem> &icon : before) {
        if (icon && std::find(m_icons.begin(), m_icons.end(), icon) == m_icons.end())
            icon->setProperty("themeColor", QColor(Qt::transparent));
    }
}

void ListTileTexts::componentComplete()
{
    QQuickItem::componentComplete();
    beginAnew();
}

void ListTileTexts::itemChange(ItemChange change, const ItemChangeData &value)
{
    if (change == ItemEnabledHasChanged) {
        changeState();
        updateIconColor();
    } else if (change == ItemVisibleHasChanged && !value.boolValue) {
        settle(); // also without a parent
    }
    QQuickItem::itemChange(change, value);
}

// The colors of the texts (list_tile.dart:882-895, 1223-1235): the disabled color of the theme
// in a disabled tile, whatever textColor is; selectedColor in a selected one; otherwise
// textColor, and without it the color of each text's style
ListTileTexts::Colors ListTileTexts::colors() const
{
    const QColor &both = !isEnabled() || m_dimmed ? m_disabledColor
            : m_selected                          ? m_selectedColor
                                                  : m_textColor;
    return both.isValid() ? Colors { both, both }
                          : Colors { m_titleStyleColor, m_subtitleStyleColor };
}

void ListTileTexts::show(const Colors &colors)
{
    const bool title = m_shown.title != colors.title;
    const bool subtitle = m_shown.subtitle != colors.subtitle;
    m_shown = colors;
    // told when both are right: a handler may read either
    if (title)
        emit titleColorChanged();
    if (subtitle)
        emit subtitleColorChanged();
}

void ListTileTexts::settle()
{
    if (!isComponentComplete())
        return;
    m_stateChanged = false;
    m_fade.reset();
    show(colors());
}

// What is shown now is the content of a new row, up to the next frame: also the changes that
// follow in this step belong to it
void ListTileTexts::beginAnew()
{
    if (!isComponentComplete())
        return;
    m_new = true;
    polish();
    settle();
}

void ListTileTexts::changeState()
{
    if (!isComponentComplete() || m_stateChanged)
        return;
    if (m_new || !isSeen(this)) {
        settle();
        return;
    }
    m_stateChanged = true;
    listenToReuse(this, SLOT(beginAnew()));
    polish();
}

void ListTileTexts::updatePolish()
{
    QQuickItem::updatePolish();
    m_new = false;
    if (!m_stateChanged)
        return;
    m_stateChanged = false;
    const Colors to = colors();
    if (m_fade && m_fade->to == to)
        return;
    // Asks the level of the theme when a way begins. A way that began with a spring ends
    // with one, under the scheme it began with, also when the theme has gone back to
    // Material 3 meanwhile.
    std::optional<SpringDescription> spring =
            Springs::expressiveSpring(this, Springs::DefaultEffects);
    if (!spring && m_fade && m_fade->spring)
        spring = m_fade->spring->spring;
    m_fade.reset();
    if (m_shown == to)
        return;
    m_fade = std::make_unique<Fade>(this, m_shown, to);
    if (spring) {
        m_fade->spring.emplace(*spring, 0.0);
        m_fade->spring->snapToEnd = true;
        m_fade->spring->animateTo(1.0);
    }
    MotionClock::run(m_fade.get());
}

// TextStyle.lerp (flutter: painting/text_style.dart) with Color.lerp, in a linear time
// (flutter: widgets/implicit_animations.dart:290)
void ListTileTexts::showFade()
{
    const bool sprung = m_fade->spring.has_value();
    const double share = sprung ? std::clamp(m_fade->spring->value(), 0.0, 1.0)
                                : m_fade->elapsed / fadeDuration;
    const Colors from = m_fade->from;
    const Colors to = m_fade->to;
    if (sprung ? !m_fade->spring->isRunning() : share >= 1.0) {
        m_fade.reset();
        show(to);
        return;
    }
    show({ mixColors(from.title, to.title, share), mixColors(from.subtitle, to.subtitle, share) });
}

} // namespace Material3
