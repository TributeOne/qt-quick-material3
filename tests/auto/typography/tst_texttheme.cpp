// SPDX-License-Identifier: BSD-3-Clause
#include "color/colorscheme.h"
#include "theme/theme.h"
#include "typography/textstyle.h"
#include "typography/texttheme.h"
#include "typography/typography.h"

#include <QtGui/QColor>
#include <QtGui/QFont>
#include <QtGui/QFontDatabase>
#include <QtTest/QTest>
#include <QtCore/QMetaProperty>
#include <QtCore/QStringList>

using Material3::ColorScheme;
using Material3::TextStyle;
using Material3::TextTheme;
using Material3::Theme;
using Material3::Typography;

// The text theme the source's ThemeData builds, as Typography::textTheme() computes it:
// every style's geometry against the source, the family of each platform, the font family
// of the theme, the colors. That Theme hands it out is tested in tst_themetext.qml.
class tst_TextTheme : public QObject
{
    Q_OBJECT

private slots:
    void geometry_data();
    void geometry();
    void fifteenStyles();
    void familyOfPlatform_data();
    void familyOfPlatform();
    void appleFamilyIsTheSystemFont();
    void linuxHasTheFallbackList();
    void fontFamilyReplacesAll_data();
    void fontFamilyReplacesAll();
    void fontFamilyKeepsTheFallbackList();
    void colors();
    void equality();
    void defaultIsEmpty();
};

// The names of TextTheme's styles, in the order of text_theme.dart:143-231
static const char *const styleNames[] = {
    "displayLarge", "displayMedium", "displaySmall", "headlineLarge", "headlineMedium",
    "headlineSmall", "titleLarge", "titleMedium", "titleSmall", "bodyLarge",
    "bodyMedium", "bodySmall", "labelLarge", "labelMedium", "labelSmall",
};

// A style by its name, read the way QML reads it
static TextStyle style(const TextTheme &theme, const char *name)
{
    const int index = TextTheme::staticMetaObject.indexOfProperty(name);
    if (index < 0)
        return TextStyle();
    return TextTheme::staticMetaObject.property(index).readOnGadget(&theme).value<TextStyle>();
}

static QString systemFamily()
{
    return QFontDatabase::systemFont(QFontDatabase::GeneralFont).family();
}

void tst_TextTheme::geometry_data()
{
    QTest::addColumn<qreal>("fontSize");
    QTest::addColumn<int>("fontWeight");
    QTest::addColumn<qreal>("letterSpacing");
    QTest::addColumn<qreal>("lineHeight");

    // _M3Typography.englishLike, generated/typography_defaults_m3.g.dart. Each row ends
    // with the lines of its four numbers there, one for each, in the order of the columns:
    // fontSize, fontWeight, letterSpacing, height.
    QTest::newRow("displayLarge") << 57.0 << 400 << -0.25 << 1.12; // :15, :16, :17, :18
    QTest::newRow("displayMedium") << 45.0 << 400 << 0.0 << 1.16; // :25, :26, :27, :28
    QTest::newRow("displaySmall") << 36.0 << 400 << 0.0 << 1.22; // :35, :36, :37, :38
    QTest::newRow("headlineLarge") << 32.0 << 400 << 0.0 << 1.25; // :45, :46, :47, :48
    QTest::newRow("headlineMedium") << 28.0 << 400 << 0.0 << 1.29; // :55, :56, :57, :58
    QTest::newRow("headlineSmall") << 24.0 << 400 << 0.0 << 1.33; // :65, :66, :67, :68
    QTest::newRow("titleLarge") << 22.0 << 400 << 0.0 << 1.27; // :75, :76, :77, :78
    QTest::newRow("titleMedium") << 16.0 << 500 << 0.15 << 1.50; // :85, :86, :87, :88
    QTest::newRow("titleSmall") << 14.0 << 500 << 0.1 << 1.43; // :95, :96, :97, :98
    QTest::newRow("labelLarge") << 14.0 << 500 << 0.1 << 1.43; // :105, :106, :107, :108
    QTest::newRow("labelMedium") << 12.0 << 500 << 0.5 << 1.33; // :115, :116, :117, :118
    QTest::newRow("labelSmall") << 11.0 << 500 << 0.5 << 1.45; // :125, :126, :127, :128
    QTest::newRow("bodyLarge") << 16.0 << 400 << 0.5 << 1.50; // :135, :136, :137, :138
    QTest::newRow("bodyMedium") << 14.0 << 400 << 0.25 << 1.43; // :145, :146, :147, :148
    QTest::newRow("bodySmall") << 12.0 << 400 << 0.4 << 1.33; // :155, :156, :157, :158
}

