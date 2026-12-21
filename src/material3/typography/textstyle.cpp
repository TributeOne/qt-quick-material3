// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages), see textstyle.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "textstyle.h"

#include "systemtracking_p.h"
#include "textleading.h"

#include <QtCore/QDebug>
#include <QtCore/QtNumeric>

namespace Material3 {

namespace {

// The size a style is drawn at, in pixels before it is rounded: the scaled size, at least one
// pixel, as Qt draws no font below one (the source draws nothing at the scale 0), and at most
// what QFont takes (textstyle.h). The font and its line both take it, so that they fit
// together at every scale. Not a number: one pixel.
qreal scaledPixelSize(qreal fontSize, qreal textScale)
{
    const qreal size = fontSize * textScale;
    if (!(size > 1))
        return 1;
    return qMin(size, TextStyle::maximumPixelSize);
}

} // namespace

TextStyle::TextStyle(const QStringList &families, qreal fontSize, int fontWeight,
                     qreal letterSpacing, qreal lineHeight, const QColor &color,
                     qreal opticalSize, qreal textScale, bool nativeTracking)
    : m_color(color)
    , m_lineHeight(lineHeight)
    , m_fontSize(fontSize)
    , m_fontWeight(fontWeight)
    , m_letterSpacing(letterSpacing)
    , m_opticalSize(opticalSize)
    , m_textScale(textScale)
    , m_nativeTracking(nativeTracking && SystemTracking::drawsNatively(families))
{
    // Only these are set, and so only these are what a control that is given the
    // font, or inherits it, takes from it; everything else stays the system's.
    m_font.setFamilies(families);
    // The source's sizes are logical pixels (flutter: painting/text_style.dart:610), as a
    // pixel size is in Qt Quick. The text scale multiplies the size and nothing else
    // (flutter 3.47.9: painting/text_style.dart:1346-1350, :1419; text_scaler.dart:88). QFont
    // takes whole pixels; every size of the text theme is whole, a scaled one is rounded
    // (decision 0009).
    m_font.setPixelSize(qRound(scaledPixelSize(fontSize, textScale)));
    // The source's FontWeight.w100 to w900 are the numbers of QFont::Weight
    m_font.setWeight(QFont::Weight(fontWeight));
    drawSpacing();
    if (opticalSize > 0)
        m_font.setVariableAxis("opsz", float(opticalSize));
}

void TextStyle::drawSpacing()
{
    const QStringList families = m_font.families();
    // With native tracking the system font is drawn as Core Text draws it: its own spacing for
    // the size once, and of the source's letterSpacing nothing, unless a component gave one to
    // copyWith (textstyle.h)
    if (m_nativeTracking) {
        m_font.setLetterSpacing(QFont::AbsoluteSpacing,
                                (m_spacingGiven ? m_letterSpacing : 0)
                                        + SystemTracking::nativeCorrection(families,
                                                                           m_font.pixelSize()));
        return;
    }
    // The source's letterSpacing is in logical pixels (flutter:
    // painting/text_style.dart:631-632). QFont keeps it in 64ths of a pixel and cuts the rest
    // off, see the known differences in textstyle.h. The text scale does not scale it, as the
    // source passes it on unscaled (painting/text_style.dart:1351-1365). Apple's system font has
    // a spacing of its own for the size it is drawn at, the scaled one, which the source does
    // not draw (systemtracking_p.h).
    m_font.setLetterSpacing(QFont::AbsoluteSpacing,
                            m_letterSpacing
                                    + SystemTracking::correction(families, m_font.pixelSize()));
}

TextStyle TextStyle::copy(qreal fontSize, int fontWeight, qreal letterSpacing, qreal textScale,
                          bool spacingGiven) const
{
    TextStyle style(m_font.families(), fontSize, fontWeight, letterSpacing, m_lineHeight, m_color,
                    m_opticalSize, textScale, m_nativeTracking);
    // only where it changes what is drawn, so that every other copy equals a style made anew
    if (spacingGiven && style.m_nativeTracking) {
        style.m_spacingGiven = true;
        style.drawSpacing();
    }
    return style;
}

TextStyle TextStyle::copyWith(qreal fontSize) const
{
    return copyWith(fontSize, m_fontWeight);
}

TextStyle TextStyle::copyWith(qreal fontSize, int fontWeight) const
{
    return copy(fontSize, fontWeight, m_letterSpacing, m_textScale, m_spacingGiven);
}

TextStyle TextStyle::copyWith(qreal fontSize, int fontWeight, qreal letterSpacing) const
{
    return copy(fontSize, fontWeight, letterSpacing, m_textScale, true);
}

TextStyle TextStyle::clampTextScale(qreal maxScaleFactor) const
{
    // the default minScaleFactor of TextScaler.clamp (painting/text_scaler.dart:92)
    return clampTextScale(0.0, maxScaleFactor);
}

TextStyle TextStyle::clampTextScale(qreal minScaleFactor, qreal maxScaleFactor) const
{
    // painting/text_scaler.dart:93-96
    if (!(maxScaleFactor >= minScaleFactor) || qIsNaN(maxScaleFactor)
        || !qIsFinite(minScaleFactor) || minScaleFactor < 0) {
        qWarning("Material3: TextStyle.clampTextScale(%g, %g) needs 0 <= minimum <= maximum, "
                 "the minimum finite: the style stays as it is",
                 minScaleFactor, maxScaleFactor);
        return *this;
    }
    // :98-99
    const qreal textScale = qBound(minScaleFactor, m_textScale, maxScaleFactor);
    if (textScale == m_textScale)
        return *this;
    return copy(m_fontSize, m_fontWeight, m_letterSpacing, textScale, m_spacingGiven);
}

qreal TextStyle::pixelLineHeight() const
{
    // the paragraph's font size is the scaled one, and its line the multiple of that
    // (painting/text_style.dart:1419-1420), of the size the font has before it is rounded
    return TextLeading::pixelLineHeight(scaledPixelSize(m_fontSize, m_textScale), m_lineHeight);
}

qreal TextStyle::pixelLineHeightFor(qreal pixelSize) const
{
    if (pixelSize == m_font.pixelSize())
        return pixelLineHeight();
    return TextLeading::pixelLineHeight(pixelSize, m_lineHeight);
}

bool TextStyle::equals(const TextStyle &other) const
{
    return m_fontSize == other.m_fontSize && m_fontWeight == other.m_fontWeight
            && m_letterSpacing == other.m_letterSpacing && m_lineHeight == other.m_lineHeight
            && m_opticalSize == other.m_opticalSize && m_textScale == other.m_textScale
            && m_nativeTracking == other.m_nativeTracking
            && m_spacingGiven == other.m_spacingGiven
            && m_color == other.m_color
            && m_font == other.m_font;
}

} // namespace Material3
