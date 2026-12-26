// SPDX-License-Identifier: BSD-3-Clause
#include "color/colorscheme.h"
#include "theme/theme.h"
#include "typography/systemtracking_p.h"
#include "typography/textleading.h"
#include "typography/textstyle.h"
#include "typography/texttheme.h"
#include "typography/typography.h"

#include <QtGui/QColor>
#include <QtGui/QFont>
#include <QtGui/QFontDatabase>
#include <QtTest/QTest>
#include <QtCore/QMetaProperty>
#include <QtCore/QRegularExpression>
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
    void thirtyStyles();
    void emphasizedGeometry_data();
    void emphasizedGeometry();
    void emphasizedFollowsItsBaseline_data();
    void emphasizedFollowsItsBaseline();
    void emphasizedOfTheEmptyThemeIsEmpty();
    void emphasizedEquality();
    void familyOfPlatform_data();
    void familyOfPlatform();
    void appleFamilyIsTheSystemFont();
    void linuxHasTheFallbackList();
    void fontFamilyReplacesAll_data();
    void fontFamilyReplacesAll();
    void fontFamilyKeepsTheFallbackList();
    void colors();
    void equality();
    void copyWith();
    void copyWithoutASize();
    void defaultIsEmpty();
    void scaled_data();
    void scaled();
    void scaleOneIsUnscaled();
    void scaleIsPartOfTheTheme();
    void scaledTracking();
    void copyWithKeepsTheScale();
    void clampTextScale();
    void clampTextScaleRefuses_data();
    void clampTextScaleRefuses();
    void pixelLineHeightFor();
    void scaleZeroHasOnePixel();
    void scaledSizeSaturates();
    void clampTextScaleToInfinity();
    void cacheEvictsScales();
};

// The names of TextTheme's styles, in the order of text_theme.dart:191-279
static const char *const styleNames[] = {
    "displayLarge", "displayMedium", "displaySmall", "headlineLarge", "headlineMedium",
    "headlineSmall", "titleLarge", "titleMedium", "titleSmall", "bodyLarge",
    "bodyMedium", "bodySmall", "labelLarge", "labelMedium", "labelSmall",
};

// The names of the emphasized styles, in the order of text_theme.dart:289-429
static const char *const emphasizedNames[] = {
    "displayLargeEmphasized", "displayMediumEmphasized", "displaySmallEmphasized",
    "headlineLargeEmphasized", "headlineMediumEmphasized", "headlineSmallEmphasized",
    "titleLargeEmphasized", "titleMediumEmphasized", "titleSmallEmphasized",
    "bodyLargeEmphasized", "bodyMediumEmphasized", "bodySmallEmphasized",
    "labelLargeEmphasized", "labelMediumEmphasized", "labelSmallEmphasized",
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
        // QFont keeps the spacing in 64ths of a pixel, cut off: 0.4 is 25/64 there. In the
        // system font of iOS and macOS it is another one (tst_systemtracking.cpp).
        const qreal drawn = letterSpacing
                + Material3::SystemTracking::correction(font.families(), int(fontSize));
        QVERIFY2(qAbs(drawn - font.letterSpacing()) < 1.0 / 64.0,
                 qPrintable(QString::number(font.letterSpacing())));
    }
}

// The properties of the value type are the fifteen styles of the source, their fifteen
// emphasized variants after them, and nothing else.
void tst_TextTheme::thirtyStyles()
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
    for (const char *name : emphasizedNames)
        expected += QString::fromLatin1(name);
    QCOMPARE(names, expected);
}

