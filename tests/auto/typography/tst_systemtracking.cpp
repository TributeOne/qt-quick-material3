// SPDX-License-Identifier: BSD-3-Clause
#include "color/colorscheme.h"
#include "theme/theme.h"
#include "typography/systemtracking_p.h"
#include "typography/textstyle.h"
#include "typography/texttheme.h"
#include "typography/typography.h"

#include <QtGui/QRawFont>
#include <QtGui/QTextLayout>
#include <QtTest/QTest>
#include <QtCore/QMetaProperty>

#ifdef Q_OS_DARWIN
#include <CoreText/CoreText.h>
#endif

using Material3::ColorScheme;
using Material3::SystemTracking;
using Material3::TextStyle;
using Material3::TextTheme;
using Material3::Theme;
using Material3::Typography;

// The spacing of Apple's system font, which the source does not draw and Qt 6.11.3 draws twice
// (systemtracking_p.h). The font is asked for by its name: with the platform plugin offscreen
// the system font is another one.
class tst_SystemTracking : public QObject
{
    Q_OBJECT

private slots:
    void whatIsAdded_data();
    void whatIsAdded();
    void otherFontsKeepTheirs();
    void widthsOfTheSource_data();
    void widthsOfTheSource();
    void everyWeight_data();
    void everyWeight();
    void drawnOnce_data();
    void drawnOnce();
    void canDrawOnce();
    void nativeOnlyForTheSystemFont();
    void nativeKeepsTheSourcesNumbers();
    void nativeFollowsTheScale();
    void themeCarriesTheFlag();
    void nativeWidths_data();
    void nativeWidths();
};

static const QString systemFont = QStringLiteral(".AppleSystemUIFont");

static bool hasSystemFont()
{
    const QRawFont font = QRawFont::fromFont(QFont(systemFont));
    return font.familyName() == systemFont && !font.fontTable("trak").isEmpty();
}

static qreal widthOf(const QString &text, const QFont &font)
{
    QTextLayout layout(text, font);
    layout.beginLayout();
    const QTextLine line = layout.createLine();
    layout.endLayout();
    return line.naturalTextWidth();
}

void tst_SystemTracking::whatIsAdded_data()
{
    QTest::addColumn<qreal>("byFont");
    QTest::addColumn<qreal>("byShaper");
    QTest::addColumn<qreal>("drawn");
    QTest::addColumn<int>("added");

    QTest::newRow("Qt 6.11.3") << -0.31 << -0.31 << 8.703 << int(SystemTracking::Both);
    QTest::newRow("a Qt that adds it once") << -0.31 << -0.31 << 9.016 << int(SystemTracking::ByFont);
    QTest::newRow("only the shaper, another size") << -0.31 << -0.1 << 9.234 << int(SystemTracking::ByShaper);
    QTest::newRow("both, nearly nothing together") << -0.15 << 0.123 << 9.308 << int(SystemTracking::Both);
    QTest::newRow("a Qt that does not add it") << -0.31 << -0.31 << 9.328 << int(SystemTracking::Nothing);
    QTest::newRow("a font without a spacing") << 0.0 << 0.0 << 9.336 << int(SystemTracking::Nothing);
    QTest::newRow("another font was drawn") << -0.31 << -0.31 << 8.86 << int(SystemTracking::Unknown);
    QTest::newRow("wider than it can be") << -0.31 << -0.31 << 10.5 << int(SystemTracking::Unknown);
    QTest::newRow("nothing was drawn") << -0.31 << -0.31 << 0.0 << int(SystemTracking::Unknown);
}

void tst_SystemTracking::whatIsAdded()
{
    QFETCH(qreal, byFont);
    QFETCH(qreal, byShaper);
    QFETCH(qreal, drawn);
    QTEST(int(SystemTracking::addedTo(9.336, byFont, byShaper, drawn)), "added");
}

