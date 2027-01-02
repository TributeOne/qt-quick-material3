// SPDX-License-Identifier: BSD-3-Clause
#include "chip/chiplayout.h"

#include <QtTest/QTest>

using Material3::ChipLayout;

// The layout of a chip as numbers, against the source's rules (chip.dart:38, 1370-1377,
// 1836-1882, 1886-1909, 1927-1968, 1971-2071, 2166-2171, 2377-2414;
// ink_decoration.dart:263-270, 321-324) and
// against the measure files of the reference (tools/golden/reference/filter_chip): the label
// "Albums" in Roboto is 48.561 wide and 20 high there.
//
// The numbers of the reference are a chip's parts less the place of its container.
class tst_ChipLayout : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void labelPadding_data();
    void labelPadding();
    void reference_data();
    void reference();
    void drawerOpens_data();
    void drawerOpens();
    void avatarWithoutCheckmark();
    void neitherAvatarNorCheckmark();
    void mirrored();
    void deleteDrawer();
    void deleteDrawerMirrored();
    void deleteReference_data();
    void deleteReference();
    void deleteButton();
    void deleteButtonMirrored();
    void deleteButtonOfNarrowChip_data();
    void deleteButtonOfNarrowChip();
    void deleteButtonScaledText_data();
    void deleteButtonScaledText();
    void deleteButtonPaddings();
    void deleteButtonOfGivenWidth();
    void scaledText();
    void paddings();
    void widthGiven();
    void widthGivenMirrored();
    void withoutLabel_data();
    void withoutLabel();
    void withoutLabelOrSlot();
    void withoutLabelGivenWidth();
    void withoutLabelDeletable();
    void object();
    void objectWithoutLabel();
};

// The measure files have three decimals, and a number here may be the difference of two
static constexpr qreal referenceTolerance = 0.0015;
static constexpr qreal labelWidth = 48.561;

static ChipLayout::Input label(qreal densityDy)
{
    ChipLayout::Input input;
    input.labelWidth = labelWidth;
    input.labelHeight = 20.0;
    input.densityDy = densityDy;
    return input;
}

#define COMPARE_NEAR(actual, expected)                                                        \
    QVERIFY2(qAbs((actual) - (expected)) < referenceTolerance,                                \
             qPrintable(QStringLiteral("%1, expected %2").arg(actual).arg(expected)))

void tst_ChipLayout::constants()
{
    QCOMPARE(ChipLayout::chipHeight, 32.0); // chip.dart:38
    QCOMPARE(ChipLayout::sideWidth, 1.0); // flutter: painting/borders.dart:71
    QCOMPARE(ChipLayout::checkmarkShare, 0.75); // chip.dart:2167
    QCOMPARE(ChipLayout::Input().leftPadding, 8.0); // filter_chip_defaults_m3.g.dart:100
    QCOMPARE(ChipLayout::Input().topPadding, 8.0);
    QCOMPARE(ChipLayout::Input().rightPadding, 8.0);
    QCOMPARE(ChipLayout::Input().bottomPadding, 8.0);
    QCOMPARE(ChipLayout::Input().labelPadding, 8.0); // filter_chip_defaults_m3.g.dart:115
}

void tst_ChipLayout::labelPadding_data()
{
    QTest::addColumn<qreal>("fontSizeRatio");
    QTest::addColumn<qreal>("expected");
    // lerp(8, 4, clamp(ratio - 1, 0, 1)) (filter_chip_defaults_m3.g.dart:111-119)
    QTest::newRow("0.5") << 0.5 << 8.0;
    QTest::newRow("1") << 1.0 << 8.0;
    QTest::newRow("1.25") << 1.25 << 7.0;
    QTest::newRow("1.5") << 1.5 << 6.0;
    QTest::newRow("2") << 2.0 << 4.0;
    QTest::newRow("3") << 3.0 << 4.0;
}

void tst_ChipLayout::labelPadding()
{
    QFETCH(qreal, fontSizeRatio);
    QFETCH(qreal, expected);
    QCOMPARE(ChipLayout::labelPaddingFor(fontSizeRatio), expected);
}

