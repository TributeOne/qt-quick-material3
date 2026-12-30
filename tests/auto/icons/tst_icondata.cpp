// SPDX-License-Identifier: BSD-3-Clause
#include "icons/icondata.h"

#include <QtGui/QFont>
#include <QtGui/QFontDatabase>
#include <QtGui/QFontMetricsF>
#include <QtGui/QRawFont>
#include <QtQuick/QQuickItem>
#include <QtCore/QHash>
#include <QtCore/QSet>
#include <QtTest/QTest>

using Material3::IconData;
using namespace Qt::StringLiterals;

// The table of icon names against values read from the source's icons.dart and from the
// .codepoints lists of the icon fonts, and the fonts the icons are drawn with. The item
// that draws them is tested in tst_icon.qml. A reference "<file>.codepoints:<line>" means
// that list beside the fonts, at the commit in cmake/SourcePin.cmake.
class tst_IconData : public QObject
{
    Q_OBJECT

private slots:
    void lookup_data();
    void lookup();
    void counts();
    void everyNameIsRounded();
    void namesAreSorted();
    void unknownNames_data();
    void unknownNames();
    void glyphIsOneCharacter();
    void fontsAreLoaded();
    void fontFamilyOfAName_data();
    void fontFamilyOfAName();
    void everyGlyphIsInItsFont();
    void fontMetrics_data();
    void fontMetrics();
    void unknownNameWarnsOncePerName();
};

void tst_IconData::lookup_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<char32_t>("codePoint");
    QTest::addColumn<bool>("matchTextDirection");

    // the first and the last name in the table's order
    // icons.dart:905, MaterialIcons-Regular.codepoints:58
    QTest::newRow("abc") << u"abc"_s << U'\ueb94' << false;
    // icons.dart:29444, MaterialIconsSharp-Regular.codepoints:2199
    QTest::newRow("zoom_out_sharp") << u"zoom_out_sharp"_s << U'\ue900' << false;
    // a name that starts with a number upstream: 10k
    // icons.dart:209, MaterialIcons-Regular.codepoints:1
    QTest::newRow("ten_k") << u"ten_k"_s << U'\ue951' << false;
    // icons.dart:19830, MaterialIcons-Regular.codepoints:1509
    QTest::newRow("play_arrow") << u"play_arrow"_s << U'\ue037' << false;
    // the same code point in the font of each style
    // icons.dart:212, MaterialIconsSharp-Regular.codepoints:1
    QTest::newRow("ten_k_sharp") << u"ten_k_sharp"_s << U'\ue951' << false;
    // icons.dart:215, MaterialIconsRound-Regular.codepoints:1
    QTest::newRow("ten_k_rounded") << u"ten_k_rounded"_s << U'\ue951' << false;
    // icons.dart:19839, MaterialIconsOutlined-Regular.codepoints:1479
    QTest::newRow("play_arrow_outlined") << u"play_arrow_outlined"_s << U'\ue037' << false;
    // mirrored in a right-to-left layout; declared over several lines in the source
    // icons.dart:2300-2304, MaterialIcons-Regular.codepoints:164
    QTest::newRow("arrow_back") << u"arrow_back"_s << U'\ue5c4' << true;
    // icons.dart:2356-2360, MaterialIcons-Regular.codepoints:166
    QTest::newRow("arrow_back_ios_new") << u"arrow_back_ios_new"_s << U'\ue2ea' << true;
    // icons.dart:2506-2510, MaterialIconsRound-Regular.codepoints:174
    QTest::newRow("arrow_forward_rounded") << u"arrow_forward_rounded"_s << U'\ue5c8' << true;
    // a Dart keyword with an underscore: class upstream
    // icons.dart:5642, MaterialIcons-Regular.codepoints:409
    QTest::newRow("class_") << u"class_"_s << U'\ue86e' << false;
    // the whole name is an upstream name of the regular font, not the outlined insert_chart
    // icons.dart:13374, MaterialIcons-Regular.codepoints:1018
    QTest::newRow("insert_chart_outlined") << u"insert_chart_outlined"_s << U'\ue26a' << false;
    // tools/icons/aliases.txt: 3d_rotation, and add_call
    // icons.dart:536, MaterialIconsOutlined-Regular.codepoints:28
    QTest::newRow("threed_rotation") << u"threed_rotation"_s << U'\ue84d' << false;
    // icons.dart:1277, MaterialIcons-Regular.codepoints:81
    QTest::newRow("add_ic_call") << u"add_ic_call"_s << U'\ue0e8' << false;
}

void tst_IconData::lookup()
{
    QFETCH(QString, name);
    QFETCH(char32_t, codePoint);
    QFETCH(bool, matchTextDirection);

    QVERIFY(IconData::contains(name));
    QCOMPARE(IconData::codePoint(name), codePoint);
    QCOMPARE(IconData::matchTextDirection(name), matchTextDirection);
    QCOMPARE(IconData::glyph(name).toUcs4(), QList<uint>{uint(codePoint)});
}