void tst_SystemTracking::otherFontsKeepTheirs()
{
    for (const int size : { 11, 14, 16, 22, 57 }) {
        QCOMPARE(SystemTracking::correction({ QStringLiteral("Roboto") }, size), 0);
        QCOMPARE(SystemTracking::correction({ QStringLiteral("Menlo"), systemFont }, size), 0);
        QCOMPARE(SystemTracking::correction({}, size), 0);
    }
    QCOMPARE(SystemTracking::correction({ systemFont }, 0), 0);
    const TextStyle style({ QStringLiteral("Roboto") }, 16, 400, 0.5, 1.5, Qt::black);
    QCOMPARE(style.font().letterSpacing(), 0.5);
#ifndef Q_OS_DARWIN
    QCOMPARE(SystemTracking::correction({ systemFont }, 16), 0);
#endif
}

void tst_SystemTracking::widthsOfTheSource_data()
{
    QTest::addColumn<qreal>("ios");
    QTest::addColumn<qreal>("macos");

    // TextPainter.width of 'Supporting text' in the original: in the Simulator of iOS 17.5 and
    // on macOS 15
    QTest::newRow("displayLarge") << 362.69 << 412.51;
    QTest::newRow("displayMedium") << 289.29 << 328.62;
    QTest::newRow("displaySmall") << 231.43 << 262.90;
    QTest::newRow("headlineLarge") << 205.72 << 233.69;
    QTest::newRow("headlineMedium") << 180.00 << 204.48;
    QTest::newRow("headlineSmall") << 154.29 << 175.27;
    QTest::newRow("titleLarge") << 141.43 << 160.66;
    QTest::newRow("titleMedium") << 122.45 << 122.14;
    QTest::newRow("titleSmall") << 106.67 << 106.40;
    QTest::newRow("bodyLarge") << 124.34 << 124.34;
    QTest::newRow("bodyMedium") << 105.99 << 105.99;
    QTest::newRow("bodySmall") << 93.63 << 93.63;
    QTest::newRow("labelLarge") << 106.67 << 106.40;
    QTest::newRow("labelMedium") << 97.65 << 97.42;
    QTest::newRow("labelSmall") << 90.13 << 89.93;
}

// QFont cuts the spacing of each of the fifteen letters off to a 64th of a pixel, and the kerning
// takes 0.3 % (textstyle.h)
void tst_SystemTracking::widthsOfTheSource()
{
    if (!hasSystemFont())
        QSKIP("not an Apple system, or its font has no spacing of its own");

    for (const Theme::Platform platform : { Theme::IOS, Theme::MacOS }) {
        // the text theme's own style, in the system font by its name (see above)
        const TextTheme theme = Typography::textTheme(platform, ColorScheme::light());
        const int index = TextTheme::staticMetaObject.indexOfProperty(QTest::currentDataTag());
        const auto style = TextTheme::staticMetaObject.property(index).readOnGadget(&theme)
                                   .value<TextStyle>();
        QFont font = TextStyle({ systemFont }, style.fontSize(), style.fontWeight(),
                               style.letterSpacing(), style.lineHeight(), style.color())
                             .font();
        const auto axes = style.font().variableAxisTags();
        for (const QFont::Tag axis : axes)
            font.setVariableAxis(axis, style.font().variableAxisValue(axis));
        const qreal drawn = widthOf(QStringLiteral("Supporting text"), font);
        QFETCH(qreal, ios);
        QFETCH(qreal, macos);
        const qreal width = platform == Theme::IOS ? ios : macos;
        QVERIFY2(qAbs(drawn - width) < 15.0 / 64 + width * 0.003,
                 qPrintable(QStringLiteral("%1, not %2").arg(drawn).arg(width)));
    }
}

void tst_SystemTracking::everyWeight_data()
{
    QTest::addColumn<int>("weight");
    for (const int weight : { 400, 500, 600, 700, 900 })
        QTest::addRow("%d", weight) << weight;
}

