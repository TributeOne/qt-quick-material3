// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages), see textstyle.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "textstyle.h"

#include "textleading.h"

namespace Material3 {

TextStyle::TextStyle(const QStringList &families, qreal fontSize, int fontWeight,
                     qreal letterSpacing, qreal lineHeight, const QColor &color)
    : m_color(color)
    , m_lineHeight(lineHeight)
    , m_fontSize(fontSize)
    , m_fontWeight(fontWeight)
    , m_letterSpacing(letterSpacing)
{
    // Only these four are set, and so only these four are what a control that is given the
    // font, or inherits it, takes from it; everything else stays the system's.
    m_font.setFamilies(families);
    // The source's sizes are logical pixels (flutter: painting/text_style.dart:610), as a
    // pixel size is in Qt Quick. QFont takes whole pixels; every size of the text theme is
    // whole.
    m_font.setPixelSize(qRound(fontSize));
    // The source's FontWeight.w100 to w900 are the numbers of QFont::Weight
    m_font.setWeight(QFont::Weight(fontWeight));
    // The source's letterSpacing is in logical pixels (flutter:
    // painting/text_style.dart:631-632). QFont keeps it in 64ths of a pixel and cuts the rest
    // off, see the known differences in textstyle.h.
    m_font.setLetterSpacing(QFont::AbsoluteSpacing, letterSpacing);
}

qreal TextStyle::pixelLineHeight() const
{
    return TextLeading::pixelLineHeight(m_fontSize, m_lineHeight);
}

bool TextStyle::equals(const TextStyle &other) const
{
    return m_fontSize == other.m_fontSize && m_fontWeight == other.m_fontWeight
            && m_letterSpacing == other.m_letterSpacing && m_lineHeight == other.m_lineHeight
            && m_color == other.m_color && m_font == other.m_font;
}

} // namespace Material3
