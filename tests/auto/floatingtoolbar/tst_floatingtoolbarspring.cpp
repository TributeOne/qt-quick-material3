// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtQml/QQmlProperty>

#include <algorithm>
#include <cmath>
#include <memory>

using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;

// What moves in a HorizontalFloatingToolbar and a VerticalFloatingToolbar without a floating
// action button, as numbers on the stepped clock (ink/steppedscene.h), against the closed
// form of the springs (spring/springsimulation.h), in both motion schemes and both levels of
// the style: the length of the box of the leading and of the trailing content, which the
// origin moves with AnimatedVisibility (compose material3: FloatingToolbar.kt:1514-1557,
// 1738-1781):
// - a way that is not interrupted goes by the fast spatial spring (:695-699, 739-755), from
//   no length to that of the content and back;
// - an exit that is interrupted goes on by the spring of the stiffness 400 without a bounce,
//   with the velocity it has (compose animation 1.12.0: EnterExitTransition.kt:1299-1307,
//   1442-1443), and one that is interrupted again by the fast spatial spring, velocity kept;
// - a way in that is interrupted goes out by the fast spatial spring with the velocity it
//   has, since a transition that is given another target is at the one it gave up (compose
//   animation core 1.12.0: Transition.kt:1318-1337; EnterExitTransition.kt:1299-1307), and
//   in a horizontal toolbar the content moves to the side of the way out by an offset on a
//   spring of the stiffness 400 (EnterExitTransition.kt:1257-1261, 1327-1346, 1377-1380);
// - where the content stands in its box on each of these ways (EnterExitTransition.kt:
//   1288-1297, 1352-1356, 1402-1404).
class tst_FloatingToolbarSpring : public QObject
{
    Q_OBJECT

private slots:
    void enterAndExit_data();
    void enterAndExit();
    void goesBeyondItsLengthAndNeverBelowNone();
    void exitInterrupted_data();
    void exitInterrupted();
    void enterInterrupted_data();
    void enterInterrupted();
    void mirroredOnTheWay();
    void contentGrowsOnTheWay();
    void unseenIsThereAtOnce();
    void madeCollapsedAndExpandedHasNoWay();
    void destroyedOnTheWay();
};

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const double a = (actual);                                                            \
        const double e = (expected);                                                          \
        QVERIFY2(std::abs(a - e) < 1e-9,                                                      \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a, 0, 'g', 12)              \
                                    .arg(e, 0, 'g', 12)));                                    \
    } while (false)

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50, 8, 8, 8, 40 };

// spring(stiffness = Spring.StiffnessMediumLow), the damping ratio 1 (compose animation
// 1.12.0: EnterExitTransition.kt:1442-1443)
static constexpr SpringDescription interruptedSpring { 1.0, 400.0, 40.0 };

static SpringDescription fastSpatial(bool standard)
{
    return standard ? Springs::standardFastSpatial : Springs::expressiveFastSpatial;
}

// The rows of both levels, both schemes and both toolbars
static void rows()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<bool>("standard");
    QTest::addColumn<bool>("vertical");
    for (bool vertical : { false, true }) {
        const QByteArray name = vertical ? "vertical, " : "horizontal, ";
        QTest::newRow(name + "expressive")
                << QByteArray("Theme.styleVariant: Theme.Material3Expressive; ") << false
                << vertical;
        QTest::newRow(name + "expressive, standard scheme")
                << QByteArray("Theme.styleVariant: Theme.Material3Expressive; "
                              "Theme.motionScheme: Theme.StandardMotion; ")
                << true << vertical;
        QTest::newRow(name + "material 3") << QByteArray() << true << vertical;
        QTest::newRow(name + "material 3, expressive scheme")
                << QByteArray("Theme.motionScheme: Theme.ExpressiveMotion; ") << false << vertical;
    }
}

