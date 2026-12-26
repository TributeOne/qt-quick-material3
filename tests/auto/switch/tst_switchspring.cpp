// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "switch/switchmotion.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>

#include <cmath>

using Material3::ColorScheme;
using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::SwitchMotion;
using Material3::Theme;

// The thumb of a switch of Material 3 Expressive, as numbers: its place and its size move by
// the fast spatial spring of the theme's motion scheme (compose material3: Switch.kt:188,
// 309, 315), where the switch of Material 3 has 300 ms and its curves. The numbers expected
// are those of the part's SpringSimulation for the spring of Springs; the clock is the
// property the test writes, as in tst_switchmotion.cpp, whose numbers hold for the other
// level and are asked here again where the level changes.
class tst_SwitchSpring : public QObject
{
    Q_OBJECT

private slots:
    void followsTheFastSpatialSpring_data();
    void followsTheFastSpatialSpring();
    void goesBeyondTheEnd_data();
    void goesBeyondTheEnd();
    void restsOnTheEnd_data();
    void restsOnTheEnd();
    void turnsRoundWithItsVelocity();
    void colorsKeepTheirTime();
    void dragFollowsTheFingerAndTheSpringTakesOver();
    void dragOnTheWayBeginsWhereTheThumbIs();
    void pressedThumbShrinksByTheSpring();
    void pressCompletingOnTheWayHoldsTheSize_data();
    void pressCompletingOnTheWayHoldsTheSize();
    void dragOnTheWayKeepsTheColors();
    void madeCheckedIsThereAtOnce();
    void settleEndsTheWay();
    void levelChangesAtRunTime();
    void backToMaterialThreeOnTheWay();
    void materialThreeHasNoSpring();
    void theThumbOfTheControl_data();
    void theThumbOfTheControl();
};

// A switch at rest below an item with a theme, whose clock the test turns
struct Scene
{
    explicit Scene(const char *theme, bool checked = false)
        : stepped(QByteArray("Item { width: 20; height: 20; ") + theme + " }")
        , motion(stepped.root())
    {
        motion.setColorScheme(ColorScheme::light());
        motion.setChecked(checked);
        motion.componentComplete();
        QCoreApplication::processEvents();
    }
    void step(double milliseconds) { motion.setClock(now += milliseconds); }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(stepped.root(), false));
    }

    SteppedScene stepped;
    SwitchMotion motion;
    double now = 0.0;
};

static const char expressive[] = "Theme.styleVariant: Theme.Material3Expressive";
static const char expressiveStandard[] = "Theme.styleVariant: Theme.Material3Expressive; "
                                         "Theme.motionScheme: Theme.StandardMotion";
static const char materialThree[] = "Theme.motionScheme: Theme.StandardMotion";

static void schemes()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spring");
    QTest::newRow("expressive") << QByteArray(expressive) << Springs::expressiveFastSpatial;
    QTest::newRow("standard") << QByteArray(expressiveStandard) << Springs::standardFastSpatial;
}

void tst_SwitchSpring::followsTheFastSpatialSpring_data()
{
    schemes();
}

// The place is the spring's from 0, off, to 1, on, and the size the same spring's from that of
// the thumb that is off to that of the thumb that is on (Switch.kt:309, 315: both by the one
// spec)
void tst_SwitchSpring::followsTheFastSpatialSpring()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spring);
    Scene s(theme.constData());
    QVERIFY(!s.motion.usesSpring());
    s.motion.setChecked(true);
    QVERIFY(s.motion.usesSpring());
    QVERIFY(s.motion.isAnimating());
    QCOMPARE(s.motion.position(), 0.0);
    QCOMPARE(s.motion.thumbWidth(), 16.0);

    const SpringSimulation on(spring, 0.0, 1.0, 0.0, true);
    double at = 0.0;
    for (double step : { 8.0, 8.0, 9.0, 16.0, 33.0, 1.0, 25.0, 50.0, 60.0 }) {
        s.step(step);
        at += step;
        const double x = on.x(at / 1000.0);
        QCOMPARE(s.motion.position(), x);
        QCOMPARE(s.motion.thumbWidth(), 16.0 + (24.0 - 16.0) * x);
        QCOMPARE(s.motion.thumbHeight(), 16.0 + (24.0 - 16.0) * x);
    }
    s.step(800);
    QVERIFY(!s.motion.isAnimating());

    s.motion.setChecked(false);
    const SpringSimulation off(spring, 1.0, 0.0, 0.0, true);
    at = 0.0;
    for (double step : { 8.0, 8.0, 9.0, 16.0, 33.0, 1.0, 25.0, 50.0, 60.0 }) {
        s.step(step);
        at += step;
        const double x = off.x(at / 1000.0);
        QCOMPARE(s.motion.position(), x);
        QCOMPARE(s.motion.thumbWidth(), 16.0 + (24.0 - 16.0) * x);
    }
}

