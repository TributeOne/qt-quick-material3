// SPDX-License-Identifier: BSD-3-Clause
#include "color/colorscheme.h"
#include "theme/theme.h"
#include "typography/systemtracking_p.h"
#include "typography/textleading.h"
#include "typography/textstyle.h"
#include "typography/texttheme.h"
#include "typography/typography.h"

#include <QtGui/QFont>
#include <QtGui/QFontMetricsF>
#include <QtGui/QRawFont>
#include <QtTest/QTest>
#include <QtCore/QtMath>
#include <QtCore/QtNumeric>

#include <cmath>

using Material3::ColorScheme;
using Material3::SystemTracking;
using Material3::TextLeading;
using Material3::TextStyle;
using Material3::TextTheme;
using Material3::Theme;
using Material3::Typography;

static const QString systemFont = QStringLiteral(".AppleSystemUIFont");

// Native line height (Theme.nativeLineHeight, decision 0030): the styles in Apple's system font
// take the font's own line height for the size they are drawn at, rounded to whole pixels as
// every line of the style, in place of the source's multiple. That Theme hands it out is
// tested in tst_theme.cpp and tst_theme.qml, the rows of a list tile in
// tst_listtilenativelines.qml.
class tst_NativeLineHeight : public QObject
{
    Q_OBJECT

private slots:
    void offByDefault();
    void otherFamiliesKeepTheMultiple();
    void multipleOfAStyleOff();
    void multipleOfAStyle();
    void sizesNotAboveZero();
    void ownLineOfTheDrawnSize();
    void macOSNumbers();
    void numbersStayTheSources();
    void withTextScale_data();
    void withTextScale();
    void clampTextScaleKeepsIt();
    void copyWithKeepsIt();
    void pixelLineHeightFor();
    void independentOfNativeTracking();
    void partOfTheTheme();
    void placementCentersTheGlyphs();
    void platformFamily();

private:
    // In the system font by its name: the platform's family is another one with the platform
    // plugin offscreen (platformFamily())
    static TextTheme theme(qreal textScale = 1.0, bool nativeLineHeight = true,
                           const QString &fontFamily = systemFont, bool nativeTracking = false)
    {
        return Typography::textTheme(Theme::MacOS, ColorScheme::light(), fontFamily, textScale,
                                     nativeTracking, nativeLineHeight);
    }
};

// The fifteen styles of a theme
static QList<TextStyle> stylesOf(const TextTheme &theme)
{
    return { theme.displayLarge(), theme.displayMedium(), theme.displaySmall(),
             theme.headlineLarge(), theme.headlineMedium(), theme.headlineSmall(),
             theme.titleLarge(), theme.titleMedium(), theme.titleSmall(),
             theme.bodyLarge(), theme.bodyMedium(), theme.bodySmall(),
             theme.labelLarge(), theme.labelMedium(), theme.labelSmall() };
}

// The font's own line height, ascent, descent and leading, as a text view of the system lays
// its lines out, rounded as every line of the style
static qreal ownLine(const QFont &font)
{
    return std::round(QFontMetricsF(font).lineSpacing());
}

// Whether Apple's system font is there to take the lines of
static bool systemFontDrawn()
{
    return SystemTracking::isSystemFont({ systemFont })
            && QRawFont::fromFont(QFont(systemFont)).familyName() == systemFont;
}

#define NEEDS_SYSTEM_FONT()                                                                    \
    if (!systemFontDrawn())                                                                    \
        QSKIP("not an Apple system, or its system font is not drawn here")

void tst_NativeLineHeight::offByDefault()
{
    const TextTheme plain = Typography::textTheme(Theme::MacOS, ColorScheme::light(), systemFont);
    QVERIFY(!plain.bodyLarge().nativeLineHeight());
    QCOMPARE(plain.bodyLarge().pixelLineHeight(), 24.0);
    QCOMPARE(plain.bodyMedium().pixelLineHeight(), 20.0);
    QCOMPARE(theme(1.0, false), plain);
}

