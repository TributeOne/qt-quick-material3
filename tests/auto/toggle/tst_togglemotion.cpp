// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "color/colormath.h"
#include "motion/easings.h"
#include "toggle/togglemotion.h"

#include <QtCore/QAbstractAnimation>
#include <QtTest/QSignalSpy>

using Material3::ColorScheme;
using Material3::Cubic;
using Material3::ToggleMotion;
using Material3::withOpacity;

// What a check box and a radio button have in common, at moments, on the test's own clock
// (ink/steppedscene.h): TG is flutter: widgets/toggleable.dart. How the two draw it is in
// checkbox/tst_checkboxmotion.cpp and radio/tst_radiobutton.cpp.
class tst_ToggleMotion : public QObject
{
    Q_OBJECT

private slots:
    void curves();
    void overlay_data();
    void overlay();
    void shownAtOnce();
    void onAndOff();
    void turnsOnTheWay();
    void partly();
    void reaction();
    void startsWhileAnotherMoves();
    void endsInAHandler();
    void restsWithoutAClock();
};

static const Cubic easeIn { 0.42, 0.0, 1.0, 1.0 };
static const Cubic easeOut { 0.0, 0.0, 0.58, 1.0 };
static const Cubic fastOutSlowIn { 0.4, 0.0, 0.2, 1.0 };

// The source searches its curves to 0.001 of the time
static constexpr double curveTolerance = 0.003;

static bool near(double value, double expected)
{
    if (qAbs(value - expected) < curveTolerance)
        return true;
    qWarning("%f, expected %f", value, expected);
    return false;
}

// A scene keeps the animation driver going
static const QByteArray scene = "Item { width: 20; height: 20 }";

void tst_ToggleMotion::curves()
{
    for (double t = 0.0; t <= 1.0; t += 0.05) {
        QVERIFY(near(ToggleMotion::positionAt(t, false), easeIn.transform(t)));
        QVERIFY(near(ToggleMotion::positionAt(t, true), easeOut.transform(t)));
        QVERIFY(near(ToggleMotion::reactionAt(t), fastOutSlowIn.transform(t)));
    }
    for (const double end : { 0.0, 1.0 }) {
        QCOMPARE(ToggleMotion::positionAt(end, false), end);
        QCOMPARE(ToggleMotion::positionAt(end, true), end);
        QCOMPARE(ToggleMotion::reactionAt(end), end);
    }
}

void tst_ToggleMotion::overlay_data()
{
    QTest::addColumn<QString>("states"); // selected, hovered, focused, pressed, error
    QTest::addColumn<QString>("role");
    QTest::addColumn<double>("opacity");

    // generated/checkbox_defaults_m3.g.dart:85-121, generated/radio_defaults_m3.g.dart:52-77
    QTest::newRow("none") << "" << "" << 0.0;
    QTest::newRow("selected") << "s" << "" << 0.0;
    QTest::newRow("hovered") << "h" << "onSurface" << 0.08;
    QTest::newRow("focused") << "f" << "onSurface" << 0.1;
    QTest::newRow("pressed") << "p" << "primary" << 0.1;
    QTest::newRow("all") << "hfp" << "primary" << 0.1;
    QTest::newRow("hovered and focused") << "hf" << "onSurface" << 0.08;
    QTest::newRow("selected, hovered") << "sh" << "primary" << 0.08;
    QTest::newRow("selected, focused") << "sf" << "primary" << 0.1;
    QTest::newRow("selected, pressed") << "shp" << "onSurface" << 0.1;
    QTest::newRow("error, hovered") << "eh" << "error" << 0.08;
    QTest::newRow("error, focused") << "esf" << "error" << 0.1;
    QTest::newRow("error, pressed") << "ehp" << "error" << 0.1;
}