// A toolbar with a leading content of 100, a content of 96 and a trailing content of 70 along
// it, all 48 across
struct Bar
{
    Bar(const QByteArray &theme, bool vertical, bool expanded,
        const QByteArray &more = QByteArray())
        : vertical(vertical)
        , scene("Item { width: 600; height: 600; " + theme + "\n"
                + (vertical ? "VerticalFloatingToolbar" : "HorizontalFloatingToolbar")
                + " { objectName: \"bar\"; x: 20; y: 20; expanded: "
                + (expanded ? "true" : "false") + "; " + more + "\nleadingContent: [ "
                + box("l1", 40, vertical) + ", " + box("l2", 60, vertical)
                + " ]\ntrailingContent: [ " + box("t1", 70, vertical) + " ]\n"
                + box("c1", 48, vertical) + "\n" + box("c2", 48, vertical) + " } }")
        , bar(scene.find(QStringLiteral("bar")))
    {
        scene.step(0);
        scene.step(16);
    }
    static QByteArray box(const char *name, int length, bool vertical)
    {
        return QByteArray("Rectangle { objectName: \"") + name + "\"; "
                + (vertical ? "width: 48; height: " : "height: 48; width: ")
                + QByteArray::number(length) + " }";
    }
    QQuickItem *part(const char *name) const { return bar->property(name).value<QQuickItem *>(); }
    QQuickItem *leading() const { return part("leadingItem"); }
    QQuickItem *trailing() const { return part("trailingItem"); }
    // what stands in a box: the row or the column of the content
    static QQuickItem *inside(const QQuickItem *box) { return box->childItems().constFirst(); }
    double length(const QQuickItem *item) const
    {
        return vertical ? item->height() : item->width();
    }
    double place(const QQuickItem *item) const { return vertical ? item->y() : item->x(); }
    double barLength() const
    {
        return vertical ? bar->implicitHeight() : bar->implicitWidth();
    }
    void expand(bool expanded) const { bar->setProperty("expanded", expanded); }
    bool moving() const { return bar->property("moving").toBool(); }

    bool vertical;
    SteppedScene scene;
    QQuickItem *bar;
};

static constexpr double leadingLength = 100.0;
static constexpr double trailingLength = 70.0;
// the content of 96 with the padding of 8 before and after it (FloatingToolbar.kt:677-683)
static constexpr double collapsedLength = 112.0;

void tst_FloatingToolbarSpring::enterAndExit_data()
{
    rows();
}