void tst_NativeLineHeight::otherFamiliesKeepTheMultiple()
{
    const QString roboto = QStringLiteral("Roboto");
    const TextTheme native = theme(1.0, true, roboto);
    QVERIFY(!native.bodyLarge().nativeLineHeight());
    QCOMPARE(native, theme(1.0, false, roboto));
    QCOMPARE(native.bodyLarge().pixelLineHeight(), 24.0);

    // a style made with the input for another family is the one without it
    const TextStyle style({ roboto }, 16, 400, 0.5, 1.5, Qt::black, 0, 1.0, false, true);
    QVERIFY(!style.nativeLineHeight());
    QCOMPARE(style, TextStyle({ roboto }, 16, 400, 0.5, 1.5, Qt::black));
}

void tst_NativeLineHeight::ownLineOfTheDrawnSize()
{
    NEEDS_SYSTEM_FONT();
    for (const TextStyle &style : stylesOf(theme())) {
        QVERIFY(style.nativeLineHeight());
        QCOMPARE(style.pixelLineHeight(), ownLine(style.font()));
    }
}

// The lines measured with the system font of macOS: 15.469 + 3.375 = 18.844 for bodyLarge's 16
// pixels, 13.531 + 2.953 = 16.484 for bodyMedium's 14, no leading
void tst_NativeLineHeight::macOSNumbers()
{
    NEEDS_SYSTEM_FONT();
#ifndef Q_OS_MACOS
    QSKIP("the numbers of macOS's system font");
#endif
    const TextTheme native = theme();
    const QFontMetricsF large(native.bodyLarge().font());
    const QFontMetricsF medium(native.bodyMedium().font());
    QCOMPARE(qRound(large.lineSpacing() * 1000), 18844);
    QCOMPARE(qRound(medium.lineSpacing() * 1000), 16484);
    QCOMPARE(native.bodyLarge().pixelLineHeight(), 19.0);
    QCOMPARE(native.bodyMedium().pixelLineHeight(), 16.0);
}

// lineHeight and fontSize are the source's numbers, and so is the font: only the line changes
void tst_NativeLineHeight::numbersStayTheSources()
{
    NEEDS_SYSTEM_FONT();
    const QList<TextStyle> native = stylesOf(theme());
    const QList<TextStyle> plain = stylesOf(theme(1.0, false));
    for (qsizetype i = 0; i < native.size(); ++i) {
        QCOMPARE(native[i].lineHeight(), plain[i].lineHeight());
        QCOMPARE(native[i].fontSize(), plain[i].fontSize());
        QCOMPARE(native[i].letterSpacing(), plain[i].letterSpacing());
        QCOMPARE(native[i].font(), plain[i].font());
    }
}

void tst_NativeLineHeight::withTextScale_data()
{
    QTest::addColumn<qreal>("textScale");
    QTest::newRow("1.1") << 1.1;
    QTest::newRow("1.5") << 1.5;
    QTest::newRow("2") << 2.0;
}

// The line of the size the font is drawn at, the scaled one
void tst_NativeLineHeight::withTextScale()
{
    NEEDS_SYSTEM_FONT();
    QFETCH(qreal, textScale);
    const TextTheme native = theme(textScale);
    for (const TextStyle &style : stylesOf(native)) {
        QCOMPARE(style.textScale(), textScale);
        QCOMPARE(style.pixelLineHeight(), ownLine(style.font()));
    }
    if (textScale == 2.0) {
        QCOMPARE(native.bodyLarge().font().pixelSize(), 32);
        QCOMPARE(native.bodyLarge().pixelLineHeight(), ownLine(theme(1.0).bodyLarge().copyWith(32).font()));
    }
}

void tst_NativeLineHeight::clampTextScaleKeepsIt()
{
    NEEDS_SYSTEM_FONT();
    const TextStyle scaled = theme(2.0).titleLarge();
    const TextStyle clamped = scaled.clampTextScale(1.34);
    QVERIFY(clamped.nativeLineHeight());
    QCOMPARE(clamped.textScale(), 1.34);
    QCOMPARE(clamped.font().pixelSize(), qRound(22 * 1.34));
    QCOMPARE(clamped.pixelLineHeight(), ownLine(clamped.font()));
    QCOMPARE(clamped, theme(1.34).titleLarge());

    // the range given, as the two-argument form has it
    const TextStyle raised = theme(1.0).titleLarge().clampTextScale(1.5, 3.0);
    QVERIFY(raised.nativeLineHeight());
    QCOMPARE(raised.pixelLineHeight(), ownLine(raised.font()));
}