void tst_ChipLayout::reference_data()
{
    QTest::addColumn<qreal>("densityDy");
    QTest::addColumn<bool>("selected");
    QTest::addColumn<QSizeF>("size");
    QTest::addColumn<QPointF>("labelPosition");
    QTest::addColumn<QPointF>("checkPosition");
    // label.enabled.ios.light.json: container [38.72, 21, 82.561, 38], label [55.72, 30, ...]
    QTest::newRow("label, ios") << 0.0 << false << QSizeF(82.561, 38) << QPointF(17, 9)
                                << QPointF();
    // label.enabled.macos.light.json: container [38.72, 23, 82.561, 34], label at 30
    QTest::newRow("label, macos") << -8.0 << false << QSizeF(82.561, 34) << QPointF(17, 7)
                                  << QPointF();
    // selected.enabled.ios.light.json: container [28.72, 21, 102.561, 38], label
    // [65.72, 30, ...], checkmark [40.22, 32.5, 15, 15]
    QTest::newRow("selected, ios") << 0.0 << true << QSizeF(102.561, 38) << QPointF(37, 9)
                                   << QPointF(11.5, 11.5);
    // selected.enabled.macos.light.json: container [28.72, 23, 102.561, 34]
    QTest::newRow("selected, macos") << -8.0 << true << QSizeF(102.561, 34) << QPointF(37, 7)
                                     << QPointF(11.5, 9.5);
}

void tst_ChipLayout::reference()
{
    QFETCH(qreal, densityDy);
    QFETCH(bool, selected);
    QFETCH(QSizeF, size);
    QFETCH(QPointF, labelPosition);
    QFETCH(QPointF, checkPosition);

    ChipLayout::Input input = label(densityDy);
    input.avatarDrawer = selected ? 1.0 : 0.0;
    const ChipLayout::Geometry geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, size.width());
    QCOMPARE(geometry.height, size.height());
    // max(32 - 16, 20) (chip.dart:1931-1934)
    QCOMPARE(geometry.contentSize, 20.0);
    QCOMPARE(geometry.labelX, labelPosition.x());
    QCOMPARE(geometry.labelY, labelPosition.y());
    QCOMPARE(geometry.labelWidth, labelWidth);
    if (selected) {
        QCOMPARE(geometry.checkmarkX, checkPosition.x());
        QCOMPARE(geometry.checkmarkY, checkPosition.y());
        QCOMPARE(geometry.checkmarkSize, 15.0);
        // the slot of the avatar: a square of the content's height (chip.dart:1861-1862)
        QCOMPARE(geometry.avatarX, 9.0);
        QCOMPARE(geometry.avatarY, labelPosition.y());
        QCOMPARE(geometry.avatarWidth, 20.0);
    } else {
        QCOMPARE(geometry.avatarWidth, 0.0);
    }
    QCOMPARE(geometry.deleteWidth, 0.0);
}

void tst_ChipLayout::drawerOpens_data()
{
    QTest::addColumn<qreal>("drawer");
    QTest::addColumn<qreal>("width");
    QTest::addColumn<qreal>("labelX");
    QTest::addColumn<qreal>("checkX");
    // select.selecting-0060.ios.light.json: container [32.586, 21, 94.828, 38], label
    // [61.853, ...], checkmark [36.353, 32.5, 15, 15]; the drawer is (94.828 - 82.561) / 20
    QTest::newRow("selecting-0060") << 12.267 / 20 << 94.828 << 29.267 << 3.767;
    // select.selecting-0120.ios.light.json: [28.967, 21, 102.067, 38], [65.472, ...],
    // [39.972, ...]
    QTest::newRow("selecting-0120") << 19.506 / 20 << 102.067 << 36.505 << 11.005;
    // select.deselecting-0030.ios.light.json: [29.886, 21, 100.228, 38], [64.553, ...],
    // [39.053, ...]
    QTest::newRow("deselecting-0030") << 17.667 / 20 << 100.228 << 34.667 << 9.167;
}

// The slot of the avatar opens: the chip grows by its share, the label moves with it, and the
// slot's box, always whole, slides in from the start (chip.dart:1864-1868, 2030)
void tst_ChipLayout::drawerOpens()
{
    QFETCH(qreal, drawer);
    QFETCH(qreal, width);
    QFETCH(qreal, labelX);
    QFETCH(qreal, checkX);

    ChipLayout::Input input = label(0.0);
    input.avatarDrawer = drawer;
    const ChipLayout::Geometry geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, width);
    COMPARE_NEAR(geometry.labelX, labelX);
    COMPARE_NEAR(geometry.checkmarkX, checkX);
    QCOMPARE(geometry.checkmarkY, 11.5);
    COMPARE_NEAR(geometry.avatarX, checkX - 2.5);
    COMPARE_NEAR(geometry.avatarWidth, 20.0 * drawer);
    QCOMPARE(geometry.contentSize, 20.0);
}