void tst_FloatingToolbarSpring::enterAndExit()
{
    QFETCH(QByteArray, theme);
    QFETCH(bool, standard);
    QFETCH(bool, vertical);
    Bar b(theme, vertical, false);
    QVERIFY(b.bar && b.leading() && b.trailing());
    QVERIFY(!b.leading()->isVisible());
    QVERIFY(!b.trailing()->isVisible());
    COMPARE_NEAR(b.barLength(), collapsedLength);

    b.expand(true);
    QVERIFY(b.moving());
    QVERIFY(b.leading()->isVisible());
    // nothing at the event itself
    COMPARE_NEAR(b.length(b.leading()), 0.0);
    COMPARE_NEAR(b.barLength(), collapsedLength);
    // MotionSchemeKeyTokens.FastSpatial (FloatingToolbar.kt:695-699, 739-745)
    const SpringSimulation lead(fastSpatial(standard), 0.0, leadingLength, 0.0, true);
    const SpringSimulation trail(fastSpatial(standard), 0.0, trailingLength, 0.0, true);
    b.scene.step(0);
    int at = 0;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        const double l = std::max(0.0, lead.x(at / 1000.0));
        const double t = std::max(0.0, trail.x(at / 1000.0));
        COMPARE_NEAR(b.length(b.leading()), l);
        COMPARE_NEAR(b.length(b.trailing()), t);
        COMPARE_NEAR(b.barLength(), collapsedLength + l + t);
        // the boxes stand before and after the content
        COMPARE_NEAR(b.place(b.leading()), 8.0);
        COMPARE_NEAR(b.place(b.trailing()), 8.0 + l + 96.0);
        // the content keeps its length and stands in its box by the alignment of the way in
        // (EnterExitTransition.kt:1288-1297, 1402-1404): the horizontal leading content from
        // the start and the trailing one from the end (FloatingToolbar.kt:1517, 1552), the
        // vertical leading one from the bottom and the trailing one from the top (:1741, 1776)
        COMPARE_NEAR(b.length(Bar::inside(b.leading())), leadingLength);
        COMPARE_NEAR(b.place(Bar::inside(b.leading())), vertical ? l - leadingLength : 0.0);
        COMPARE_NEAR(b.place(Bar::inside(b.trailing())), vertical ? 0.0 : t - trailingLength);
        QVERIFY(b.leading()->clip() && b.trailing()->clip());
    }
    QVERIFY(b.moving());
    b.scene.step(2000);
    QVERIFY(!b.moving());
    QCOMPARE(b.length(b.leading()), leadingLength);
    QCOMPARE(b.length(b.trailing()), trailingLength);
    QCOMPARE(b.barLength(), collapsedLength + leadingLength + trailingLength);
    QCOMPARE(b.place(Bar::inside(b.leading())), 0.0);
    QCOMPARE(b.place(Bar::inside(b.trailing())), 0.0);

    // and back, from rest: MotionSchemeKeyTokens.FastSpatial again (:747-755)
    b.expand(false);
    QVERIFY(b.moving());
    COMPARE_NEAR(b.length(b.leading()), leadingLength);
    const SpringSimulation leadOut(fastSpatial(standard), leadingLength, 0.0, 0.0, true);
    const SpringSimulation trailOut(fastSpatial(standard), trailingLength, 0.0, 0.0, true);
    b.scene.step(0);
    at = 0;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        // never below none (EnterExitTransition.kt:1376)
        const double l = std::max(0.0, leadOut.x(at / 1000.0));
        const double t = std::max(0.0, trailOut.x(at / 1000.0));
        COMPARE_NEAR(b.length(b.leading()), l);
        COMPARE_NEAR(b.length(b.trailing()), t);
        COMPARE_NEAR(b.barLength(), collapsedLength + l + t);
        // by the alignment of the way out: the horizontal leading content towards the end
        // and the trailing one towards the start (FloatingToolbar.kt:1518, 1553), the
        // vertical leading one towards the bottom and the trailing one towards the top
        // (:1742, 1777)
        COMPARE_NEAR(b.place(Bar::inside(b.leading())), l - leadingLength);
        COMPARE_NEAR(b.place(Bar::inside(b.trailing())), 0.0);
        QVERIFY(b.leading()->isVisible());
    }
    b.scene.step(2000);
    QVERIFY(!b.moving());
    // gone, as what the origin no longer composes (AnimatedVisibility.kt:780, 854)
    QVERIFY(!b.leading()->isVisible());
    QVERIFY(!b.trailing()->isVisible());
    QCOMPARE(b.barLength(), collapsedLength);
}

// The expressive fast spatial spring goes beyond its end: the box is longer than its content
// for a while, which nothing keeps in a range, and on its way out it is never shorter than
// nothing, where the origin constrains the size (EnterExitTransition.kt:1376)
void tst_FloatingToolbarSpring::goesBeyondItsLengthAndNeverBelowNone()
{
    Bar b("Theme.motionScheme: Theme.ExpressiveMotion; ", false, false);
    b.expand(true);
    b.scene.step(0);
    double most = 0.0;
    for (int i = 0; i < 100; ++i) {
        b.scene.step(8);
        most = std::max(most, b.leading()->width());
    }
    QVERIFY2(most > leadingLength + 1.0, qPrintable(QString::number(most)));
    b.scene.step(2000);
    b.expand(false);
    b.scene.step(0);
    const SpringSimulation out(Springs::expressiveFastSpatial, leadingLength, 0.0, 0.0, true);
    bool below = false;
    for (int i = 1; i <= 100; ++i) {
        b.scene.step(8);
        below = below || out.x(i * 0.008) < -0.5;
        QVERIFY(b.leading()->width() >= 0.0);
        QVERIFY(b.barLength() >= collapsedLength);
    }
    // the spring itself was below none on that way
    QVERIFY(below);
}

void tst_FloatingToolbarSpring::exitInterrupted_data()
{
    rows();
}

