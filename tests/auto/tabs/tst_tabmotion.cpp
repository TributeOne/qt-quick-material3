// SPDX-License-Identifier: BSD-3-Clause
#include "tabs/tabmotion.h"

#include <QtTest/QTest>
#include <QtCore/QtMath>

#include <cmath>

using Material3::TabMotion;
using Material3::TabPosition;
using Material3::TabSpan;

// What a TabBar computes from the fractional position, against numbers worked out by hand
// from tabs.dart (material_ui 1.14.0): while the index changes by itself and while somebody
// drags the value, as a swiped page view will.
class tst_TabMotion : public QObject
{
    Q_OBJECT

private slots:
    void value_data();
    void value();
    void labelIndicator();
    void linear_data();
    void linear();
    void elastic_data();
    void elastic();
    void elasticHasNoStretchAtRest_data();
    void elasticHasNoStretchAtRest();
    void shares_data();
    void shares();
    void placeOf_data();
    void placeOf();
    void placeAt_data();
    void placeAt();
};

Q_DECLARE_METATYPE(TabPosition)

static constexpr double tolerance = 1e-9;

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const double a = (actual);                                                            \
        const double e = (expected);                                                          \
        QVERIFY2(std::abs(a - e) < tolerance,                                                 \
                 qPrintable(QStringLiteral("%1, expected %2")                                \
                                    .arg(a, 0, 'g', 12)                                       \
                                    .arg(e, 0, 'g', 12)));                                    \
    } while (false)

// The index changes by itself; somebody drags the value
static TabPosition changing(double value, int index, int previous)
{
    return { value, index, previous, true };
}
static TabPosition dragged(double value, int index)
{
    return { value, index, index, false };
}

// The tabs of a bar of 4, of different widths, and the same mirrored in a bar of 400
static const QList<TabSpan> leftToRight { { 0, 40 }, { 100, 160 }, { 200, 280 }, { 300, 400 } };
static const QList<TabSpan> rightToLeft { { 360, 400 }, { 240, 300 }, { 120, 200 }, { 0, 100 } };

// The share of the way of the end in front and of the one behind (:692-699)
static double ahead(double share)
{
    return std::sin(share * M_PI / 2);
}
static double behind(double share)
{
    return 1 - std::cos(share * M_PI / 2);
}
static double between(double from, double to, double share)
{
    return from + (to - from) * share;
}

void tst_TabMotion::value_data()
{
    QTest::addColumn<double>("milliseconds");
    QTest::addColumn<double>("share");
    QTest::newRow("start") << 0.0 << 0.0;
    // Cubic(0.25, 0.1, 0.25, 1.0) as the framework evaluates it, within its error bound
    QTest::newRow("30 ms") << 30.0 << 0.0948;
    QTest::newRow("75 ms") << 75.0 << 0.4085;
    QTest::newRow("150 ms") << 150.0 << 0.8024;
    QTest::newRow("end") << 300.0 << 1.0;
    QTest::newRow("later") << 400.0 << 1.0;
}

void tst_TabMotion::value()
{
    QFETCH(double, milliseconds);
    QFETCH(double, share);
    const double there = TabMotion::valueAt(0, 1, milliseconds);
    QVERIFY2(std::abs(there - share) < 0.002, qPrintable(QString::number(there)));
    // from anywhere to anywhere
    COMPARE_NEAR(TabMotion::valueAt(2.25, 0, milliseconds), 2.25 * (1 - there));
}

void tst_TabMotion::labelIndicator()
{
    TabSpan rest = TabMotion::labelIndicator({ 20, 80 });
    QCOMPARE(rest.left, 20);
    QCOMPARE(rest.right, 80);
    // at least 24, around the same middle (:632-636)
    rest = TabMotion::labelIndicator({ 20, 30 });
    QCOMPARE(rest.left, 13);
    QCOMPARE(rest.right, 37);
}

static void spanColumns()
{
    QTest::addColumn<TabPosition>("at");
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<double>("left");
    QTest::addColumn<double>("right");
}