// avatar.enabled.ios.light.json: container [28.72, 21, 102.561, 38], label [65.72, 30, ...],
// the avatar's icon of 18 at [38.72, 31], in the middle of the slot of 20 at (9, 9)
void tst_ChipLayout::avatarWithoutCheckmark()
{
    ChipLayout::Input input = label(0.0);
    input.hasAvatar = true;
    input.showCheckmark = false;
    input.avatarDrawer = 1.0;
    const ChipLayout::Geometry geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, 102.561);
    QCOMPARE(geometry.avatarX, 9.0);
    QCOMPARE(geometry.avatarY, 9.0);
    QCOMPARE(geometry.avatarWidth, 20.0);
    QCOMPARE(geometry.labelX, 37.0);
}

// Without an avatar and without the check mark the slot has no width, whatever the drawer
// says (chip.dart:1864-1866)
void tst_ChipLayout::neitherAvatarNorCheckmark()
{
    ChipLayout::Input input = label(0.0);
    input.showCheckmark = false;
    input.avatarDrawer = 1.0;
    const ChipLayout::Geometry geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, 82.561);
    QCOMPARE(geometry.avatarWidth, 0.0);
    QCOMPARE(geometry.labelX, 17.0);
}

// Right to left the slot is at the right end and slides in from there, the label's box ends
// where the slot begins (chip.dart:1981-1985, 1997-2004)
void tst_ChipLayout::mirrored()
{
    ChipLayout::Input input = label(0.0);
    input.mirrored = true;
    input.avatarDrawer = 1.0;
    ChipLayout::Geometry geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, 102.561);
    // 1 + 8 from the left, then the label's padding of 8
    QCOMPARE(geometry.labelX, 17.0);
    // the slot in the last 20 before the padding and the side
    COMPARE_NEAR(geometry.avatarX, 102.561 - 9.0 - 20.0);
    COMPARE_NEAR(geometry.checkmarkX, 102.561 - 9.0 - 20.0 + 2.5);
    QCOMPARE(geometry.avatarY, 9.0);

    // half open: the chip is 10 narrower, the slot's whole box begins 10 before the padding
    input.avatarDrawer = 0.5;
    geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, 92.561);
    QCOMPARE(geometry.labelX, 17.0);
    COMPARE_NEAR(geometry.avatarX, 92.561 - 9.0 - 10.0);
}

// The room of the delete icon after the label: a slot like the avatar's that slides in from
// the end (chip.dart:1875-1882, 2047-2049)
void tst_ChipLayout::deleteDrawer()
{
    ChipLayout::Input input = label(0.0);
    input.deleteDrawer = 1.0;
    ChipLayout::Geometry geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, 102.561);
    QCOMPARE(geometry.labelX, 17.0);
    QCOMPARE(geometry.deleteWidth, 20.0);
    // after the label with its paddings: 1 + 8 + 64.561
    COMPARE_NEAR(geometry.deleteX, 73.561);
    QCOMPARE(geometry.deleteY, 9.0);

    input.deleteDrawer = 0.25;
    input.avatarDrawer = 1.0;
    geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, 82.561 + 20.0 + 5.0);
    QCOMPARE(geometry.deleteWidth, 5.0);
    // the whole box ends 15 beyond the room it has
    COMPARE_NEAR(geometry.deleteX, 93.561 - 15.0);
}

void tst_ChipLayout::deleteDrawerMirrored()
{
    ChipLayout::Input input = label(0.0);
    input.mirrored = true;
    input.deleteDrawer = 0.25;
    const ChipLayout::Geometry geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, 87.561);
    // the box begins at the padding, the label after the 5 of its room (chip.dart:2012-2016)
    QCOMPARE(geometry.deleteX, 9.0);
    QCOMPARE(geometry.labelX, 9.0 + 5.0 + 8.0);
}

void tst_ChipLayout::deleteReference_data()
{
    QTest::addColumn<qreal>("densityDy");
    QTest::addColumn<QSizeF>("size");
    QTest::addColumn<QPointF>("iconPosition");
    // delete.enabled.ios.light.json: container [28.72, 21, 102.561, 38], label
    // [45.72, 30, ...], delete_icon [103.28, 31, 18, 18]
    QTest::newRow("ios") << 0.0 << QSizeF(102.561, 38) << QPointF(74.56, 10);
    // delete.enabled.macos.light.json: container [28.72, 23, 102.561, 34], delete_icon
    // [103.28, 31, 18, 18]
    QTest::newRow("macos") << -8.0 << QSizeF(102.561, 34) << QPointF(74.56, 8);
}