void tst_FloatingToolbarSpring::exitInterrupted()
{
    QFETCH(QByteArray, theme);
    QFETCH(bool, standard);
    QFETCH(bool, vertical);
    Bar b(theme, vertical, true);
    QVERIFY(!b.moving());
    QCOMPARE(b.length(b.leading()), leadingLength);
    b.expand(false);
    b.scene.step(0);
    const SpringSimulation out(fastSpatial(standard), leadingLength, 0.0, 0.0, true);
    const SpringSimulation trailOut(fastSpatial(standard), trailingLength, 0.0, 0.0, true);
    b.scene.step(8);
    b.scene.step(8);
    b.scene.step(9);
    const double t0 = 0.025;
    COMPARE_NEAR(b.length(b.leading()), out.x(t0));

    // Expanded again on the way out: the segment is neither the way in nor the way out, so
    // the spring is the default one, stiffness 400 and no bounce (EnterExitTransition.kt:
    // 1299-1307, 1442-1443), and the transition's animation keeps its velocity (compose
    // animation core 1.12.0: Transition.kt:1526, 1630)
    b.expand(true);
    QVERIFY(b.moving());
    const SpringSimulation back(interruptedSpring, out.x(t0), leadingLength, out.dx(t0), true);
    const SpringSimulation trailBack(interruptedSpring, trailOut.x(t0), trailingLength,
                                     trailOut.dx(t0), true);
    int at = 0;
    for (int step : { 8, 8, 16, 9 }) {
        b.scene.step(step);
        at += step;
        const double l = back.x(at / 1000.0);
        const double t = trailBack.x(at / 1000.0);
        COMPARE_NEAR(b.length(b.leading()), l);
        COMPARE_NEAR(b.length(b.trailing()), t);
        COMPARE_NEAR(b.barLength(), collapsedLength + l + t);
        // The child transition is now at "post exit" and goes to "visible", so the node
        // keeps the alignment it moved by, that of the way out, and the alignment of this
        // segment is the same (EnterExitTransition.kt:1288-1297, 1352-1356): no offset
        COMPARE_NEAR(b.place(Bar::inside(b.leading())), l - leadingLength);
        COMPARE_NEAR(b.place(Bar::inside(b.trailing())), 0.0);
    }
    const double t1 = at / 1000.0;

    // Collapsed again on that way: the segment is the way out, so the fast spatial spring
    // again, the velocity kept, and the content by the alignment of the way out
    b.expand(false);
    const SpringSimulation again(fastSpatial(standard), back.x(t1), 0.0, back.dx(t1), true);
    at = 0;
    for (int step : { 8, 8, 16 }) {
        b.scene.step(step);
        at += step;
        const double l = std::max(0.0, again.x(at / 1000.0));
        COMPARE_NEAR(b.length(b.leading()), l);
        COMPARE_NEAR(b.place(Bar::inside(b.leading())), l - leadingLength);
        COMPARE_NEAR(b.place(Bar::inside(b.trailing())), 0.0);
    }
    b.scene.step(2000);
    QVERIFY(!b.moving());
    QVERIFY(!b.leading()->isVisible());
    QCOMPARE(b.barLength(), collapsedLength);

    // and the next way in is a new one, from rest by the fast spatial spring
    b.expand(true);
    b.scene.step(0);
    b.scene.step(16);
    const SpringSimulation in(fastSpatial(standard), 0.0, leadingLength, 0.0, true);
    COMPARE_NEAR(b.length(b.leading()), std::max(0.0, in.x(0.016)));
}

void tst_FloatingToolbarSpring::enterInterrupted_data()
{
    rows();
}

