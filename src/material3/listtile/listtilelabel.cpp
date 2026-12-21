// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see listtilelabel_p.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "listtilelabel_p.h"

#include "listtiletexts.h"
#include "theme/theme.h"
#include "typography/textleading.h"

namespace Material3 {

ListTileLabel::ListTileLabel(QQuickItem *label, ListTileTexts *texts)
    : m_label(label), m_texts(texts),
      m_theme(qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(texts)))
{
    // by name, since the class of the Label is private
    connect(label, SIGNAL(colorChanged()), this, SLOT(apply()));
    connect(label, SIGNAL(fontChanged(QFont)), this, SLOT(apply()));
    connect(label, SIGNAL(lineHeightChanged(qreal)), this, SLOT(apply()));
    connect(texts, &ListTileTexts::subtitleColorChanged, this, &ListTileLabel::apply);
    connect(texts, &ListTileTexts::leadingAndTrailingStyleChanged, this, &ListTileLabel::apply);
    connect(m_theme, &Theme::colorSchemeChanged, this, &ListTileLabel::apply);
    apply();
}

void ListTileLabel::apply()
{
    if (!m_label)
        return;

    // The color is the subtitle's in every state: effectiveColor, or else onSurfaceVariant
    // (generated/list_tile_defaults_m3.g.dart:36)
    const QColor color = m_label->property("color").value<QColor>();
    if (color == m_color || color == m_theme->colorScheme().onSurface()) {
        m_color = m_texts->subtitleColor();
        // each write comes back here, and finds what it has written
        if (color != m_color)
            m_label->setProperty("color", m_color);
    }

    // The tile inherits the font that the Label would
    const TextStyle style = m_texts->leadingAndTrailingStyle();
    const QFont font = m_label->property("font").value<QFont>();
    const QQuickItem *tile = m_texts->parentItem();
    if ((m_fontIsTile && font == m_font) || (tile && font == tile->property("font").value<QFont>())) {
        m_fontIsTile = true;
        m_font = style.font();
        if (font != m_font)
            m_label->setProperty("font", m_font);
    } else {
        m_fontIsTile = false;
    }

    // Label.qml has the height of bodyMedium for every font (lineHeight there), with native
    // lines the font's own (decision 0030)
    const qreal lineHeight = m_label->property("lineHeight").toReal();
    const int size = m_label->property("font").value<QFont>().pixelSize();
    const TextStyle bodyMedium = m_theme->textTheme().bodyMedium();
    if (m_fontIsTile
        && (lineHeight == m_lineHeight
            || lineHeight == TextLeading::pixelLineHeight(size, bodyMedium.lineHeight())
            || (bodyMedium.nativeLineHeight()
                && lineHeight == bodyMedium.pixelLineHeightFor(size)))) {
        m_lineHeight = style.pixelLineHeight();
        if (lineHeight != m_lineHeight)
            m_label->setProperty("lineHeight", m_lineHeight);
    }
}

} // namespace Material3