void tst_SwitchSpring::goesBeyondTheEnd_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<double>("least");
    QTest::addColumn<double>("most");
    // exp(-pi ratio / sqrt(1 - ratio^2)) of the way: the damping ratios 0.6 and 0.9
    QTest::newRow("expressive") << QByteArray(expressive) << 0.0940 << 0.0949;
    QTest::newRow("standard") << QByteArray(expressiveStandard) << 0.0014 << 0.0016;
}

// Nothing keeps the thumb between the ends: Compose places it where the spring is
// (Switch.kt:325)
void tst_SwitchSpring::goesBeyondTheEnd()
{
    QFETCH(QByteArray, theme);
    QFETCH(double, least);
    QFETCH(double, most);
    Scene s(theme.constData());
    s.motion.setChecked(true);
    double highest = 0.0;
    double widest = 0.0;
    for (int i = 0; i < 600; ++i) {
        s.step(1);
        highest = std::max(highest, s.motion.position());
        widest = std::max(widest, s.motion.thumbWidth());
    }
    QVERIFY2(highest - 1.0 > least && highest - 1.0 < most,
             qPrintable(QString::number(highest, 'g', 10)));
    QCOMPARE(widest, 16.0 + 8.0 * highest);

    s.motion.setChecked(false);
    double lowest = 1.0;
    double narrowest = 24.0;
    for (int i = 0; i < 600; ++i) {
        s.step(1);
        lowest = std::min(lowest, s.motion.position());
        narrowest = std::min(narrowest, s.motion.thumbWidth());
    }
    QVERIFY2(-lowest > least && -lowest < most, qPrintable(QString::number(lowest, 'g', 10)));
    QCOMPARE(narrowest, 16.0 + 8.0 * lowest);
}

void tst_SwitchSpring::restsOnTheEnd_data()
{
    schemes();
}

// On the ends themselves, where the thumb's radii and the next way read them, and the clock
// stops when the springs and the 300 ms of the colors are all over
void tst_SwitchSpring::restsOnTheEnd()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spring);
    Scene s(theme.constData());
    s.motion.setChecked(true);
    const int done = SpringMotion::restTime(spring, 0.0, 1.0, 0.0);
    // the size counts pixels, so it is within the tolerance later
    const int sized = SpringMotion::restTime(spring, 16.0, 24.0, 0.0);
    QVERIFY2(done > 100 && sized >= done && sized < 700,
             qPrintable(QStringLiteral("%1 %2").arg(done).arg(sized)));
    const int last = std::max(sized, 300);
    for (int i = 0; i < last - 1; ++i)
        s.step(1);
    QVERIFY(s.motion.isAnimating());
    s.step(1);
    QVERIFY(!s.motion.isAnimating());
    QCOMPARE(s.motion.position(), 1.0);
    QCOMPARE(s.motion.thumbWidth(), 24.0);
    QCOMPARE(s.motion.thumbHeight(), 24.0);
    s.step(100);
    QCOMPARE(s.motion.position(), 1.0);
}