// A way in that is interrupted: the transition is then at "visible", the target it gave up
// (compose animation core 1.12.0: Transition.kt:1318-1337), so the content stays, and the
// segment is the way out: the fast spatial spring from where the length is, with the velocity
// it has (EnterExitTransition.kt:1299-1307; FloatingToolbar.kt:747-755). The node keeps the
// alignment of the way in (EnterExitTransition.kt:1352-1356). Where that is another one than
// the way out's, in the horizontal toolbar (FloatingToolbar.kt:1517-1518, 1552-1553), an
// offset goes from none to what the two alignments differ by at the end, the content's
// length, to the left for the leading and to the right for the trailing content, by the
// spring of the stiffness 400 without a bounce, from rest (EnterExitTransition.kt:1257-1261,
// 1327-1346, 1377-1380, 1402-1408)
void tst_FloatingToolbarSpring::enterInterrupted()
{
    QFETCH(QByteArray, theme);
    QFETCH(bool, standard);
    QFETCH(bool, vertical);
    Bar b(theme, vertical, false);
    b.expand(true);
    b.scene.step(0);
    b.scene.step(8);
    b.scene.step(16);
    const double t0 = 0.024;
    const SpringSimulation in(fastSpatial(standard), 0.0, leadingLength, 0.0, true);
    const SpringSimulation trailIn(fastSpatial(standard), 0.0, trailingLength, 0.0, true);
    COMPARE_NEAR(b.length(b.leading()), in.x(t0));

    b.expand(false);
    QVERIFY(b.moving());
    QVERIFY(b.leading()->isVisible());
    const SpringSimulation out(fastSpatial(standard), in.x(t0), 0.0, in.dx(t0), true);
    const SpringSimulation trailOut(fastSpatial(standard), trailIn.x(t0), 0.0, trailIn.dx(t0),
                                    true);
    const SpringSimulation shift(interruptedSpring, 0.0, -leadingLength, 0.0, true);
    const SpringSimulation trailShift(interruptedSpring, 0.0, trailingLength, 0.0, true);
    int at = 0;
    for (int step : { 8, 8, 16 }) {
        b.scene.step(step);
        at += step;
        const double time = at / 1000.0;
        const double l = std::max(0.0, out.x(time));
        const double t = std::max(0.0, trailOut.x(time));
        COMPARE_NEAR(b.length(b.leading()), l);
        COMPARE_NEAR(b.length(b.trailing()), t);
        COMPARE_NEAR(b.barLength(), collapsedLength + l + t);
        if (vertical) {
            // the same alignment on both ways: no offset
            COMPARE_NEAR(b.place(Bar::inside(b.leading())), l - leadingLength);
            COMPARE_NEAR(b.place(Bar::inside(b.trailing())), 0.0);
        } else {
            // at the start, and at the end, of the way in, with the offset
            COMPARE_NEAR(b.place(Bar::inside(b.leading())), shift.x(time));
            COMPARE_NEAR(b.place(Bar::inside(b.trailing())),
                         t - trailingLength + trailShift.x(time));
        }
    }
    const double t1 = at / 1000.0;

    // Expanded once more on that way: neither the way in nor the way out, so the length goes
    // by the spring of the stiffness 400, velocity kept, and the offset back to none, with
    // the velocity it has (EnterExitTransition.kt:1334-1335)
    b.expand(true);
    const SpringSimulation back(interruptedSpring, out.x(t1), leadingLength, out.dx(t1), true);
    const SpringSimulation shiftBack(interruptedSpring, shift.x(t1), 0.0, shift.dx(t1), true);
    at = 0;
    for (int step : { 8, 16 }) {
        b.scene.step(step);
        at += step;
        const double l = back.x(at / 1000.0);
        COMPARE_NEAR(b.length(b.leading()), l);
        COMPARE_NEAR(b.place(Bar::inside(b.leading())),
                     vertical ? l - leadingLength : shiftBack.x(at / 1000.0));
    }
    const double t2 = at / 1000.0;

    // and collapsed again: the way out, and the offset to the content's length again
    b.expand(false);
    const SpringSimulation again(fastSpatial(standard), back.x(t2), 0.0, back.dx(t2), true);
    const SpringSimulation shiftAgain(interruptedSpring, shiftBack.x(t2), -leadingLength,
                                      shiftBack.dx(t2), true);
    at = 0;
    for (int step : { 8, 16 }) {
        b.scene.step(step);
        at += step;
        const double l = std::max(0.0, again.x(at / 1000.0));
        COMPARE_NEAR(b.length(b.leading()), l);
        COMPARE_NEAR(b.place(Bar::inside(b.leading())),
                     vertical ? l - leadingLength : shiftAgain.x(at / 1000.0));
    }
    // the content goes when the way out has ended
    QVERIFY(b.leading()->isVisible());
    b.scene.step(2000);
    QVERIFY(!b.moving());
    QVERIFY(!b.leading()->isVisible());
    QVERIFY(!b.trailing()->isVisible());
    QCOMPARE(b.barLength(), collapsedLength);
    // the next way in begins anew, from nothing and from rest
    b.expand(true);
    b.scene.step(0);
    b.scene.step(16);
    COMPARE_NEAR(b.length(b.leading()), std::max(0.0, in.x(0.016)));
    COMPARE_NEAR(b.place(Bar::inside(b.leading())), vertical ? in.x(0.016) - leadingLength : 0.0);
}