// The chip that can be deleted, as the reference measures it: 20 wider, the label where it
// was, and the delete icon of 18 (filter_chip.dart:261) in the middle of its slot of 20
void tst_ChipLayout::deleteReference()
{
    QFETCH(qreal, densityDy);
    QFETCH(QSizeF, size);
    QFETCH(QPointF, iconPosition);

    ChipLayout::Input input = label(densityDy);
    input.deleteDrawer = 1.0;
    const ChipLayout::Geometry geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, size.width());
    QCOMPARE(geometry.height, size.height());
    QCOMPARE(geometry.labelX, 17.0);
    QCOMPARE(geometry.deleteWidth, 20.0);
    COMPARE_NEAR(geometry.deleteX + (20.0 - 18.0) / 2.0, iconPosition.x());
    QCOMPARE(geometry.deleteY + (20.0 - 18.0) / 2.0, iconPosition.y());
}

// Where a tap is the delete button's (chip.dart:1886-1909, 2377-2414): in the last 28 of the
// width inside the padding, min(8 + 20, 24 + 10), and in the padding after them, up to the
// end of the render object, which lies 1 inside the container
void tst_ChipLayout::deleteButton()
{
    ChipLayout::Input input = label(0.0);
    input.deleteDrawer = 1.0;
    const ChipLayout::DeleteButton button = ChipLayout::deleteButtonFor(input, 102.561);
    QCOMPARE(button.width, 28.0 + 8.0);
    COMPARE_NEAR(button.x, 102.561 - 1.0 - 36.0);
    // the slot of 20 lies in it, 8 from both of its ends
    const ChipLayout::Geometry geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.deleteX - button.x, 8.0);

    // the same of a chip that cannot be deleted, where nothing is there to take the tap
    // (chip.dart:1898-1908)
    input.deleteDrawer = 0.0;
    const ChipLayout::DeleteButton none = ChipLayout::deleteButtonFor(input, 82.561);
    QCOMPARE(none.width, 36.0);
    COMPARE_NEAR(none.x, 82.561 - 37.0);
}

// Right to left it is the first 28 inside the padding and the padding before them
// (chip.dart:2412)
void tst_ChipLayout::deleteButtonMirrored()
{
    ChipLayout::Input input = label(0.0);
    input.mirrored = true;
    input.deleteDrawer = 1.0;
    const ChipLayout::DeleteButton button = ChipLayout::deleteButtonFor(input, 102.561);
    QCOMPARE(button.x, 1.0);
    QCOMPARE(button.width, 8.0 + 28.0);
    QCOMPARE(ChipLayout::compute(input).deleteX - button.x, 8.0);
}

void tst_ChipLayout::deleteButtonOfNarrowChip_data()
{
    QTest::addColumn<qreal>("containerWidth");
    QTest::addColumn<qreal>("share");
    // 0.499 of the width inside the padding where that is less than 28 (chip.dart:2403-2404)
    QTest::newRow("72.1") << 72.1 << 0.499 * 54.1;
    QTest::newRow("63") << 63.0 << 0.499 * 45.0;
    QTest::newRow("40") << 40.0 << 0.499 * 22.0;
    // at 56 of them and above it is the 28
    QTest::newRow("74.2") << 74.2 << 28.0;
}

// A small chip keeps the larger half for its own tap: its middle is never the delete
// button's (chip.dart:2401-2404)
void tst_ChipLayout::deleteButtonOfNarrowChip()
{
    QFETCH(qreal, containerWidth);
    QFETCH(qreal, share);

    ChipLayout::Input input = label(0.0);
    input.deleteDrawer = 1.0;
    ChipLayout::DeleteButton button = ChipLayout::deleteButtonFor(input, containerWidth);
    COMPARE_NEAR(button.width, share + 8.0);
    COMPARE_NEAR(button.x, containerWidth - 1.0 - 8.0 - share);
    QVERIFY(button.x > containerWidth / 2.0);

    input.mirrored = true;
    button = ChipLayout::deleteButtonFor(input, containerWidth);
    QCOMPARE(button.x, 1.0);
    COMPARE_NEAR(button.width, 8.0 + share);
    QVERIFY(button.x + button.width < containerWidth / 2.0);
}