void tst_TextTheme::geometry()
{
    QFETCH(qreal, fontSize);
    QFETCH(int, fontWeight);
    QFETCH(qreal, letterSpacing);
    QFETCH(qreal, lineHeight);

    // the geometry is the same on every platform
    for (const Theme::Platform platform : { Theme::Android, Theme::IOS, Theme::Windows }) {
        const TextTheme theme = Typography::textTheme(platform, ColorScheme::light());
        const TextStyle s = style(theme, QTest::currentDataTag());

        QCOMPARE(s.fontSize(), fontSize);
        QCOMPARE(s.fontWeight(), fontWeight);
        QCOMPARE(s.letterSpacing(), letterSpacing);
        QCOMPARE(s.lineHeight(), lineHeight);

        // and the font carries the same
        const QFont font = s.font();
        QCOMPARE(font.pixelSize(), int(fontSize));
        QCOMPARE(int(font.weight()), fontWeight);
        QCOMPARE(font.letterSpacingType(), QFont::AbsoluteSpacing);
        // QFont keeps the spacing in 64ths of a pixel, cut off: 0.4 is 25/64 there
        QVERIFY2(font.letterSpacing() <= letterSpacing
                         && letterSpacing - font.letterSpacing() < 1.0 / 64.0,
                 qPrintable(QString::number(font.letterSpacing())));
    }
}

// The properties of the value type are the fifteen styles of the source and nothing else.
void tst_TextTheme::fifteenStyles()
{
    const QMetaObject &type = TextTheme::staticMetaObject;
    QStringList names;
    for (int i = type.propertyOffset(); i < type.propertyCount(); ++i) {
        names += QString::fromLatin1(type.property(i).name());
        QCOMPARE(type.property(i).metaType(), QMetaType::fromType<TextStyle>());
        QVERIFY(!type.property(i).isWritable());
    }
    QStringList expected;
    for (const char *name : styleNames)
        expected += QString::fromLatin1(name);
    QCOMPARE(names, expected);
}

void tst_TextTheme::familyOfPlatform_data()
{
    QTest::addColumn<Theme::Platform>("platform");
    QTest::addColumn<QString>("family");

    // typography.dart:252-258 chooses the theme, the lines below are its first family
    QTest::newRow("android") << Theme::Android << QStringLiteral("Roboto"); // :413
    QTest::newRow("fuchsia") << Theme::Fuchsia << QStringLiteral("Roboto"); // :413
    QTest::newRow("windows") << Theme::Windows << QStringLiteral("Segoe UI"); // :605
    QTest::newRow("linux") << Theme::Linux << QStringLiteral("Roboto"); // :808
    // CupertinoSystemDisplay (:1032), CupertinoSystemText (:1074) and .AppleSystemUIFont
    // (:1228) are the source's names for the system font
    QTest::newRow("ios") << Theme::IOS << systemFamily();
    QTest::newRow("macos") << Theme::MacOS << systemFamily();
}

void tst_TextTheme::familyOfPlatform()
{
    QFETCH(Theme::Platform, platform);
    QFETCH(QString, family);

    const TextTheme theme = Typography::textTheme(platform, ColorScheme::light());
    for (const char *name : styleNames)
        QCOMPARE(style(theme, name).font().family(), family);
}

void tst_TextTheme::appleFamilyIsTheSystemFont()
{
    QVERIFY(!systemFamily().isEmpty());
#ifdef Q_OS_DARWIN
    // the library ships no Roboto, and an Apple system's own font is not it
    QVERIFY(systemFamily() != QLatin1String("Roboto"));
#endif
    for (const Theme::Platform platform : { Theme::IOS, Theme::MacOS }) {
        const TextTheme theme = Typography::textTheme(platform, ColorScheme::light());
        QCOMPARE(theme.displayLarge().font().families(),
                 QFontDatabase::systemFont(QFontDatabase::GeneralFont).families());
        QCOMPARE(theme.bodyMedium().font().families(),
                 QFontDatabase::systemFont(QFontDatabase::GeneralFont).families());
    }
}

void tst_TextTheme::linuxHasTheFallbackList()
{
    // typography.dart:808 and _helsinkiFontFallbacks, :791-798
    const QStringList expected = {
        QStringLiteral("Roboto"),      QStringLiteral("Ubuntu"),
        QStringLiteral("Adwaita Sans"), QStringLiteral("Cantarell"),
        QStringLiteral("DejaVu Sans"), QStringLiteral("Liberation Sans"),
        QStringLiteral("Arial"),
    };
    const TextTheme theme = Typography::textTheme(Theme::Linux, ColorScheme::light());
    for (const char *name : styleNames)
        QCOMPARE(style(theme, name).font().families(), expected);

    // the other platforms name one family
    const TextTheme android = Typography::textTheme(Theme::Android, ColorScheme::light());
    QCOMPARE(android.bodyMedium().font().families(), QStringList{ QStringLiteral("Roboto") });
    const TextTheme windows = Typography::textTheme(Theme::Windows, ColorScheme::light());
    QCOMPARE(windows.bodyMedium().font().families(), QStringList{ QStringLiteral("Segoe UI") });
}