// A mirrored layout turns the row round, and nothing in a box: the origin aligns a content
// in its box without the layout direction (EnterExitTransition.kt:1403)
void tst_FloatingToolbarSpring::mirroredOnTheWay()
{
    Bar b(QByteArray(), false, false, "LayoutMirroring.enabled: true; ");
    b.expand(true);
    b.scene.step(0);
    b.scene.step(8);
    b.scene.step(16);
    const SpringSimulation in(Springs::standardFastSpatial, 0.0, leadingLength, 0.0, true);
    const SpringSimulation trailIn(Springs::standardFastSpatial, 0.0, trailingLength, 0.0, true);
    const double l = in.x(0.024);
    const double t = trailIn.x(0.024);
    const double whole = collapsedLength + l + t;
    COMPARE_NEAR(b.bar->width(), whole);
    // the leading box at the right, the trailing one at the left
    COMPARE_NEAR(b.leading()->x(), whole - 8.0 - l);
    COMPARE_NEAR(b.trailing()->x(), 8.0);
    COMPARE_NEAR(b.leading()->width(), l);
    // in its box the leading content still stands at the left and the trailing one at the
    // right, as on a way in that is not mirrored
    COMPARE_NEAR(Bar::inside(b.leading())->x(), 0.0);
    COMPARE_NEAR(Bar::inside(b.trailing())->x(), t - trailingLength);
    // and its items go from the right
    QCOMPARE(b.scene.find(QStringLiteral("l1"))->x(), 60.0);
    QCOMPARE(b.scene.find(QStringLiteral("l2"))->x(), 0.0);
}

// The content gets longer on its way in: the way goes on to the new length, with the
// velocity it has
void tst_FloatingToolbarSpring::contentGrowsOnTheWay()
{
    Bar b(QByteArray(), false, false);
    b.expand(true);
    b.scene.step(0);
    b.scene.step(8);
    b.scene.step(16);
    const SpringSimulation in(Springs::standardFastSpatial, 0.0, leadingLength, 0.0, true);
    COMPARE_NEAR(b.leading()->width(), in.x(0.024));
    b.scene.find(QStringLiteral("l2"))->setWidth(90.0);
    const SpringSimulation on(Springs::standardFastSpatial, in.x(0.024), 130.0, in.dx(0.024),
                              true);
    int at = 0;
    for (int step : { 8, 16, 33 }) {
        b.scene.step(step);
        at += step;
        COMPARE_NEAR(b.leading()->width(), on.x(at / 1000.0));
    }
    b.scene.step(2000);
    QCOMPARE(b.leading()->width(), 130.0);
    // at rest the box follows its content at once
    b.scene.find(QStringLiteral("l2"))->setWidth(60.0);
    // with the next frame, when the row has placed its items anew
    QTRY_COMPARE(b.leading()->width(), 100.0);
    QVERIFY(!b.moving());
}

// A toolbar that nobody sees does not move: it is where it goes at once
void tst_FloatingToolbarSpring::unseenIsThereAtOnce()
{
    Bar b(QByteArray(), false, false, "visible: false; ");
    b.expand(true);
    QVERIFY(!b.moving());
    QCOMPARE(b.leading()->width(), leadingLength);
    QCOMPARE(b.barLength(), collapsedLength + leadingLength + trailingLength);
    b.expand(false);
    QVERIFY(!b.moving());
    QCOMPARE(b.barLength(), collapsedLength);
}

// What a toolbar is made with is there at once, expanded or not
void tst_FloatingToolbarSpring::madeCollapsedAndExpandedHasNoWay()
{
    for (bool expanded : { false, true }) {
        Bar b(QByteArray(), true, expanded);
        QVERIFY(!b.moving());
        QCOMPARE(b.leading()->isVisible(), expanded);
        QCOMPARE(b.barLength(),
                 collapsedLength + (expanded ? leadingLength + trailingLength : 0.0));
    }
}

void tst_FloatingToolbarSpring::destroyedOnTheWay()
{
    Bar b(QByteArray(), false, false);
    b.expand(true);
    b.scene.step(0);
    b.scene.step(16);
    QVERIFY(b.moving());
    delete b.bar;
    b.scene.step(16);
    b.scene.step(500);
}

int main(int argc, char **argv)
{
    return steppedSceneMain<tst_FloatingToolbarSpring>(argc, argv);
}

#include "tst_floatingtoolbarspring.moc"