void tst_ChipLayout::deleteButtonScaledText_data()
{
    QTest::addColumn<qreal>("fontSizeRatio");
    QTest::addColumn<qreal>("labelHeight");
    QTest::addColumn<qreal>("share");
    // min(labelPadding + slot, 24 + slot / 2) (chip.dart:2405-2408): the label's padding
    // and the slot of the line's height (filter_chip_defaults_m3.g.dart:111-119;
    // chip.dart:1875-1877)
    QTest::newRow("1.5") << 1.5 << 30.0 << 6.0 + 30.0;
    QTest::newRow("2") << 2.0 << 40.0 << 4.0 + 40.0;
    QTest::newRow("3") << 3.0 << 60.0 << 24.0 + 30.0;
}

void tst_ChipLayout::deleteButtonScaledText()
{
    QFETCH(qreal, fontSizeRatio);
    QFETCH(qreal, labelHeight);
    QFETCH(qreal, share);

    ChipLayout::Input input;
    input.labelWidth = 200.0;
    input.labelHeight = labelHeight;
    input.labelPadding = ChipLayout::labelPaddingFor(fontSizeRatio);
    input.deleteDrawer = 1.0;
    const qreal width = ChipLayout::compute(input).width;
    const ChipLayout::DeleteButton button = ChipLayout::deleteButtonFor(input, width);
    QCOMPARE(button.width, share + 8.0);
    QCOMPARE(button.x, width - 1.0 - 8.0 - share);
}

// Other paddings: the left one is taken off the tap's place and both off the width
// (chip.dart:2387-2389), and the one at the end belongs to the delete button
void tst_ChipLayout::deleteButtonPaddings()
{
    ChipLayout::Input input = label(0.0);
    input.leftPadding = 4.0;
    input.topPadding = 4.0;
    input.rightPadding = 12.0;
    input.bottomPadding = 2.0;
    input.deleteDrawer = 1.0;
    // the slot is 26 (chip.dart:1931-1934): min(8 + 26, 24 + 13)
    ChipLayout::DeleteButton button = ChipLayout::deleteButtonFor(input, 150.0);
    QCOMPARE(button.width, 34.0 + 12.0);
    QCOMPARE(button.x, 150.0 - 1.0 - 46.0);

    input.mirrored = true;
    button = ChipLayout::deleteButtonFor(input, 150.0);
    QCOMPARE(button.x, 1.0);
    QCOMPARE(button.width, 4.0 + 34.0);
}

// A chip that is given a width: the delete button is at the end of the container as it is,
// whatever the content wants (chip.dart:1894)
void tst_ChipLayout::deleteButtonOfGivenWidth()
{
    ChipLayout::Input input = label(0.0);
    input.deleteDrawer = 1.0;
    const ChipLayout::DeleteButton wide = ChipLayout::deleteButtonFor(input, 300.0);
    QCOMPARE(wide.width, 36.0);
    QCOMPARE(wide.x, 300.0 - 37.0);
    // no room at all
    const ChipLayout::DeleteButton none = ChipLayout::deleteButtonFor(input, 0.0);
    QCOMPARE(none.width, 0.0);
}

// A label of 40 high, labelLarge at the text scale 2: the content, the slot of the avatar and
// the check mark grow with the line (chip.dart:1931-1934, 1861-1862, 2167), the label's
// padding is 4 (filter_chip_defaults_m3.g.dart:111-119)
void tst_ChipLayout::scaledText()
{
    ChipLayout::Input input;
    input.labelWidth = 100.0;
    input.labelHeight = 40.0;
    input.labelPadding = ChipLayout::labelPaddingFor(2.0);
    input.avatarDrawer = 1.0;
    ChipLayout::Geometry geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.contentSize, 40.0);
    QCOMPARE(geometry.height, 58.0);
    QCOMPARE(geometry.width, 2.0 + 16.0 + 40.0 + 8.0 + 100.0);
    QCOMPARE(geometry.avatarWidth, 40.0);
    QCOMPARE(geometry.labelX, 9.0 + 40.0 + 4.0);
    QCOMPARE(geometry.labelY, 9.0);
    QCOMPARE(geometry.checkmarkSize, 30.0);
    QCOMPARE(geometry.checkmarkX, 14.0);
    QCOMPARE(geometry.checkmarkY, 14.0);

    // the compact density takes 4 off the height, and the line then reaches 2 into each
    // padding (chip.dart:1947-1956, 1987)
    input.densityDy = -8.0;
    geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.height, 54.0);
    QCOMPARE(geometry.labelY, 7.0);
}