void tst_TabMotion::linear_data()
{
    spanColumns();
    QTest::newRow("at rest") << dragged(1, 1) << false << 100.0 << 160.0;
    QTest::newRow("to the next") << changing(0.25, 1, 0) << false << 25.0 << 70.0;
    QTest::newRow("to the one before") << changing(0.25, 0, 1) << false << 25.0 << 70.0;
    // a jump from 0 to 3 goes over the tabs between them, with their widths
    QTest::newRow("jump, first stretch") << changing(0.5, 3, 0) << false << 50.0 << 100.0;
    QTest::newRow("jump, on a tab between") << changing(2, 3, 0) << false << 200.0 << 280.0;
    QTest::newRow("jump, last stretch") << changing(2.5, 3, 0) << false << 250.0 << 340.0;
    QTest::newRow("jump back") << changing(2.5, 0, 3) << false << 250.0 << 340.0;
    QTest::newRow("dragged to the next") << dragged(1.25, 1) << false << 125.0 << 190.0;
    QTest::newRow("dragged back") << dragged(0.75, 1) << false << 75.0 << 130.0;
    // beyond the ends the source goes toward the neighbor (:684-688)
    QTest::newRow("dragged before the first") << dragged(-0.5, 0) << false << 50.0 << 100.0;
    QTest::newRow("mirrored") << changing(0.25, 1, 0) << true << 330.0 << 375.0;
}

void tst_TabMotion::linear()
{
    QFETCH(TabPosition, at);
    QFETCH(bool, mirrored);
    QFETCH(double, left);
    QFETCH(double, right);
    const TabSpan span = TabMotion::linearIndicator(mirrored ? rightToLeft : leftToRight, at);
    COMPARE_NEAR(span.left, left);
    COMPARE_NEAR(span.right, right);
}

void tst_TabMotion::elastic_data()
{
    spanColumns();
    // the right end goes ahead on the way to the right, the left one on the way back
    QTest::newRow("to the next") << changing(0.25, 1, 0) << false
                                 << between(0, 100, behind(0.25)) << between(40, 160, ahead(0.25));
    QTest::newRow("to the one before")
            << changing(0.25, 0, 1) << false << between(100, 0, ahead(0.75))
            << between(160, 40, behind(0.75));
    // a jump knows its two ends only, the share is that of the whole way
    QTest::newRow("jump") << changing(1.5, 3, 0) << false << between(0, 300, behind(0.5))
                          << between(40, 400, ahead(0.5));
    QTest::newRow("jump back") << changing(2.25, 0, 3) << false << between(300, 0, ahead(0.25))
                               << between(400, 40, behind(0.25));
    // chosen anew on the way from 0 to 2, at 1.25: the tab before is 2 now and the value
    // begins within the new way
    QTest::newRow("back on the way") << changing(1.25, 0, 2) << false
                                     << between(200, 0, ahead(0.375))
                                     << between(280, 40, behind(0.375));
    // chosen anew on the way from 0 to 3, at 0.5: the way from 3 to 2 is not begun yet
    QTest::newRow("beyond the way") << changing(0.5, 2, 3) << false << 300.0 << 400.0;
    QTest::newRow("dragged to the next") << dragged(1.25, 1) << false
                                         << between(100, 200, behind(0.25))
                                         << between(160, 280, ahead(0.25));
    QTest::newRow("dragged back") << dragged(0.75, 1) << false << between(100, 0, ahead(0.25))
                                  << between(160, 40, behind(0.25));
    QTest::newRow("mirrored, to the next")
            << changing(0.25, 1, 0) << true << between(360, 240, ahead(0.25))
            << between(400, 300, behind(0.25));
    QTest::newRow("mirrored, to the one before")
            << changing(0.25, 0, 1) << true << between(240, 360, behind(0.75))
            << between(300, 400, ahead(0.75));
    QTest::newRow("mirrored, dragged to the next")
            << dragged(1.25, 1) << true << between(240, 120, ahead(0.25))
            << between(300, 200, behind(0.25));
    QTest::newRow("mirrored, dragged back")
            << dragged(0.75, 1) << true << between(240, 360, behind(0.25))
            << between(300, 400, ahead(0.25));
}

void tst_TabMotion::elastic()
{
    QFETCH(TabPosition, at);
    QFETCH(bool, mirrored);
    QFETCH(double, left);
    QFETCH(double, right);
    const TabSpan span =
            TabMotion::elasticIndicator(mirrored ? rightToLeft : leftToRight, at, mirrored);
    COMPARE_NEAR(span.left, left);
    COMPARE_NEAR(span.right, right);
}

void tst_TabMotion::elasticHasNoStretchAtRest_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::newRow("left to right") << false;
    QTest::newRow("right to left") << true;
}

