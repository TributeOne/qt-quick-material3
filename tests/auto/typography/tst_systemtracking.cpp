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

QTEST_MAIN(tst_SystemTracking)
#include "tst_systemtracking.moc"