// Other paddings: the content is at least 32 less the vertical ones (chip.dart:1931-1934)
void tst_ChipLayout::paddings()
{
    ChipLayout::Input input = label(0.0);
    input.leftPadding = 4.0;
    input.topPadding = 4.0;
    input.rightPadding = 12.0;
    input.bottomPadding = 2.0;
    input.avatarDrawer = 1.0;
    const ChipLayout::Geometry geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.contentSize, 26.0);
    QCOMPARE(geometry.height, 2.0 + 26.0 + 6.0);
    COMPARE_NEAR(geometry.width, 2.0 + 16.0 + 26.0 + 64.561);
    QCOMPARE(geometry.avatarX, 5.0);
    QCOMPARE(geometry.avatarY, 5.0);
    QCOMPARE(geometry.avatarWidth, 26.0);
    QCOMPARE(geometry.labelX, 5.0 + 26.0 + 8.0);
    // the line of 20 in the middle of the 26
    QCOMPARE(geometry.labelY, 8.0);
}

// A chip that has less room than it wants: the label gets what the paddings and the slots
// leave (chip.dart:1844-1854), the chip is as wide as the room
void tst_ChipLayout::widthGiven()
{
    ChipLayout::Input input = label(0.0);
    input.avatarDrawer = 1.0;
    input.maximumWidth = 80.0;
    ChipLayout::Geometry geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.width, 80.0);
    // 80 - 2 - 16 - 20 - 16
    QCOMPARE(geometry.labelWidth, 26.0);
    QCOMPARE(geometry.labelX, 37.0);

    // no room at all
    input.maximumWidth = 30.0;
    geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.width, 30.0);
    QCOMPARE(geometry.labelWidth, 0.0);

    // more room than it wants changes nothing
    input.maximumWidth = 400.0;
    geometry = ChipLayout::compute(input);
    COMPARE_NEAR(geometry.width, 102.561);
    QCOMPARE(geometry.labelWidth, labelWidth);
}

void tst_ChipLayout::widthGivenMirrored()
{
    ChipLayout::Input input = label(0.0);
    input.mirrored = true;
    input.avatarDrawer = 1.0;
    input.maximumWidth = 80.0;
    const ChipLayout::Geometry geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.width, 80.0);
    QCOMPARE(geometry.labelWidth, 26.0);
    QCOMPARE(geometry.labelX, 17.0);
    QCOMPARE(geometry.avatarX, 80.0 - 9.0 - 20.0);
}

// A chip without a label (a deviation, see chiplayout.h): a square as high as the container,
// with the slot's box in its middle, whatever the text scale, the density, the direction and
// the drawer. The height is the source's (chip.dart:1931-1934, 1947-1956); the width is not.
void tst_ChipLayout::withoutLabel_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<qreal>("fontSizeRatio");
    QTest::addColumn<qreal>("line");
    QTest::addColumn<qreal>("densityDy");
    // the lines of labelLarge at the text scales of tst_filterchip.qml
    const qreal scales[][2] = { { 1.0, 20.0 }, { 1.5, 30.0 }, { 2.0, 40.0 }, { 3.0, 60.0 } };
    for (const bool mirrored : { false, true }) {
        for (const auto &scale : scales) {
            for (const qreal densityDy : { 0.0, -8.0 }) {
                QTest::addRow("%s, %g, %g", mirrored ? "rtl" : "ltr", scale[0], densityDy)
                        << mirrored << scale[0] << scale[1] << densityDy;
            }
        }
    }
}