void tst_TabMotion::elasticHasNoStretchAtRest()
{
    QFETCH(bool, mirrored);
    const QList<TabSpan> &tabs = mirrored ? rightToLeft : leftToRight;
    for (int i = 0; i < tabs.size(); ++i) {
        const TabPosition arrived = changing(i, i, i == 0 ? 3 : 0);
        for (const TabPosition &at : { dragged(i, i), arrived }) {
            const TabSpan span = TabMotion::elasticIndicator(tabs, at, mirrored);
            COMPARE_NEAR(span.left, tabs.at(i).left);
            COMPARE_NEAR(span.right, tabs.at(i).right);
        }
    }
}

void tst_TabMotion::shares_data()
{
    QTest::addColumn<TabPosition>("at");
    QTest::addColumn<QList<double>>("shares");
    using Shares = QList<double>;
    QTest::newRow("at rest") << dragged(1, 1) << Shares { 0, 1, 0, 0 };
    QTest::newRow("to the next") << changing(0.25, 1, 0) << Shares { 0.75, 0.25, 0, 0 };
    // the tabs between stay as they are
    QTest::newRow("jump") << changing(1.5, 3, 0) << Shares { 0.5, 0, 0, 0.5 };
    QTest::newRow("jump back") << changing(0.75, 0, 3) << Shares { 0.75, 0, 0, 0.25 };
    QTest::newRow("back on the way") << changing(1.25, 0, 2) << Shares { 0.375, 0, 0.625, 0 };
    // beyond 0 and 1, for the color to cut off (:449, no clamp)
    QTest::newRow("beyond the way") << changing(0.5, 2, 3) << Shares { 0, 0, -0.5, 1.5 };
    QTest::newRow("dragged to the next") << dragged(1.25, 1) << Shares { 0, 0.75, 0.25, 0 };
    QTest::newRow("dragged back") << dragged(0.75, 1) << Shares { 0.25, 0.75, 0, 0 };
    QTest::newRow("dragged a whole tab") << dragged(2, 1) << Shares { 0, 0, 1, 0 };
}

void tst_TabMotion::shares()
{
    QFETCH(TabPosition, at);
    QFETCH(QList<double>, shares);
    for (int i = 0; i < shares.size(); ++i)
        COMPARE_NEAR(TabMotion::selectedShare(i, at), shares.at(i));
}

void tst_TabMotion::placeOf_data()
{
    QTest::addColumn<TabSpan>("tab");
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<double>("place");

    // A view of 300 over 1000 of tabs. The first tab begins at 0, 52 after the start of what
    // scrolls: contentX is -52 there, and at most 700. The source takes the tab's middle
    // within the row of tabs and leaves the 52 before it out (:1896-1907): unless an end
    // stops it, the tab rests 52 beyond the middle of the view.
    QTest::newRow("between") << TabSpan { 400, 500 } << false << 450.0 - 150 - 52;
    QTest::newRow("near the start") << TabSpan { 0, 100 } << false << -52.0;
    QTest::newRow("near the end") << TabSpan { 900, 1000 } << false << 700.0;
    // Mirrored the first tab ends at 0 and the tabs go on to -1000; contentX goes from
    // -1000 to 52 - 300 + 0
    QTest::newRow("mirrored, between") << TabSpan { -500, -400 } << true << -450.0 - 150 + 52;
    QTest::newRow("mirrored, near the start") << TabSpan { -100, 0 } << true << -248.0;
    QTest::newRow("mirrored, near the end") << TabSpan { -1000, -900 } << true << -1000.0;
}

void tst_TabMotion::placeOf()
{
    QFETCH(TabSpan, tab);
    QFETCH(bool, mirrored);
    QFETCH(double, place);
    COMPARE_NEAR(TabMotion::placeOf(tab, 300, mirrored ? -1000 : -52, mirrored ? -248 : 700,
                                    mirrored),
                 place);
}

void tst_TabMotion::placeAt_data()
{
    QTest::addColumn<TabPosition>("at");
    QTest::addColumn<double>("place");
    QTest::newRow("at rest") << dragged(1, 1) << 100.0;
    QTest::newRow("to the next") << dragged(1.25, 1) << 150.0;
    QTest::newRow("at the next") << dragged(2, 1) << 300.0;
    QTest::newRow("back") << dragged(0.5, 1) << 50.0;
    QTest::newRow("before the first") << dragged(-0.5, 0) << 0.0;
    QTest::newRow("behind the last") << dragged(2.5, 2) << 300.0;
}

void tst_TabMotion::placeAt()
{
    QFETCH(TabPosition, at);
    QFETCH(double, place);
    COMPARE_NEAR(TabMotion::placeAt({ 0, 100, 300 }, at), place);
}

QTEST_APPLESS_MAIN(tst_TabMotion)

#include "tst_tabmotion.moc"