void tst_TextTheme::emphasizedGeometry_data()
{
    QTest::addColumn<qreal>("fontSize");
    QTest::addColumn<int>("fontWeight");
    QTest::addColumn<qreal>("letterSpacing");
    QTest::addColumn<qreal>("lineHeight");

    // _M3ETypography.englishLike, generated/typography_defaults_m3e.g.dart. Each row ends
    // with the lines of its four numbers there, one for each, in the order of the columns:
    // fontSize, fontWeight, letterSpacing, height.
    // :165, :166, :167, :168
    QTest::newRow("displayLargeEmphasized") << 57.0 << 500 << -0.25 << 1.12;
    // :175, :176, :177, :178
    QTest::newRow("displayMediumEmphasized") << 45.0 << 500 << 0.0 << 1.16;
    // :185, :186, :187, :188
    QTest::newRow("displaySmallEmphasized") << 36.0 << 500 << 0.0 << 1.22;
    // :195, :196, :197, :198
    QTest::newRow("headlineLargeEmphasized") << 32.0 << 500 << 0.0 << 1.25;
    // :205, :206, :207, :208
    QTest::newRow("headlineMediumEmphasized") << 28.0 << 500 << 0.0 << 1.29;
    // :215, :216, :217, :218
    QTest::newRow("headlineSmallEmphasized") << 24.0 << 500 << 0.0 << 1.33;
    // :225, :226, :227, :228
    QTest::newRow("titleLargeEmphasized") << 22.0 << 500 << 0.0 << 1.27;
    // :235, :236, :237, :238
    QTest::newRow("titleMediumEmphasized") << 16.0 << 700 << 0.15 << 1.50;
    // :245, :246, :247, :248
    QTest::newRow("titleSmallEmphasized") << 14.0 << 700 << 0.1 << 1.43;
    // :255, :256, :257, :258
    QTest::newRow("labelLargeEmphasized") << 14.0 << 700 << 0.1 << 1.43;
    // :265, :266, :267, :268
    QTest::newRow("labelMediumEmphasized") << 12.0 << 700 << 0.5 << 1.33;
    // :275, :276, :277, :278
    QTest::newRow("labelSmallEmphasized") << 11.0 << 700 << 0.5 << 1.45;
    // :285, :286, :287, :288
    QTest::newRow("bodyLargeEmphasized") << 16.0 << 500 << 0.5 << 1.50;
    // :295, :296, :297, :298
    QTest::newRow("bodyMediumEmphasized") << 14.0 << 500 << 0.25 << 1.43;
    // :305, :306, :307, :308
    QTest::newRow("bodySmallEmphasized") << 12.0 << 500 << 0.4 << 1.33;
}

void tst_TextTheme::emphasizedGeometry()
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

        // and the font carries the same, as the font of a baseline style does
        const QFont font = s.font();
        QCOMPARE(font.pixelSize(), int(fontSize));
        QCOMPARE(int(font.weight()), fontWeight);
        QCOMPARE(font.letterSpacingType(), QFont::AbsoluteSpacing);
        const qreal drawn = letterSpacing
                + Material3::SystemTracking::correction(font.families(), int(fontSize));
        QVERIFY2(qAbs(drawn - font.letterSpacing()) < 1.0 / 64.0,
                 qPrintable(QString::number(font.letterSpacing())));
    }
}

void tst_TextTheme::emphasizedFollowsItsBaseline_data()
{
    QTest::addColumn<Theme::Platform>("platform");
    QTest::addColumn<QString>("fontFamily");
    QTest::addColumn<qreal>("textScale");
    QTest::addColumn<bool>("nativeTracking");
    QTest::addColumn<bool>("nativeLineHeight");

    QTest::newRow("Android") << Theme::Android << QString() << 1.0 << false << false;
    QTest::newRow("Linux") << Theme::Linux << QString() << 1.0 << false << false;
    QTest::newRow("Windows") << Theme::Windows << QString() << 1.0 << false << false;
    QTest::newRow("iOS") << Theme::IOS << QString() << 1.0 << false << false;
    QTest::newRow("macOS") << Theme::MacOS << QString() << 1.0 << false << false;
    QTest::newRow("a family") << Theme::Linux << QStringLiteral("Family A") << 1.0 << false
                              << false;
    QTest::newRow("scaled") << Theme::IOS << QString() << 1.3 << false << false;
    QTest::newRow("native tracking") << Theme::IOS << QString() << 1.0 << true << false;
    QTest::newRow("native lines") << Theme::MacOS << QString() << 1.3 << false << true;
}

