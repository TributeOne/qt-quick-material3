// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): what the styles of its text theme set of the
// framework's TextStyle (flutter 3.47.9: painting/text_style.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtGui/QFont>
#include <QtCore/QObject>
#include <QtCore/QStringList>

namespace Material3 {

// One style of the text theme: the source's TextStyle, reduced to what the text theme
// sets. A value. In QML it is what a style of Theme.textTheme gives:
//
//     Label {
//         font: Theme.textTheme.titleLarge.font
//         lineHeight: Theme.textTheme.titleLarge.pixelLineHeight
//     }
//
// Another size or weight, as the source's copyWith(fontSize:, fontWeight:,
// letterSpacing:):
//
//     font: Theme.textTheme.headlineSmall.copyWith(40, Font.Bold).font
//
// and not font.pixelSize beside it: the letter spacing in the font goes with the size in the
// system font of iOS and macOS. There the copy keeps the shapes too: the seven large styles
// have those for large texts on iOS, the others those for small ones in any size.
//
// font carries the families, the size in pixels, the weight and the letter spacing in
// pixels. The color and the line height are not part of a font in Qt and are set beside it.
//
// lineHeight is the source's height, a multiple of the font size (flutter:
// painting/text_style.dart:644-649); pixelLineHeight is what a text item is given, the
// height of a line in pixels, for Text.FixedHeight, which this style's Label has. The
// multiple is not for Text.ProportionalHeight: that multiplies the font's own line
// height, which is larger than the font size (bodyMedium in the system font of macOS: 17
// by itself, 24.31 with the multiple 1.43, where the source has 20).
//
// The source's layout rounds the height of every line to whole pixels (textleading.h): the
// fifteen styles have lines of 64, 52, 44, 40, 36, 32, 28, 24, 20, 24, 20, 16, 20, 16 and 16
// pixels, which are the line heights of the Material type scale the multiples were made
// from.
//
// Known differences from the source:
// - Letter spacing. QFont keeps it in 64ths of a pixel and cuts the rest off: 0.4 becomes
//   25/64, 0.15 becomes 9/64, 0.1 becomes 6/64; the other values of the text theme are
//   exact. A text is narrower by at most 0.24 % for it (measured against images of the
//   original). letterSpacing has the source's number, font.letterSpacing what is drawn.
//   In the system font of iOS and macOS that is another number, which takes away a spacing
//   the font has of its own and the source does not draw (systemtracking_p.h).
// - Kerning in the system font of iOS and macOS. Qt gives HarfBuzz no variations (Qt 6.11.3:
//   qharfbuzzng.cpp:677-696), so that all shapes of the font get the kerning of the large ones.
//   'Supporting text' is 0.3 % wider in the small ones (displayLarge on macOS: 413.58 against
//   412.51).
// - The place of the glyphs in a line is computed from the line height in whole pixels,
//   where the source computes it from the product before rounding: the baseline differs by
//   half of what the rounding takes, at most 0.1 pixels in the fifteen styles
//   (displayMedium, 52.2) and never more than 0.25.
// - A text that is aligned to the center or the bottom of its item is drawn where the
//   source draws it, but its baselineOffset is the one of Qt Quick, which leaves out what
//   it moves such a text by: half of the whole pixels the line has beyond the font, or all
//   of them (measured for bodyMedium in the system font of macOS: 1.5 and 3 pixels too
//   high). Top-aligned text, the default, reports the baseline it has.
// - Glyphs the font lacks come from another font, with other metrics. The source lets
//   such a run of text make its line higher; here the place of the glyphs is that of the
//   font asked for.
// - Only the geometry for scripts like the Latin one is ported (typography.h).
class TextStyle
{
    Q_GADGET
    Q_PROPERTY(QFont font READ font FINAL)
    Q_PROPERTY(QColor color READ color FINAL)
    Q_PROPERTY(qreal lineHeight READ lineHeight FINAL)
    Q_PROPERTY(qreal pixelLineHeight READ pixelLineHeight FINAL)
    Q_PROPERTY(qreal fontSize READ fontSize FINAL)
    Q_PROPERTY(int fontWeight READ fontWeight FINAL)
    Q_PROPERTY(qreal letterSpacing READ letterSpacing FINAL)
    QML_VALUE_TYPE(textStyle)

public:
    // The empty style: no size, no color
    TextStyle() = default;
    // families: the family and its fallbacks (the source's fontFamily and
    // fontFamilyFallback). fontSize and letterSpacing in logical pixels, fontWeight from 100
    // to 900, lineHeight as a multiple of fontSize. opticalSize chooses the shapes of a font
    // that has them for several sizes (the axis opsz); 0 leaves it to the font.
    TextStyle(const QStringList &families, qreal fontSize, int fontWeight, qreal letterSpacing,
              qreal lineHeight, const QColor &color, qreal opticalSize = 0);

    // The same style in another size in pixels, weight and letter spacing: the source's copyWith.
    // What is not given stays, and so does the multiple lineHeight. A size that is not above 0
    // gives a font of one pixel.
    Q_INVOKABLE Material3::TextStyle copyWith(qreal fontSize) const;
    Q_INVOKABLE Material3::TextStyle copyWith(qreal fontSize, int fontWeight) const;
    Q_INVOKABLE Material3::TextStyle copyWith(qreal fontSize, int fontWeight, qreal letterSpacing) const;

    QFont font() const { return m_font; }
    QColor color() const { return m_color; }
    qreal lineHeight() const { return m_lineHeight; }
    // The height of a line in pixels: fontSize * lineHeight, rounded to whole pixels as the
    // source's layout rounds it (textleading.h)
    qreal pixelLineHeight() const;

    // The numbers of the source, as they are in font
    qreal fontSize() const { return m_fontSize; }
    int fontWeight() const { return m_fontWeight; }
    qreal letterSpacing() const { return m_letterSpacing; }

    friend bool operator==(const TextStyle &a, const TextStyle &b) { return a.equals(b); }
    friend bool operator!=(const TextStyle &a, const TextStyle &b) { return !a.equals(b); }

private:
    bool equals(const TextStyle &other) const;

    QFont m_font;
    QColor m_color;
    qreal m_lineHeight = 0.0;
    qreal m_fontSize = 0.0;
    int m_fontWeight = 0;
    qreal m_letterSpacing = 0.0;
    qreal m_opticalSize = 0.0;
};

} // namespace Material3
