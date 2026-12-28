// SPDX-License-Identifier: BSD-3-Clause
#include "navigationbar/navigationmotion.h"

#include <QtTest/QTest>

using Material3::NavigationMotion;

// The motion of a destination of the NavigationBar as numbers, against the source's rules
// (navigation_bar.dart:31-32, 329, 863-870, 894, 995-1007, 1280-1301; flutter 3.47.9:
// animation/curves.dart:93-95, 453-528, 1239-1250, 1781-1787).
//
// The expected numbers of the curve were computed outside of this project's code, by the
// framework's rules (motion/tst_curves.cpp, which tests the curve itself).
class tst_NavigationMotion : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void indicatorScale_data();
    void indicatorScale();
    void layoutValue_data();
    void layoutValue();
    void shownAtOnceWhenMade();
    void dismissedAndCompleted();
    void railConstants();
    void railLayoutValue_data();
    void railLayoutValue();
    void railLabelValue_data();
    void railLabelValue();
    void placeOfTheDestination();
    void settled();
};

static constexpr qreal computedTolerance = 1e-9;

void tst_NavigationMotion::constants()
{
    QCOMPARE(NavigationMotion::selectionDuration, 500.0); // navigation_bar.dart:329
    QCOMPARE(NavigationMotion::fadeDuration, 100.0); // navigation_bar.dart:894
    QCOMPARE(NavigationMotion::indicatorWidth, 64.0); // navigation_bar.dart:32
    QCOMPARE(NavigationMotion::indicatorHeight, 32.0); // navigation_bar.dart:31
}

void tst_NavigationMotion::indicatorScale_data()
{
    QTest::addColumn<qreal>("value");
    QTest::addColumn<qreal>("expected");
    // Tween(0.4, 1.0) of the curve (navigation_bar.dart:866-870)
    QTest::newRow("0") << 0.0 << 0.4;
    QTest::newRow("0.1") << 0.1 << 0.456230292;
    QTest::newRow("0.2") << 0.2 << 0.780584951;
    QTest::newRow("0.5") << 0.5 << 0.970502396;
    QTest::newRow("1") << 1.0 << 1.0;
}

void tst_NavigationMotion::indicatorScale()
{
    QFETCH(qreal, value);
    QFETCH(qreal, expected);
    const double scale = NavigationMotion::indicatorScaleAt(value);
    QVERIFY2(qAbs(scale - expected) < computedTolerance,
             qPrintable(QString::number(scale, 'g', 12)));
}

void tst_NavigationMotion::layoutValue_data()
{
    QTest::addColumn<int>("behavior");
    QTest::addColumn<qreal>("value");
    QTest::addColumn<bool>("reverseCurve");
    QTest::addColumn<qreal>("expected");
    // kAlwaysCompleteAnimation and kAlwaysDismissedAnimation (navigation_bar.dart:996-999)
    for (const qreal value : { 0.0, 0.3, 1.0 }) {
        QTest::addRow("always show, %g", value)
                << int(NavigationMotion::AlwaysShow) << value << false << 1.0;
        QTest::addRow("always hide, %g", value)
                << int(NavigationMotion::AlwaysHide) << value << true << 0.0;
    }
    // the curve and its flipped form (navigation_bar.dart:1000-1006)
    QTest::newRow("only selected, 0.2") << int(NavigationMotion::OnlyShowSelected) << 0.2 << false
                                        << 0.634308252;
    QTest::newRow("only selected, 0.7") << int(NavigationMotion::OnlyShowSelected) << 0.7 << false
                                        << 0.986923531;
    QTest::newRow("only selected, back, 0.2")
            << int(NavigationMotion::OnlyShowSelected) << 0.2 << true << 0.005205721;
    QTest::newRow("only selected, back, 0.7")
            << int(NavigationMotion::OnlyShowSelected) << 0.7 << true << 0.158968359;
    QTest::newRow("only selected, back, 1")
            << int(NavigationMotion::OnlyShowSelected) << 1.0 << true << 1.0;
}

void tst_NavigationMotion::layoutValue()
{
    QFETCH(int, behavior);
    QFETCH(qreal, value);
    QFETCH(bool, reverseCurve);
    QFETCH(qreal, expected);
    const double shown = NavigationMotion::layoutValueAt(behavior, value, reverseCurve);
    QVERIFY2(qAbs(shown - expected) < computedTolerance,
             qPrintable(QString::number(shown, 'g', 12)));
}

// initState (navigation_bar.dart:1280-1286): what is set while the destination is made, and
// until the events of the moment in which it is done are handled, is shown at once
void tst_NavigationMotion::shownAtOnceWhenMade()
{
    NavigationMotion motion;
    motion.classBegin();
    motion.setSelected(true);
    motion.componentComplete();
    QCOMPARE(motion.value(), 1.0);
    QVERIFY(motion.isForwardOrCompleted());
    QVERIFY(motion.isIndicatorShown());
    QCOMPARE(motion.indicatorScale(), 1.0);
    // the bar chooses when it is complete itself, after its destinations, and that may be
    // turns of the event loop later when they are made over several frames
    QCoreApplication::processEvents();
    motion.setSelected(false);
    QCOMPARE(motion.value(), 0.0);
    QVERIFY(!motion.isForwardOrCompleted());
    QVERIFY(!motion.isIndicatorShown());
    // the destination is done (its Component.onCompleted), but the moment is not over yet
    motion.completed();
    motion.setSelected(true);
    QCOMPARE(motion.value(), 1.0);
    QCoreApplication::processEvents();
    // from now on it moves: the selection begins its way
    motion.setSelected(false);
    QCOMPARE(motion.value(), 1.0);
    QVERIFY(!motion.isForwardOrCompleted());
    // the fade runs back from 1: still shown, and as wide as at the end
    QVERIFY(motion.isIndicatorShown());
    QCOMPARE(motion.indicatorScale(), 1.0);
}

