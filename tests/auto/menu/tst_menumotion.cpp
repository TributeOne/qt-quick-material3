// SPDX-License-Identifier: BSD-3-Clause
#include "menu/menumotion.h"

#include <QtTest/QTest>

using Material3::MenuMotion;

// The popup menu's animation and width as numbers, against the source's rules
// (popup_menu.dart) and against what the reference measures of the original
// (tools/golden/reference/popup_menu, tools/golden/SCENES.md "popup_menu").
class tst_MenuMotion : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void timeWhileOpening();
    void timeWhileClosing();
    void surfaceOfThreeEntries_data();
    void surfaceOfThreeEntries();
    void entriesOfThree_data();
    void entriesOfThree();
    void fourEntriesWithADivider();
    void closingFromOpen_data();
    void closingFromOpen();
    void edges();
    void width_data();
    void width();
};

void tst_MenuMotion::constants()
{
    QCOMPARE(MenuMotion::duration, 300); // popup_menu.dart:44
    QCOMPARE(MenuMotion::closeIntervalEnd, 2.0 / 3.0); // popup_menu.dart:45
    QCOMPARE(MenuMotion::widthStep, 56.0); // popup_menu.dart:49
    QCOMPARE(MenuMotion::minWidth, 112.0); // popup_menu.dart:48
    QCOMPARE(MenuMotion::maxWidth, 280.0); // popup_menu.dart:47
}

// Curves.linear (popup_menu.dart:998)
void tst_MenuMotion::timeWhileOpening()
{
    for (qreal progress : { 0.0, 0.1, 1.0 / 3.0, 0.5, 0.9, 1.0 })
        QCOMPARE(MenuMotion::time(progress, false), progress);
    QCOMPARE(MenuMotion::time(-0.5, false), 0.0);
    QCOMPARE(MenuMotion::time(1.5, false), 1.0);
}

// Interval(0, 2/3) on the progress that runs back (popup_menu.dart:999-1000; flutter:
// animation/curves.dart:176-187): 1 down to the progress 2/3, then three halves of it
void tst_MenuMotion::timeWhileClosing()
{
    QCOMPARE(MenuMotion::time(1.0, true), 1.0);
    QCOMPARE(MenuMotion::time(0.9, true), 1.0);
    QCOMPARE(MenuMotion::time(2.0 / 3.0, true), 1.0);
    QCOMPARE(MenuMotion::time(0.5, true), 0.75);
    QCOMPARE(MenuMotion::time(1.0 / 3.0, true), 0.5);
    QCOMPARE(MenuMotion::time(0.1, true), 0.15);
    QCOMPARE(MenuMotion::time(0.0, true), 0.0);
}

void tst_MenuMotion::surfaceOfThreeEntries_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("width");
    QTest::addColumn<qreal>("height");
    QTest::addColumn<qreal>("opacity");

    // The container of the scene popup_menu/menu at its time points, measured on the
    // original: tools/golden/reference/popup_menu/menu.open-0050.macos.light.json and its
    // siblings -0100, -0150, -0250 and menu.open (the same on ios and in dark); the
    // opacities from tools/golden/SCENES.md, "popup_menu". Settled it is 112 x 160.
    QTest::newRow("0") << 0 << 0.0 << 0.0 << 0.0;
    QTest::newRow("50") << 50 << 84.0 << 40.0 << 0.5;
    QTest::newRow("100") << 100 << 112.0 << 80.0 << 1.0;
    QTest::newRow("150") << 150 << 112.0 << 120.0 << 1.0;
    QTest::newRow("250") << 250 << 112.0 << 160.0 << 1.0;
    QTest::newRow("300") << 300 << 112.0 << 160.0 << 1.0;
}

