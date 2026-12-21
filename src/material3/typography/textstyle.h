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
// textScale is the text scale the style is drawn at, Theme.textScale for the styles of
// Theme.textTheme: the factor of the source's linear TextScaler, which scales the font size
// and nothing else (flutter 3.47.9: painting/text_style.dart:1346-1350, :1419;
// painting/text_scaler.dart:85-89). fontSize stays the source's number; font has the scaled
// size, rounded to whole pixels as every size here (decision 0009), and pixelLineHeight is
// the scaled size before that rounding times the multiple, rounded as every line. The letter
// spacing is not scaled, as in the source; the spacing Apple's system font has of its own is
// taken away for the size the font is drawn at, the scaled one (systemtracking_p.h). A part
// that the source limits to a largest scale asks for clampTextScale() (decision 0026):
//
//     font: Theme.textTheme.titleLarge.clampTextScale(1.34).font
//
// nativeTracking (Theme.nativeTracking) draws Apple's system font as Core Text alone draws it:
// the font's own spacing for the size once (systemtracking_p.h) and none of the source's
// letterSpacing, which stays the source's number. A spacing a component gives to
// copyWith(fontSize, fontWeight, letterSpacing) is drawn on top of the font's own; copies of
// other sizes and clampTextScale() keep both. Only where the first family is the system font
// and Qt's spacings could be measured (SystemTracking::drawsNatively()): elsewhere
// nativeTracking is false and the style is the source's.
//
// nativeLineHeight (Theme.nativeLineHeight) gives Apple's system font the lines of the
// system's own text views: pixelLineHeight is the font's own line height (ascent, descent and
// leading, as QFontMetricsF reads them of Core Text) for the size the font is drawn at,
// rounded to whole pixels as every line here, in place of the multiple: bodyLarge 19 pixels
// on macOS where the source has 24, bodyMedium 16 where it has 20. lineHeight and fontSize
// stay the source's numbers; the glyphs stand in the middle of the line as they do in the
// source's (textleading.h). copyWith() and clampTextScale() keep it, each copy with the line
// of its own size. Only where the first family is the system font
// (SystemTracking::isSystemFont()); elsewhere nativeLineHeight is false. It is apart from
// nativeTracking: either can be on alone (decision 0030).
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
    Q_PROPERTY(qreal textScale READ textScale FINAL)
    Q_PROPERTY(bool nativeTracking READ nativeTracking FINAL)
    Q_PROPERTY(bool nativeLineHeight READ nativeLineHeight FINAL)
    QML_VALUE_TYPE(textStyle)