// The correction is measured on a regular n and does for every weight. From 80 pixels on the
// font has no spacing of its own: a text of any size is that large one made smaller, with the
// same shapes.
void tst_SystemTracking::everyWeight()
{
    QFETCH(int, weight);
    if (!hasSystemFont())
        QSKIP("not an Apple system, or its font has no spacing of its own");

    const QString text = QStringLiteral("Supporting text");
    const int large = 400;
    QFont font(systemFont);
    font.setPixelSize(large);
    font.setWeight(QFont::Weight(weight));
    font.setVariableAxis("opsz", 29);
    const qreal em = widthOf(text, font) / large;
    const TextStyle style({ systemFont }, 24, 400, 0, 1.5, Qt::black, 29);
    for (const int size : { 11, 14, 16, 22, 32, 40, 57 }) {
        const qreal drawn = widthOf(text, style.copyWith(size, weight).font());
        QVERIFY2(qAbs(drawn - em * size) < 0.5,
                 qPrintable(QStringLiteral("%1: %2, not %3").arg(size).arg(drawn).arg(em * size)));
    }
}

void tst_SystemTracking::drawnOnce_data()
{
    QTest::addColumn<int>("added");
    QTest::addColumn<qreal>("byShaper");
    QTest::addColumn<qreal>("spacing");

    // the font's own spacing at the size in pixels is -0.31 in every row
    QTest::newRow("both: the shaper's copy goes") << int(SystemTracking::Both) << -0.31 << 0.31;
    QTest::newRow("both, the shaper's for another size") << int(SystemTracking::Both) << -0.1 << 0.1;
    QTest::newRow("only the font's") << int(SystemTracking::ByFont) << -0.31 << 0.0;
    QTest::newRow("only the shaper's") << int(SystemTracking::ByShaper) << -0.31 << 0.0;
    QTest::newRow("only the shaper's, another size") << int(SystemTracking::ByShaper) << -0.1 << -0.21;
    QTest::newRow("nothing: the font's is added") << int(SystemTracking::Nothing) << -0.31 << -0.31;
    QTest::newRow("unknown: nothing is added") << int(SystemTracking::Unknown) << -0.31 << 0.0;
}

// What makes the drawn advance the outline's and the font's own spacing once
void tst_SystemTracking::drawnOnce()
{
    QFETCH(int, added);
    QFETCH(qreal, byShaper);
    QFETCH(qreal, spacing);
    const qreal drawn = SystemTracking::drawnOnce(SystemTracking::Added(added), -0.31, byShaper);
    QVERIFY2(qAbs(drawn - spacing) < 1e-9,
             qPrintable(QStringLiteral("%1, not %2").arg(drawn).arg(spacing)));
}

// A Qt whose spacings the measuring cannot tell gets no native tracking: a style with it is
// the one without
void tst_SystemTracking::canDrawOnce()
{
    QVERIFY(SystemTracking::canDrawOnce(SystemTracking::Nothing));
    QVERIFY(SystemTracking::canDrawOnce(SystemTracking::ByFont));
    QVERIFY(SystemTracking::canDrawOnce(SystemTracking::ByShaper));
    QVERIFY(SystemTracking::canDrawOnce(SystemTracking::Both));
    QVERIFY(!SystemTracking::canDrawOnce(SystemTracking::Unknown));
    QVERIFY(!SystemTracking::drawsNatively({ QStringLiteral("Roboto") }));
    QVERIFY(!SystemTracking::drawsNatively({}));
#ifndef Q_OS_DARWIN
    QVERIFY(!SystemTracking::drawsNatively({ systemFont }));
#endif
}

void tst_SystemTracking::nativeOnlyForTheSystemFont()
{
    for (const int size : { 11, 14, 16, 22, 57 }) {
        QCOMPARE(SystemTracking::nativeCorrection({ QStringLiteral("Roboto") }, size), 0);
        QCOMPARE(SystemTracking::nativeCorrection({ QStringLiteral("Menlo"), systemFont }, size), 0);
        QCOMPARE(SystemTracking::nativeCorrection({}, size), 0);
    }
    QCOMPARE(SystemTracking::nativeCorrection({ systemFont }, 0), 0);
    // another family keeps the source's spacing, and the style is the one without
    const TextStyle style({ QStringLiteral("Roboto") }, 16, 400, 0.5, 1.5, Qt::black, 0, 1.0, true);
    QCOMPARE(style.font().letterSpacing(), 0.5);
    QVERIFY(!style.nativeTracking());
    QCOMPARE(style, TextStyle({ QStringLiteral("Roboto") }, 16, 400, 0.5, 1.5, Qt::black));
#ifndef Q_OS_DARWIN
    QCOMPARE(SystemTracking::nativeCorrection({ systemFont }, 16), 0);
#endif
}