void tst_MenuMotion::surfaceOfThreeEntries()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, width);
    QFETCH(qreal, height);
    QFETCH(qreal, opacity);

    const qreal time = MenuMotion::time(qreal(milliseconds) / MenuMotion::duration, false);
    QCOMPARE(112.0 * MenuMotion::widthFactor(time, 3), width);
    QCOMPARE(160.0 * MenuMotion::heightFactor(time, 3), height);
    QCOMPARE(MenuMotion::surfaceOpacity(time), opacity);
}

void tst_MenuMotion::entriesOfThree_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("entry0");
    QTest::addColumn<qreal>("entry1");
    QTest::addColumn<qreal>("entry2");

    // unit = 1 / 4.5: entry i fades over [(i + 1) / 4.5, (i + 2.5) / 4.5] of the time
    // (popup_menu.dart:719-725), that is 66.7 to 166.7 ms, 133.3 to 233.3 ms and 200 to
    // 300 ms
    QTest::newRow("50") << 50 << 0.0 << 0.0 << 0.0;
    QTest::newRow("100") << 100 << 1.0 / 3.0 << 0.0 << 0.0;
    QTest::newRow("150") << 150 << 5.0 / 6.0 << 1.0 / 6.0 << 0.0;
    QTest::newRow("250") << 250 << 1.0 << 1.0 << 0.5;
    QTest::newRow("300") << 300 << 1.0 << 1.0 << 1.0;
}

void tst_MenuMotion::entriesOfThree()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, entry0);
    QFETCH(qreal, entry1);
    QFETCH(qreal, entry2);

    const qreal time = qreal(milliseconds) / MenuMotion::duration;
    QCOMPARE(MenuMotion::entryOpacity(time, 0, 3), entry0);
    QCOMPARE(MenuMotion::entryOpacity(time, 1, 3), entry1);
    QCOMPARE(MenuMotion::entryOpacity(time, 2, 3), entry2);
}

// The scene popup_menu/divider: two items, a divider, an item. The divider is an entry
// like any other (popup_menu.dart:719-722), so unit = 1 / 5.5.
void tst_MenuMotion::fourEntriesWithADivider()
{
    const qreal unit = 1.0 / 5.5;
    QCOMPARE(MenuMotion::widthFactor(unit / 2.0, 4), 0.5);
    QCOMPARE(MenuMotion::widthFactor(unit, 4), 1.0);
    QCOMPARE(MenuMotion::heightFactor(2.0 * unit, 4), 0.5);
    QCOMPARE(MenuMotion::heightFactor(4.0 * unit, 4), 1.0);
    // the divider, entry 2, over [3 unit, 4.5 unit]
    QCOMPARE(MenuMotion::entryOpacity(3.0 * unit, 2, 4), 0.0);
    QCOMPARE(MenuMotion::entryOpacity(3.75 * unit, 2, 4), 0.5);
    QCOMPARE(MenuMotion::entryOpacity(4.5 * unit, 2, 4), 1.0);
    // the last entry over [4 unit, 5.5 unit] = [4 unit, 1]
    QCOMPARE(MenuMotion::entryOpacity(4.0 * unit, 3, 4), 0.0);
    QCOMPARE(MenuMotion::entryOpacity(1.0, 3, 4), 1.0);
}

void tst_MenuMotion::closingFromOpen_data()
{
    QTest::addColumn<int>("milliseconds"); // since the closing began
    QTest::addColumn<qreal>("width");
    QTest::addColumn<qreal>("height");
    QTest::addColumn<qreal>("opacity");
    QTest::addColumn<qreal>("entry2");

    // Three entries, 112 x 160. Nothing for 100 ms, then the opening backwards in 200 ms
    // (popup_menu.dart:999-1000): the moment m of the closing shows the opening at
    // 300 - (m - 100) * 1.5 ms.
    QTest::newRow("0") << 0 << 112.0 << 160.0 << 1.0 << 1.0;
    QTest::newRow("50") << 50 << 112.0 << 160.0 << 1.0 << 1.0;
    QTest::newRow("100") << 100 << 112.0 << 160.0 << 1.0 << 1.0;
    QTest::newRow("150, the opening at 225") << 150 << 112.0 << 160.0 << 1.0 << 0.25;
    QTest::newRow("200, the opening at 150") << 200 << 112.0 << 120.0 << 1.0 << 0.0;
    QTest::newRow("250, the opening at 75") << 250 << 112.0 << 60.0 << 0.75 << 0.0;
    QTest::newRow("280, the opening at 30") << 280 << 50.4 << 24.0 << 0.3 << 0.0;
    QTest::newRow("300") << 300 << 0.0 << 0.0 << 0.0 << 0.0;
}