// An emphasized style is its baseline style in another weight and in nothing else: the
// source gives it the family, the fallbacks and the color of the baseline style
// (typography.dart:389-427, :371-380) and the same size, spacing and height
// (generated/typography_defaults_m3e.g.dart). So it is what copyWith() makes of the baseline
// style with that weight, with the family and its shapes, the scale, the spacing and the
// lines of the theme.
void tst_TextTheme::emphasizedFollowsItsBaseline()
{
    QFETCH(Theme::Platform, platform);
    QFETCH(QString, fontFamily);
    QFETCH(qreal, textScale);
    QFETCH(bool, nativeTracking);
    QFETCH(bool, nativeLineHeight);

    const ColorScheme scheme = ColorScheme::fromSeed(QColor(0x42, 0x85, 0xF4), ColorScheme::Dark);
    const TextTheme theme = Typography::textTheme(platform, scheme, fontFamily, textScale,
                                                  nativeTracking, nativeLineHeight);
    // The numbers of three of them as the source writes them
    // (generated/typography_defaults_m3e.g.dart), apart from what the fifteen have:
    // fontSize, fontWeight, letterSpacing, height
    struct Literal
    {
        const char *name;
        qreal fontSize;
        int fontWeight;
        qreal letterSpacing;
        qreal lineHeight;
    };
    const Literal literals[] = {
        { "displayLargeEmphasized", 57.0, 500, -0.25, 1.12 }, // :165, :166, :167, :168
        { "titleMediumEmphasized", 16.0, 700, 0.15, 1.50 }, // :235, :236, :237, :238
        { "bodyMediumEmphasized", 14.0, 500, 0.25, 1.43 }, // :295, :296, :297, :298
    };
    for (const Literal &literal : literals) {
        const TextStyle s = style(theme, literal.name);
        QCOMPARE(s.fontSize(), literal.fontSize);
        QCOMPARE(s.fontWeight(), literal.fontWeight);
        QCOMPARE(s.letterSpacing(), literal.letterSpacing);
        QCOMPARE(s.lineHeight(), literal.lineHeight);
        QCOMPARE(int(s.font().weight()), literal.fontWeight);
        QCOMPARE(s.font().pixelSize(), qRound(literal.fontSize * textScale));
        if (!s.nativeLineHeight()) {
            QCOMPARE(s.pixelLineHeight(),
                     Material3::TextLeading::pixelLineHeight(literal.fontSize * textScale,
                                                             literal.lineHeight));
        }
        if (!fontFamily.isEmpty())
            QCOMPARE(s.font().families().first(), fontFamily);
    }

    for (int i = 0; i < int(std::size(styleNames)); ++i) {
        const TextStyle baseline = style(theme, styleNames[i]);
        const TextStyle emphasized = style(theme, emphasizedNames[i]);
        // heavier than the baseline: 500 over 400, 700 over 500
        QCOMPARE(emphasized.fontWeight(), baseline.fontWeight() == 400 ? 500 : 700);
        QCOMPARE(emphasized, baseline.copyWith(baseline.fontSize(), emphasized.fontWeight()));

        QCOMPARE(emphasized.font().families(), baseline.font().families());
        QCOMPARE(emphasized.color(), scheme.onSurface());
        QCOMPARE(emphasized.textScale(), textScale);
        QCOMPARE(emphasized.font().pixelSize(), baseline.font().pixelSize());
        QCOMPARE(emphasized.nativeTracking(), baseline.nativeTracking());
        QCOMPARE(emphasized.nativeLineHeight(), baseline.nativeLineHeight());
        if (!baseline.nativeLineHeight())
            QCOMPARE(emphasized.pixelLineHeight(), baseline.pixelLineHeight());
        // the shapes of the system font that the baseline style has
        QCOMPARE(emphasized.font().variableAxisTags(), baseline.font().variableAxisTags());
        const auto axes = baseline.font().variableAxisTags();
        for (const QFont::Tag axis : axes) {
            QCOMPARE(emphasized.font().variableAxisValue(axis),
                     baseline.font().variableAxisValue(axis));
        }
    }
}

void tst_TextTheme::emphasizedOfTheEmptyThemeIsEmpty()
{
    const TextTheme theme;
    for (const char *name : emphasizedNames)
        QCOMPARE(style(theme, name), TextStyle());
}