// letterSpacing stays the source's number, the font draws none of it; a spacing given to
// copyWith is drawn
void tst_SystemTracking::nativeKeepsTheSourcesNumbers()
{
    if (!hasSystemFont())
        QSKIP("not an Apple system, or its font has no spacing of its own");

    const TextStyle style({ systemFont }, 16, 400, 0.5, 1.5, Qt::black, 17, 1.0, true);
    QVERIFY(style.nativeTracking());
    QCOMPARE(style.letterSpacing(), 0.5);
    // QFont keeps 64ths of a pixel
    const qreal native = SystemTracking::nativeCorrection({ systemFont }, 16);
    QVERIFY(qAbs(style.font().letterSpacing() - native) < 1.0 / 64);
    QVERIFY(style != TextStyle({ systemFont }, 16, 400, 0.5, 1.5, Qt::black, 17));

    // the theme's spacing stays dropped in a copy of another size, and the copy is native
    const TextStyle larger = style.copyWith(20);
    QVERIFY(larger.nativeTracking());
    QCOMPARE(larger.letterSpacing(), 0.5);
    QVERIFY(qAbs(larger.font().letterSpacing()
                 - SystemTracking::nativeCorrection({ systemFont }, 20)) < 1.0 / 64);
    QVERIFY(style.copyWith(16, 500).nativeTracking());

    // a spacing a component gives is drawn, also in a copy of the copy and when clamped
    const TextStyle given = style.copyWith(16, 400, 1.0);
    QCOMPARE(given.letterSpacing(), 1.0);
    QVERIFY(qAbs(given.font().letterSpacing() - (1.0 + native)) < 1.0 / 64);
    QVERIFY(qAbs(given.copyWith(16).font().letterSpacing() - (1.0 + native)) < 1.0 / 64);
    const TextStyle scaled({ systemFont }, 16, 400, 0.5, 1.5, Qt::black, 17, 2.0, true);
    const TextStyle givenScaled = scaled.copyWith(16, 400, 1.0).clampTextScale(1.0);
    QCOMPARE(givenScaled.textScale(), 1.0);
    QVERIFY(qAbs(givenScaled.font().letterSpacing() - (1.0 + native)) < 1.0 / 64);
}

// The spacing is the one for the size the font is drawn at, the scaled one, and a copy or a
// clamp computes it again for its own size
void tst_SystemTracking::nativeFollowsTheScale()
{
    if (!hasSystemFont())
        QSKIP("not an Apple system, or its font has no spacing of its own");

    const auto spacingAt = [](int pixelSize) {
        return SystemTracking::nativeCorrection({ systemFont }, pixelSize);
    };
    // sizes whose spacings differ, so that the wrong one shows
    QVERIFY(qAbs(spacingAt(14) - spacingAt(28)) > 1.0 / 32);
    const TextStyle scaled({ systemFont }, 14, 400, 0.25, 1.43, Qt::black, 17, 2.0, true);
    QCOMPARE(scaled.font().pixelSize(), 28);
    QVERIFY(qAbs(scaled.font().letterSpacing() - spacingAt(28)) < 1.0 / 64);

    const TextStyle clamped = scaled.clampTextScale(1.0);
    QVERIFY(clamped.nativeTracking());
    QCOMPARE(clamped.letterSpacing(), 0.25);
    QCOMPARE(clamped.font().pixelSize(), 14);
    QVERIFY(qAbs(clamped.font().letterSpacing() - spacingAt(14)) < 1.0 / 64);

    // copyWith in its three forms, at the scale 2
    QVERIFY(qAbs(scaled.copyWith(7).font().letterSpacing() - spacingAt(14)) < 1.0 / 64);
    const TextStyle medium = scaled.copyWith(7, 500);
    QVERIFY(medium.nativeTracking());
    QCOMPARE(medium.font().pixelSize(), 14);
    QVERIFY(qAbs(medium.font().letterSpacing() - spacingAt(14)) < 1.0 / 64);
    const TextStyle given = scaled.copyWith(7, 500, 0.5);
    QVERIFY(qAbs(given.font().letterSpacing() - (0.5 + spacingAt(14))) < 1.0 / 64);
}

