// SPDX-License-Identifier: BSD-3-Clause
#include "chip/chipmotion.h"

#include <QtTest/QTest>

using Material3::ChipMotion;

// The motion of a chip as numbers, against the source's rules (chip.dart:41, 44-49,
// 1014-1062, 1198-1238, 2089-2101, 2113-2125; flutter 3.47.9: animation/curves.dart:176-187,
// 365-394, 1867, animation/animations.dart:424-435, widgets/animated_switcher.dart:118,
// 317-333).
//
// The expected numbers of the curve were computed outside of this project's code, by the
// framework's rules: Cubic(0.4, 0.0, 0.2, 1.0) with its search to 0.001, inside an Interval
// where the source has one. Three of them are also in the measure files of the reference
// (tools/golden/reference/filter_chip/select.*.json), as the width the chip has gained.
class tst_ChipMotion : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void curve_data();
    void curve();
    void checkmark_data();
    void checkmark();
    void avatarDrawer_data();
    void avatarDrawer();
    void contentOpacity_data();
    void contentOpacity();
    void deleteIconFade_data();
    void deleteIconFade();
    void shownAtOnceWhenMade();
    void selecting();
    void deselecting();
    void avatarKeepsTheDrawerOpen();
    void deleteDrawer();
    void disabling();
};

static constexpr qreal computedTolerance = 1e-9;

#define COMPARE_COMPUTED(actual, expected)                                                    \
    QVERIFY2(qAbs((actual) - (expected)) < computedTolerance,                                 \
             qPrintable(QString::number((actual), 'g', 12)))

void tst_ChipMotion::constants()
{
    QCOMPARE(ChipMotion::selectDuration, 195.0); // chip.dart:44
    QCOMPARE(ChipMotion::checkmarkDuration, 150.0); // chip.dart:45
    QCOMPARE(ChipMotion::checkmarkReverseDuration, 50.0); // chip.dart:46
    QCOMPARE(ChipMotion::drawerDuration, 150.0); // chip.dart:47
    QCOMPARE(ChipMotion::reverseDrawerDuration, 100.0); // chip.dart:48
    QCOMPARE(ChipMotion::disableDuration, 75.0); // chip.dart:49
    QCOMPARE(ChipMotion::disabledAlpha, 0x61); // chip.dart:41
}

void tst_ChipMotion::curve_data()
{
    QTest::addColumn<qreal>("value");
    QTest::addColumn<qreal>("expected");
    QTest::newRow("0") << 0.0 << 0.0;
    QTest::newRow("0.1") << 0.1 << 0.025724158;
    QTest::newRow("0.25") << 0.25 << 0.236986041;
    // select.selecting-0060: 60 of the drawer's 150 ms, the chip 12.267 of the 20 wider
    QTest::newRow("0.4") << 0.4 << 0.613373891;
    QTest::newRow("0.5") << 0.5 << 0.775580481;
    // select.selecting-0120: 19.506 of the 20
    QTest::newRow("0.8") << 0.8 << 0.975280762;
    QTest::newRow("1") << 1.0 << 1.0;
}

// Curves.fastOutSlowIn, the curve of the delete drawer and of the enable fade
// (chip.dart:1053-1056, 1062)
void tst_ChipMotion::curve()
{
    QFETCH(qreal, value);
    QFETCH(qreal, expected);
    COMPARE_COMPUTED(ChipMotion::curveAt(value), expected);
}

void tst_ChipMotion::checkmark_data()
{
    QTest::addColumn<qreal>("value");
    QTest::addColumn<bool>("reverseCurve");
    QTest::addColumn<qreal>("expected");
    // Interval(1 - 150 / 195, 1): nothing in the first 45 of the 195 ms (chip.dart:1050)
    QTest::newRow("forward, 0") << 0.0 << false << 0.0;
    QTest::newRow("forward, 0.2") << 0.2 << false << 0.0;
    QTest::newRow("forward, 60 ms") << 60.0 / 195.0 << false << 0.025724158;
    QTest::newRow("forward, 120 ms") << 120.0 / 195.0 << false << 0.775580481;
    QTest::newRow("forward, 0.9") << 0.9 << false << 0.990102649;
    QTest::newRow("forward, 1") << 1.0 << false << 1.0;
    // Interval(1 - 50 / 195, 1): gone after the first 50 ms of the way back (chip.dart:1051)
    QTest::newRow("back, 1") << 1.0 << true << 1.0;
    QTest::newRow("back, 0.95") << 0.95 << true << 0.976753244;
    QTest::newRow("back, 30 ms") << 165.0 / 195.0 << true << 0.613373891;
    QTest::newRow("back, 0.8") << 0.8 << true << 0.169636369;
    QTest::newRow("back, 0.7") << 0.7 << true << 0.0;
    QTest::newRow("back, 0") << 0.0 << true << 0.0;
}

