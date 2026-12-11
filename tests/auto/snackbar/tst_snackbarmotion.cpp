// SPDX-License-Identifier: BSD-3-Clause
#include "snackbar/snackbarmotion.h"

#include <QtTest/QTest>

using Material3::SnackBarMotion;

// The snack bar's entrance and exit as numbers, against the source's rules
// (snack_bar.dart:29-37, 594-610, 871-896) and against what the reference measures of the
// original (tools/golden/reference/snack_bar/text.open-0100.macos.light.json and
// text.open-0175.macos.light.json, tools/golden/SCENES.md "snack_bar").
//
// The expected numbers of the curves were computed outside of this project's code, by the
// framework's rule for a Cubic (flutter 3.41.7: animation/curves.dart:396-427): bisection
// until x is closer to the time than 0.001.
class tst_SnackBarMotion : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void fixedHeight_data();
    void fixedHeight();
    void fixedAgainstTheReference();
    void fixedDoesNotFade();
    void floatingEntrance_data();
    void floatingEntrance();
    void floatingExit_data();
    void floatingExit();
    void floatingClosedWhileEntering();
    void edges();
};

void tst_SnackBarMotion::constants()
{
    QCOMPARE(SnackBarMotion::transitionDuration, 250); // snack_bar.dart:30
    QCOMPARE(SnackBarMotion::displayDuration, 4000); // snack_bar.dart:31
}

void tst_SnackBarMotion::fixedHeight_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("factor");

    QTest::newRow("0") << 0 << 0.0;
    QTest::newRow("25") << 25 << 0.025724158;
    QTest::newRow("50") << 50 << 0.134864450;
    QTest::newRow("100") << 100 << 0.613373891;
    QTest::newRow("125") << 125 << 0.775580481;
    QTest::newRow("175") << 175 << 0.938200181;
    QTest::newRow("225") << 225 << 0.994376162;
    QTest::newRow("250") << 250 << 1.0;
}

// Curves.fastOutSlowIn in both directions: the fixed bar's animation has no reverse curve
// (snack_bar.dart:32, 596)
void tst_SnackBarMotion::fixedHeight()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, factor);
    const qreal progress = milliseconds / 250.0;
    QVERIFY(qAbs(SnackBarMotion::heightFactor(progress, false, false) - factor) < 1e-8);
    QVERIFY(qAbs(SnackBarMotion::heightFactor(progress, false, true) - factor) < 1e-8);
}

// The reference: a bar of 48 with its bottom at 160 has its top at 130.558 after 100 ms
// and at 114.966 after 175 ms. The measure files have three decimals.
void tst_SnackBarMotion::fixedAgainstTheReference()
{
    const qreal at100 = 160.0 - 48.0 * SnackBarMotion::heightFactor(100 / 250.0, false, false);
    const qreal at175 = 160.0 - 48.0 * SnackBarMotion::heightFactor(175 / 250.0, false, false);
    QVERIFY2(qAbs(at100 - 130.558) < 0.0005, qPrintable(QString::number(at100, 'f', 6)));
    QVERIFY2(qAbs(at175 - 114.966) < 0.0005, qPrintable(QString::number(at175, 'f', 6)));
}

// snack_bar.dart:888-895: no FadeTransition around the fixed bar
void tst_SnackBarMotion::fixedDoesNotFade()
{
    for (qreal progress : { 0.0, 0.01, 0.4, 0.5, 0.6, 1.0 })
        QCOMPARE(SnackBarMotion::opacity(progress, false), 1.0);
}