// Typography passes the flag on to the styles of the text theme: with the system font named
// as the theme's family, which works with any platform plugin, and with the platform's own
// family where that is the system font
void tst_SystemTracking::themeCarriesTheFlag()
{
    const bool native = SystemTracking::drawsNatively({ systemFont });
    for (const qreal scale : { 1.0, 1.5 }) {
        const TextTheme named = Typography::textTheme(Theme::MacOS, ColorScheme::light(),
                                                      systemFont, scale, true);
        const TextStyle style = named.bodyLarge();
        QCOMPARE(style.nativeTracking(), native);
        QCOMPARE(style.letterSpacing(), 0.5);
        const qreal spacing = native
                ? SystemTracking::nativeCorrection({ systemFont }, style.font().pixelSize())
                : 0.5;
        QVERIFY2(qAbs(style.font().letterSpacing() - spacing) < 1.0 / 64,
                 qPrintable(QStringLiteral("%1, not %2")
                                    .arg(style.font().letterSpacing())
                                    .arg(spacing)));
        // off, the same family keeps today's style
        QCOMPARE(Typography::textTheme(Theme::MacOS, ColorScheme::light(), systemFont, scale)
                         .bodyLarge()
                         .nativeTracking(),
                 false);
    }

    for (const Theme::Platform platform : { Theme::IOS, Theme::MacOS }) {
        const TextTheme theme =
                Typography::textTheme(platform, ColorScheme::light(), QString(), 1.0, true);
        const QStringList families = theme.bodyLarge().font().families();
        if (!SystemTracking::drawsNatively(families))
            continue; // the platform plugin's family is another one, offscreen
        QVERIFY(theme.bodyLarge().nativeTracking());
        QVERIFY(qAbs(theme.bodyLarge().font().letterSpacing()
                     - SystemTracking::nativeCorrection(families, 16)) < 1.0 / 64);
    }
}

void tst_SystemTracking::nativeWidths_data()
{
    QTest::addColumn<QString>("style");
    for (const char *style : { "displayLarge", "displayMedium", "displaySmall", "headlineLarge",
                               "headlineMedium", "headlineSmall", "titleLarge", "titleMedium",
                               "titleSmall", "bodyLarge", "bodyMedium", "bodySmall",
                               "labelLarge", "labelMedium", "labelSmall" })
        QTest::newRow(style) << QString::fromLatin1(style);
}