// The three forms of copyWith keep the input, and the copy has the line of its own size
void tst_NativeLineHeight::copyWithKeepsIt()
{
    NEEDS_SYSTEM_FONT();
    for (const qreal textScale : { 1.0, 2.0 }) {
        const TextStyle style = theme(textScale).bodyLarge();
        const TextStyle size = style.copyWith(13);
        const TextStyle weight = style.copyWith(20, 700);
        const TextStyle spacing = style.copyWith(12, 500, 1.0);
        for (const TextStyle &copy : { size, weight, spacing }) {
            QVERIFY(copy.nativeLineHeight());
            QCOMPARE(copy.textScale(), textScale);
            QCOMPARE(copy.lineHeight(), 1.5);
            QCOMPARE(copy.pixelLineHeight(), ownLine(copy.font()));
        }
        QCOMPARE(size.font().pixelSize(), qRound(13 * textScale));
        QCOMPARE(weight.font().pixelSize(), qRound(20 * textScale));
    }
}

// A size that is not the font's: the line of the style's font in that size
void tst_NativeLineHeight::pixelLineHeightFor()
{
    NEEDS_SYSTEM_FONT();
    const TextStyle style = theme().bodyMedium();
    QCOMPARE(style.pixelLineHeightFor(14), style.pixelLineHeight());
    for (const int size : { 10, 13, 20, 29 }) {
        QFont font = style.font();
        font.setPixelSize(size);
        QCOMPARE(style.pixelLineHeightFor(size), ownLine(font));
    }
    // the same as a copy in that size, and at a text scale the line of the scaled font
    QCOMPARE(style.pixelLineHeightFor(20), style.copyWith(20).pixelLineHeight());
    const TextStyle scaled = theme(1.1).bodyMedium();
    QCOMPARE(scaled.pixelLineHeightFor(scaled.font().pixelSize()), scaled.pixelLineHeight());
    QCOMPARE(scaled.pixelLineHeight(), ownLine(scaled.font()));
}

// Native tracking and native lines are two inputs: either alone changes only its own part
void tst_NativeLineHeight::independentOfNativeTracking()
{
    NEEDS_SYSTEM_FONT();
    const TextTheme plain = theme(1.0, false);
    const TextTheme lines = theme(1.0, true);
    const TextTheme tracking = theme(1.0, false, systemFont, true);
    const TextTheme both = theme(1.0, true, systemFont, true);

    QVERIFY(lines.bodyLarge().nativeLineHeight());
    QVERIFY(!lines.bodyLarge().nativeTracking());
    QCOMPARE(lines.bodyLarge().font().letterSpacing(), plain.bodyLarge().font().letterSpacing());

    QVERIFY(!tracking.bodyLarge().nativeLineHeight());
    QCOMPARE(tracking.bodyLarge().pixelLineHeight(), 24.0);

    QVERIFY(both.bodyLarge().nativeLineHeight());
    QCOMPARE(both.bodyLarge().pixelLineHeight(), lines.bodyLarge().pixelLineHeight());
    QCOMPARE(both.bodyLarge().font(), tracking.bodyLarge().font());
}

// The cache of the text theme keeps the two apart
void tst_NativeLineHeight::partOfTheTheme()
{
    NEEDS_SYSTEM_FONT();
    QVERIFY(theme(1.0, true) != theme(1.0, false));
    QCOMPARE(theme(1.0, true), theme(1.0, true));
    QVERIFY(theme(1.0, true).bodyLarge() != theme(1.0, false).bodyLarge());
}

