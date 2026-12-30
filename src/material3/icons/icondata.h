// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the icons are the constants of its class Icons
// (icons.dart), which are values of the framework's IconData
// (flutter: widgets/icon_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
// The glyphs are those of the icon fonts of Material Design icons
// (https://github.com/google/material-design-icons, Apache License 2.0), which are
// resources of the module, see THIRD_PARTY_NOTICES.md.

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

namespace Material3 {

// What the type Icon draws with: the icons by their names, and the icon fonts. Internal:
// a singleton for Icon.qml (and the gallery's page of all icons), not part of the documented
// API, and free to change. An app uses Icon.
//
// A name is the identifier of the constant in the source's class Icons: Icons.play_arrow
// is "play_arrow". Everything here is static, the object exists for QML only.
//
// A name is drawn from one of two sets (Theme.iconSet): the source's icons, or, where rounded
// is asked for, Material Symbols Rounded (decision 0038). There the style in a name counts
// nothing: every icon is an outline, and filled with the suffix _filled, which the first set
// takes too, for the icon without it. What the symbols do not have, brands for the most part,
// gets the glyph of the round font of the first set, and so does every name in a library
// without the symbols' fonts (the CMake option MATERIAL3_SYMBOLS_ROUNDED), but for the few
// it does not draw.
//
// There are four fonts, one per style of the icons (regular, outlined, round, sharp). An
// icon is a code point in one of them: the glyph of a name is drawn with glyph(name) in
// the family fontFamily(name), and means nothing in another family. The symbols have two
// more, the outlined and the filled one.
class IconData : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList fontFamilies READ fontFamilies CONSTANT FINAL)
    Q_PROPERTY(QStringList names READ names CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit IconData(QObject *parent = nullptr);

    // The families of the four icon fonts as the font database reports them, in the order
    // regular, outlined, round, sharp; an empty string for a font that could not be
    // loaded. The first call adds the fonts to the application's fonts; it needs the
    // QGuiApplication.
    static QStringList fontFamilies();
    // The families of Material Symbols Rounded, outlined and filled; empty strings where the
    // library is built without them. Loaded by the first call, as above.
    Q_INVOKABLE static QStringList symbolFontFamilies();
    // The family of the font that has the icon's glyph; empty for an unknown name
    Q_INVOKABLE static QString fontFamily(const QString &name, bool rounded = false);

    // All names, sorted
    static QStringList names();

    Q_INVOKABLE static bool contains(const QString &name, bool rounded = false);
    // The code point of the icon's glyph in the font of fontFamily(name), which is not
    // the source's IconData.codePoint: that one belongs to the source's font. 0 for an
    // unknown name
    static char32_t codePoint(const QString &name, bool rounded = false);
    // The code point as a string to draw (one or two UTF-16 units); empty for an unknown
    // name
    Q_INVOKABLE static QString glyph(const QString &name, bool rounded = false);
    // IconData.matchTextDirection: whether the icon is mirrored in a right-to-left layout;
    // false for an unknown name
    Q_INVOKABLE static bool matchTextDirection(const QString &name);

    // Warns, as item, that there is no icon of this name: once per name while the program
    // runs, not once per item or per evaluation of a binding.
    Q_INVOKABLE static void warnUnknownName(QObject *item, const QString &name);
};

} // namespace Material3