// Reading the emphasized styles of a theme, which makes them, changes nothing in what it
// equals; and they are the same from every copy.
void tst_TextTheme::emphasizedEquality()
{
    const TextTheme a = Typography::textTheme(Theme::Windows, ColorScheme::dark());
    const TextTheme copy = a;
    const TextStyle emphasized = a.titleMediumEmphasized();
    QCOMPARE(emphasized.fontWeight(), 700);
    QCOMPARE(copy.titleMediumEmphasized(), emphasized);
    QCOMPARE(a, copy);
    QCOMPARE(a, Typography::textTheme(Theme::Windows, ColorScheme::dark()));
    QVERIFY(a.titleMediumEmphasized() != a.titleMedium());
    // equal in the numbers, and still two styles, as their baseline styles are
    QCOMPARE(a.titleSmallEmphasized(), a.labelLargeEmphasized());
    QVERIFY(a.titleMediumEmphasized()
            != Typography::textTheme(Theme::Android, ColorScheme::dark()).titleMediumEmphasized());
}

void tst_TextTheme::familyOfPlatform_data()
{
    QTest::addColumn<Theme::Platform>("platform");
    QTest::addColumn<QString>("family");

    // typography.dart:347-353 chooses the theme, the lines below are its first family
    QTest::newRow("android") << Theme::Android << QStringLiteral("Roboto"); // :576
    QTest::newRow("fuchsia") << Theme::Fuchsia << QStringLiteral("Roboto"); // :576
    QTest::newRow("windows") << Theme::Windows << QStringLiteral("Segoe UI"); // :768
    QTest::newRow("linux") << Theme::Linux << QStringLiteral("Roboto"); // :971
    // CupertinoSystemDisplay (:1195), CupertinoSystemText (:1237) and .AppleSystemUIFont
    // (:1391) are the source's names for the system font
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
    // typography.dart:971 and _helsinkiFontFallbacks, :954-961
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

// theme_data.dart:606-608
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
// are (text_theme.dart:678-679, where theme_data.dart:607 passes no fontFamilyFallback).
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

// Every style has the color scheme's onSurface, light and dark (typography.dart:240-245, 371-380
// with theme_data.dart:604).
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
// The source's copyWith(fontSize:, fontWeight:): the rest stays
void tst_TextTheme::copyWith()
{
    for (const Theme::Platform platform : { Theme::Android, Theme::IOS }) {
        const TextTheme theme = Typography::textTheme(platform, ColorScheme::light());
        const TextStyle body = theme.bodyLarge();
        const TextStyle larger = body.copyWith(40);
        QCOMPARE(larger.fontSize(), 40);
        QCOMPARE(larger.font().pixelSize(), 40);
        QCOMPARE(larger.fontWeight(), body.fontWeight());
        QCOMPARE(larger.letterSpacing(), 0.5);
        QCOMPARE(larger.lineHeight(), body.lineHeight());
        QCOMPARE(larger.pixelLineHeight(), 60);
        QCOMPARE(larger.color(), body.color());
        QCOMPARE(larger.font().families(), body.font().families());

        const TextStyle bold = body.copyWith(37.4, QFont::Bold);
        QCOMPARE(bold.fontSize(), 37.4);
        QCOMPARE(bold.font().pixelSize(), 37);
        QCOMPARE(bold.fontWeight(), 700);
        QCOMPARE(int(bold.font().weight()), 700);

        // there and back is the same style, the spacing of the font included
        QCOMPARE(larger.copyWith(16), body);
        QCOMPARE(body.copyWith(16, 400), body);
        QCOMPARE(body.copyWith(16, 400, 0.5), body);

        // the letter spacing given is the source's number; the font has what is drawn
        const TextStyle plain = body.copyWith(31, QFont::Bold, 0);
        QCOMPARE(plain.letterSpacing(), 0);
        QCOMPARE(plain.fontWeight(), 700);
        QVERIFY(qAbs(body.copyWith(31, QFont::Bold).font().letterSpacing()
                     - plain.font().letterSpacing() - 0.5) < 1.0 / 32);
        const TextStyle head = theme.headlineSmall();
        QCOMPARE(head.copyWith(57).font(), theme.displayMedium().copyWith(57).font());
#ifdef Q_OS_DARWIN
        // a small style made large keeps its shapes, as in the source
        if (platform == Theme::IOS)
            QVERIFY(body.copyWith(57).font() != theme.displayMedium().copyWith(57).font());
#endif
    }
}

// A page that is being taken down may have no size for a moment
void tst_TextTheme::copyWithoutASize()
{
    QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));
    const TextStyle body = Typography::textTheme(Theme::IOS, ColorScheme::light()).bodyLarge();
    for (const qreal size : { 0.0, -3.0, 0.2, qQNaN() })
        QCOMPARE(body.copyWith(size, QFont::Bold).font().pixelSize(), 1);
}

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