// The glyphs stand in the middle of the native line as in the source's: half of what the line
// has beyond the ascent and the descent above them
void tst_NativeLineHeight::placementCentersTheGlyphs()
{
    NEEDS_SYSTEM_FONT();
    const TextStyle style = theme().bodyLarge();
    const QFontMetricsF metrics(style.font());
    const qreal line = style.pixelLineHeight();
    const qreal top = TextLeading::topPadding(style.font(), line);
    const qreal bottom = TextLeading::bottomPadding(style.font(), line);
    QCOMPARE(top, (line - (metrics.ascent() + metrics.descent())) / 2);
    // the item as high as its line: what Qt Quick adds where the line is lower than the font
    // is taken away again
    const qreal excess = qMax(0, qCeil(metrics.height()) - int(line));
    QCOMPARE(top + bottom, -qreal(excess));
}

// The platform's own family on macOS, without a fontFamily: the large styles keep their pinned
// optical size, and the lines are those of the font as drawn
void tst_NativeLineHeight::platformFamily()
{
    NEEDS_SYSTEM_FONT();
    const TextTheme native = theme(1.0, true, QString());
    if (native.bodyLarge().font().families().value(0) != systemFont)
        QSKIP("the platform's family is not the system font here (the platform plugin offscreen)");
    for (const TextStyle &style : stylesOf(native)) {
        QVERIFY(style.nativeLineHeight());
        QCOMPARE(style.pixelLineHeight(), ownLine(style.font()));
    }
    QCOMPARE(native.bodyLarge().pixelLineHeight(), theme().bodyLarge().pixelLineHeight());
}

// Without native lines the two-argument form is what the controls did before it: the style's
// line where the multiple is the style's, otherwise the multiple of the size
void tst_NativeLineHeight::multipleOfAStyleOff()
{
    const TextStyle style = theme(1.1, false, QStringLiteral("Roboto")).bodyMedium();
    QCOMPARE(style.pixelLineHeightFor(15, 1.43), style.pixelLineHeightFor(15));
    QCOMPARE(style.pixelLineHeightFor(15, 1.43), 22.0); // 15.4 * 1.43
    QCOMPARE(style.pixelLineHeightFor(16, 1.5), TextLeading::pixelLineHeight(16, 1.5));
    QCOMPARE(style.pixelLineHeightFor(16, 2.0), 32.0);
}

// A multiple of a style of the text theme is that style's line: with native lines the font's
// own line in the size, as a Label of that style has it. Another multiple is the app's.
void tst_NativeLineHeight::multipleOfAStyle()
{
    NEEDS_SYSTEM_FONT();
    const TextTheme native = theme();
    const TextStyle medium = native.bodyMedium();
    // bodyLarge's multiple in bodyLarge's size: bodyLarge's line
    QCOMPARE(medium.pixelLineHeightFor(16, native.bodyLarge().lineHeight()),
             native.bodyLarge().pixelLineHeight());
    QCOMPARE(medium.pixelLineHeightFor(14, 1.43), medium.pixelLineHeight());
    QCOMPARE(medium.pixelLineHeightFor(22, native.titleLarge().lineHeight()),
             native.titleLarge().pixelLineHeight());
    // a multiple of no style
    QCOMPARE(medium.pixelLineHeightFor(16, 2.0), 32.0);
    QCOMPARE(medium.pixelLineHeightFor(16, 1.6), TextLeading::pixelLineHeight(16, 1.6));
}

// A size that is not above 0, or not a number, keeps what the multiple gives it
void tst_NativeLineHeight::sizesNotAboveZero()
{
    const TextStyle off = theme(1.0, false).bodyMedium();
    const TextStyle on = theme(1.0, true).bodyMedium();
    for (const qreal size : { 0.0, -5.0 }) {
        QCOMPARE(on.pixelLineHeightFor(size), off.pixelLineHeightFor(size));
        QCOMPARE(on.pixelLineHeightFor(size, 1.5), off.pixelLineHeightFor(size, 1.5));
    }
    QVERIFY(qIsNaN(off.pixelLineHeightFor(qQNaN())));
    QVERIFY(qIsNaN(on.pixelLineHeightFor(qQNaN())));
    QVERIFY(qIsNaN(on.pixelLineHeightFor(qQNaN(), 1.5)));
}

QTEST_MAIN(tst_NativeLineHeight)
#include "tst_nativelineheight.moc"
