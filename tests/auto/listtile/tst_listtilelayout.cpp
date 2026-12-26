// SPDX-License-Identifier: BSD-3-Clause
#include "density/visualdensity.h"
#include "listtile/listtilelayout.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtCore/QPointF>
#include <QtCore/QRectF>
#include <QtCore/QSizeF>

using Material3::ListTileLayout;
using Material3::VisualDensity;

// The layout of a list tile as a function of numbers, against the rectangles the
// reference measured on the original (tools/golden/reference/list_tile/*.json) and against
// the rules of the source (list_tile.dart). The reference scenes are 360 wide with the
// content padding 16 and 24, so the content is 320 wide; a rectangle of the reference is in
// the content's coordinates after 16 is taken from its x and the container's y from its y.
class tst_ListTileLayout : public QObject
{
    Q_OBJECT

private slots:
    void defaultTileHeight_data();
    void defaultTileHeight();
    void reference_data();
    void reference();
    void mirrored();
    void dense();
    void trailingTakesAtLeast32();
    void leadingTakesAtLeastMinLeadingWidth();
    void horizontalTitleGap();
    void minTileHeight();
    void highTitleMakesTheTileHigher();
    void compactWhenTheTextsDoNotFit();
    void threeLinePutsTheItemsAtTheTop();
    void noRoomForText();
    void twoLineTargetsWithoutTheInput_data();
    void twoLineTargetsWithoutTheInput();
    void twoLineTargetsFollowTheDensity_data();
    void twoLineTargetsFollowTheDensity();
    void otherTilesIgnoreTheTargetsInput();
    void compactRuleWithTheTargetsInput();
    void objectFollowsItsInputs();
};

namespace {

// The lines of the reference's texts in Roboto: bodyLarge is 24 high with its baseline
// 17.469 below its top (one_line.enabled.ios.light.json: rect y 32, baseline 49.469),
// bodyMedium 20 high with 14.795 (two_line.enabled.ios.light.json: 53.868 and 68.663)
constexpr qreal titleLine = 24.0;
constexpr qreal titleBaseline = 17.469;
constexpr qreal subtitleLine = 20.0;
constexpr qreal subtitleBaseline = 14.795;

// The measures are written with three decimals, and the baselines above are differences
// of two of them
constexpr qreal tolerance = 0.003;

ListTileLayout::Input input(const VisualDensity &density, int lines)
{
    ListTileLayout::Input input;
    input.tileWidth = 320.0;
    input.visualDensity = density;
    input.titleHeight = titleLine;
    input.titleBaseline = titleBaseline;
    input.hasSubtitle = lines > 1;
    input.isThreeLine = lines == 3;
    if (lines > 1) {
        input.subtitleHeight = (lines - 1) * subtitleLine;
        input.subtitleBaseline = subtitleBaseline;
    }
    input.minTileHeight = ListTileLayout::defaultTileHeight(input.isThreeLine, input.hasSubtitle,
                                                            input.dense, density);
    return input;
}

bool near(qreal actual, qreal expected)
{
    return qAbs(actual - expected) <= tolerance;
}

} // namespace