void tst_ChipLayout::withoutLabel()
{
    QFETCH(bool, mirrored);
    QFETCH(qreal, fontSizeRatio);
    QFETCH(qreal, line);
    QFETCH(qreal, densityDy);

    const qreal height = 2.0 + 16.0 + line + densityDy / 2.0;
    const qreal slotX = (height - line) / 2.0;
    const qreal slotY = 9.0 + densityDy / 4.0;
    struct Slot
    {
        const char *name;
        bool hasAvatar;
        bool showCheckmark;
        qreal drawer;
    };
    // an avatar; the check mark of a selected chip without one, whose slot opens; the check
    // mark over an avatar
    const Slot cases[] = { { "avatar", true, false, 1.0 },
                           { "check mark", false, true, 1.0 },
                           { "opening check mark", false, true, 0.25 },
                           { "check mark over avatar", true, true, 1.0 } };
    for (const Slot &slot : cases) {
        ChipLayout::Input input;
        input.hasLabel = false;
        input.labelHeight = line;
        input.labelPadding = ChipLayout::labelPaddingFor(fontSizeRatio);
        input.densityDy = densityDy;
        input.mirrored = mirrored;
        input.hasAvatar = slot.hasAvatar;
        input.showCheckmark = slot.showCheckmark;
        input.avatarDrawer = slot.drawer;
        const ChipLayout::Geometry geometry = ChipLayout::compute(input);
        QVERIFY2(geometry.height == height, slot.name);
        QVERIFY2(geometry.width == height,
                 qPrintable(QStringLiteral("%1: width %2, expected %3")
                                    .arg(slot.name)
                                    .arg(geometry.width)
                                    .arg(height)));
        QVERIFY2(geometry.contentSize == line, slot.name);
        QVERIFY2(geometry.labelWidth == 0.0, slot.name);
        QVERIFY2(geometry.avatarX == slotX,
                 qPrintable(QStringLiteral("%1: avatarX %2, expected %3")
                                    .arg(slot.name)
                                    .arg(geometry.avatarX)
                                    .arg(slotX)));
        QVERIFY2(geometry.avatarY == slotY, slot.name);
        QVERIFY2(geometry.checkmarkX == slotX + line / 8.0, slot.name);
        QVERIFY2(geometry.checkmarkY == slotY + line / 8.0, slot.name);
        QVERIFY2(geometry.checkmarkSize == line * 0.75, slot.name);
    }
}

// Without an avatar and without a check mark the square stays, with nothing in it
void tst_ChipLayout::withoutLabelOrSlot()
{
    ChipLayout::Input input;
    input.hasLabel = false;
    input.labelHeight = 20.0;
    input.avatarDrawer = 0.0;
    ChipLayout::Geometry geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.width, 38.0);
    QCOMPARE(geometry.height, 38.0);
    QCOMPARE(geometry.avatarWidth, 0.0);

    input.showCheckmark = false;
    input.avatarDrawer = 1.0;
    geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.width, 38.0);
    QCOMPARE(geometry.avatarWidth, 0.0);
}

// Less room than the square: the container has the room, and the slot stays in its middle,
// left to right and right to left; more room changes nothing
void tst_ChipLayout::withoutLabelGivenWidth()
{
    ChipLayout::Input input;
    input.hasLabel = false;
    input.labelHeight = 20.0;
    input.hasAvatar = true;
    input.avatarDrawer = 1.0;
    input.maximumWidth = 32.0;
    for (const bool mirrored : { false, true }) {
        input.mirrored = mirrored;
        const ChipLayout::Geometry geometry = ChipLayout::compute(input);
        QCOMPARE(geometry.width, 32.0);
        QCOMPARE(geometry.height, 38.0);
        QCOMPARE(geometry.avatarX, 6.0);
        QCOMPARE(geometry.avatarY, 9.0);
    }
    input.maximumWidth = 400.0;
    QCOMPARE(ChipLayout::compute(input).width, 38.0);
}

// A chip without a label whose delete icon shows is no square: the source's layout without
// the label's box, the slot of the avatar and the delete icon's side by side between the
// paddings (chip.dart:1993-2059)
void tst_ChipLayout::withoutLabelDeletable()
{
    ChipLayout::Input input;
    input.hasLabel = false;
    input.labelHeight = 20.0;
    input.hasAvatar = true;
    input.avatarDrawer = 1.0;
    input.deleteDrawer = 1.0;
    ChipLayout::Geometry geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.width, 2.0 + 16.0 + 20.0 + 20.0);
    QCOMPARE(geometry.labelWidth, 0.0);
    QCOMPARE(geometry.avatarX, 9.0);
    QCOMPARE(geometry.deleteX, 29.0);
    QCOMPARE(geometry.deleteY, 9.0);

    input.mirrored = true;
    geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.width, 58.0);
    QCOMPARE(geometry.avatarX, 29.0);
    QCOMPARE(geometry.deleteX, 9.0);

    // the delete icon alone, half open: it slides in from the end
    input.mirrored = false;
    input.hasAvatar = false;
    input.showCheckmark = false;
    input.deleteDrawer = 0.5;
    geometry = ChipLayout::compute(input);
    QCOMPARE(geometry.width, 2.0 + 16.0 + 10.0);
    QCOMPARE(geometry.deleteX, 9.0 - 10.0);
}