void tst_ToggleMotion::overlay()
{
    QFETCH(QString, states);
    QFETCH(QString, role);
    QFETCH(double, opacity);
    const ColorScheme colors;
    const auto has = [&states](char state) { return states.contains(QLatin1Char(state)); };
    const QColor color = ToggleMotion::overlayColor(colors, has('s'), has('h'), has('f'),
                                                    has('p'), has('e'));
    const QColor base = role == "primary" ? colors.primary()
            : role == "error"             ? colors.error()
                                          : colors.onSurface();
    QCOMPARE(color, role.isEmpty() ? QColor(0, 0, 0, 0) : withOpacity(base, opacity));
}

// initState (TG:150-182): the value and the fades that are there when it is made have no way
void tst_ToggleMotion::shownAtOnce()
{
    ToggleMotion motion;
    motion.setCheckState(Qt::Checked);
    motion.setFocused(true);
    QCOMPARE(motion.position(), 0.0);
    motion.componentComplete();
    QCOMPARE(motion.position(), 1.0);
    QVERIFY(motion.isReactionShown());
    QCOMPARE(motion.reactionRadius(), 20.0);
    QCOMPARE(motion.reactionColor(),
             ToggleMotion::overlayColor(motion.colorScheme(), true, false, true, false, false));
}

void tst_ToggleMotion::onAndOff()
{
    SteppedScene stepped(scene);
    ToggleMotion motion;
    motion.componentComplete();
    QSignalSpy moved(&motion, &ToggleMotion::positionChanged);
    for (const Qt::CheckState state : { Qt::Checked, Qt::Unchecked }) {
        const bool on = state == Qt::Checked;
        motion.setCheckState(state);
        stepped.step(0);
        QCOMPARE(motion.position(), on ? 0.0 : 1.0);
        for (int time = 40; time <= 200; time += 40) {
            stepped.step(40);
            const double t = time / 200.0;
            QVERIFY(near(motion.position(),
                         on ? easeIn.transform(t) : easeOut.transform(1.0 - t)));
        }
        QCOMPARE(motion.position(), on ? 1.0 : 0.0);
    }
    QCOMPARE(moved.size(), 10);
    // at rest
    stepped.step(100);
    QCOMPARE(moved.size(), 10);
}

// The way back takes the share that is left, along the curve the way began with, until it
// rests (flutter: animation/animations.dart:424-434)
void tst_ToggleMotion::turnsOnTheWay()
{
    SteppedScene stepped(scene);
    ToggleMotion motion;
    motion.componentComplete();
    motion.setCheckState(Qt::Checked);
    stepped.step(0);
    stepped.step(120);
    motion.setCheckState(Qt::Unchecked);
    stepped.step(60);
    QVERIFY(near(motion.position(), easeIn.transform(0.3)));
    stepped.step(60);
    QCOMPARE(motion.position(), 0.0);
    motion.setCheckState(Qt::Checked);
    stepped.step(0);
    stepped.step(200);
    motion.setCheckState(Qt::Unchecked);
    stepped.step(0);
    stepped.step(60);
    QVERIFY(near(motion.position(), easeOut.transform(0.7)));
}

// A value of null starts again from 0 (TG:189-199)
void tst_ToggleMotion::partly()
{
    SteppedScene stepped(scene);
    ToggleMotion motion;
    motion.setCheckState(Qt::Checked);
    motion.componentComplete();
    motion.setCheckState(Qt::PartiallyChecked);
    QCOMPARE(motion.position(), 0.0);
    stepped.step(0);
    stepped.step(100);
    QVERIFY(near(motion.position(), easeIn.transform(0.5)));
    stepped.step(100);
    QCOMPARE(motion.position(), 1.0);
}