#define COMPARE_NEAR(actual, expected) \
    QVERIFY2(near(actual, expected), \
             qPrintable(QStringLiteral("%1 is %2, expected %3") \
                                .arg(QLatin1String(#actual)) \
                                .arg(actual) \
                                .arg(expected)))

void tst_ListTileLayout::defaultTileHeight_data()
{
    QTest::addColumn<bool>("isThreeLine");
    QTest::addColumn<bool>("hasSubtitle");
    QTest::addColumn<bool>("dense");
    QTest::addColumn<qreal>("vertical");
    QTest::addColumn<qreal>("height");

    // list_tile.dart:1503-1505
    QTest::newRow("one line") << false << false << false << 0.0 << 56.0;
    QTest::newRow("two lines") << false << true << false << 0.0 << 72.0;
    QTest::newRow("three lines") << true << true << false << 0.0 << 88.0;
    QTest::newRow("one line, dense") << false << false << true << 0.0 << 48.0;
    QTest::newRow("two lines, dense") << false << true << true << 0.0 << 64.0;
    QTest::newRow("three lines, dense") << true << true << true << 0.0 << 76.0;
    // plus the density, four pixels a step (list_tile.dart:1500-1501); the measured
    // heights of macos, tools/golden/SCENES.md
    QTest::newRow("one line, compact") << false << false << false << -2.0 << 48.0;
    QTest::newRow("two lines, compact") << false << true << false << -2.0 << 64.0;
    QTest::newRow("three lines, compact") << true << true << false << -2.0 << 80.0;
    QTest::newRow("one line, comfortable") << false << false << false << -1.0 << 52.0;
    QTest::newRow("one line, dense and compact") << false << false << true << -2.0 << 40.0;
}

void tst_ListTileLayout::defaultTileHeight()
{
    QFETCH(bool, isThreeLine);
    QFETCH(bool, hasSubtitle);
    QFETCH(bool, dense);
    QFETCH(qreal, vertical);
    QFETCH(qreal, height);

    QCOMPARE(ListTileLayout::defaultTileHeight(isThreeLine, hasSubtitle, dense,
                                               VisualDensity(vertical, vertical)),
             height);
}

void tst_ListTileLayout::reference_data()
{
    QTest::addColumn<bool>("compactDensity"); // macos
    QTest::addColumn<int>("lines");
    QTest::addColumn<QSizeF>("leading"); // empty: none
    QTest::addColumn<QSizeF>("trailing");
    QTest::addColumn<qreal>("tileHeight");
    QTest::addColumn<QRectF>("title");
    QTest::addColumn<QRectF>("subtitle");
    QTest::addColumn<QPointF>("leadingAt");
    QTest::addColumn<QPointF>("trailingAt");

    const QSizeF none;
    const QSizeF icon(24, 24);
    const QSizeF switchBox(60, 40);

    // one_line.enabled.ios.light.json: container [0, 16, 360, 56], title [16, 32, 320, 24]
    QTest::newRow("one_line ios") << false << 1 << none << none << 56.0
                                  << QRectF(0, 16, 320, 24) << QRectF() << QPointF() << QPointF();
    // one_line.enabled.macos.light.json: container [0, 20, 360, 48], title [16, 32, 320, 24]
    QTest::newRow("one_line macos") << true << 1 << none << none << 48.0
                                    << QRectF(0, 12, 320, 24) << QRectF() << QPointF()
                                    << QPointF();
    // two_line.enabled.ios.light.json: container [0, 16, 360, 72],
    // title [16, 29.868, 320, 24], subtitle [16, 53.868, 320, 20]
    QTest::newRow("two_line ios") << false << 2 << none << none << 72.0
                                  << QRectF(0, 13.868, 320, 24) << QRectF(0, 37.868, 320, 20)
                                  << QPointF() << QPointF();
    // two_line.enabled.macos.light.json: container [0, 20, 360, 64],
    // title [16, 31.868, 320, 24], subtitle [16, 55.868, 320, 20]
    QTest::newRow("two_line macos") << true << 2 << none << none << 64.0
                                    << QRectF(0, 11.868, 320, 24) << QRectF(0, 35.868, 320, 20)
                                    << QPointF() << QPointF();
    // three_line.enabled.ios.light.json: container [0, 16, 360, 88],
    // title [16, 25.868, 320, 24], subtitle [16, 49.868, 320, 40]
    QTest::newRow("three_line ios") << false << 3 << none << none << 88.0
                                    << QRectF(0, 9.868, 320, 24) << QRectF(0, 33.868, 320, 40)
                                    << QPointF() << QPointF();
    // three_line.enabled.macos.light.json: container [0, 20, 360, 80],
    // title [16, 28, 320, 24], subtitle [16, 52, 320, 40]
    QTest::newRow("three_line macos") << true << 3 << none << none << 80.0
                                      << QRectF(0, 8, 320, 24) << QRectF(0, 32, 320, 40)
                                      << QPointF() << QPointF();
    // leading_trailing.enabled.ios.light.json: container [0, 16, 360, 56],
    // title [56, 32, 240, 24], leading [16, 32, 24, 24], trailing [312, 32, 24, 24]
    QTest::newRow("leading_trailing ios") << false << 1 << icon << icon << 56.0
                                          << QRectF(40, 16, 240, 24) << QRectF()
                                          << QPointF(0, 16) << QPointF(296, 16);
    // leading_trailing.enabled.macos.light.json: container [0, 20, 360, 48],
    // title [52, 32, 248, 24], leading [16, 32, 24, 24], trailing [312, 32, 24, 24]
    QTest::newRow("leading_trailing macos") << true << 1 << icon << icon << 48.0
                                            << QRectF(36, 12, 248, 24) << QRectF()
                                            << QPointF(0, 12) << QPointF(296, 12);
    // switch.enabled.ios.light.json and switch.selected.ios.light.json:
    // container [0, 16, 360, 56], title [16, 32, 244, 24], trailing [276, 24, 60, 40]
    QTest::newRow("switch ios") << false << 1 << none << switchBox << 56.0
                                << QRectF(0, 16, 244, 24) << QRectF() << QPointF()
                                << QPointF(260, 8);
    // switch.enabled.macos.light.json and switch.selected.macos.light.json:
    // container [0, 20, 360, 48], title [16, 32, 248, 24], trailing [276, 24, 60, 40]
    QTest::newRow("switch macos") << true << 1 << none << switchBox << 48.0
                                  << QRectF(0, 12, 248, 24) << QRectF() << QPointF()
                                  << QPointF(260, 4);
}

void tst_ListTileLayout::reference()
{
    QFETCH(bool, compactDensity);
    QFETCH(int, lines);
    QFETCH(QSizeF, leading);
    QFETCH(QSizeF, trailing);
    QFETCH(qreal, tileHeight);
    QFETCH(QRectF, title);
    QFETCH(QRectF, subtitle);
    QFETCH(QPointF, leadingAt);
    QFETCH(QPointF, trailingAt);

    // theme_data.dart:3409-3414: standard on ios, compact on macos
    ListTileLayout::Input in = input(compactDensity ? VisualDensity::compact()
                                                    : VisualDensity::standard(),
                                     lines);
    in.hasLeading = leading.isValid();
    in.leadingWidth = leading.width();
    in.leadingHeight = leading.height();
    in.hasTrailing = trailing.isValid();
    in.trailingWidth = trailing.width();
    in.trailingHeight = trailing.height();
    const ListTileLayout::Geometry geometry = ListTileLayout::compute(in);

    COMPARE_NEAR(geometry.tileHeight, tileHeight);
    COMPARE_NEAR(geometry.textX, title.x());
    COMPARE_NEAR(geometry.textWidth, title.width());
    COMPARE_NEAR(geometry.titleY, title.y());
    if (lines > 1)
        COMPARE_NEAR(geometry.subtitleY, subtitle.y());
    if (in.hasLeading) {
        COMPARE_NEAR(geometry.leadingX, leadingAt.x());
        COMPARE_NEAR(geometry.leadingY, leadingAt.y());
    }
    if (in.hasTrailing) {
        COMPARE_NEAR(geometry.trailingX, trailingAt.x());
        COMPARE_NEAR(geometry.trailingY, trailingAt.y());
    }
}

// list_tile.dart:1632, 1665, 1672, 1682: from right to left the leading item is at the
// right edge, the trailing one at the left, and the texts begin after the trailing item
void tst_ListTileLayout::mirrored()
{
    ListTileLayout::Input in = input(VisualDensity::standard(), 2);
    in.hasLeading = true;
    in.leadingWidth = 24;
    in.leadingHeight = 24;
    in.hasTrailing = true;
    in.trailingWidth = 60;
    in.trailingHeight = 40;
    in.mirrored = true;
    const ListTileLayout::Geometry geometry = ListTileLayout::compute(in);

    QCOMPARE(geometry.titleStart, 40.0);
    QCOMPARE(geometry.adjustedTrailingWidth, 76.0);
    QCOMPARE(geometry.textX, 76.0);
    QCOMPARE(geometry.textWidth, 320.0 - 40.0 - 76.0);
    QCOMPARE(geometry.leadingX, 296.0);
    QCOMPARE(geometry.trailingX, 0.0);
    QCOMPARE(geometry.leadingY, 24.0);
    QCOMPARE(geometry.trailingY, 16.0);
}

// list_tile.dart:1622-1625: the baselines of a dense tile are at 28 and 48, at 22 and 42
// with three lines
void tst_ListTileLayout::dense()
{
    ListTileLayout::Input in;
    in.tileWidth = 320;
    in.dense = true;
    in.titleHeight = 20;
    in.titleBaseline = 15;
    in.hasSubtitle = true;
    in.subtitleHeight = 17;
    in.subtitleBaseline = 13;
    in.minTileHeight = ListTileLayout::defaultTileHeight(false, true, true, VisualDensity());
    ListTileLayout::Geometry geometry = ListTileLayout::compute(in);
    QCOMPARE(geometry.tileHeight, 64.0);
    QCOMPARE(geometry.titleY, 13.0);
    QCOMPARE(geometry.subtitleY, 35.0);

    in.isThreeLine = true;
    in.subtitleHeight = 34;
    in.minTileHeight = ListTileLayout::defaultTileHeight(true, true, true, VisualDensity());
    geometry = ListTileLayout::compute(in);
    // 22 - 15 = 7 is less than the padding 8: stacked between the paddings, and the tile
    // is as high as that needs, which is less than the 76 of its default height
    // (list_tile.dart:1631-1648)
    QCOMPARE(geometry.titleY, 8.0);
    QCOMPARE(geometry.subtitleY, 28.0);
    QCOMPARE(geometry.tileHeight, 8.0 + 20.0 + 34.0 + 8.0);
}

// list_tile.dart:1593-1595
void tst_ListTileLayout::trailingTakesAtLeast32()
{
    ListTileLayout::Input in = input(VisualDensity::standard(), 1);
    in.hasTrailing = true;
    in.trailingWidth = 10;
    in.trailingHeight = 10;
    const ListTileLayout::Geometry geometry = ListTileLayout::compute(in);
    QCOMPARE(geometry.adjustedTrailingWidth, 32.0);
    QCOMPARE(geometry.textWidth, 288.0);
    QCOMPARE(geometry.trailingX, 310.0);
    QCOMPARE(geometry.trailingY, 23.0);
}

// list_tile.dart:1589-1591
void tst_ListTileLayout::leadingTakesAtLeastMinLeadingWidth()
{
    ListTileLayout::Input in = input(VisualDensity::standard(), 1);
    in.hasLeading = true;
    in.leadingWidth = 10;
    in.leadingHeight = 10;
    QCOMPARE(ListTileLayout::compute(in).textX, 24.0 + 16.0);
    in.minLeadingWidth = 40;
    QCOMPARE(ListTileLayout::compute(in).textX, 40.0 + 16.0);
    in.leadingWidth = 56;
    QCOMPARE(ListTileLayout::compute(in).textX, 56.0 + 16.0);
    QCOMPARE(ListTileLayout::compute(in).leadingX, 0.0);
}

// list_tile.dart:1413: the gap, plus two pixels per step of the horizontal density
void tst_ListTileLayout::horizontalTitleGap()
{
    ListTileLayout::Input in = input(VisualDensity(-2.0, 0.0), 1);
    in.hasLeading = true;
    in.leadingWidth = 24;
    in.leadingHeight = 24;
    in.horizontalTitleGap = 8;
    QCOMPARE(ListTileLayout::compute(in).textX, 24.0 + 8.0 - 4.0);
    in.visualDensity = VisualDensity(1.0, 0.0);
    QCOMPARE(ListTileLayout::compute(in).textX, 24.0 + 8.0 + 2.0);
}

// list_tile.dart:1509: minTileHeight stands in place of the default height
void tst_ListTileLayout::minTileHeight()
{
    ListTileLayout::Input in = input(VisualDensity::standard(), 1);
    in.minTileHeight = 100;
    ListTileLayout::Geometry geometry = ListTileLayout::compute(in);
    QCOMPARE(geometry.tileHeight, 100.0);
    QCOMPARE(geometry.titleY, 38.0);

    in.minTileHeight = 0;
    geometry = ListTileLayout::compute(in);
    // the title and the smallest padding above and below it (list_tile.dart:1611)
    QCOMPARE(geometry.tileHeight, 40.0);
    QCOMPARE(geometry.titleY, 8.0);
}

void tst_ListTileLayout::highTitleMakesTheTileHigher()
{
    ListTileLayout::Input in = input(VisualDensity::standard(), 1);
    in.titleHeight = 72; // three lines of 24
    const ListTileLayout::Geometry geometry = ListTileLayout::compute(in);
    QCOMPARE(geometry.tileHeight, 88.0);
    QCOMPARE(geometry.titleY, 8.0);
}

// list_tile.dart:1631-1648
void tst_ListTileLayout::compactWhenTheTextsDoNotFit()
{
    ListTileLayout::Input in = input(VisualDensity::standard(), 2);
    in.subtitleHeight = 60; // three lines of 20
    const ListTileLayout::Geometry geometry = ListTileLayout::compute(in);
    QCOMPARE(geometry.titleY, 8.0);
    QCOMPARE(geometry.subtitleY, 32.0);
    QCOMPARE(geometry.tileHeight, 8.0 + 24.0 + 60.0 + 8.0);
}

// list_tile.dart:140-148, 163: the default alignment of Material 3 puts the items of a
// tile of three lines at the smallest padding from the top
void tst_ListTileLayout::threeLinePutsTheItemsAtTheTop()
{
    ListTileLayout::Input in = input(VisualDensity::standard(), 3);
    in.hasLeading = true;
    in.leadingWidth = 24;
    in.leadingHeight = 24;
    in.hasTrailing = true;
    in.trailingWidth = 24;
    in.trailingHeight = 24;
    ListTileLayout::Geometry geometry = ListTileLayout::compute(in);
    QCOMPARE(geometry.leadingY, 8.0);
    QCOMPARE(geometry.trailingY, 8.0);
    in.minVerticalPadding = 12;
    geometry = ListTileLayout::compute(in);
    QCOMPARE(geometry.leadingY, 12.0);
    QCOMPARE(geometry.trailingY, 12.0);
}

void tst_ListTileLayout::noRoomForText()
{
    ListTileLayout::Input in = input(VisualDensity::standard(), 1);
    in.tileWidth = 50;
    in.hasLeading = true;
    in.leadingWidth = 24;
    in.hasTrailing = true;
    in.trailingWidth = 24;
    QCOMPARE(ListTileLayout::compute(in).textWidth, 0.0);
}

// The places of a tile of two lines without targetsFollowDensity, which are the source's
// (list_tile.dart:1620-1648), pinned for the vertical densities -4 to 3, normal and dense:
// the title's target stays at 32 (28) and the subtitle's moves by 2 a step
void tst_ListTileLayout::twoLineTargetsWithoutTheInput_data()
{
    QTest::addColumn<bool>("dense");
    QTest::addColumn<qreal>("vertical");
    QTest::addColumn<qreal>("titleY");
    QTest::addColumn<qreal>("subtitleY");
    QTest::addColumn<qreal>("tileHeight");

    // the reference's lines in Roboto; at -4 and -3 the texts do not fit and are stacked
    // between the paddings (list_tile.dart:1631-1648)
    QTest::newRow("-4") << false << -4.0 << 8.0 << 32.0 << 60.0;
    QTest::newRow("-3") << false << -3.0 << 8.0 << 32.0 << 60.0;
    QTest::newRow("-2") << false << -2.0 << 11.868 << 35.868 << 64.0;
    QTest::newRow("-1") << false << -1.0 << 12.868 << 36.868 << 68.0;
    QTest::newRow("0") << false << 0.0 << 13.868 << 37.868 << 72.0;
    QTest::newRow("1") << false << 1.0 << 14.531 << 39.205 << 76.0;
    QTest::newRow("2") << false << 2.0 << 14.531 << 41.205 << 80.0;
    QTest::newRow("3") << false << 3.0 << 14.531 << 43.205 << 84.0;
    // the lines of dense() below
    QTest::newRow("dense -4") << true << -4.0 << 8.0 << 28.0 << 53.0;
    QTest::newRow("dense -3") << true << -3.0 << 8.0 << 28.0 << 53.0;
    QTest::newRow("dense -2") << true << -2.0 << 8.0 << 28.0 << 53.0;
    QTest::newRow("dense -1") << true << -1.0 << 13.0 << 33.0 << 60.0;
    QTest::newRow("dense 0") << true << 0.0 << 13.0 << 35.0 << 64.0;
    QTest::newRow("dense 1") << true << 1.0 << 13.0 << 37.0 << 68.0;
    QTest::newRow("dense 2") << true << 2.0 << 13.0 << 39.0 << 72.0;
    QTest::newRow("dense 3") << true << 3.0 << 13.0 << 41.0 << 76.0;
}

void tst_ListTileLayout::twoLineTargetsWithoutTheInput()
{
    QFETCH(bool, dense);
    QFETCH(qreal, vertical);
    QFETCH(qreal, titleY);
    QFETCH(qreal, subtitleY);
    QFETCH(qreal, tileHeight);

    const VisualDensity density(0.0, vertical);
    ListTileLayout::Input in = input(density, 2);
    if (dense) {
        in.dense = true;
        in.titleHeight = 20;
        in.titleBaseline = 15;
        in.subtitleHeight = 17;
        in.subtitleBaseline = 13;
        in.minTileHeight = ListTileLayout::defaultTileHeight(false, true, true, density);
    }
    QVERIFY(!in.targetsFollowDensity);
    const ListTileLayout::Geometry geometry = ListTileLayout::compute(in);
    COMPARE_NEAR(geometry.titleY, titleY);
    COMPARE_NEAR(geometry.subtitleY, subtitleY);
    COMPARE_NEAR(geometry.tileHeight, tileHeight);
}

namespace {

// The lines of native text on macOS (decision 0030): bodyLarge 19 high with its baseline
// 15.55 below its top, bodyMedium 16 with 13.292; dense, at 13 and 12 pixels, 15 with 12.41
// and 14 with 11.54
ListTileLayout::Input nativeTwoLines(bool dense, qreal vertical, bool follow)
{
    const VisualDensity density(0.0, vertical);
    ListTileLayout::Input in;
    in.tileWidth = 320.0;
    in.visualDensity = density;
    in.dense = dense;
    in.hasSubtitle = true;
    in.titleHeight = dense ? 15.0 : 19.0;
    in.titleBaseline = dense ? 12.41 : 15.55;
    in.subtitleHeight = dense ? 14.0 : 16.0;
    in.subtitleBaseline = dense ? 11.54 : 13.292;
    in.minTileHeight = ListTileLayout::defaultTileHeight(false, true, dense, density);
    in.targetsFollowDensity = follow;
    return in;
}

// How far the middle between the two baselines lies below the middle of the tile
qreal baselinesBelowCenter(const ListTileLayout::Input &in,
                           const ListTileLayout::Geometry &geometry)
{
    return (geometry.titleY + in.titleBaseline + geometry.subtitleY + in.subtitleBaseline) / 2.0
            - geometry.tileHeight / 2.0;
}

} // namespace

void tst_ListTileLayout::twoLineTargetsFollowTheDensity_data()
{
    QTest::addColumn<bool>("dense");
    QTest::addColumn<qreal>("vertical");

    for (const bool dense : { false, true }) {
        for (int vertical = -4; vertical <= 3; ++vertical) {
            QTest::addRow("%s%d", dense ? "dense " : "", vertical)
                    << dense << qreal(vertical);
        }
    }
}

// With targetsFollowDensity the targets of a tile of two lines are 32 + v and 52 + 3v (dense
// 28 + v and 48 + 3v): the middle of the baselines keeps the place it has at the density 0, 6
// below the middle of the tile, where the source's targets leave it v lower
void tst_ListTileLayout::twoLineTargetsFollowTheDensity()
{
    QFETCH(bool, dense);
    QFETCH(qreal, vertical);

    const ListTileLayout::Input off = nativeTwoLines(dense, vertical, false);
    const ListTileLayout::Input on = nativeTwoLines(dense, vertical, true);
    const ListTileLayout::Geometry offGeometry = ListTileLayout::compute(off);
    const ListTileLayout::Geometry onGeometry = ListTileLayout::compute(on);

    // the tile keeps the height of its density, with room for both texts
    QCOMPARE(onGeometry.tileHeight, on.minTileHeight);
    QVERIFY(onGeometry.titleY >= on.minVerticalPadding);
    QVERIFY(onGeometry.subtitleY + on.subtitleHeight + on.minVerticalPadding
            <= onGeometry.tileHeight);
    // they do not overlap
    QVERIFY(onGeometry.titleY + on.titleHeight <= onGeometry.subtitleY + 1e-9);
    COMPARE_NEAR(baselinesBelowCenter(on, onGeometry), 6.0);

    if (vertical == 0) {
        // the same places as the source's at the density 0
        QCOMPARE(onGeometry.titleY, offGeometry.titleY);
        QCOMPARE(onGeometry.subtitleY, offGeometry.subtitleY);
        QCOMPARE(onGeometry.tileHeight, offGeometry.tileHeight);
    } else if (!(offGeometry.titleY == off.minVerticalPadding
                 && offGeometry.subtitleY == off.minVerticalPadding + off.titleHeight)) {
        // without the input the block lies v below where it lies at 0
        COMPARE_NEAR(baselinesBelowCenter(off, offGeometry), 6.0 - vertical);
    }
}

// A tile of one or three lines has the source's places with the input as well
void tst_ListTileLayout::otherTilesIgnoreTheTargetsInput()
{
    for (const int lines : { 1, 3 }) {
        for (const bool dense : { false, true }) {
            for (int vertical = -4; vertical <= 3; ++vertical) {
                const VisualDensity density(0.0, vertical);
                ListTileLayout::Input in = input(density, lines);
                in.dense = dense;
                in.minTileHeight = ListTileLayout::defaultTileHeight(in.isThreeLine,
                                                                     in.hasSubtitle, dense,
                                                                     density);
                const ListTileLayout::Geometry off = ListTileLayout::compute(in);
                in.targetsFollowDensity = true;
                const ListTileLayout::Geometry on = ListTileLayout::compute(in);
                const QByteArray row = QByteArray::number(lines) + " lines, "
                        + (dense ? "dense, " : "") + QByteArray::number(vertical);
                QVERIFY2(on.titleY == off.titleY, row.constData());
                QVERIFY2(on.subtitleY == off.subtitleY, row.constData());
                QVERIFY2(on.tileHeight == off.tileHeight, row.constData());
            }
        }
    }
}

// Texts that do not fit between the paddings are stacked between them with the input too
// (list_tile.dart:1631-1648): the places do not depend on the targets then
void tst_ListTileLayout::compactRuleWithTheTargetsInput()
{
    for (const qreal vertical : { -4.0, -2.0, 0.0, 2.0 }) {
        ListTileLayout::Input in = nativeTwoLines(false, vertical, true);
        in.subtitleHeight = 48; // three lines of 16
        const ListTileLayout::Geometry on = ListTileLayout::compute(in);
        in.targetsFollowDensity = false;
        const ListTileLayout::Geometry off = ListTileLayout::compute(in);
        QCOMPARE(on.titleY, 8.0);
        QCOMPARE(on.subtitleY, 8.0 + 19.0);
        QCOMPARE(on.tileHeight, 8.0 + 19.0 + 48.0 + 8.0);
        QCOMPARE(on.titleY, off.titleY);
        QCOMPARE(on.subtitleY, off.subtitleY);
        QCOMPARE(on.tileHeight, off.tileHeight);
    }
}

// The object QML binds to: the defaults of Material 3, and a new geometry with every
// input that changes
void tst_ListTileLayout::objectFollowsItsInputs()
{
    ListTileLayout layout;
    QCOMPARE(layout.property("horizontalTitleGap").toReal(), 16.0); // list_tile.dart:1035
    // generated/list_tile_defaults_m3.g.dart:14-15
    QCOMPARE(layout.property("minLeadingWidth").toReal(), 24.0);
    QCOMPARE(layout.property("minVerticalPadding").toReal(), 8.0);
    QCOMPARE(layout.defaultTileHeight(), 56.0);
    QCOMPARE(layout.tileHeight(), 56.0);

    QSignalSpy inputSpy(&layout, &ListTileLayout::inputChanged);
    QSignalSpy textWidthSpy(&layout, &ListTileLayout::textWidthChanged);
    QSignalSpy titleYSpy(&layout, &ListTileLayout::titleYChanged);
    QSignalSpy tileHeightSpy(&layout, &ListTileLayout::tileHeightChanged);
    QVERIFY(layout.setProperty("tileWidth", 320.0));
    QCOMPARE(layout.textWidth(), 320.0);
    QCOMPARE(textWidthSpy.size(), 1);
    // a result that stays as it is does not tell of a change: the title's height follows
    // the width of the text, and must not make that width be read again
    QVERIFY(layout.setProperty("titleHeight", 24.0));
    QCOMPARE(inputSpy.size(), 2);
    QCOMPARE(textWidthSpy.size(), 1);
    QCOMPARE(titleYSpy.size(), 1);
    QCOMPARE(tileHeightSpy.size(), 0);
    QCOMPARE(layout.titleY(), 16.0);

    // the same value again changes nothing
    QVERIFY(layout.setProperty("titleHeight", 24.0));
    QCOMPARE(inputSpy.size(), 2);
    QCOMPARE(titleYSpy.size(), 1);

    QVERIFY(layout.setProperty("visualDensity", QVariant::fromValue(VisualDensity::compact())));
    QCOMPARE(layout.defaultTileHeight(), 48.0);
    QVERIFY(layout.setProperty("minTileHeight", layout.defaultTileHeight()));
    QCOMPARE(layout.tileHeight(), 48.0);
    QCOMPARE(layout.titleY(), 12.0);

    QVERIFY(layout.setProperty("hasTrailing", true));
    QVERIFY(layout.setProperty("trailingWidth", 60.0));
    QVERIFY(layout.setProperty("trailingHeight", 40.0));
    QCOMPARE(layout.textWidth(), 248.0);
    QCOMPARE(layout.trailingX(), 260.0);
    QCOMPARE(layout.trailingY(), 4.0);
    QCOMPARE(layout.adjustedTrailingWidth(), 72.0);
    QCOMPARE(layout.titleStart(), 0.0);

    // targetsFollowDensity, off by default, moves the texts of two lines
    QCOMPARE(layout.property("targetsFollowDensity").toBool(), false);
    QVERIFY(layout.setProperty("hasSubtitle", true));
    QVERIFY(layout.setProperty("titleBaseline", 18.0));
    QVERIFY(layout.setProperty("subtitleHeight", 20.0));
    QVERIFY(layout.setProperty("subtitleBaseline", 15.0));
    QVERIFY(layout.setProperty("minTileHeight", 64.0));
    const qreal before = layout.subtitleY();
    QVERIFY(layout.setProperty("targetsFollowDensity", true));
    QCOMPARE(layout.subtitleY(), before - 2.0);
}

QTEST_APPLESS_MAIN(tst_ListTileLayout)

#include "tst_listtilelayout.moc"