// The object QML binds to gives what compute() gives, and the width the chip wants whatever
// room it has
void tst_ChipLayout::object()
{
    ChipLayout layout;
    QVERIFY(layout.setProperty("labelWidth", labelWidth));
    QVERIFY(layout.setProperty("labelHeight", 20.0));
    QVERIFY(layout.setProperty("avatarDrawer", 1.0));
    COMPARE_NEAR(layout.property("implicitWidth").toReal(), 102.561);
    QCOMPARE(layout.property("implicitHeight").toReal(), 38.0);
    QCOMPARE(layout.property("contentSize").toReal(), 20.0);
    QCOMPARE(layout.property("labelX").toReal(), 37.0);
    QCOMPARE(layout.property("labelY").toReal(), 9.0);
    QCOMPARE(layout.property("labelRoom").toReal(), labelWidth);
    QCOMPARE(layout.property("avatarX").toReal(), 9.0);
    QCOMPARE(layout.property("avatarY").toReal(), 9.0);
    QCOMPARE(layout.property("checkmarkX").toReal(), 11.5);
    QCOMPARE(layout.property("checkmarkY").toReal(), 11.5);
    QCOMPARE(layout.property("checkmarkSize").toReal(), 15.0);

    QVERIFY(layout.setProperty("densityDy", -8.0));
    QCOMPARE(layout.property("implicitHeight").toReal(), 34.0);
    QCOMPARE(layout.property("labelY").toReal(), 7.0);

    QVERIFY(layout.setProperty("availableWidth", 80.0));
    COMPARE_NEAR(layout.property("implicitWidth").toReal(), 102.561);
    QCOMPARE(layout.property("labelRoom").toReal(), 26.0);

    QVERIFY(layout.setProperty("deleteDrawer", 1.0));
    COMPARE_NEAR(layout.property("implicitWidth").toReal(), 122.561);
    QCOMPARE(layout.property("deleteY").toReal(), 7.0);
    QCOMPARE(layout.property("labelRoom").toReal(), 6.0);

    // the label's padding of 6 at one and a half times the font size
    QVERIFY(layout.setProperty("fontSizeRatio", 1.5));
    COMPARE_NEAR(layout.property("implicitWidth").toReal(), 118.561);
    QCOMPARE(layout.property("labelX").toReal(), 35.0);
    QCOMPARE(layout.property("labelRoom").toReal(), 10.0);

    // the delete button in the container as wide as it is: the 80 it has, min(6 + 20, 34)
    // and the padding before the side
    QCOMPARE(layout.property("deleteButtonWidth").toReal(), 34.0);
    QCOMPARE(layout.property("deleteButtonX").toReal(), 80.0 - 35.0);
    QVERIFY(layout.setProperty("mirrored", true));
    QCOMPARE(layout.property("deleteButtonX").toReal(), 1.0);
}

// The object without a label: the square, as compute() gives it
void tst_ChipLayout::objectWithoutLabel()
{
    ChipLayout layout;
    QVERIFY(layout.setProperty("labelHeight", 20.0));
    QVERIFY(layout.setProperty("hasAvatar", true));
    QVERIFY(layout.setProperty("avatarDrawer", 1.0));
    QVERIFY(layout.setProperty("densityDy", -8.0));
    QVERIFY(layout.setProperty("hasLabel", false));
    QCOMPARE(layout.property("implicitWidth").toReal(), 34.0);
    QCOMPARE(layout.property("implicitHeight").toReal(), 34.0);
    QCOMPARE(layout.property("avatarX").toReal(), 7.0);
    QCOMPARE(layout.property("avatarY").toReal(), 7.0);
    QCOMPARE(layout.property("labelRoom").toReal(), 0.0);

    QVERIFY(layout.setProperty("hasLabel", true));
    QCOMPARE(layout.property("implicitWidth").toReal(), 2.0 + 16.0 + 20.0 + 16.0);
    QCOMPARE(layout.property("avatarX").toReal(), 9.0);
}

QTEST_APPLESS_MAIN(tst_ChipLayout)

#include "tst_chiplayout.moc"