void tst_TextTheme::scaled_data()
{
    QTest::addColumn<qreal>("scale");
    QTest::addColumn<int>("pixelSize");
    QTest::addColumn<qreal>("pixelLineHeight");

    // The source scales the font size and nothing else (flutter 3.47.9:
    // painting/text_style.dart:1346-1350, :1419; text_scaler.dart:88); the line is the
    // scaled size times the multiple, rounded as every line (textleading.h). The size of the
    // font is rounded to whole pixels; the line is computed from the size before that:
    // titleLarge at 1.3 has a font of 29 (28.6) and a line of 36 (36.32), not 37 (29 * 1.27).
    QTest::newRow("displayLarge 1.3") << 1.3 << 74 << 83.0; // 74.1, 82.99
    QTest::newRow("titleLarge 1.3") << 1.3 << 29 << 36.0; // 28.6, 36.32
    QTest::newRow("bodyMedium 1.3") << 1.3 << 18 << 26.0; // 18.2, 26.03
    QTest::newRow("labelSmall 1.3") << 1.3 << 14 << 21.0; // 14.3, 20.74
    QTest::newRow("displayLarge 0.82") << 0.82 << 47 << 52.0; // 46.74, 52.35
    QTest::newRow("titleLarge 0.82") << 0.82 << 18 << 23.0; // 18.04, 22.91
    QTest::newRow("bodyMedium 0.82") << 0.82 << 11 << 16.0; // 11.48, 16.42
    QTest::newRow("labelSmall 0.82") << 0.82 << 9 << 13.0; // 9.02, 13.08
}

void tst_TextTheme::scaled()
{
    QFETCH(qreal, scale);
    QFETCH(int, pixelSize);
    QFETCH(qreal, pixelLineHeight);

    const QString name = QString::fromLatin1(QTest::currentDataTag()).section(u' ', 0, 0);
    for (const Theme::Platform platform : { Theme::Android, Theme::IOS, Theme::Windows }) {
        const TextTheme plain = Typography::textTheme(platform, ColorScheme::light());
        const TextTheme theme = Typography::textTheme(platform, ColorScheme::light(), QString(),
                                                      scale);
        const TextStyle s = style(theme, qPrintable(name));
        const TextStyle unscaled = style(plain, qPrintable(name));
        QCOMPARE(s.textScale(), scale);
        // the numbers stay the source's
        QCOMPARE(s.fontSize(), unscaled.fontSize());
        QCOMPARE(s.fontWeight(), unscaled.fontWeight());
        QCOMPARE(s.letterSpacing(), unscaled.letterSpacing());
        QCOMPARE(s.lineHeight(), unscaled.lineHeight());
        QCOMPARE(s.color(), unscaled.color());
        // what is drawn is scaled
        QCOMPARE(s.font().pixelSize(), pixelSize);
        QCOMPARE(s.pixelLineHeight(), pixelLineHeight);
        QCOMPARE(s.font().families(), unscaled.font().families());
        QCOMPARE(s.font().weight(), unscaled.font().weight());
        // the letter spacing is not scaled; only the system font's own changes with the size
        const qreal drawn = s.letterSpacing()
                + Material3::SystemTracking::correction(s.font().families(), pixelSize);
        QVERIFY2(qAbs(drawn - s.font().letterSpacing()) < 1.0 / 64.0,
                 qPrintable(QString::number(s.font().letterSpacing())));
    }
}

