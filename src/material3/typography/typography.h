// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): Typography.material2021 of its Typography
// (typography.dart), with the geometry of its _M3Typography.englishLike
// (generated/typography_defaults_m3.g.dart), as its ThemeData makes a text theme of them
// (theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "texttheme.h"

#include "color/colorscheme.h"
#include "theme/theme.h"

#include <QtCore/QString>

namespace Material3 {

// The source's Typography, reduced to the one text theme its ThemeData takes from it in
// Material 3. Theme hands the result out as Theme.textTheme; this is the function behind it.
class Typography
{
public:
    // The text theme of ThemeData(platform:, colorScheme:, fontFamily:)
    // (theme_data.dart:601-608, :620).
    //
    // Geometry (sizes, weights, letter spacing, line heights): the same on every platform,
    // _M3Typography.englishLike. The source has two more sets, dense and tall, for scripts
    // like Chinese and Thai (typography_defaults_m3.g.dart:164, :317), and chooses by the
    // locale; they are not ported, every language gets the English-like geometry here.
    //
    // The emphasized styles of Material 3 Expressive, which the source's Typography.material2025
    // adds to the same fifteen (typography.dart:304-332,
    // generated/typography_defaults_m3e.g.dart), are part of every text theme here: each its
    // baseline style in a heavier weight, with that style's family, color and scale
    // (typography.cpp). The source chooses that Typography apart from a StyleVariant, and no
    // component reads an emphasized style by default (text_theme.dart:88-92).
    //
    // Color: every style has colorScheme's onSurface.
    //
    // Family, by platform (typography.dart:347-353):
    //   Android, Fuchsia   Roboto
    //   Linux              Roboto, then Ubuntu, Adwaita Sans, Cantarell, DejaVu Sans,
    //                      Liberation Sans, Arial
    //   Windows            Segoe UI
    //   IOS, MacOS         the system's font, QFontDatabase::GeneralFont, of the system the
    //                      program runs on
    // This library ships no font. Android has Roboto; on other systems an app that selects
    // the platform Android, Fuchsia or Linux provides the family itself, or Qt takes
    // another one.
    //
    // A fontFamily that is not empty replaces the family in every style
    // (theme_data.dart:606-608); Linux keeps its fallback families behind it.
    //
    // textScale scales every style as the source's text is drawn with a linear TextScaler
    // (flutter 3.47.9: painting/text_style.dart:1346-1350, :1419): the styles keep the font
    // sizes above, their fonts and lines are scaled (textstyle.h). 1: no scale, the same
    // styles as without it.
    //
    // nativeTracking draws the styles in Apple's system font as Core Text does, with the
    // font's own spacing once and without the spacing of the source (textstyle.h). Other
    // families keep the source's spacing; false: the source's styles.
    //
    // nativeLineHeight gives the styles in Apple's system font the font's own line height for
    // the size they are drawn at in place of the source's multiple (textstyle.h). Other
    // families keep the source's lines; false: the source's styles.
    //
    // Needs the QGuiApplication. The last few results are kept and shared: the many items
    // that ask for the same theme get the same data.
    static TextTheme textTheme(Theme::Platform platform, const ColorScheme &colorScheme,
                               const QString &fontFamily = QString(), qreal textScale = 1.0,
                               bool nativeTracking = false, bool nativeLineHeight = false);

    // Whether lineHeight is the multiple of one of the styles of the text theme: a text that
    // gives it has that style's line (TextStyle::pixelLineHeightFor(), decision 0030)
    static bool isStyleLineHeight(qreal lineHeight);
};

} // namespace Material3