// The press grows the circle in 100 ms (TG:228-259); a hover has all of it at once and fades
// in within 50 ms (TG:636-642)
void tst_ToggleMotion::reaction()
{
    SteppedScene stepped(scene);
    ToggleMotion motion;
    motion.componentComplete();
    QVERIFY(!motion.isReactionShown());
    motion.setPressed(true);
    QVERIFY(motion.isReactionShown());
    QCOMPARE(motion.reactionRadius(), 0.0);
    stepped.step(0);
    stepped.step(50);
    QVERIFY(near(motion.reactionRadius() / 20.0, fastOutSlowIn.transform(0.5)));
    motion.setPressed(false);
    stepped.step(20);
    QVERIFY(near(motion.reactionRadius() / 20.0, fastOutSlowIn.transform(0.3)));
    stepped.step(30);
    QVERIFY(!motion.isReactionShown());

    const ColorScheme colors = motion.colorScheme();
    motion.setHovered(true);
    QCOMPARE(motion.reactionRadius(), 20.0);
    QCOMPARE(motion.reactionColor(), withOpacity(colors.primary(), 0.1));
    stepped.step(0);
    stepped.step(25);
    const double half = fastOutSlowIn.transform(0.5);
    QVERIFY(near(motion.reactionColor().redF(),
                 colors.primary().redF() * (1.0 - half) + colors.onSurface().redF() * half));
    stepped.step(25);
    QCOMPARE(motion.reactionColor(), withOpacity(colors.onSurface(), 0.08));
    motion.setHovered(false);
    // the press's share of the radius, which is none, for the rest of the fade
    QCOMPARE(motion.reactionRadius(), 0.0);
    QVERIFY(motion.isReactionShown());
    stepped.step(0);
    stepped.step(50);
    QVERIFY(!motion.isReactionShown());
}

// One clock for all: each has its own time on it
void tst_ToggleMotion::startsWhileAnotherMoves()
{
    SteppedScene stepped(scene);
    ToggleMotion first;
    ToggleMotion second;
    first.componentComplete();
    second.componentComplete();
    first.setCheckState(Qt::Checked);
    stepped.step(0);
    stepped.step(80);
    second.setCheckState(Qt::Checked);
    stepped.step(80);
    QVERIFY(near(first.position(), easeIn.transform(0.8)));
    QVERIFY(near(second.position(), easeIn.transform(0.4)));
    stepped.step(80);
    QCOMPARE(first.position(), 1.0);
    QVERIFY(near(second.position(), easeIn.transform(0.8)));
    stepped.step(80);
    QCOMPARE(second.position(), 1.0);
}

// A toggle goes while the clock tells the time, and another begins
void tst_ToggleMotion::endsInAHandler()
{
    SteppedScene stepped(scene);
    ToggleMotion first;
    auto second = std::make_unique<ToggleMotion>();
    ToggleMotion third;
    for (ToggleMotion *motion : { &first, second.get(), &third })
        motion->componentComplete();
    connect(&first, &ToggleMotion::positionChanged, this, [&] {
        second.reset();
        third.setCheckState(Qt::Checked);
    });
    first.setCheckState(Qt::Checked);
    second->setCheckState(Qt::Checked);
    stepped.step(0);
    stepped.step(40);
    QVERIFY(!second);
    stepped.step(160);
    QCOMPARE(first.position(), 1.0);
    stepped.step(40);
    QCOMPARE(third.position(), 1.0);
}

void tst_ToggleMotion::restsWithoutAClock()
{
    const auto running = [] {
        int count = 0;
        const auto animations = qApp->findChildren<QAbstractAnimation *>();
        for (const QAbstractAnimation *animation : animations)
            count += animation->state() == QAbstractAnimation::Running;
        return count;
    };
    SteppedScene stepped(scene);
    ToggleMotion motion;
    ToggleMotion other;
    motion.componentComplete();
    other.componentComplete();
    QCOMPARE(running(), 0);
    motion.setCheckState(Qt::Checked);
    other.setHovered(true);
    QCOMPARE(running(), 1);
    stepped.step(0);
    stepped.step(200);
    QCOMPARE(running(), 0);
    // also when the last one goes on its way
    {
        ToggleMotion gone;
        gone.componentComplete();
        gone.setCheckState(Qt::Checked);
        QCOMPARE(running(), 1);
    }
    stepped.step(0);
    stepped.step(10);
    QCOMPARE(running(), 0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ToggleMotion>(argc, argv);
}

#include "tst_togglemotion.moc"