// The scale 1 is the text theme without a scale, to the last bit
void tst_TextTheme::scaleOneIsUnscaled()
{
    for (const Theme::Platform platform :
         { Theme::Android, Theme::IOS, Theme::Linux, Theme::MacOS, Theme::Windows }) {
        const TextTheme plain = Typography::textTheme(platform, ColorScheme::light());
        const TextTheme one = Typography::textTheme(platform, ColorScheme::light(), QString(), 1.0);
        QCOMPARE(one, plain);
        for (const char *name : styleNames) {
            const TextStyle s = style(one, name);
            QCOMPARE(s, style(plain, name));
            QCOMPARE(s.textScale(), 1.0);
            QCOMPARE(s.font(), style(plain, name).font());
            QCOMPARE(s.font().pixelSize(), int(s.fontSize()));
        }
    }
    const QStringList families{ QStringLiteral("Family A") };
    QCOMPARE(TextStyle(families, 14, 400, 0.25, 1.43, Qt::black, 0, 1.0),
             TextStyle(families, 14, 400, 0.25, 1.43, Qt::black));
}

void tst_TextTheme::scaleIsPartOfTheTheme()
{
    const TextTheme plain = Typography::textTheme(Theme::Android, ColorScheme::light());
    const TextTheme scaled = Typography::textTheme(Theme::Android, ColorScheme::light(),
                                                   QString(), 1.3);
    QVERIFY(plain != scaled);
    QVERIFY(plain.bodyMedium() != scaled.bodyMedium());
    // kept apart: asking for one does not hand out the other
    QCOMPARE(Typography::textTheme(Theme::Android, ColorScheme::light()).bodyMedium().textScale(),
             1.0);
    QCOMPARE(Typography::textTheme(Theme::Android, ColorScheme::light(), QString(), 1.3),
             scaled);
    // a scale whose fonts happen to round alike is still another style
    const QStringList families{ QStringLiteral("Family A") };
    QVERIFY(TextStyle(families, 14, 400, 0.25, 1.43, Qt::black, 0, 1.01)
            != TextStyle(families, 14, 400, 0.25, 1.43, Qt::black));
}

// The spacing Apple's system font has of its own goes with the size it is drawn at, the scaled
// one (systemtracking_p.h)
void tst_TextTheme::scaledTracking()
{
    const QStringList families{ QStringLiteral(".AppleSystemUIFont") };
    const qreal atFourteen = Material3::SystemTracking::correction(families, 14);
    const qreal atTwentyEight = Material3::SystemTracking::correction(families, 28);
    if (qAbs(atFourteen - atTwentyEight) < 2.0 / 64.0)
        QSKIP("No font here with a spacing of its own that changes between 14 and 28 pixels.");

    const TextStyle style(families, 14, 400, 0.25, 1.43, Qt::black, 17, 2.0);
    QCOMPARE(style.font().pixelSize(), 28);
    QVERIFY2(qAbs(style.font().letterSpacing() - (0.25 + atTwentyEight)) < 1.0 / 64.0,
             qPrintable(QString::number(style.font().letterSpacing())));
    QVERIFY(qAbs(style.font().letterSpacing() - (0.25 + atFourteen)) > 1.0 / 64.0);
}

// The source's copyWith takes the unscaled size; the scale is the theme's and stays
void tst_TextTheme::copyWithKeepsTheScale()
{
    const TextTheme theme = Typography::textTheme(Theme::Android, ColorScheme::light(), QString(),
                                                  2.0);
    const TextStyle body = theme.bodyLarge();
    const TextStyle larger = body.copyWith(40);
    QCOMPARE(larger.textScale(), 2.0);
    QCOMPARE(larger.fontSize(), 40);
    QCOMPARE(larger.font().pixelSize(), 80);
    QCOMPARE(larger.pixelLineHeight(), 120);
    QCOMPARE(body.copyWith(40, QFont::Bold).textScale(), 2.0);
    QCOMPARE(body.copyWith(40, QFont::Bold, 0).textScale(), 2.0);
    QCOMPARE(body.copyWith(40, QFont::Bold, 0).letterSpacing(), 0);
    // there and back
    QCOMPARE(larger.copyWith(16), body);
}

