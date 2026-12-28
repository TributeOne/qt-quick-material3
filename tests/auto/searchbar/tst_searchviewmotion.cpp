// SPDX-License-Identifier: BSD-3-Clause
#include "motion/curves.h"
#include "searchbar/searchviewmotion.h"

#include <QtTest/QTest>
#include <QtCore/QtNumeric>

using Material3::Curves;
using Material3::SearchViewMotion;

// The numbers of a search view on its way and its rectangle (searchbar/searchviewmotion.h):
// the intervals and durations of search_anchor.dart:41-51, 907-924, 1106-1122 and the place of
// search_anchor.dart:841-893. What the view looks like with them: tools/compare,
// search_anchor/*.
class tst_SearchViewMotion : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void curve();
    void fades_data();
    void fades();
    void ends();
    void place_data();
    void place();
    void between();
};

void tst_SearchViewMotion::constants()
{
    QCOMPARE(SearchViewMotion::openDuration, 600);
    QCOMPARE(SearchViewMotion::anchorFadeDuration, 150);
    QCOMPARE(SearchViewMotion::disabledOpacity, 0.38);
}

void tst_SearchViewMotion::curve()
{
    for (const double t : { 0.1, 0.25, 0.5, 0.9 }) {
        QCOMPARE(SearchViewMotion::curved(t, false), Curves::easeInOutCubicEmphasized.transform(t));
        // the way back is the same curve turned round
        QCOMPARE(SearchViewMotion::curved(t, true),
                 1.0 - Curves::easeInOutCubicEmphasized.transform(1.0 - t));
    }
}

void tst_SearchViewMotion::fades_data()
{
    QTest::addColumn<double>("t");
    QTest::addColumn<bool>("backwards");
    QTest::addColumn<double>("view");
    QTest::addColumn<double>("icons");
    QTest::addColumn<double>("divider");
    QTest::addColumn<double>("list");
    // the view in the first half, the icons from 1/6 to 2/6, the divider to 1/6, the list from
    // 133/600 to 233/600
    QTest::newRow("0.05") << 0.05 << false << 0.1 << 0.0 << 0.3 << 0.0;
    QTest::newRow("0.25") << 0.25 << false << 0.5 << 0.5 << 1.0 << 17.0 / 100.0;
    QTest::newRow("0.3") << 0.3 << false << 0.6 << 0.8 << 1.0 << 47.0 / 100.0;
    QTest::newRow("0.6") << 0.6 << false << 1.0 << 1.0 << 1.0 << 1.0;
    // back: 1 - the interval of 1 - t, and the divider goes with the view's
    QTest::newRow("0.4, back") << 0.4 << true << 0.0 << 0.0 << 0.0 << 0.0;
    QTest::newRow("0.7, back") << 0.7 << true << 0.4 << 0.2 << 0.4 << 1.0 - 47.0 / 100.0;
    QTest::newRow("0.75, back") << 0.75 << true << 0.5 << 0.5 << 0.5 << 1.0 - 17.0 / 100.0;
    QTest::newRow("0.95, back") << 0.95 << true << 0.9 << 1.0 << 0.9 << 1.0;
}

void tst_SearchViewMotion::fades()
{
    QFETCH(double, t);
    QFETCH(bool, backwards);
    QTEST(SearchViewMotion::viewOpacity(t, backwards), "view");
    QTEST(SearchViewMotion::iconsOpacity(t, backwards), "icons");
    QTEST(SearchViewMotion::dividerOpacity(t, backwards), "divider");
    QTEST(SearchViewMotion::listOpacity(t, backwards), "list");
}

// At its ends a curved animation is its parent's value, whichever curve is in use
void tst_SearchViewMotion::ends()
{
    for (const bool backwards : { false, true }) {
        for (const double end : { 0.0, 1.0 }) {
            QCOMPARE(SearchViewMotion::curved(end, backwards), end);
            QCOMPARE(SearchViewMotion::viewOpacity(end, backwards), end);
            QCOMPARE(SearchViewMotion::iconsOpacity(end, backwards), end);
            QCOMPARE(SearchViewMotion::dividerOpacity(end, backwards), end);
            QCOMPARE(SearchViewMotion::listOpacity(end, backwards), end);
        }
    }
}

void tst_SearchViewMotion::place_data()
{
    QTest::addColumn<QRectF>("anchor");
    QTest::addColumn<QSizeF>("window");
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<QRectF>("expected");
    const QSizeF window(900, 600);
    QTest::newRow("over the anchor") << QRectF(20, 30, 500, 56) << window << false
                                     << QRectF(20, 30, 500, 400);
    QTest::newRow("at least 360") << QRectF(20, 30, 48, 48) << window << false
                                  << QRectF(20, 30, 360, 400);
    QTest::newRow("at least 240") << QRectF(20, 10, 500, 56) << QSizeF(900, 300) << false
                                  << QRectF(20, 10, 500, 240);
    QTest::newRow("end of the window") << QRectF(840, 30, 48, 48) << window << false
                                       << QRectF(540, 30, 360, 400);
    QTest::newRow("bottom of the window") << QRectF(20, 500, 500, 56) << window << false
                                          << QRectF(20, 200, 500, 400);
    QTest::newRow("narrow window") << QRectF(20, 30, 48, 48) << QSizeF(300, 600) << false
                                   << QRectF(0, 30, 360, 400);
    QTest::newRow("low window") << QRectF(20, 30, 500, 56) << QSizeF(900, 200) << false
                                << QRectF(20, 0, 500, 240);
    // mirrored it hangs at the anchor's right edge
    QTest::newRow("mirrored") << QRectF(840, 30, 48, 48) << window << true
                              << QRectF(528, 30, 360, 400);
    QTest::newRow("mirrored, end of the window") << QRectF(20, 30, 48, 48) << window << true
                                                 << QRectF(0, 30, 360, 400);
}

void tst_SearchViewMotion::place()
{
    QFETCH(QRectF, anchor);
    QFETCH(QSizeF, window);
    QFETCH(bool, mirrored);
    QTEST(SearchViewMotion::dockedRect(anchor, window, QSizeF(360, 240),
                                       QSizeF(qInf(), qInf()), 2.0 / 3.0, mirrored),
          "expected");
}

void tst_SearchViewMotion::between()
{
    const QRectF from(10, 20, 100, 50);
    const QRectF to(30, 0, 300, 400);
    QCOMPARE(SearchViewMotion::between(from, to, 0.0), from);
    QCOMPARE(SearchViewMotion::between(from, to, 1.0), to);
    QCOMPARE(SearchViewMotion::between(from, to, 0.5), QRectF(20, 10, 200, 225));
}

QTEST_APPLESS_MAIN(tst_SearchViewMotion)
#include "tst_searchviewmotion.moc"