// A dismissed selection has no indicator, one that runs forward from 0 has 0.4 of its width
// (navigation_bar.dart:866-870); the layout of AlwaysShow does not move
void tst_NavigationMotion::dismissedAndCompleted()
{
    NavigationMotion motion;
    motion.classBegin();
    motion.componentComplete();
    motion.completed();
    QCoreApplication::processEvents();
    QCOMPARE(motion.value(), 0.0);
    QVERIFY(!motion.isIndicatorShown());
    QCOMPARE(motion.indicatorScale(), 0.0);
    QCOMPARE(motion.layoutValue(), 1.0);
    motion.setSelected(true);
    QCOMPARE(motion.value(), 0.0);
    QVERIFY(motion.isForwardOrCompleted());
    QCOMPARE(motion.indicatorScale(), 0.4);
    // the fade begins at 0: not drawn yet
    QVERIFY(!motion.isIndicatorShown());
    motion.setLabelBehavior(NavigationMotion::AlwaysHide);
    QCOMPARE(motion.layoutValue(), 0.0);
    motion.setLabelBehavior(NavigationMotion::OnlyShowSelected);
    QCOMPARE(motion.layoutValue(), 0.0);
}

// The NavigationRail's numbers (navigation_rail.dart:27, 618; theme.dart:20)
void tst_NavigationMotion::railConstants()
{
    QCOMPARE(NavigationMotion::railSelectionDuration, 200.0);
    QCOMPARE(NavigationMotion::railIndicatorWidth, 56.0);
}

void tst_NavigationMotion::railLayoutValue_data()
{
    QTest::addColumn<qreal>("value");
    QTest::addColumn<qreal>("expected");
    // Curves.easeInOut by the framework's bisection, computed outside of this project's code;
    // it is its own flipped curve (navigation_rail.dart:712-718, 850)
    QTest::newRow("0") << 0.0 << 0.0;
    QTest::newRow("0.25") << 0.25 << 0.12868531;
    QTest::newRow("0.4") << 0.4 << 0.33298552;
    QTest::newRow("0.5") << 0.5 << 0.5;
    QTest::newRow("0.75") << 0.75 << 0.87131469;
    QTest::newRow("1") << 1.0 << 1.0;
}

void tst_NavigationMotion::railLayoutValue()
{
    QFETCH(qreal, value);
    QFETCH(qreal, expected);
    for (const bool reverseCurve : { false, true }) {
        const double shown = NavigationMotion::railLayoutValueAt(value, reverseCurve);
        QVERIFY2(qAbs(shown - expected) < 1e-8, qPrintable(QString::number(shown, 'g', 12)));
    }
}

void tst_NavigationMotion::railLabelValue_data()
{
    QTest::addColumn<qreal>("value");
    QTest::addColumn<qreal>("selected");
    QTest::addColumn<qreal>("other");
    // Interval(0.25, 0.75) and Interval(0.75, 1.0) (navigation_rail.dart:856-859)
    QTest::newRow("0") << 0.0 << 0.0 << 0.0;
    QTest::newRow("0.25") << 0.25 << 0.0 << 0.0;
    QTest::newRow("0.5") << 0.5 << 0.5 << 0.0;
    QTest::newRow("0.75") << 0.75 << 1.0 << 0.0;
    QTest::newRow("0.875") << 0.875 << 1.0 << 0.5;
    QTest::newRow("1") << 1.0 << 1.0 << 1.0;
}

void tst_NavigationMotion::railLabelValue()
{
    QFETCH(qreal, value);
    QFETCH(qreal, selected);
    QFETCH(qreal, other);
    QCOMPARE(NavigationMotion::railLabelValueAt(value, true), selected);
    QCOMPARE(NavigationMotion::railLabelValueAt(value, false), other);
}

void tst_NavigationMotion::placeOfTheDestination()
{
    NavigationMotion motion;
    QCOMPARE(motion.place(), NavigationMotion::InBar);
    QCOMPARE(motion.placedIndicatorWidth(), 64.0);
    motion.setPlace(NavigationMotion::InRail);
    QCOMPARE(motion.placedIndicatorWidth(), 56.0);
}

// _resetState (navigation_rail.dart:443-447, 638-641): what is on its way is at its end, and a
// choice of the same moment has no way
void tst_NavigationMotion::settled()
{
    NavigationMotion motion;
    motion.classBegin();
    motion.setPlace(NavigationMotion::InRail);
    motion.setSelected(true);
    motion.componentComplete();
    // before it is done there is nothing to settle, and it stays as it is
    motion.settle();
    QCoreApplication::processEvents();
    motion.setSelected(false);
    QCOMPARE(motion.value(), 0.0);
    motion.completed();
    QCoreApplication::processEvents();
    motion.setSelected(true);
    QCOMPARE(motion.value(), 0.0);
    motion.settle();
    QCOMPARE(motion.value(), 1.0);
    QCOMPARE(motion.indicatorScale(), 1.0);
    motion.setSelected(false);
    QCOMPARE(motion.value(), 0.0);
    QVERIFY(!motion.isIndicatorShown());
    QCoreApplication::processEvents();
    motion.setSelected(true);
    QCOMPARE(motion.value(), 0.0);
    QVERIFY(motion.isForwardOrCompleted());
}

QTEST_GUILESS_MAIN(tst_NavigationMotion)

#include "tst_navigationmotion.moc"