public:
    // The empty style: no size, no color
    TextStyle() = default;
    // families: the family and its fallbacks (the source's fontFamily and
    // fontFamilyFallback). fontSize and letterSpacing in logical pixels, fontWeight from 100
    // to 900, lineHeight as a multiple of fontSize. opticalSize chooses the shapes of a font
    // that has them for several sizes (the axis opsz); 0 leaves it to the font. It is not
    // scaled. textScale scales the font size as it is drawn, at least 0. The scaled size,
    // fontSize * textScale, is kept between one pixel, the least Qt draws, and
    // maximumPixelSize, for the font and the line alike (decision 0026). nativeTracking asks
    // for the system font's own spacing in place of letterSpacing, nativeLineHeight for its
    // own line height in place of the multiple (see above).
    // The largest size a style's font is drawn at, in pixels: QFont takes a pixel size of at
    // most an unsigned 16-bit integer (QFont::setPixelSize()). A larger scaled size, of a
    // fontSize or a textScale out of range, saturates here before it is rounded.
    static constexpr qreal maximumPixelSize = 65535.0;
    TextStyle(const QStringList &families, qreal fontSize, int fontWeight, qreal letterSpacing,
              qreal lineHeight, const QColor &color, qreal opticalSize = 0,
              qreal textScale = 1.0, bool nativeTracking = false,
              bool nativeLineHeight = false);

    // The same style in another size in pixels, weight and letter spacing: the source's copyWith.
    // What is not given stays, and so does the multiple lineHeight. The size is the unscaled
    // one, as fontSize is; the copy keeps the style's textScale. A size that is not above 0
    // gives a font of one pixel.
    Q_INVOKABLE Material3::TextStyle copyWith(qreal fontSize) const;
    Q_INVOKABLE Material3::TextStyle copyWith(qreal fontSize, int fontWeight) const;
    Q_INVOKABLE Material3::TextStyle copyWith(qreal fontSize, int fontWeight, qreal letterSpacing) const;

    // The same style with its textScale clamped into [minScaleFactor, maxScaleFactor]: the
    // source's TextScaler.clamp of a linear scaler (flutter 3.47.9:
    // painting/text_scaler.dart:62-75, 91-100); the first form has the source's default
    // minScaleFactor 0. What the source asserts against (maxScaleFactor below minScaleFactor
    // or not a number, minScaleFactor not finite or below 0, :93-96) gives the style as it is,
    // with a warning.
    Q_INVOKABLE Material3::TextStyle clampTextScale(qreal maxScaleFactor) const;
    Q_INVOKABLE Material3::TextStyle clampTextScale(qreal minScaleFactor,
                                                    qreal maxScaleFactor) const;
    QFont font() const { return m_font; }
    QColor color() const { return m_color; }
    qreal lineHeight() const { return m_lineHeight; }
    // The height of a line in pixels: fontSize * textScale * lineHeight, rounded to whole
    // pixels as the source's layout rounds it (textleading.h), with the scaled size kept
    // between one pixel and maximumPixelSize as the font's is: at the scale 0 a font of one
    // pixel and a line of the multiple of that pixel, where the source draws nothing. With
    // nativeLineHeight the font's own line height for its drawn size, rounded the same way.
    qreal pixelLineHeight() const;
    // The height of a line in pixels for a text item that draws with this style's multiple
    // and a font of pixelSize pixels: pixelLineHeight when pixelSize is the size of the
    // style's font, so that the line is the multiple of the scaled size before it was
    // rounded (painting/text_style.dart:1419-1420), and otherwise pixelSize * lineHeight
    // rounded, the line of a size an app gave the item (decision 0026). At the text scale 1
    // the two are the same. With nativeLineHeight the font's own line height in that size.
    Q_INVOKABLE qreal pixelLineHeightFor(qreal pixelSize) const;
    // The same for a text item that gives its own multiple lineHeight, as SelectableText does:
    // this style's line where lineHeight is this style's multiple, otherwise pixelSize *
    // lineHeight rounded. With nativeLineHeight a multiple of any style of the text theme
    // counts as that style's line, the font's own line height in that size, so that such a
    // text has the lines of a Label of that style; a multiple of no style stays the app's.
    // A size that is not above 0, or not a number, has what the multiple gives it.
    Q_INVOKABLE qreal pixelLineHeightFor(qreal pixelSize, qreal lineHeight) const;

    // The numbers of the source, as they are in font
    qreal fontSize() const { return m_fontSize; }
    int fontWeight() const { return m_fontWeight; }
    qreal letterSpacing() const { return m_letterSpacing; }
    qreal textScale() const { return m_textScale; }
    // Whether the font draws Apple's system font as Core Text does, with its own spacing once
    // and without the source's letterSpacing: asked for (Theme.nativeTracking) and the first
    // family the system font. letterSpacing stays the source's number all the same.
    bool nativeTracking() const { return m_nativeTracking; }
    // Whether the lines are the font's own line height for the drawn size in place of the
    // source's multiple: asked for (Theme.nativeLineHeight) and the first family Apple's
    // system font. lineHeight stays the source's multiple all the same.
    bool nativeLineHeight() const { return m_nativeLineHeight; }

    friend bool operator==(const TextStyle &a, const TextStyle &b) { return a.equals(b); }
    friend bool operator!=(const TextStyle &a, const TextStyle &b) { return !a.equals(b); }

private:
    bool equals(const TextStyle &other) const;
    // the line of a font of pixelSize pixels: the font's own with native lines, otherwise the
    // multiple lineHeight of the size
    qreal lineFor(qreal pixelSize, qreal lineHeight, bool native) const;
    // sets the letter spacing of m_font from the members
    void drawSpacing();
    TextStyle copy(qreal fontSize, int fontWeight, qreal letterSpacing, qreal textScale,
                   bool spacingGiven) const;

    QFont m_font;
    QColor m_color;
    qreal m_lineHeight = 0.0;
    qreal m_fontSize = 0.0;
    int m_fontWeight = 0;
    qreal m_letterSpacing = 0.0;
    qreal m_opticalSize = 0.0;
    qreal m_textScale = 1.0;
    bool m_nativeTracking = false;
    bool m_nativeLineHeight = false;
    // the font's own line height with native lines, read once
    qreal m_ownLineHeight = 0.0;
    // whether letterSpacing was given to copyWith, and so is drawn with native tracking too
    bool m_spacingGiven = false;
};

} // namespace Material3