void tst_TextTheme::fontFamilyReplacesAll_data()
{
    QTest::addColumn<Theme::Platform>("platform");
    QTest::newRow("android") << Theme::Android;
    QTest::newRow("fuchsia") << Theme::Fuchsia;
    QTest::newRow("ios") << Theme::IOS;
    QTest::newRow("linux") << Theme::Linux;
    QTest::newRow("macos") << Theme::MacOS;
    QTest::newRow("windows") << Theme::Windows;
}

// theme_data.dart:604-606
void tst_TextTheme::fontFamilyReplacesAll()
{
    QFETCH(Theme::Platform, platform);

    const QString family = QStringLiteral("Family A");
    const TextTheme theme = Typography::textTheme(platform, ColorScheme::light(), family);
    const TextTheme plain = Typography::textTheme(platform, ColorScheme::light());
    for (const char *name : styleNames) {
        const TextStyle s = style(theme, name);
        QCOMPARE(s.font().family(), family);
        // and nothing else changes
        QCOMPARE(s.fontSize(), style(plain, name).fontSize());
        QCOMPARE(s.fontWeight(), style(plain, name).fontWeight());
        QCOMPARE(s.letterSpacing(), style(plain, name).letterSpacing());
        QCOMPARE(s.lineHeight(), style(plain, name).lineHeight());
        QCOMPARE(s.color(), style(plain, name).color());
    }
    // an empty family is none
    QCOMPARE(Typography::textTheme(platform, ColorScheme::light(), QString()), plain);
}

// TextTheme.apply(fontFamily:) replaces the family and leaves the fallback families as they
// are (text_theme.dart:430-431, where theme_data.dart:605 passes no fontFamilyFallback).
void tst_TextTheme::fontFamilyKeepsTheFallbackList()
{
    const QString family = QStringLiteral("Family A");
    const QStringList expected = {
        family,
        QStringLiteral("Ubuntu"),
        QStringLiteral("Adwaita Sans"),
        QStringLiteral("Cantarell"),
        QStringLiteral("DejaVu Sans"),
        QStringLiteral("Liberation Sans"),
        QStringLiteral("Arial"),
    };
    const TextTheme onLinux = Typography::textTheme(Theme::Linux, ColorScheme::light(), family);
    QCOMPARE(onLinux.bodyMedium().font().families(), expected);
    QCOMPARE(onLinux.displayLarge().font().families(), expected);

    for (const Theme::Platform platform :
         { Theme::Android, Theme::IOS, Theme::MacOS, Theme::Windows }) {
        const TextTheme theme = Typography::textTheme(platform, ColorScheme::light(), family);
        QCOMPARE(theme.bodyMedium().font().families(), QStringList{ family });
    }
}

// Every style has the color scheme's onSurface, light and dark (typography.dart:231-240
// with theme_data.dart:602).
void tst_TextTheme::colors()
{
    // generated/color_scheme_defaults.g.dart:50 and :102
    const QColor lightOnSurface(0x1D, 0x1B, 0x20);
    const QColor darkOnSurface(0xE6, 0xE0, 0xE9);

    const TextTheme light = Typography::textTheme(Theme::Android, ColorScheme::light());
    const TextTheme dark = Typography::textTheme(Theme::Android, ColorScheme::dark());
    for (const char *name : styleNames) {
        QCOMPARE(style(light, name).color(), lightOnSurface);
        QCOMPARE(style(dark, name).color(), darkOnSurface);
    }

    // and of a scheme computed from a seed color
    const ColorScheme seeded = ColorScheme::fromSeed(QColor(0x42, 0x85, 0xF4), ColorScheme::Dark);
    const TextTheme seededTheme = Typography::textTheme(Theme::IOS, seeded);
    for (const char *name : styleNames)
        QCOMPARE(style(seededTheme, name).color(), seeded.onSurface());
}

void tst_TextTheme::equality()
{
    const TextTheme a = Typography::textTheme(Theme::Android, ColorScheme::light());
    const TextTheme b = Typography::textTheme(Theme::Android, ColorScheme::light());
    QCOMPARE(a, b);
    QVERIFY(a != Typography::textTheme(Theme::Windows, ColorScheme::light()));
    QVERIFY(a != Typography::textTheme(Theme::Android, ColorScheme::dark()));
    QVERIFY(a != Typography::textTheme(Theme::Android, ColorScheme::light(),
                                       QStringLiteral("Family A")));
    QCOMPARE(a.bodyMedium(), b.bodyMedium());
    QVERIFY(a.bodyMedium() != a.bodyLarge());
    // equal in the numbers, and still two styles
    QCOMPARE(a.titleSmall(), a.labelLarge());
}

// What a property of the type holds before a theme is assigned
void tst_TextTheme::defaultIsEmpty()
{
    const TextTheme theme;
    QCOMPARE(theme, TextTheme());
    for (const char *name : styleNames) {
        QCOMPARE(style(theme, name), TextStyle());
        QCOMPARE(style(theme, name).fontSize(), 0.0);
        QVERIFY(!style(theme, name).color().isValid());
    }
}

QTEST_MAIN(tst_TextTheme)

#include "tst_texttheme.moc"