// TextScaler.clamp of a linear scaler (flutter 3.47.9: painting/text_scaler.dart:91-100): the
// scale is clamped into the range, the style stays otherwise
void tst_TextTheme::clampTextScale()
{
    const auto themeAt = [](qreal scale) {
        return Typography::textTheme(Theme::IOS, ColorScheme::light(), QString(), scale);
    };
    QCOMPARE(themeAt(2.0).titleLarge().clampTextScale(1.3), themeAt(1.3).titleLarge());
    QCOMPARE(themeAt(2.0).titleLarge().clampTextScale(1.3).font().pixelSize(), 29);
    QCOMPARE(themeAt(1.2).titleLarge().clampTextScale(1.3), themeAt(1.2).titleLarge());
    QCOMPARE(themeAt(1.0).bodyMedium().clampTextScale(1.3), themeAt(1.0).bodyMedium());
    QCOMPARE(themeAt(0.82).bodyMedium().clampTextScale(0.9, 1.3), themeAt(0.9).bodyMedium());
    QCOMPARE(themeAt(2.0).bodyMedium().clampTextScale(0.9, 1.3), themeAt(1.3).bodyMedium());
    QCOMPARE(themeAt(1.1).bodyMedium().clampTextScale(0.9, 1.3), themeAt(1.1).bodyMedium());
    // a copy clamps as the style it was made from
    QCOMPARE(themeAt(2.0).bodyMedium().copyWith(20).clampTextScale(1.3),
             themeAt(1.3).bodyMedium().copyWith(20));
    // min == max: that scale (text_scaler.dart:72-73)
    QCOMPARE(themeAt(2.0).bodyMedium().clampTextScale(1.0, 1.0), themeAt(1.0).bodyMedium());
}

void tst_TextTheme::clampTextScaleRefuses_data()
{
    QTest::addColumn<qreal>("minimum");
    QTest::addColumn<qreal>("maximum");
    // the asserts of text_scaler.dart:93-96
    QTest::newRow("max below min") << 1.3 << 1.0;
    QTest::newRow("max nan") << 0.0 << qQNaN();
    QTest::newRow("min infinite") << qInf() << qInf();
    QTest::newRow("min negative") << -1.0 << 1.3;
}

// What the source asserts against is refused with a warning: the style stays as it is
void tst_TextTheme::clampTextScaleRefuses()
{
    QFETCH(qreal, minimum);
    QFETCH(qreal, maximum);
    const TextStyle body = Typography::textTheme(Theme::Android, ColorScheme::light(), QString(),
                                                 2.0)
                                   .bodyMedium();
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("clampTextScale")));
    QCOMPARE(body.clampTextScale(minimum, maximum), body);
}

// The line of a text item drawn with a size of its own: the style's line when the size is the
// style's font's, which is the multiple of the size before rounding (flutter 3.47.9:
// painting/text_style.dart:1419-1420), and otherwise the multiple of the size given.
void tst_TextTheme::pixelLineHeightFor()
{
    const TextTheme plain = Typography::textTheme(Theme::Android, ColorScheme::light());
    const TextTheme scaled = Typography::textTheme(Theme::Android, ColorScheme::light(), QString(),
                                                   1.1);
    // bodyMedium: 14 and 1.43 (typography_defaults_m3.g.dart:142-148)
    QCOMPARE(plain.bodyMedium().pixelLineHeightFor(14), 20);
    QCOMPARE(plain.bodyMedium().pixelLineHeightFor(20), 29);
    // at 1.1 the font has 15 (15.4) and the line 22 (22.02), a font of 15 of its own 21
    QCOMPARE(scaled.bodyMedium().font().pixelSize(), 15);
    QCOMPARE(scaled.bodyMedium().pixelLineHeightFor(15), 22);
    QCOMPARE(plain.bodyMedium().pixelLineHeightFor(15), 21);
    QCOMPARE(scaled.bodyMedium().pixelLineHeightFor(20), 29);
    // at the scale 1 it is the line of the size for every style
    for (const char *name : styleNames) {
        const TextStyle s = style(plain, name);
        QCOMPARE(s.pixelLineHeightFor(s.font().pixelSize()),
                 Material3::TextLeading::pixelLineHeight(s.font().pixelSize(), s.lineHeight()));
    }
}