void tst_IconData::counts()
{
    // the "static const IconData" declarations of icons.dart, and those of them with
    // "matchTextDirection: true"
    const QStringList names = IconData::names();
    QCOMPARE(names.size(), 8825);
    qsizetype mirrored = 0;
    for (const QString &name : names) {
        QVERIFY2(IconData::contains(name), qPrintable(name));
        if (IconData::matchTextDirection(name))
            ++mirrored;
    }
    QCOMPARE(mirrored, 303);
}

// Every name of the source is drawn with Material Symbols Rounded too, by a symbol or by the
// round font of Material Icons, which has the brands: never by another style's font
void tst_IconData::everyNameIsRounded()
{
    const QStringList symbols = IconData::symbolFontFamilies();
    QCOMPARE(symbols.size(), 2);
    // a library built without the symbols draws every name with the round font, and says so once
#ifdef MATERIAL3_TEST_HAS_SYMBOLS
    const bool built = true;
#else
    const bool built = false;
#endif
    QCOMPARE(!symbols[0].isEmpty(), built);
    QCOMPARE(symbols[0] == symbols[1], !built);
    const QString round = IconData::fontFamilies().value(2);
    QSet<QString> withoutSymbol;
    for (const QString &name : IconData::names()) {
        const QString family = IconData::fontFamily(name, true);
        const uint codePoint = uint(IconData::codePoint(name, true));
        QVERIFY2(codePoint != 0, qPrintable(name));
        QVERIFY2(QRawFont::fromFont(QFont(family)).supportsCharacter(codePoint), qPrintable(name));
        if (built && symbols.contains(family))
            continue;
        QString base = name;
        for (const char *style : { "_outlined", "_rounded", "_sharp" }) {
            if (name.endsWith(QLatin1StringView(style)))
                base = name.chopped(qsizetype(qstrlen(style)));
        }
        // a few names have no drawing in the round font: without the symbols they keep their own
        QVERIFY2(family == round || (!built && IconData::fontFamily(base + u"_rounded"_s) != round),
                 qPrintable(name + u' ' + family));
        withoutSymbol += base;
    }
    // one drawing for all styles of an icon, also of one whose name with a style is another symbol
    if (built) {
        QCOMPARE(IconData::codePoint(u"power_rounded"_s, true), IconData::codePoint(u"power"_s, true));
        QCOMPARE(IconData::codePoint(u"power_rounded"_s, true), U'\ue63c');
    }
    // the section "none" of tools/icons/symbol_aliases.txt
    if (built)
        QCOMPARE(withoutSymbol.size(), 21);
}

void tst_IconData::namesAreSorted()
{
    const QStringList names = IconData::names();
    QCOMPARE(names.first(), u"abc"_s);
    QCOMPARE(names.last(), u"zoom_out_sharp"_s);
    QVERIFY(std::is_sorted(names.cbegin(), names.cend()));
    QVERIFY(std::adjacent_find(names.cbegin(), names.cend()) == names.cend());
}

void tst_IconData::unknownNames_data()
{
    QTest::addColumn<QString>("name");

    QTest::newRow("empty") << QString();
    QTest::newRow("unknown") << u"no_such_icon"_s;
    QTest::newRow("prefix of a name") << u"ab"_s;
    QTest::newRow("a name and more") << u"abcd"_s;
    QTest::newRow("before the first") << u"aaa"_s;
    QTest::newRow("after the last") << u"zzz"_s;
    QTest::newRow("other case") << u"Play_Arrow"_s;
    QTest::newRow("surrounding space") << u" play_arrow"_s;
    // must not be folded to a name by a lossy conversion
    QTest::newRow("not Latin-1") << u"аbc"_s;
    QTest::newRow("the source's Dart name of the class") << u"Icons.abc"_s;
}

void tst_IconData::unknownNames()
{
    QFETCH(QString, name);

    QVERIFY(!IconData::contains(name));
    QCOMPARE(IconData::codePoint(name), U'\0');
    QCOMPARE(IconData::matchTextDirection(name), false);
    QCOMPARE(IconData::glyph(name), QString());
    QCOMPARE(IconData::fontFamily(name), QString());
}

void tst_IconData::glyphIsOneCharacter()
{
    const QString glyph = IconData::glyph(u"play_arrow"_s);
    QCOMPARE(glyph.size(), 1);
    QCOMPARE(glyph.at(0), QChar(0xe037)); // MaterialIcons-Regular.codepoints:1509
}

// The families of the four font files as their name tables have them (name ID 1), in the
// order of IconTable::fontFiles: regular, outlined, round, sharp.
static const QStringList expectedFamilies = {
    u"Material Icons"_s,
    u"Material Icons Outlined"_s,
    u"Material Icons Round"_s,
    u"Material Icons Sharp"_s,
};