void tst_MenuMotion::closingFromOpen()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, width);
    QFETCH(qreal, height);
    QFETCH(qreal, opacity);
    QFETCH(qreal, entry2);

    const qreal progress = 1.0 - qreal(milliseconds) / MenuMotion::duration;
    const qreal time = MenuMotion::time(progress, true);
    QCOMPARE(112.0 * MenuMotion::widthFactor(time, 3), width);
    QCOMPARE(160.0 * MenuMotion::heightFactor(time, 3), height);
    QCOMPARE(MenuMotion::surfaceOpacity(time), opacity);
    QCOMPARE(MenuMotion::entryOpacity(time, 2, 3), entry2);
}

void tst_MenuMotion::edges()
{
    // no entries: unit = 1 / 1.5, and the interval of the height is empty
    QCOMPARE(MenuMotion::widthFactor(1.0 / 3.0, 0), 0.5);
    QCOMPARE(MenuMotion::heightFactor(0.0, 0), 1.0);
    QCOMPARE(MenuMotion::heightFactor(0.5, 0), 1.0);
    // an index that is no entry of the menu: an entry outside a menu, a hidden one
    QCOMPARE(MenuMotion::entryOpacity(0.0, -1, 3), 1.0);
    QCOMPARE(MenuMotion::entryOpacity(0.0, 3, 3), 1.0);
    QCOMPARE(MenuMotion::entryOpacity(0.0, 0, 0), 1.0);
    // one entry: over [1 / 2.5, 1], the end cut off at 1 (popup_menu.dart:723)
    QCOMPARE(MenuMotion::entryOpacity(0.4, 0, 1), 0.0);
    QCOMPARE(MenuMotion::entryOpacity(0.7, 0, 1), 0.5);
    QCOMPARE(MenuMotion::entryOpacity(1.0, 0, 1), 1.0);
    // times outside 0..1
    QCOMPARE(MenuMotion::surfaceOpacity(-1.0), 0.0);
    QCOMPARE(MenuMotion::surfaceOpacity(2.0), 1.0);
    QCOMPARE(MenuMotion::widthFactor(2.0, 3), 1.0);
    QCOMPARE(MenuMotion::heightFactor(-1.0, 3), 0.0);
}

void tst_MenuMotion::width_data()
{
    QTest::addColumn<qreal>("entryWidth");
    QTest::addColumn<qreal>("width");

    QTest::newRow("nothing") << 0.0 << 112.0;
    // the entries of the reference scene: a label of 40.344 and 12 on each side
    QTest::newRow("64.344") << 64.344 << 112.0;
    QTest::newRow("112") << 112.0 << 112.0;
    QTest::newRow("112.01") << 112.01 << 168.0;
    QTest::newRow("168") << 168.0 << 168.0;
    QTest::newRow("200") << 200.0 << 224.0;
    QTest::newRow("225") << 225.0 << 280.0;
    QTest::newRow("280") << 280.0 << 280.0;
    QTest::newRow("281") << 281.0 << 280.0;
    QTest::newRow("1000") << 1000.0 << 280.0;
}

void tst_MenuMotion::width()
{
    QFETCH(qreal, entryWidth);
    QFETCH(qreal, width);
    QCOMPARE(MenuMotion::width(entryWidth), width);
}

QTEST_APPLESS_MAIN(tst_MenuMotion)

#include "tst_menumotion.moc"