// Qt draws no font below one pixel (textstyle.cpp), so a style's scaled size has a floor of
// one pixel for the font and its line alike, where the source draws nothing at the scale 0
// (decision 0026): the line is the multiple of one pixel, never 0
void tst_TextTheme::scaleZeroHasOnePixel()
{
    const TextTheme theme = Typography::textTheme(Theme::Android, ColorScheme::light(), QString(),
                                                  0.0);
    for (const char *name : styleNames) {
        const TextStyle s = style(theme, name);
        QCOMPARE(s.textScale(), 0.0);
        QCOMPARE(s.font().pixelSize(), 1);
        QCOMPARE(s.pixelLineHeight(),
                 Material3::TextLeading::pixelLineHeight(1.0, s.lineHeight()));
        QVERIFY2(s.pixelLineHeight() >= 1, name);
        QCOMPARE(s.pixelLineHeightFor(1), s.pixelLineHeight());
    }
    // a size below one pixel at a scale: the same floor (bodyLarge, 1.5)
    const TextStyle tiny = theme.bodyLarge().clampTextScale(0.05, 0.05); // 0.8 pixels
    QCOMPARE(tiny.font().pixelSize(), 1);
    QCOMPARE(tiny.pixelLineHeight(), 2.0);
}

// QFont takes a pixel size of at most an unsigned 16-bit integer (QFont::setPixelSize()): the
// scaled size saturates there before it is rounded, for the font and its line
void tst_TextTheme::scaledSizeSaturates()
{
    QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));
    const QStringList families{ QStringLiteral("Family A") };
    for (const qreal scale : { 1e9, 1e10, 1e300 }) {
        const TextStyle s(families, 14, 400, 0.25, 1.5, Qt::black, 0, scale);
        QCOMPARE(s.font().pixelSize(), int(TextStyle::maximumPixelSize));
        QCOMPARE(s.pixelLineHeight(),
                 Material3::TextLeading::pixelLineHeight(TextStyle::maximumPixelSize, 1.5));
    }
    QCOMPARE(TextStyle::maximumPixelSize, 65535.0);
    const TextStyle body = Typography::textTheme(Theme::Android, ColorScheme::light()).bodyLarge();
    QCOMPARE(body.copyWith(1e10).font().pixelSize(), 65535);
    QCOMPARE(body.copyWith(qInf()).font().pixelSize(), 65535);
    QCOMPARE(body.copyWith(65535).font().pixelSize(), 65535);
    QCOMPARE(body.copyWith(65534).font().pixelSize(), 65534);
}

// TextScaler.clamp's default maxScaleFactor is infinity (flutter 3.47.9:
// painting/text_scaler.dart:62): nothing to clamp, the same style
void tst_TextTheme::clampTextScaleToInfinity()
{
    QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));
    for (const qreal scale : { 0.0, 1.0, 2.5 }) {
        const TextStyle s = Typography::textTheme(Theme::IOS, ColorScheme::light(), QString(),
                                                  scale)
                                    .titleLarge();
        QCOMPARE(s.clampTextScale(qInf()), s);
        QCOMPARE(s.clampTextScale(0.0, qInf()), s);
        QCOMPARE(s.clampTextScale(qInf()).textScale(), scale);
    }
}

// The last few text themes are kept (typography.h); past that many scales the ones asked for
// again are built anew, and right
void tst_TextTheme::cacheEvictsScales()
{
    const QList<qreal> scales{ 0.5, 0.75, 1.0, 1.1, 1.2, 1.3, 1.5, 1.75, 2.0, 2.5, 3.0, 4.0 };
    const auto check = [](qreal scale) {
        const TextTheme theme = Typography::textTheme(Theme::Android, ColorScheme::light(),
                                                      QString(), scale);
        const TextStyle body = theme.bodyMedium();
        QCOMPARE(body.textScale(), scale);
        QCOMPARE(body.fontSize(), 14.0);
        QCOMPARE(body.font().pixelSize(), qRound(14 * scale));
        QCOMPARE(body.pixelLineHeight(),
                 Material3::TextLeading::pixelLineHeight(14 * scale, 1.43));
    };
    for (int round = 0; round < 2; ++round) {
        for (const qreal scale : scales)
            check(scale);
        for (auto it = scales.crbegin(); it != scales.crend(); ++it)
            check(*it);
    }
}

QTEST_MAIN(tst_TextTheme)

#include "tst_texttheme.moc"
