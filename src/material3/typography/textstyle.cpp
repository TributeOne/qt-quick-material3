// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages), see textstyle.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "textstyle.h"

#include "systemtracking_p.h"
#include "textleading.h"

namespace Material3 {

TextStyle::TextStyle(const QStringList &families, qreal fontSize, int fontWeight,
                     qreal letterSpacing, qreal lineHeight, const QColor &color,
                     qreal opticalSize)
    : m_color(color)
    , m_lineHeight(lineHeight)
    , m_fontSize(fontSize)
    , m_fontWeight(fontWeight)
    , m_letterSpacing(letterSpacing)
    , m_opticalSize(opticalSize)
{
    // Only these are set, and so only these are what a control that is given the
    // font, or inherits it, takes from it; everything else stays the system's.
    m_font.setFamilies(families);
    // The source's sizes are logical pixels (flutter: painting/text_style.dart:610), as a
    // pixel size is in Qt Quick. QFont takes whole pixels; every size of the text theme is
    // whole.
    m_font.setPixelSize(fontSize > 1 ? qRound(fontSize) : 1);
    // The source's FontWeight.w100 to w900 are the numbers of QFont::Weight
    m_font.setWeight(QFont::Weight(fontWeight));
    // The source's letterSpacing is in logical pixels (flutter:
    // painting/text_style.dart:631-632). QFont keeps it in 64ths of a pixel and cuts the rest
    // off, see the known differences in textstyle.h. Apple's system font has a spacing of its
    // own, which the source does not draw (systemtracking_p.h).
    m_font.setLetterSpacing(QFont::AbsoluteSpacing,
                            letterSpacing
                                    + SystemTracking::correction(families, m_font.pixelSize()));
    if (opticalSize > 0)
        m_font.setVariableAxis("opsz", float(opticalSize));
}

TextStyle TextStyle::copyWith(qreal fontSize) const
{
    return copyWith(fontSize, m_fontWeight);
}

TextStyle TextStyle::copyWith(qreal fontSize, int fontWeight) const
{
    return copyWith(fontSize, fontWeight, m_letterSpacing);
}

TextStyle TextStyle::copyWith(qreal fontSize, int fontWeight, qreal letterSpacing) const
{
    return TextStyle(m_font.families(), fontSize, fontWeight, letterSpacing, m_lineHeight, m_color,
                     m_opticalSize);
}

qreal TextStyle::pixelLineHeight() const
{
    return TextLeading::pixelLineHeight(m_fontSize, m_lineHeight);
}

bool TextStyle::equals(const TextStyle &other) const
{
    return m_fontSize == other.m_fontSize && m_fontWeight == other.m_fontWeight
            && m_letterSpacing == other.m_letterSpacing && m_lineHeight == other.m_lineHeight
            && m_opticalSize == other.m_opticalSize && m_color == other.m_color
            && m_font == other.m_font;
}

} // namespace Material3
