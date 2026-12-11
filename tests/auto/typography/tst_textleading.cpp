// SPDX-License-Identifier: BSD-3-Clause
#include "color/colorscheme.h"
#include "theme/theme.h"
#include "typography/textleading.h"
#include "typography/textstyle.h"
#include "typography/texttheme.h"
#include "typography/typography.h"

#include <QtGui/QFont>
#include <QtGui/QFontDatabase>
#include <QtGui/QFontInfo>
#include <QtGui/QFontMetricsF>
#include <QtTest/QTest>
#include <QtCore/QMetaProperty>
#include <QtCore/QStringList>
#include <QtCore/QtMath>

using Material3::ColorScheme;
using Material3::TextLeading;
using Material3::TextStyle;
using Material3::TextTheme;
using Material3::Theme;
using Material3::Typography;

// The height of a line in whole pixels, and where the glyphs stand in it: the paddings
// TextLeading gives a text item, against the rule of the source's paragraph layout and the
// metrics of the font in use. That a Label draws there is tested in tst_label.qml.
class tst_TextLeading : public QObject
{
    Q_OBJECT

private slots:
    void pixelLineHeightOfStyles_data();
    void pixelLineHeightOfStyles();
    void pixelLineHeightRounds();
    void paddings_data();
    void paddings();
    void substitutedFamilyUsesTheMetricsInUse();
    void invalid();
};

// Two families this machine has, the system's own first
static QStringList families()
{
    QStringList found = { QFontDatabase::systemFont(QFontDatabase::GeneralFont).family() };
    const QStringList all = QFontDatabase::families();
    for (const QString &family : all) {
        if (family.startsWith(QLatin1Char('.')) || found.contains(family))
            continue;
        // one whose line is not the system font's, so that the two really differ
        QFont font(family);
        font.setPixelSize(100);
        QFont system(found.first());
        system.setPixelSize(100);
        if (qAbs(QFontMetricsF(font).height() - QFontMetricsF(system).height()) < 2.0)
            continue;
        found += family;
        break;
    }
    return found;
}

static TextStyle style(const TextTheme &theme, const char *name)
{
    const int index = TextTheme::staticMetaObject.indexOfProperty(name);
    if (index < 0)
        return TextStyle();
    return TextTheme::staticMetaObject.property(index).readOnGadget(&theme).value<TextStyle>();
}

void tst_TextLeading::pixelLineHeightOfStyles_data()
{
    QTest::addColumn<qreal>("pixels");

    // The source's paragraph layout rounds the height of a line, fontSize * height, to
    // whole logical pixels (Skia: modules/skparagraph/src/Run.h:483-485). The numbers are
    // the products of generated/typography_defaults_m3.g.dart, rounded; the lines are
    // those of fontSize, height follows three lines below.
    QTest::newRow("displayLarge") << 64.0; // :15, 57 * 1.12 = 63.84
    QTest::newRow("displayMedium") << 52.0; // :25, 45 * 1.16 = 52.2
    QTest::newRow("displaySmall") << 44.0; // :35, 36 * 1.22 = 43.92
    QTest::newRow("headlineLarge") << 40.0; // :45, 32 * 1.25 = 40
    QTest::newRow("headlineMedium") << 36.0; // :55, 28 * 1.29 = 36.12
    QTest::newRow("headlineSmall") << 32.0; // :65, 24 * 1.33 = 31.92
    QTest::newRow("titleLarge") << 28.0; // :75, 22 * 1.27 = 27.94
    QTest::newRow("titleMedium") << 24.0; // :85, 16 * 1.5 = 24
    QTest::newRow("titleSmall") << 20.0; // :95, 14 * 1.43 = 20.02
    QTest::newRow("labelLarge") << 20.0; // :105, 14 * 1.43 = 20.02
    QTest::newRow("labelMedium") << 16.0; // :115, 12 * 1.33 = 15.96
    QTest::newRow("labelSmall") << 16.0; // :125, 11 * 1.45 = 15.95
    QTest::newRow("bodyLarge") << 24.0; // :135, 16 * 1.5 = 24
    QTest::newRow("bodyMedium") << 20.0; // :145, 14 * 1.43 = 20.02
    QTest::newRow("bodySmall") << 16.0; // :155, 12 * 1.33 = 15.96
}

void tst_TextLeading::pixelLineHeightOfStyles()
{
    QFETCH(qreal, pixels);

    const TextTheme theme = Typography::textTheme(Theme::Android, ColorScheme::light());
    const TextStyle s = style(theme, QTest::currentDataTag());
    QCOMPARE(s.pixelLineHeight(), pixels);
    QCOMPARE(TextLeading::pixelLineHeight(s.fontSize(), s.lineHeight()), pixels);
    // as QML reads it
    const int index = TextStyle::staticMetaObject.indexOfProperty("pixelLineHeight");
    QVERIFY(index >= 0);
    QCOMPARE(TextStyle::staticMetaObject.property(index).readOnGadget(&s).toDouble(), pixels);
}

// A size that is not a style's, with the multiple of bodyMedium
// (typography_defaults_m3.g.dart:148): the product is rounded, not cut off
void tst_TextLeading::pixelLineHeightRounds()
{
    QCOMPARE(TextLeading::pixelLineHeight(20.0, 1.43), 29.0); // 28.6
    QCOMPARE(TextLeading::pixelLineHeight(16.0, 1.43), 23.0); // 22.88
    QCOMPARE(TextLeading::pixelLineHeight(13.0, 1.43), 19.0); // 18.59
    QCOMPARE(TextLeading::pixelLineHeight(10.0, 1.43), 14.0); // 14.3
    QCOMPARE(TextLeading::pixelLineHeight(0.0, 1.43), 0.0);
    QCOMPARE(TextStyle().pixelLineHeight(), 0.0);
}

