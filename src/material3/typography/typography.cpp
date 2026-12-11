// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages), see typography.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "typography.h"
#include "texttheme_p.h"

#include <QtGui/QFontDatabase>
#include <QtCore/QList>
#include <QtCore/QMutex>
#include <QtCore/QStringList>

#include <iterator>

namespace Material3 {

struct Geometry
{
    qreal fontSize;
    int fontWeight;
    qreal letterSpacing;
    qreal lineHeight;
};

// _M3Typography.englishLike, in the order of TextTheme::Style. After the name of a style
// stand the lines of its four numbers in generated/typography_defaults_m3.g.dart, one for
// each, in the order of the numbers: fontSize, fontWeight, letterSpacing, height.
static const Geometry englishLike[] = {
    { 57.0, 400, -0.25, 1.12 }, // displayLarge :15, :16, :17, :18
    { 45.0, 400, 0.0, 1.16 }, // displayMedium :25, :26, :27, :28
    { 36.0, 400, 0.0, 1.22 }, // displaySmall :35, :36, :37, :38
    { 32.0, 400, 0.0, 1.25 }, // headlineLarge :45, :46, :47, :48
    { 28.0, 400, 0.0, 1.29 }, // headlineMedium :55, :56, :57, :58
    { 24.0, 400, 0.0, 1.33 }, // headlineSmall :65, :66, :67, :68
    { 22.0, 400, 0.0, 1.27 }, // titleLarge :75, :76, :77, :78
    { 16.0, 500, 0.15, 1.50 }, // titleMedium :85, :86, :87, :88
    { 14.0, 500, 0.1, 1.43 }, // titleSmall :95, :96, :97, :98
    { 16.0, 400, 0.5, 1.50 }, // bodyLarge :135, :136, :137, :138
    { 14.0, 400, 0.25, 1.43 }, // bodyMedium :145, :146, :147, :148
    { 12.0, 400, 0.4, 1.33 }, // bodySmall :155, :156, :157, :158
    { 14.0, 500, 0.1, 1.43 }, // labelLarge :105, :106, :107, :108
    { 12.0, 500, 0.5, 1.33 }, // labelMedium :115, :116, :117, :118
    { 11.0, 500, 0.5, 1.45 }, // labelSmall :125, :126, :127, :128
};

// The families of the source's text themes, which give color and family but no geometry.
// Two platforms can share one.
enum FamilyTheme {
    MountainView,
    Cupertino,
    RedwoodCity,
    Redmond,
    Helsinki,
};

// Typography._withPlatform, typography.dart:252-258
static FamilyTheme familyThemeOf(Theme::Platform platform)
{
    switch (platform) {
    case Theme::IOS:
        return Cupertino; // :253
    case Theme::Android:
    case Theme::Fuchsia:
        return MountainView; // :254-255
    case Theme::Windows:
        return Redmond; // :256
    case Theme::MacOS:
        return RedwoodCity; // :257
    case Theme::Linux:
        return Helsinki; // :258
    }
    return MountainView;
}

struct Families
{
    QStringList family; // the source's fontFamily; more than one name only from Qt
    QStringList fallback; // the source's fontFamilyFallback
};

static Families familiesOf(FamilyTheme theme)
{
    switch (theme) {
    case MountainView:
        // blackMountainView and whiteMountainView, typography.dart:413, :509
        return { { QStringLiteral("Roboto") }, {} };
    case Redmond:
        // blackRedmond and whiteRedmond, typography.dart:605, :701
        return { { QStringLiteral("Segoe UI") }, {} };
    case Helsinki:
        // blackHelsinki and whiteHelsinki, typography.dart:808-809, :919-920, with
        // _helsinkiFontFallbacks, :791-798
        return { { QStringLiteral("Roboto") },
                 { QStringLiteral("Ubuntu"), QStringLiteral("Adwaita Sans"),
                   QStringLiteral("Cantarell"), QStringLiteral("DejaVu Sans"),
                   QStringLiteral("Liberation Sans"), QStringLiteral("Arial") } };
    case Cupertino:
        // blackCupertino and whiteCupertino name CupertinoSystemDisplay for displayLarge to
        // titleLarge (typography.dart:1032-1068) and CupertinoSystemText for the others
        // (:1074-1116). Both are the framework's names for the one system font, at large
        // and at small sizes (flutter: painting/text_style.dart:473-478); Core Text picks
        // the cut for a size by itself when Qt asks it for the system font.
    case RedwoodCity:
        // blackRedwoodCity and whiteRedwoodCity, typography.dart:1228, :1326:
        // .AppleSystemUIFont, the system font by its name on macOS.
        //
        // On a system that is not Apple's the source's names match no font and the text
        // gets "the regular fallback font family" (flutter: painting/text_style.dart:478-479).
        // That is the system's font here too: Qt's general system font is asked for on
        // every system.
        return { QFontDatabase::systemFont(QFontDatabase::GeneralFont).families(), {} };
    }
    return {};
}

TextTheme Typography::textTheme(Theme::Platform platform, const ColorScheme &colorScheme,
                                const QString &fontFamily)
{
    static_assert(std::size(englishLike) == TextTheme::StyleCount);

    // Typography.material2021 gives its "black" text theme the scheme's onSurface when the
    // scheme is light and its "white" one when the scheme is dark (typography.dart:231-240),
    // and ThemeData takes the black one for a light theme and the white one for a dark
    // theme (theme_data.dart:602). So every style has onSurface, whatever the brightness:
    // the styles of Material 3 do not differ in color.
    const QColor color = colorScheme.onSurface();
    const FamilyTheme familyTheme = familyThemeOf(platform);

    // Every item with a Theme object asks for its theme, and all items below the one that
    // sets the platform or the family ask for the same: the last few results are kept, so
    // that a change of the theme builds fifteen fonts once and not once per item. The
    // system's font is read when a result is built; a system that changes its font while
    // the program runs is not followed for results already kept.
    struct Entry
    {
        FamilyTheme familyTheme;
        QRgb color;
        QString fontFamily;
        TextTheme theme;
    };
    static QBasicMutex mutex;
    static QList<Entry> entries; // the most recently used first
    const int maxEntries = 8;

    const QRgb rgba = color.rgba();
    const QMutexLocker locker(&mutex);
    for (int i = 0; i < entries.size(); ++i) {
        const Entry &entry = entries.at(i);
        if (entry.familyTheme == familyTheme && entry.color == rgba
            && entry.fontFamily == fontFamily) {
            if (i > 0)
                entries.move(i, 0);
            return entries.first().theme;
        }
    }

    Families families = familiesOf(familyTheme);
    // theme_data.dart:604-606: TextTheme.apply(fontFamily:) replaces the family of every
    // style and, without a fontFamilyFallback, leaves the fallback families
    // (text_theme.dart:430-431)
    if (!fontFamily.isEmpty())
        families.family = { fontFamily };
    const QStringList all = families.family + families.fallback;

    auto *data = new TextThemeData;
    for (int i = 0; i < TextTheme::StyleCount; ++i) {
        const Geometry &geometry = englishLike[i];
        data->styles[i] = TextStyle(all, geometry.fontSize, geometry.fontWeight,
                                    geometry.letterSpacing, geometry.lineHeight,
                                    QColor::fromRgba(rgba));
    }
    const TextTheme theme(data);

    if (entries.size() == maxEntries)
        entries.removeLast();
    entries.prepend({ familyTheme, rgba, fontFamily, theme });
    return theme;
}

} // namespace Material3