// Another value on the way bends the motion, where the switch of Material 3 turns round on
// its curve
void tst_SwitchSpring::turnsRoundWithItsVelocity()
{
    Scene s(expressive);
    s.motion.setChecked(true);
    s.step(48);
    const SpringSimulation on(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const double place = on.x(0.048);
    const double velocity = on.dx(0.048);
    QCOMPARE(s.motion.position(), place);
    QVERIFY(velocity > 5.0);

    s.motion.setChecked(false);
    QCOMPARE(s.motion.position(), place);
    const SpringSimulation off(Springs::expressiveFastSpatial, place, 0.0, velocity, true);
    s.step(4);
    QCOMPARE(s.motion.position(), off.x(0.004));
    // still towards on for a moment
    QVERIFY(s.motion.position() > place);
    s.step(60);
    QCOMPARE(s.motion.position(), off.x(0.064));
    QCOMPARE(s.motion.thumbWidth(), 16.0 + 8.0 * off.x(0.064));
    s.step(1000);
    QCOMPARE(s.motion.position(), 0.0);
    QCOMPARE(s.motion.thumbWidth(), 16.0);
}

// Compose changes the colors at once (Switch.kt:109-112), so nothing of it replaces the
// source's 300 ms along easeOut: the colors are those of the switch of Material 3 at that
// time
void tst_SwitchSpring::colorsKeepTheirTime()
{
    Scene s(expressive);
    Scene m(materialThree);
    s.motion.setChecked(true);
    m.motion.setChecked(true);
    for (double step : { 15.0, 45.0, 90.0, 149.0, 1.0, 100.0 }) {
        s.step(step);
        m.step(step);
        QCOMPARE(s.motion.trackColor(), m.motion.trackColor());
        QCOMPARE(s.motion.outlineColor(), m.motion.outlineColor());
        QCOMPARE(s.motion.thumbColor(), m.motion.thumbColor());
    }
    QCOMPARE(s.motion.trackColor(), ColorScheme::light().primary());
}

// A drag is the finger's, without a spring; when it lets go the spring takes the thumb from
// where it is, at rest (the source hands over no velocity, and Compose's switch has no drag)
void tst_SwitchSpring::dragFollowsTheFingerAndTheSpringTakesOver()
{
    Scene s(expressive);
    s.motion.beginPress(true);
    s.motion.beginDrag();
    s.step(100);
    s.motion.moveDrag(5);
    QCOMPARE(s.motion.position(), 0.25);
    s.motion.moveDrag(7);
    QCOMPARE(s.motion.position(), 0.6);
    QCOMPARE(s.motion.thumbWidth(), 28.0);
    s.motion.moveDrag(40);
    QCOMPARE(s.motion.position(), 1.0);
    s.motion.moveDrag(-6);
    QCOMPARE(s.motion.position(), 0.7);
    s.step(50);
    QCOMPARE(s.motion.position(), 0.7);

    QVERIFY(s.motion.endDrag());
    s.motion.setChecked(true);
    QCOMPARE(s.motion.thumbWidth(), 28.0);
    const SpringSimulation on(Springs::expressiveFastSpatial, 0.7, 1.0, 0.0, true);
    // the thumb that was held goes from its 28 to the 24 of its end while it moves
    // (Switch.kt:286-309)
    const SpringSimulation size(Springs::expressiveFastSpatial, 28.0, 24.0, 0.0, true);
    double at = 0.0;
    for (double step : { 8.0, 16.0, 40.0, 75.0 }) {
        s.step(step);
        at += step;
        QCOMPARE(s.motion.position(), on.x(at / 1000.0));
        QCOMPARE(s.motion.thumbWidth(), size.x(at / 1000.0));
        QCOMPARE(s.motion.thumbHeight(), size.x(at / 1000.0));
    }
    // beyond its end: smaller than 24 for a moment
    QVERIFY(s.motion.thumbWidth() < 24.0);
    s.step(1000);
    QCOMPARE(s.motion.position(), 1.0);
    QCOMPARE(s.motion.thumbWidth(), 24.0);
    QVERIFY(!s.motion.isAnimating());

    // a drag that does not change the value: back from where it was let go
    s.motion.beginPress(true);
    s.motion.beginDrag();
    s.step(100);
    s.motion.moveDrag(-4);
    QCOMPARE(s.motion.position(), 0.8);
    QVERIFY(!s.motion.endDrag());
    const SpringSimulation back(Springs::expressiveFastSpatial, 0.8, 1.0, 0.0, true);
    s.step(24);
    QCOMPARE(s.motion.position(), back.x(0.024));
    QCOMPARE(s.motion.thumbWidth(), size.x(0.024));
    s.step(1000);
    QCOMPARE(s.motion.position(), 1.0);
    QCOMPARE(s.motion.thumbWidth(), 24.0);
}

// A finger that takes the thumb on its way has it where it is shown, between the ends
void tst_SwitchSpring::dragOnTheWayBeginsWhereTheThumbIs()
{
    Scene s(expressive);
    s.motion.setChecked(true);
    s.step(40);
    const SpringSimulation on(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const double place = on.x(0.040);
    QVERIFY(place > 0.3 && place < 0.7);
    s.motion.beginPress(true);
    s.motion.beginDrag();
    s.motion.moveDrag(2);
    QCOMPARE(s.motion.position(), place + 0.1);
    s.step(30);
    QCOMPARE(s.motion.position(), place + 0.1);

    // beyond the end the finger has the end
    Scene t(expressive, true);
    t.motion.setChecked(false);
    t.step(139);
    QVERIFY(t.motion.position() < -0.05);
    t.motion.beginPress(true);
    t.motion.beginDrag();
    t.motion.moveDrag(3);
    QCOMPARE(t.motion.position(), 0.15);
}

// The thumb of a press that was held is 28 and goes from there to the size of its end by the
// spring (Switch.kt:286-309: the pressed size snaps, the release animates), where the switch
// of Material 3 stretches it over 34 by 22
void tst_SwitchSpring::pressedThumbShrinksByTheSpring()
{
    Scene s(expressive);
    s.motion.beginPress(true);
    s.step(100);
    s.step(100);
    QCOMPARE(s.motion.thumbWidth(), 28.0);
    s.motion.endPress();
    s.motion.setChecked(true);
    const SpringSimulation on(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    double at = 0.0;
    for (double step : { 8.0, 16.0, 40.0, 60.0 }) {
        s.step(step);
        at += step;
        const double x = on.x(at / 1000.0);
        QCOMPARE(s.motion.position(), x);
        QCOMPARE(s.motion.thumbWidth(), 28.0 + (24.0 - 28.0) * x);
        QCOMPARE(s.motion.thumbHeight(), 28.0 + (24.0 - 28.0) * x);
    }
    s.step(1000);
    QCOMPARE(s.motion.thumbWidth(), 24.0);
}

void tst_SwitchSpring::pressCompletingOnTheWayHoldsTheSize_data()
{
    QTest::addColumn<int>("release");
    QTest::newRow("the tap is lost") << 0;
    QTest::newRow("the press ends") << 1;
    QTest::newRow("the value changes") << 2;
}

// A press that is held while the thumb is on its way makes it 28, and the size's spring is
// told so: Compose puts the animation of the size on the pressed size (Switch.kt:307-311).
// When the press ends the size goes on from 28 by the spring, without a step.
void tst_SwitchSpring::pressCompletingOnTheWayHoldsTheSize()
{
    QFETCH(int, release);
    Scene s(expressive);
    s.motion.setChecked(true);
    s.step(60);
    const SpringSimulation on(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    QVERIFY(s.motion.thumbWidth() > 17.0 && s.motion.thumbWidth() < 26.0);
    s.motion.beginPress(true);
    // the press timeout, then the 100 ms of the reaction
    s.step(100);
    s.step(100);
    QCOMPARE(s.motion.thumbWidth(), 28.0);
    // the place went on meanwhile, and is still on its way
    QCOMPARE(s.motion.position(), on.x(0.260));
    QVERIFY(s.motion.position() != 1.0);

    double target = 24.0;
    if (release == 0) {
        s.motion.loseTap();
    } else if (release == 1) {
        s.motion.endPress();
    } else {
        s.motion.endPress();
        s.motion.setChecked(false);
        target = 16.0;
    }
    QCOMPARE(s.motion.thumbWidth(), 28.0);
    const SpringSimulation size(Springs::expressiveFastSpatial, 28.0, target, 0.0, true);
    double at = 0.0;
    double last = 28.0;
    for (double step : { 1.0, 7.0, 16.0, 40.0, 60.0 }) {
        s.step(step);
        at += step;
        QCOMPARE(s.motion.thumbWidth(), size.x(at / 1000.0));
        QCOMPARE(s.motion.thumbHeight(), size.x(at / 1000.0));
        // no more than the spring goes in that time
        QVERIFY2(std::abs(s.motion.thumbWidth() - last) < 0.2 * step,
                 qPrintable(QString::number(s.motion.thumbWidth())));
        last = s.motion.thumbWidth();
    }
    s.step(1500);
    QCOMPARE(s.motion.thumbWidth(), target);
    QVERIFY(!s.motion.isAnimating());
}

// A finger that takes the thumb on its way moves the colors from where they are, by the way
// it goes, as the thumb: nothing steps when the drag begins. (The colors keep the source's
// 300 ms, so they are not where the thumb's spring is.)
void tst_SwitchSpring::dragOnTheWayKeepsTheColors()
{
    Scene s(expressive);
    const ColorScheme colors = ColorScheme::light();
    s.motion.setChecked(true);
    s.step(40);
    const SpringSimulation on(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const double place = on.x(0.040);
    const QColor before = s.motion.trackColor();
    QCOMPARE(before, SwitchMotion::mix(colors.surfaceContainerHighest(), colors.primary(),
                                       SwitchMotion::colorShareAt(40.0 / 300.0, false)));
    s.motion.beginPress(true);
    s.motion.beginDrag();
    QCOMPARE(s.motion.trackColor(), before);
    QCOMPARE(s.motion.position(), place);
    // a way of 2 of the 20: a tenth for the thumb and for the colors
    s.motion.moveDrag(2);
    QCOMPARE(s.motion.position(), place + 0.1);
    QCOMPARE(s.motion.trackColor(),
             SwitchMotion::mix(colors.surfaceContainerHighest(), colors.primary(),
                               SwitchMotion::colorShareAt(40.0 / 300.0 + 0.1, false)));
    // to the end: both are there
    s.motion.moveDrag(40);
    QCOMPARE(s.motion.position(), 1.0);
    QCOMPARE(s.motion.trackColor(), colors.primary());
}

void tst_SwitchSpring::madeCheckedIsThereAtOnce()
{
    Scene s(expressive, true);
    QCOMPARE(s.motion.position(), 1.0);
    QCOMPARE(s.motion.thumbWidth(), 24.0);
    QVERIFY(!s.motion.isAnimating());
    QVERIFY(!s.motion.usesSpring());
}

// A row of a list that becomes another row
void tst_SwitchSpring::settleEndsTheWay()
{
    Scene s(expressive);
    s.motion.setChecked(true);
    s.step(40);
    s.motion.settle();
    QCOMPARE(s.motion.position(), 1.0);
    QCOMPARE(s.motion.thumbWidth(), 24.0);
    QVERIFY(!s.motion.isAnimating());
    s.step(40);
    QCOMPARE(s.motion.position(), 1.0);
}

// The level and the scheme are asked when a way begins
void tst_SwitchSpring::levelChangesAtRunTime()
{
    Scene s(materialThree);
    Scene m(materialThree);
    s.motion.setChecked(true);
    m.motion.setChecked(true);
    QVERIFY(!s.motion.usesSpring());
    s.step(60);
    m.step(60);
    QCOMPARE(s.motion.position(), m.motion.position());
    s.step(300);
    m.step(300);

    // Material 3 Expressive, with the standard scheme of the scene
    s.theme()->setStyleVariant(Theme::Material3Expressive);
    QCOMPARE(s.motion.position(), 1.0);
    s.motion.setChecked(false);
    QVERIFY(s.motion.usesSpring());
    const SpringSimulation off(Springs::standardFastSpatial, 1.0, 0.0, 0.0, true);
    s.step(40);
    QCOMPARE(s.motion.position(), off.x(0.040));
    s.step(1000);
    QCOMPARE(s.motion.position(), 0.0);

    // the expressive scheme
    s.theme()->setMotionScheme(Theme::ExpressiveMotion);
    s.motion.setChecked(true);
    const SpringSimulation on(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    s.step(40);
    QCOMPARE(s.motion.position(), on.x(0.040));
    s.step(1000);

    // and Material 3 again: the way of tst_switchmotion.cpp
    s.theme()->setStyleVariant(Theme::Material3);
    m.motion.setChecked(false);
    s.motion.setChecked(false);
    QVERIFY(!s.motion.usesSpring());
    for (double step : { 15.0, 45.0, 90.0, 149.0, 1.0 }) {
        s.step(step);
        m.step(step);
        QCOMPARE(s.motion.position(), m.motion.position());
        QCOMPARE(s.motion.thumbWidth(), m.motion.thumbWidth());
        QCOMPARE(s.motion.thumbHeight(), m.motion.thumbHeight());
    }
    QVERIFY(!s.motion.isAnimating());
}

// With Material 3 a motion scheme changes nothing, and no spring is made
void tst_SwitchSpring::materialThreeHasNoSpring()
{
    Scene s(materialThree);
    SwitchMotion plain;
    plain.setColorScheme(ColorScheme::light());
    plain.componentComplete();
    QCoreApplication::processEvents();
    double now = 0.0;
    s.motion.setChecked(true);
    plain.setChecked(true);
    for (double step : { 15.0, 18.0, 27.0, 60.0, 70.0, 80.0, 29.0, 1.0 }) {
        s.step(step);
        plain.setClock(now += step);
        QCOMPARE(s.motion.position(), plain.position());
        QCOMPARE(s.motion.thumbWidth(), plain.thumbWidth());
        QVERIFY(!s.motion.usesSpring());
    }
    QVERIFY(!s.motion.isAnimating());
    s.motion.beginPress(true);
    s.motion.beginDrag();
    s.motion.moveDrag(5);
    s.motion.endDrag();
    s.step(400);
    QVERIFY(!s.motion.usesSpring());
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(&s.motion, false));
}

void tst_SwitchSpring::theThumbOfTheControl_data()
{
    QTest::addColumn<bool>("isExpressive");
    QTest::newRow("Material 3 Expressive") << true;
    QTest::newRow("Material 3") << false;
}

// The Switch of the style in a scene: its thumb is drawn where the spring is, beyond the end
// too, and the one of Material 3 beside it is the one it was
void tst_SwitchSpring::theThumbOfTheControl()
{
    QFETCH(bool, isExpressive);
    SteppedScene stepped(QByteArray("Item {\n    width: 120; height: 60\n")
                         + (isExpressive ? "    Theme.styleVariant: Theme.Material3Expressive\n"
                                         : "")
                         + "    Switch { objectName: \"switch\" }\n}");
    QVERIFY(stepped.isValid());
    QQuickItem *control = stepped.find(QStringLiteral("switch"));
    QVERIFY(control);
    QQuickItem *indicator = control->property("indicator").value<QQuickItem *>();
    QVERIFY(indicator);
    QQuickItem *thumb = indicator->property("thumbItem").value<QQuickItem *>();
    QQuickItem *track = indicator->property("trackItem").value<QQuickItem *>();
    auto *motion = indicator->property("motion").value<SwitchMotion *>();
    QVERIFY(thumb && track && motion);
    stepped.step(0);
    stepped.step(16);
    const auto middle = [thumb, track] { return thumb->x() + thumb->width() / 2.0 - track->x(); };
    QCOMPARE(middle(), 16.0);

    control->setProperty("checked", true);
    QCOMPARE(motion->usesSpring(), isExpressive);
    const SpringSimulation on(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    stepped.step(0);
    int elapsed = 0;
    double farthest = 0.0;
    for (int step : { 8, 8, 16, 32, 36, 40, 60 }) {
        stepped.step(step);
        elapsed += step;
        farthest = std::max(farthest, middle());
        if (isExpressive) {
            const double x = on.x(elapsed / 1000.0);
            QCOMPARE(middle(), 16.0 + 20.0 * x);
            QCOMPARE(thumb->width(), 16.0 + 8.0 * x);
            QCOMPARE(thumb->height(), 16.0 + 8.0 * x);
        } else {
            QCOMPARE(middle(), 16.0 + 20.0 * SwitchMotion::positionAt(elapsed / 300.0, false,
                                                                      false));
        }
    }
    // 139 ms: the spring is at its farthest, 0.095 of the way of 20 beyond the end
    if (isExpressive)
        QVERIFY2(farthest > 37.8 && farthest < 37.9, qPrintable(QString::number(farthest)));
    stepped.step(600);
    stepped.step(16);
    QCOMPARE(middle(), 36.0);
    QCOMPARE(thumb->width(), 24.0);
    QVERIFY(!motion->isAnimating());
}

// The level goes back to Material 3 while a way of Material 3 Expressive runs, and the value
// changes then: the way that began with springs ends with springs, from what is shown and
// with the velocity it has. At rest the springs are gone, and the next way is Material 3's.
void tst_SwitchSpring::backToMaterialThreeOnTheWay()
{
    Scene s(expressive);
    s.motion.setChecked(true);
    s.step(40);
    const SpringSimulation on(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    QCOMPARE(s.motion.position(), on.x(0.040));
    s.theme()->setStyleVariant(Theme::Material3);
    s.motion.setChecked(false);
    QVERIFY(s.motion.usesSpring());
    QCOMPARE(s.motion.position(), on.x(0.040));
    const SpringSimulation off(Springs::expressiveFastSpatial, on.x(0.040), 0.0, on.dx(0.040),
                               true);
    s.step(8);
    QCOMPARE(s.motion.position(), off.x(0.008));
    s.step(1500);
    QCOMPARE(s.motion.position(), 0.0);
    s.motion.setChecked(true);
    QVERIFY(!s.motion.usesSpring());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SwitchSpring>(argc, argv);
}

#include "tst_switchspring.moc"