void tst_TextLeading::paddings_data()
{
    QTest::addColumn<QString>("family");
    QTest::addColumn<int>("pixelSize");
    QTest::addColumn<qreal>("lineHeight");

    const QStringList found = families();
    if (found.size() < 2)
        QSKIP("This machine has no second font family with other metrics than the system's");
    for (const QString &family : found) {
        const QByteArray tag = family.toUtf8();
        // sizes and whole line heights of typography_defaults_m3.g.dart, see above
        QTest::addRow("%s bodyMedium", tag.constData()) << family << 14 << 20.0;
        QTest::addRow("%s titleMedium", tag.constData()) << family << 16 << 24.0;
        QTest::addRow("%s labelSmall", tag.constData()) << family << 11 << 16.0;
        QTest::addRow("%s headlineSmall", tag.constData()) << family << 24 << 32.0;
        // lines lower than the font's own
        QTest::addRow("%s displayLarge", tag.constData()) << family << 57 << 64.0;
        QTest::addRow("%s displayMedium", tag.constData()) << family << 45 << 52.0;
        // and far lower
        QTest::addRow("%s tight", tag.constData()) << family << 40 << 30.0;
    }
}

// The source spreads what a line has beyond, or lacks of, the font's ascent and descent
// evenly above and below the glyphs (Skia: modules/skparagraph/src/Run.cpp:71-76). Qt Quick
// puts the glyphs of a line at its top, takes the line for as high as the font, rounded
// up, when it aligns a text in its item, and makes an item with a line lower than the
// font that much higher (Qt Declarative 6.11.3: src/quick/items/qquicktext.cpp:1048,
// :1371-1377, :2624). The paddings undo all three.
void tst_TextLeading::paddings()
{
    QFETCH(QString, family);
    QFETCH(int, pixelSize);
    QFETCH(qreal, lineHeight);

    QFont font(family);
    font.setPixelSize(pixelSize);
    const QFontMetricsF metrics(font);
    // half of what the line has beyond the font's ascent and descent
    const qreal shift = (lineHeight - (metrics.ascent() + metrics.descent())) / 2.0;
    // what Qt Quick adds to the font's line when it aligns: negative when the line is higher
    const int offset = int(qCeil(metrics.height()) - lineHeight);
    const int excess = qMax(offset, 0);
    const int slack = qMin(offset, 0);

    // top: the glyphs move down by the shift, the box is one line
    const qreal top = TextLeading::topPadding(font, lineHeight, Qt::AlignTop);
    const qreal bottom = TextLeading::bottomPadding(font, lineHeight, Qt::AlignTop);
    QCOMPARE(top, shift);
    QCOMPARE(top + bottom, qreal(-excess));
    // the default is the top
    QCOMPARE(TextLeading::topPadding(font, lineHeight), top);
    QCOMPARE(TextLeading::bottomPadding(font, lineHeight), bottom);

    // centered and at the bottom Qt Quick has moved the glyphs by a part of the slack
    // already
    const qreal centerTop = TextLeading::topPadding(font, lineHeight, Qt::AlignVCenter);
    const qreal centerBottom = TextLeading::bottomPadding(font, lineHeight, Qt::AlignVCenter);
    QCOMPARE(centerTop, shift + slack / 2.0);
    QCOMPARE(centerTop + centerBottom, qreal(-excess));

    const qreal bottomTop = TextLeading::topPadding(font, lineHeight, Qt::AlignBottom);
    const qreal bottomBottom = TextLeading::bottomPadding(font, lineHeight, Qt::AlignBottom);
    QCOMPARE(bottomTop, shift + slack);
    QCOMPARE(bottomTop + bottomBottom, qreal(-excess));

    // a line lower than the font moves the glyphs up, as far above the box as below it
    if (lineHeight < metrics.ascent() + metrics.descent())
        QVERIFY(top < 0.0);
    else
        QVERIFY(top >= 0.0);

    // the same again, from what is kept
    QCOMPARE(TextLeading::topPadding(font, lineHeight, Qt::AlignTop), top);
}

// A family the machine does not have is drawn with another one: the paddings are those of
// the font in use
void tst_TextLeading::substitutedFamilyUsesTheMetricsInUse()
{
    QFont missing(QStringLiteral("A family that no machine has"));
    missing.setPixelSize(14);
    QVERIFY(QFontInfo(missing).family() != missing.family());

    const QFontMetricsF metrics(missing);
    QCOMPARE(TextLeading::topPadding(missing, 20.0),
             (20.0 - (metrics.ascent() + metrics.descent())) / 2.0);
}

// No line height, as Text has it for a moment while its bindings are set up
void tst_TextLeading::invalid()
{
    QFont font;
    font.setPixelSize(14);
    QCOMPARE(TextLeading::topPadding(font, 0.0), 0.0);
    QCOMPARE(TextLeading::bottomPadding(font, 0.0), 0.0);
    QCOMPARE(TextLeading::topPadding(font, -1.0), 0.0);
}

QTEST_MAIN(tst_TextLeading)

#include "tst_textleading.moc"