void tst_ChipMotion::checkmark()
{
    QFETCH(qreal, value);
    QFETCH(bool, reverseCurve);
    QFETCH(qreal, expected);
    COMPARE_COMPUTED(ChipMotion::checkmarkAt(value, reverseCurve), expected);
}

void tst_ChipMotion::avatarDrawer_data()
{
    QTest::addColumn<qreal>("value");
    QTest::addColumn<bool>("reverseCurve");
    QTest::addColumn<qreal>("expected");
    // the whole curve (chip.dart:1059)
    QTest::newRow("forward, 0.4") << 0.4 << false << 0.613373891;
    QTest::newRow("forward, 0.8") << 0.8 << false << 0.975280762;
    // Interval(1 - 100 / 195, 1) of the drawer's own 150 ms (chip.dart:1060)
    QTest::newRow("back, 1") << 1.0 << true << 1.0;
    QTest::newRow("back, 0.9") << 0.9 << true << 0.976753244;
    // select.deselecting-0030: 30 of the 150 ms, the chip still 17.667 of the 20 wider
    QTest::newRow("back, 0.8") << 0.8 << true << 0.883330181;
    QTest::newRow("back, 0.6") << 0.6 << true << 0.169636369;
    QTest::newRow("back, 0.4") << 0.4 << true << 0.0;
    QTest::newRow("back, 0") << 0.0 << true << 0.0;
}

void tst_ChipMotion::avatarDrawer()
{
    QFETCH(qreal, value);
    QFETCH(bool, reverseCurve);
    QFETCH(qreal, expected);
    COMPARE_COMPUTED(ChipMotion::avatarDrawerAt(value, reverseCurve), expected);
}

void tst_ChipMotion::contentOpacity_data()
{
    QTest::addColumn<qreal>("value");
    QTest::addColumn<qreal>("expected");
    // the alpha from 0x61 to 0xff along the curve (chip.dart:2089-2101)
    QTest::newRow("0") << 0.0 << 97.0 / 255.0;
    QTest::newRow("0.5") << 0.5 << 0.860947906;
    QTest::newRow("1") << 1.0 << 1.0;
}

void tst_ChipMotion::contentOpacity()
{
    QFETCH(qreal, value);
    QFETCH(qreal, expected);
    COMPARE_COMPUTED(ChipMotion::contentOpacityAt(value), expected);
}

void tst_ChipMotion::deleteIconFade_data()
{
    QTest::addColumn<qreal>("value");
    QTest::addColumn<bool>("reverseCurve");
    QTest::addColumn<qreal>("expected");
    // switchInCurve: Curves.fastOutSlowIn (chip.dart:1441)
    QTest::newRow("in, 0") << 0.0 << false << 0.0;
    QTest::newRow("in, 0.4") << 0.4 << false << 0.613373891;
    QTest::newRow("in, 0.8") << 0.8 << false << 0.975280762;
    QTest::newRow("in, 1") << 1.0 << false << 1.0;
    // switchOutCurve: Curves.linear (flutter: widgets/animated_switcher.dart:118)
    QTest::newRow("out, 1") << 1.0 << true << 1.0;
    QTest::newRow("out, 0.8") << 0.8 << true << 0.8;
    QTest::newRow("out, 0.4") << 0.4 << true << 0.4;
    QTest::newRow("out, 0") << 0.0 << true << 0.0;
}

// The AnimatedSwitcher around the delete icon (chip.dart:1439-1443): the icon fades in along
// the curve and out linearly
void tst_ChipMotion::deleteIconFade()
{
    QFETCH(qreal, value);
    QFETCH(bool, reverseCurve);
    QFETCH(qreal, expected);
    COMPARE_COMPUTED(ChipMotion::deleteIconFadeAt(value, reverseCurve), expected);
}

// initState (chip.dart:1014-1038): the controllers begin where the chip is
void tst_ChipMotion::shownAtOnceWhenMade()
{
    ChipMotion motion;
    motion.classBegin();
    motion.setSelected(true);
    motion.setDeletable(true);
    motion.setEnabled(false);
    motion.componentComplete();
    QVERIFY(motion.isCheckmarkDrawn());
    QCOMPARE(motion.checkmarkValue(), 1.0);
    QCOMPARE(motion.checkmarkProgress(), 1.0);
    QCOMPARE(motion.checkmarkFade(), 1.0);
    QCOMPARE(motion.avatarDrawer(), 1.0);
    QCOMPARE(motion.deleteDrawer(), 1.0);
    // and the icon in it is whole (flutter: widgets/animated_switcher.dart:331-333)
    QVERIFY(motion.isDeleteIconShown());
    QCOMPARE(motion.deleteIconOpacity(), 1.0);
    COMPARE_COMPUTED(motion.contentOpacity(), 97.0 / 255.0);

    ChipMotion plain;
    plain.classBegin();
    plain.componentComplete();
    QVERIFY(!plain.isCheckmarkDrawn());
    QCOMPARE(plain.checkmarkValue(), 0.0);
    QCOMPARE(plain.avatarDrawer(), 0.0);
    QCOMPARE(plain.deleteDrawer(), 0.0);
    QVERIFY(!plain.isDeleteIconShown());
    QCOMPARE(plain.contentOpacity(), 1.0);

    ChipMotion withAvatar;
    withAvatar.classBegin();
    withAvatar.setHasAvatar(true);
    withAvatar.componentComplete();
    QVERIFY(!withAvatar.isCheckmarkDrawn());
    QCOMPARE(withAvatar.avatarDrawer(), 1.0);
}