#ifdef Q_OS_DARWIN
// The width Core Text gives a line of text in the system font: the outlines and the font's own
// spacing for the size, once, and nothing else. In the shapes the style draws (its optical
// size), so that only the spacing is compared.
static qreal coreTextWidth(const QString &text, int pixelSize, int weight, qreal opticalSize)
{
    const CTFontRef system = CTFontCreateUIFontForLanguage(kCTFontUIFontSystem, pixelSize, nullptr);
    if (!system)
        return 0;
    // the axes as a variation of the descriptor: CTFontDescriptorCreateCopyWithVariation()
    // leaves the system font's optical size as it is
    const CFMutableDictionaryRef variation =
            CFDictionaryCreateMutable(nullptr, 2, &kCFTypeDictionaryKeyCallBacks,
                                      &kCFTypeDictionaryValueCallBacks);
    const auto setAxis = [variation](QFont::Tag tag, qreal value) {
        const int code = int(tag.value());
        const double number = value;
        const CFNumberRef axis = CFNumberCreate(nullptr, kCFNumberIntType, &code);
        const CFNumberRef axisValue = CFNumberCreate(nullptr, kCFNumberDoubleType, &number);
        CFDictionarySetValue(variation, axis, axisValue);
        CFRelease(axisValue);
        CFRelease(axis);
    };
    // QFont's Medium is the system font's instance Medium, at 510 on the axis and not 500, as
    // UIFont's and NSFont's are; the text theme has no other weight than 400 and 500
    setAxis(QFont::Tag("wght"), weight == 500 ? 510 : weight);
    if (opticalSize > 0)
        setAxis(QFont::Tag("opsz"), opticalSize);
    const void *attributeKeys[] = { kCTFontVariationAttribute };
    const void *attributeValues[] = { variation };
    const CFDictionaryRef variationAttributes =
            CFDictionaryCreate(nullptr, attributeKeys, attributeValues, 1,
                               &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    const CTFontDescriptorRef systemDescriptor = CTFontCopyFontDescriptor(system);
    const CTFontDescriptorRef descriptor =
            CTFontDescriptorCreateCopyWithAttributes(systemDescriptor, variationAttributes);
    const CTFontRef font = CTFontCreateWithFontDescriptor(descriptor, pixelSize, nullptr);
    CFRelease(descriptor);
    CFRelease(systemDescriptor);
    CFRelease(variationAttributes);
    CFRelease(variation);
    CFRelease(system);

    const CFStringRef string = text.toCFString();
    const void *keys[] = { kCTFontAttributeName };
    const void *values[] = { font };
    const CFDictionaryRef attributes =
            CFDictionaryCreate(nullptr, keys, values, 1, &kCFTypeDictionaryKeyCallBacks,
                               &kCFTypeDictionaryValueCallBacks);
    const CFAttributedStringRef attributed = CFAttributedStringCreate(nullptr, string, attributes);
    const CTLineRef line = CTLineCreateWithAttributedString(attributed);
    const qreal width = CTLineGetTypographicBounds(line, nullptr, nullptr, nullptr);
    CFRelease(line);
    CFRelease(attributed);
    CFRelease(attributes);
    CFRelease(string);
    CFRelease(font);
    return width;
}
#endif

// With nativeTracking the text theme draws as Core Text does: the font's own spacing once and
// no spacing of the source. The tolerance is widthsOfTheSource's.
void tst_SystemTracking::nativeWidths()
{
#ifdef Q_OS_DARWIN
    if (!hasSystemFont())
        QSKIP("not an Apple system, or its font has no spacing of its own");

    QFETCH(QString, style);
    const QString text = QStringLiteral("Supporting text");
    for (const Theme::Platform platform : { Theme::IOS, Theme::MacOS }) {
        const TextTheme theme =
                Typography::textTheme(platform, ColorScheme::light(), QString(), 1.0, true);
        const int index = TextTheme::staticMetaObject.indexOfProperty(qPrintable(style));
        const auto themed = TextTheme::staticMetaObject.property(index).readOnGadget(&theme)
                                    .value<TextStyle>();
        QFont font = TextStyle({ systemFont }, themed.fontSize(), themed.fontWeight(),
                               themed.letterSpacing(), themed.lineHeight(), themed.color(), 0,
                               1.0, true)
                             .font();
        qreal opticalSize = 0;
        const auto axes = themed.font().variableAxisTags();
        for (const QFont::Tag axis : axes) {
            font.setVariableAxis(axis, themed.font().variableAxisValue(axis));
            if (axis == QFont::Tag("opsz"))
                opticalSize = themed.font().variableAxisValue(axis);
        }
        const qreal drawn = widthOf(text, font);
        const qreal width = coreTextWidth(text, font.pixelSize(), themed.fontWeight(), opticalSize);
        QVERIFY2(qAbs(drawn - width) < 15.0 / 64 + width * 0.003,
                 qPrintable(QStringLiteral("%1 on %2: %3, not %4")
                                    .arg(style)
                                    .arg(platform == Theme::IOS ? "iOS" : "macOS")
                                    .arg(drawn)
                                    .arg(width)));
    }
#else
    QSKIP("not an Apple system");
#endif
}

QTEST_MAIN(tst_SystemTracking)
#include "tst_systemtracking.moc"
