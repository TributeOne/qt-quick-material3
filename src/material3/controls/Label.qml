// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the default text style of its Material.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// Text without a style of its own: the source's Text below a Material, which has the
// text theme's bodyMedium (material.dart:472).
//
// The font is inherited. In a window of this style that is bodyMedium, which the window
// carries (ApplicationWindow.qml). The color and the line height are not part of a font in
// Qt and are set here.
//
// Another style of the text theme is set as a whole, with its line height beside it:
//
//     Label {
//         font: Theme.textTheme.titleLarge.font
//         lineHeight: Theme.textTheme.titleLarge.pixelLineHeight
//     }
//
// A font does not say which style it belongs to, so a label that is given the font alone
// keeps the line height multiple of bodyMedium.
T.Label {
    id: control

    // The color of the default text style below a Material (material.dart:472), which is
    // the text theme's bodyMedium and so, as every style of the text theme, the color
    // scheme's onSurface (typography.dart:240-245, 371-380, theme_data.dart:604)
    color: control.Theme.colorScheme.onSurface

    // The source's height is a multiple of the font size, and its layout rounds the height
    // of a line to whole pixels (textleading.h). Qt's proportional line height multiplies
    // the font's own line height instead, which is larger than the font size, so the height
    // is given in pixels. The multiple is bodyMedium's also when the label has its own font
    // size: a TextStyle that sets a size only keeps the inherited height in the source
    // (flutter: widgets/text.dart:720). A label with the size 20 has lines of 29 pixels,
    // 20 * 1.43 = 28.6 rounded. A font of bodyMedium's size has bodyMedium's line, which at a
    // text scale is the multiple of the scaled size before it was rounded
    // (painting/text_style.dart:1419-1420, decision 0026): 22 at 1.1 (15.4 * 1.43), where the
    // font has 15.
    lineHeightMode: Text.FixedHeight
    lineHeight: control.Theme.textTheme.bodyMedium.pixelLineHeightFor(control.font.pixelSize)

    // The glyphs stand in the middle of their line, as the source's styles have it
    // (TextLeadingDistribution.even, typography_defaults_m3.g.dart:150), where Qt Quick puts
    // them at its top: the two paddings move them and leave the label as high as its lines
    // (textleading.h). An app's padding lies around that; an app that sets topPadding or
    // bottomPadding itself replaces the move. Qt's own line height has no box to stand in.
    topPadding: control.padding + (control.lineHeightMode === Text.FixedHeight ? TextLeading.topPadding(control.font, control.lineHeight, control.verticalAlignment) : 0)
    bottomPadding: control.padding + (control.lineHeightMode === Text.FixedHeight ? TextLeading.bottomPadding(control.font, control.lineHeight, control.verticalAlignment) : 0)
}