// A chip that is selected: its controllers begin their ways from 0 (chip.dart:1210-1228).
// The check mark is drawn from then on, as a path without a length at first
// (chip.dart:1789, 2126-2129).
void tst_ChipMotion::selecting()
{
    ChipMotion motion;
    motion.classBegin();
    motion.componentComplete();
    motion.setSelected(true);
    QVERIFY(motion.isCheckmarkDrawn());
    QCOMPARE(motion.checkmarkValue(), 0.0);
    QCOMPARE(motion.checkmarkProgress(), 0.0);
    QCOMPARE(motion.checkmarkFade(), 1.0);
    QCOMPARE(motion.avatarDrawer(), 0.0);
    QCOMPARE(motion.deleteDrawer(), 0.0);
}

// A chip that is deselected: the whole check mark, which fades (chip.dart:2113-2125)
void tst_ChipMotion::deselecting()
{
    ChipMotion motion;
    motion.classBegin();
    motion.setSelected(true);
    motion.componentComplete();
    motion.setSelected(false);
    QVERIFY(motion.isCheckmarkDrawn());
    QCOMPARE(motion.checkmarkValue(), 1.0);
    QCOMPARE(motion.checkmarkProgress(), 1.0);
    QCOMPARE(motion.checkmarkFade(), 1.0);
    QCOMPARE(motion.avatarDrawer(), 1.0);
}

// The drawer of the avatar is open while the chip has an avatar or is selected
// (chip.dart:1210-1217)
void tst_ChipMotion::avatarKeepsTheDrawerOpen()
{
    ChipMotion motion;
    motion.classBegin();
    motion.setSelected(true);
    motion.setHasAvatar(true);
    motion.componentComplete();
    QVERIFY(!motion.isMoving());
    motion.setSelected(false);
    // the selection runs back, the drawer stays
    QVERIFY(motion.isMoving());
    QCOMPARE(motion.avatarDrawer(), 1.0);
    motion.setSelected(true);
    motion.setHasAvatar(false);
    QCOMPARE(motion.avatarDrawer(), 1.0);
}

// The drawer of the delete icon opens and closes with deletable (chip.dart:1229-1237). The
// icon is painted while the drawer is not dismissed (chip.dart:1790, 2284-2286), and fades
// in from nothing
void tst_ChipMotion::deleteDrawer()
{
    ChipMotion motion;
    motion.classBegin();
    motion.componentComplete();
    QVERIFY(!motion.isMoving());
    QVERIFY(!motion.isDeleteIconShown());
    motion.setDeletable(true);
    QVERIFY(motion.isMoving());
    QCOMPARE(motion.deleteDrawer(), 0.0);
    QCOMPARE(motion.avatarDrawer(), 0.0);
    QVERIFY(motion.isDeleteIconShown());
    QCOMPARE(motion.deleteIconOpacity(), 0.0);

    // closing from the open drawer: still there, whole, in the moment of the change
    ChipMotion open;
    open.classBegin();
    open.setDeletable(true);
    open.componentComplete();
    QVERIFY(!open.isMoving());
    open.setDeletable(false);
    QVERIFY(open.isMoving());
    QVERIFY(open.isDeleteIconShown());
    QCOMPARE(open.deleteDrawer(), 1.0);
    QCOMPARE(open.deleteIconOpacity(), 1.0);
}

// The content fades to 0x61 of 0xff when the chip is disabled, from where it is
// (chip.dart:1200-1209)
void tst_ChipMotion::disabling()
{
    ChipMotion motion;
    motion.classBegin();
    motion.componentComplete();
    QCOMPARE(motion.contentOpacity(), 1.0);
    motion.setEnabled(false);
    QVERIFY(motion.isMoving());
    // the way begins at the far end: Colors.white only while completed (chip.dart:2090-2092)
    QCOMPARE(motion.contentOpacity(), 1.0);
}

QTEST_GUILESS_MAIN(tst_ChipMotion)

#include "tst_chipmotion.moc"