void tst_SnackBarMotion::floatingEntrance_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("factor");
    QTest::addColumn<qreal>("opacity");

    // Curves.easeInOutQuart (snack_bar.dart:33, 607) and
    // Interval(0.4, 0.6, curve: Curves.easeInCirc) (snack_bar.dart:36, 598)
    QTest::newRow("0") << 0 << 0.0 << 0.0;
    QTest::newRow("50") << 50 << 0.030474031 << 0.0;
    QTest::newRow("100") << 100 << 0.216985106 << 0.0;
    QTest::newRow("110") << 110 << -1.0 << 0.024457108;
    QTest::newRow("125") << 125 << 0.593261719 << 0.118197910;
    QTest::newRow("140") << 140 << -1.0 << 0.356088459;
    QTest::newRow("150") << 150 << 0.839332700 << 1.0;
    QTest::newRow("175") << 175 << 0.930475885 << 1.0;
    QTest::newRow("250") << 250 << 1.0 << 1.0;
}

void tst_SnackBarMotion::floatingEntrance()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, factor);
    QFETCH(qreal, opacity);
    const qreal progress = milliseconds / 250.0;
    if (factor >= 0.0)
        QVERIFY(qAbs(SnackBarMotion::heightFactor(progress, true, false) - factor) < 1e-8);
    QVERIFY(qAbs(SnackBarMotion::opacity(progress, true) - opacity) < 1e-8);
}

void tst_SnackBarMotion::floatingExit_data()
{
    QTest::addColumn<int>("milliseconds"); // since the exit began
    QTest::addColumn<qreal>("factor");
    QTest::addColumn<qreal>("opacity");

    // The box keeps its height, Threshold(0.0) (snack_bar.dart:608; flutter 3.41.7:
    // animation/curves.dart:280-284), and the fade runs back (snack_bar.dart:598, 879):
    // the progress is 1 - ms / 250
    QTest::newRow("0") << 0 << 1.0 << 1.0;
    QTest::newRow("50") << 50 << 1.0 << 1.0;
    QTest::newRow("100") << 100 << 1.0 << 1.0;
    QTest::newRow("110") << 110 << 1.0 << 0.356088459;
    QTest::newRow("125") << 125 << 1.0 << 0.118197910;
    QTest::newRow("150") << 150 << 1.0 << 0.0;
    QTest::newRow("249") << 249 << 1.0 << 0.0;
    // every curve is 0 at 0 (flutter 3.41.7: animation/animations.dart:442)
    QTest::newRow("250") << 250 << 0.0 << 0.0;
}

void tst_SnackBarMotion::floatingExit()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, factor);
    QFETCH(qreal, opacity);
    const qreal progress = (250 - milliseconds) / 250.0;
    QCOMPARE(SnackBarMotion::heightFactor(progress, true, true), factor);
    QVERIFY(qAbs(SnackBarMotion::opacity(progress, true) - opacity) < 1e-8);
}

// A bar that is closed before it has fully entered stays on the curve of the entrance
// (flutter 3.41.7: animation/animations.dart:396-399, 419-425)
void tst_SnackBarMotion::floatingClosedWhileEntering()
{
    QVERIFY(qAbs(SnackBarMotion::heightFactor(0.5, true, false) - 0.593261719) < 1e-8);
    QCOMPARE(SnackBarMotion::heightFactor(0.5, true, true), 1.0);
}

void tst_SnackBarMotion::edges()
{
    for (bool floating : { false, true }) {
        for (bool reverse : { false, true }) {
            QCOMPARE(SnackBarMotion::heightFactor(-0.5, floating, reverse), 0.0);
            QCOMPARE(SnackBarMotion::heightFactor(0.0, floating, reverse), 0.0);
            QCOMPARE(SnackBarMotion::heightFactor(1.0, floating, reverse), 1.0);
            QCOMPARE(SnackBarMotion::heightFactor(1.5, floating, reverse), 1.0);
        }
    }
    QCOMPARE(SnackBarMotion::opacity(-0.5, true), 0.0);
    QCOMPARE(SnackBarMotion::opacity(1.5, true), 1.0);
}

QTEST_APPLESS_MAIN(tst_SnackBarMotion)

#include "tst_snackbarmotion.moc"