void tst_IconData::fontsAreLoaded()
{
    const QStringList families = IconData::fontFamilies();
    QCOMPARE(families, expectedFamilies);
    for (const QString &family : families) {
        QVERIFY2(QFontDatabase::hasFamily(family), qPrintable(family));
        // the font of that family is the one drawn with, not a substitute
        const QRawFont font = QRawFont::fromFont(QFont(family));
        QVERIFY2(font.isValid(), qPrintable(family));
        QCOMPARE(font.familyName(), family);
    }
    // the same answer every time: the fonts are added once
    QCOMPARE(IconData::fontFamilies(), families);
}

void tst_IconData::fontFamilyOfAName_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>("font");

    // the suffix of the name selects the font
    QTest::newRow("play_arrow") << u"play_arrow"_s << 0;
    QTest::newRow("play_arrow_outlined") << u"play_arrow_outlined"_s << 1;
    QTest::newRow("play_arrow_rounded") << u"play_arrow_rounded"_s << 2;
    QTest::newRow("play_arrow_sharp") << u"play_arrow_sharp"_s << 3;
    // tools/icons/reassigned.txt: the original's drawing is the one of another style
    QTest::newRow("playlist_add") << u"playlist_add"_s << 1;
    QTest::newRow("search") << u"search"_s << 1;
    QTest::newRow("account_box") << u"account_box"_s << 2;
    QTest::newRow("backup") << u"backup"_s << 3;
    // tools/icons/aliases.txt: the regular 3d_rotation is another drawing
    QTest::newRow("threed_rotation") << u"threed_rotation"_s << 1;
    // whole names of the regular font that end in the word of a style
    QTest::newRow("insert_chart_outlined") << u"insert_chart_outlined"_s << 0;
    QTest::newRow("wifi_tethering_error_rounded") << u"wifi_tethering_error_rounded"_s << 0;
}

void tst_IconData::fontFamilyOfAName()
{
    QFETCH(QString, name);
    QFETCH(int, font);

    QCOMPARE(IconData::fontFamily(name), expectedFamilies.at(font));
}

void tst_IconData::everyGlyphIsInItsFont()
{
    // A code point of the table means a glyph in the font of its entry only: every name
    // has a family, and the font of that family has the character.
    QHash<QString, QRawFont> fonts;
    for (const QString &family : IconData::fontFamilies())
        fonts.insert(family, QRawFont::fromFont(QFont(family)));
    QHash<QString, int> namesOfFamily;
    for (const QString &name : IconData::names()) {
        const QString family = IconData::fontFamily(name);
        QVERIFY2(fonts.contains(family), qPrintable(name));
        QVERIFY2(fonts.value(family).supportsCharacter(IconData::codePoint(name)),
                 qPrintable(name));
        ++namesOfFamily[family];
    }
    // the numbers of tools/icons/check_lists.py
    QCOMPARE(namesOfFamily.value(expectedFamilies.at(0)), 2055);
    QCOMPARE(namesOfFamily.value(expectedFamilies.at(1)), 2319);
    QCOMPARE(namesOfFamily.value(expectedFamilies.at(2)), 2218);
    QCOMPARE(namesOfFamily.value(expectedFamilies.at(3)), 2233);
}

void tst_IconData::fontMetrics_data()
{
    QTest::addColumn<QString>("name");

    QTest::newRow("regular") << u"play_arrow"_s;
    QTest::newRow("outlined") << u"play_arrow_outlined"_s;
    QTest::newRow("round") << u"play_arrow_rounded"_s;
    QTest::newRow("sharp") << u"play_arrow_sharp"_s;
}

void tst_IconData::fontMetrics()
{
    QFETCH(QString, name);

    const QString family = IconData::fontFamily(name);
    const QRawFont font = QRawFont::fromFont(QFont(family));
    QVERIFY(font.isValid());
    // Not a character that is no icon. (The fonts do have Latin letters: they also offer
    // the icons as ligatures of their names.)
    QVERIFY(!font.supportsCharacter(U'\u4e2d'));
    // one line of the font is as high as its size: Icon.qml centers the glyph by that
    QCOMPARE(font.unitsPerEm(), 512.0);
    QFont sized(family);
    sized.setPixelSize(24);
    const QFontMetricsF metrics(sized);
    QCOMPARE(metrics.ascent(), 24.0);
    QCOMPARE(metrics.descent(), 0.0);
    QCOMPARE(metrics.horizontalAdvance(IconData::glyph(name)), 24.0);
}

void tst_IconData::unknownNameWarnsOncePerName()
{
    QQuickItem item;
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"no icon named \"first_unknown\""_s));
    IconData::warnUnknownName(&item, u"first_unknown"_s);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"no icon named \"second_unknown\""_s));
    IconData::warnUnknownName(&item, u"second_unknown"_s);

    // not again, neither for the same item nor for another
    QTest::failOnWarning(QRegularExpression(u"no icon named"_s));
    QQuickItem other;
    IconData::warnUnknownName(&item, u"first_unknown"_s);
    IconData::warnUnknownName(&other, u"first_unknown"_s);
    IconData::warnUnknownName(&other, u"second_unknown"_s);
}

QTEST_MAIN(tst_IconData)

#include "tst_icondata.moc"
