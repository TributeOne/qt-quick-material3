// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"
#include "toggle/togglemotion.h"

#include <QtQml/qqml.h>
#include <QtTest/QSignalSpy>

#include <algorithm>
#include <memory>

using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;
using Material3::ToggleMotion;

// What moves in a check box of Material 3 Expressive, as numbers: how much of the mark is
// drawn and the mark between the check and the dash by the default spatial spring of the
// theme's motion scheme, the colors of the box, the side and the mark by its default effects
// spring, and by the fast one when the box is unchecked, with the mark held for 100 ms then
// (compose material3: Checkbox.kt:530-582, 976-996), where the check box of Material 3 has
// 200 ms and its curves. The numbers expected are those of the part's SpringSimulation for
// the springs of Springs, on the stepped clock (ink/steppedscene.h).
class tst_CheckBoxSpring : public QObject
{
    Q_OBJECT

private slots:
    void checkingFollowsItsSprings_data();
    void checkingFollowsItsSprings();
    void uncheckingHoldsTheMarkAndFadesFast_data();
    void uncheckingHoldsTheMarkAndFadesFast();
    void markGoesBeyondItsEndAndIsDrawnToIt();
    void restsOnTheEnds_data();
    void restsOnTheEnds();
    void turnsRoundWithItsVelocity();
    void checkedAgainWhileTheMarkIsHeld();
    void morphsBetweenCheckAndDash_data();
    void morphsBetweenCheckAndDash();
    void dashFromOffIsThereAtOnce();
    void madeCheckedIsThereAtOnce();
    void levelChangesAtRunTime();
    void levelChangesOnTheWay();
    void destroyedOnTheWay();
    void backToMaterialThreeOnTheWay();
    void becomingEnabledIsAtOnce();
    void materialThreeHasNoSprings();
    void theCheckBoxOfTheStyle();
    void disabledBoxHasItsColorsAtOnce();
    void markRunsToItsEndWithoutAStep();
};

static const char expressive[] = "Theme.styleVariant: Theme.Material3Expressive";
static const char expressiveStandard[] = "Theme.styleVariant: Theme.Material3Expressive; "
                                         "Theme.motionScheme: Theme.StandardMotion";
static const char materialThree[] = "Theme.motionScheme: Theme.StandardMotion";

static void schemes()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spatial");
    QTest::addColumn<SpringDescription>("effects");
    QTest::addColumn<SpringDescription>("fastEffects");
    QTest::newRow("expressive") << QByteArray(expressive) << Springs::expressiveDefaultSpatial
                                << Springs::expressiveDefaultEffects
                                << Springs::expressiveFastEffects;
    QTest::newRow("standard") << QByteArray(expressiveStandard)
                              << Springs::standardDefaultSpatial
                              << Springs::standardDefaultEffects
                              << Springs::standardFastEffects;
}

// A check box's motion at rest below an item with a theme, on the stepped clock
struct Scene
{
    explicit Scene(const char *theme, Qt::CheckState state = Qt::Unchecked)
        : stepped(QByteArray("Item { width: 20; height: 20; ") + theme + " }")
        , motion(new ToggleMotion(stepped.root()))
    {
        motion->classBegin();
        motion->setCheckState(state);
        motion->componentComplete();
        stepped.step(0);
    }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(stepped.root(), false));
    }

    SteppedScene stepped;
    std::unique_ptr<ToggleMotion> motion;
};

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

void tst_CheckBoxSpring::checkingFollowsItsSprings_data()
{
    schemes();
}

void tst_CheckBoxSpring::checkingFollowsItsSprings()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    Scene s(theme.constData());
    QVERIFY(!s.motion->usesSprings());
    QCOMPARE(s.motion->markValue(), 0.0);
    QCOMPARE(s.motion->boxValue(), 0.0);
    s.motion->setCheckState(Qt::Checked);
    QVERIFY(s.motion->usesSprings());
    QCOMPARE(s.motion->markValue(), 0.0);
    QCOMPARE(s.motion->morphValue(), 0.0);
    QCOMPARE(s.motion->boxValue(), 0.0);

    const SpringSimulation mark(spatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation color(effects, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    int at = 0;
    for (int step : steps) {
        s.stepped.step(step);
        at += step;
        QCOMPARE(s.motion->markValue(), mark.x(at / 1000.0));
        QCOMPARE(s.motion->boxValue(), color.x(at / 1000.0));
        QCOMPARE(s.motion->sideValue(), color.x(at / 1000.0));
        QCOMPARE(s.motion->checkValue(), color.x(at / 1000.0));
        QCOMPARE(s.motion->morphValue(), 0.0);
    }
}

void tst_CheckBoxSpring::uncheckingHoldsTheMarkAndFadesFast_data()
{
    schemes();
}

// snap(delayMillis = 100) of the mark, and the box out by the fast effects spring
// (Checkbox.kt:538, 556, 976-980)
void tst_CheckBoxSpring::uncheckingHoldsTheMarkAndFadesFast()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, fastEffects);
    Scene s(theme.constData(), Qt::Checked);
    QCOMPARE(s.motion->markValue(), 1.0);
    s.motion->setCheckState(Qt::Unchecked);
    QVERIFY(s.motion->usesSprings());
    const SpringSimulation color(fastEffects, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    int at = 0;
    for (int step : { 8, 8, 9, 16, 33, 25 }) {
        s.stepped.step(step);
        at += step;
        QCOMPARE(s.motion->markValue(), 1.0);
        QCOMPARE(s.motion->boxValue(), color.x(at / 1000.0));
        QCOMPARE(s.motion->checkValue(), color.x(at / 1000.0));
    }
    QCOMPARE(at, 99);
    s.stepped.step(1);
    QCOMPARE(s.motion->markValue(), 0.0);
    QCOMPARE(s.motion->morphValue(), 0.0);

    // a dash is held as a dash
    Scene d(theme.constData(), Qt::PartiallyChecked);
    QCOMPARE(d.motion->morphValue(), 1.0);
    d.motion->setCheckState(Qt::Unchecked);
    d.stepped.step(0);
    d.stepped.step(99);
    QCOMPARE(d.motion->morphValue(), 1.0);
    QCOMPARE(d.motion->markValue(), 1.0);
    d.stepped.step(1);
    QCOMPARE(d.motion->morphValue(), 0.0);
    QCOMPARE(d.motion->markValue(), 0.0);
}

// The spring of the expressive scheme goes beyond 1; the number is the spring's, and what is
// drawn of the mark ends at its end (the control's test below)
void tst_CheckBoxSpring::markGoesBeyondItsEndAndIsDrawnToIt()
{
    Scene s(expressive);
    s.motion->setCheckState(Qt::Checked);
    s.stepped.step(0);
    double highest = 0.0;
    double color = 0.0;
    for (int i = 0; i < 700; ++i) {
        s.stepped.step(1);
        highest = std::max(highest, s.motion->markValue());
        color = std::max(color, s.motion->boxValue());
    }
    // exp(-pi ratio / sqrt(1 - ratio^2)) of the way, the damping ratio 0.8
    QVERIFY2(highest > 1.014 && highest < 1.016, qPrintable(QString::number(highest, 'g', 10)));
    QCOMPARE(color, 1.0);
}

void tst_CheckBoxSpring::restsOnTheEnds_data()
{
    schemes();
}

void tst_CheckBoxSpring::restsOnTheEnds()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    Scene s(theme.constData());
    s.motion->setCheckState(Qt::Checked);
    s.stepped.step(0);
    const int done = SpringMotion::restTime(spatial, 0.0, 1.0, 0.0);
    const int faded = SpringMotion::restTime(effects, 0.0, 1.0, 0.0);
    QVERIFY2(done > 200 && done > faded && done < 900,
             qPrintable(QStringLiteral("%1 %2").arg(done).arg(faded)));
    QSignalSpy spy(s.motion.get(), &ToggleMotion::springsChanged);
    for (int i = 0; i < done - 1; ++i)
        s.stepped.step(1);
    QVERIFY(s.motion->markValue() != 1.0);
    QCOMPARE(s.motion->boxValue(), 1.0);
    s.stepped.step(1);
    QCOMPARE(s.motion->markValue(), 1.0);
    const int told = spy.count();
    // at rest nothing is told any more
    s.stepped.step(100);
    s.stepped.step(100);
    QCOMPARE(spy.count(), told);
    QVERIFY(s.motion->usesSprings());
}

// A value that changes on the way: the colors turn round with the velocity they have, by the
// spring of the new end
void tst_CheckBoxSpring::turnsRoundWithItsVelocity()
{
    Scene s(expressive);
    s.motion->setCheckState(Qt::Checked);
    s.stepped.step(0);
    s.stepped.step(20);
    const SpringSimulation in(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    const SpringSimulation mark(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0, true);
    QCOMPARE(s.motion->boxValue(), in.x(0.020));
    const double held = mark.x(0.020);
    QVERIFY(held > 0.01 && held < 0.5);
    s.motion->setCheckState(Qt::Unchecked);
    // from what is shown
    QCOMPARE(s.motion->boxValue(), in.x(0.020));
    QCOMPARE(s.motion->markValue(), held);
    const SpringSimulation out(Springs::expressiveFastEffects, in.x(0.020), 0.0, in.dx(0.020),
                               true);
    QVERIFY(in.dx(0.020) > 1.0);
    s.stepped.step(16);
    QCOMPARE(s.motion->boxValue(), std::clamp(out.x(0.016), 0.0, 1.0));
    // it still rises for a moment
    QVERIFY(s.motion->boxValue() > in.x(0.020));
    // the mark is held where it was drawn to
    QCOMPARE(s.motion->markValue(), held);
    s.stepped.step(84);
    QCOMPARE(s.motion->markValue(), 0.0);
    s.stepped.step(600);
    QCOMPARE(s.motion->boxValue(), 0.0);
    QCOMPARE(s.motion->checkValue(), 0.0);
}

// Checked again within the 100 ms: the mark is not taken away, and the colors come back from
// where they are
void tst_CheckBoxSpring::checkedAgainWhileTheMarkIsHeld()
{
    Scene s(expressive, Qt::Checked);
    s.motion->setCheckState(Qt::Unchecked);
    s.stepped.step(0);
    s.stepped.step(40);
    const SpringSimulation out(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    QCOMPARE(s.motion->checkValue(), out.x(0.040));
    s.motion->setCheckState(Qt::Checked);
    QCOMPARE(s.motion->markValue(), 1.0);
    QCOMPARE(s.motion->checkValue(), out.x(0.040));
    const SpringSimulation in(Springs::expressiveDefaultEffects, out.x(0.040), 1.0,
                              out.dx(0.040), true);
    s.stepped.step(30);
    QCOMPARE(s.motion->checkValue(), std::clamp(in.x(0.030), 0.0, 1.0));
    QCOMPARE(s.motion->markValue(), 1.0);
    s.stepped.step(200);
    QCOMPARE(s.motion->markValue(), 1.0);
    s.stepped.step(600);
    QCOMPARE(s.motion->checkValue(), 1.0);
}

void tst_CheckBoxSpring::morphsBetweenCheckAndDash_data()
{
    schemes();
}

// Between on and partly checked by the default spatial spring, in both directions
// (Checkbox.kt:557), kept between its two ends
void tst_CheckBoxSpring::morphsBetweenCheckAndDash()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    Scene s(theme.constData(), Qt::Checked);
    s.motion->setCheckState(Qt::PartiallyChecked);
    QCOMPARE(s.motion->morphValue(), 0.0);
    const SpringSimulation toDash(spatial, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    int at = 0;
    for (int step : steps) {
        s.stepped.step(step);
        at += step;
        QCOMPARE(s.motion->morphValue(), std::clamp(toDash.x(at / 1000.0), 0.0, 1.0));
        QCOMPARE(s.motion->markValue(), 1.0);
        QCOMPARE(s.motion->boxValue(), 1.0);
    }
    s.stepped.step(1500);
    QCOMPARE(s.motion->morphValue(), 1.0);

    s.motion->setCheckState(Qt::Checked);
    const SpringSimulation toCheck(spatial, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(48);
    QCOMPARE(s.motion->morphValue(), toCheck.x(0.048));
    // turned round on the way, with the velocity
    s.motion->setCheckState(Qt::PartiallyChecked);
    const SpringSimulation again(spatial, toCheck.x(0.048), 1.0, toCheck.dx(0.048), true);
    s.stepped.step(24);
    QCOMPARE(s.motion->morphValue(), std::clamp(again.x(0.024), 0.0, 1.0));
}

// snap() of the morph from off (Checkbox.kt:555)
void tst_CheckBoxSpring::dashFromOffIsThereAtOnce()
{
    Scene s(expressive);
    s.motion->setCheckState(Qt::PartiallyChecked);
    QCOMPARE(s.motion->morphValue(), 1.0);
    const SpringSimulation mark(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(40);
    QCOMPARE(s.motion->morphValue(), 1.0);
    QCOMPARE(s.motion->markValue(), mark.x(0.040));
}

void tst_CheckBoxSpring::madeCheckedIsThereAtOnce()
{
    Scene s(expressive, Qt::Checked);
    QVERIFY(!s.motion->usesSprings());
    QCOMPARE(s.motion->position(), 1.0);
    QCOMPARE(s.motion->markValue(), 1.0);
    QCOMPARE(s.motion->boxValue(), 1.0);
    QCOMPARE(s.motion->checkValue(), 1.0);
}

// The level and the scheme are asked when the value changes
void tst_CheckBoxSpring::levelChangesAtRunTime()
{
    Scene s(materialThree);
    Scene m(materialThree);
    s.motion->setCheckState(Qt::Checked);
    m.motion->setCheckState(Qt::Checked);
    QVERIFY(!s.motion->usesSprings());
    s.stepped.step(0);
    s.stepped.step(120);
    QCOMPARE(s.motion->position(), m.motion->position());
    s.stepped.step(300);

    s.theme()->setStyleVariant(Theme::Material3Expressive);
    QVERIFY(!s.motion->usesSprings());
    s.motion->setCheckState(Qt::Unchecked);
    m.motion->setCheckState(Qt::Unchecked);
    QVERIFY(s.motion->usesSprings());
    const SpringSimulation out(Springs::standardFastEffects, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(24);
    QCOMPARE(s.motion->boxValue(), out.x(0.024));
    // the position of the other level goes on beside the springs
    QCOMPARE(s.motion->position(), m.motion->position());
    s.stepped.step(900);

    s.theme()->setMotionScheme(Theme::ExpressiveMotion);
    s.motion->setCheckState(Qt::Checked);
    m.motion->setCheckState(Qt::Checked);
    const SpringSimulation mark(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(40);
    QCOMPARE(s.motion->markValue(), mark.x(0.040));
    s.stepped.step(1500);

    s.theme()->setStyleVariant(Theme::Material3);
    QSignalSpy spy(s.motion.get(), &ToggleMotion::springsChanged);
    s.motion->setCheckState(Qt::Unchecked);
    m.motion->setCheckState(Qt::Unchecked);
    QVERIFY(!s.motion->usesSprings());
    QCOMPARE(spy.count(), 1);
    s.stepped.step(0);
    for (int step : { 15, 45, 60, 80, 1, 100 }) {
        s.stepped.step(step);
        QCOMPARE(s.motion->position(), m.motion->position());
    }
    QCOMPARE(spy.count(), 1);
}

// The level changes while the box of Material 3 is on its way, and the value changes then:
// each spring begins with what is shown, not with an end
void tst_CheckBoxSpring::levelChangesOnTheWay()
{
    Scene s(materialThree);
    s.motion->setCheckState(Qt::Checked);
    s.stepped.step(0);
    s.stepped.step(60);
    const double t = s.motion->position();
    QVERIFY2(t > 0.05 && t < 0.2, qPrintable(QString::number(t)));
    s.theme()->setStyleVariant(Theme::Material3Expressive);
    s.motion->setCheckState(Qt::Unchecked);
    QVERIFY(s.motion->usesSprings());
    // the fill over the first quarter, the side over the first half, no mark yet, and the
    // mark's color that of a checked box (checkbox.dart:772-776, 885-895, 639-643)
    QCOMPARE(s.motion->boxValue(), 4.0 * t);
    QCOMPARE(s.motion->sideValue(), t);
    QCOMPARE(s.motion->markValue(), 0.0);
    QCOMPARE(s.motion->checkValue(), 1.0);
    const SpringSimulation box(Springs::standardFastEffects, 4.0 * t, 0.0, 0.0, true);
    const SpringSimulation side(Springs::standardFastEffects, t, 0.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(24);
    QCOMPARE(s.motion->boxValue(), box.x(0.024));
    QCOMPARE(s.motion->sideValue(), side.x(0.024));
    s.stepped.step(1500);
    QCOMPARE(s.motion->boxValue(), 0.0);

    // on the second half of its way: the mark as far as it is drawn
    Scene u(materialThree);
    u.motion->setCheckState(Qt::Checked);
    u.stepped.step(0);
    u.stepped.step(170);
    const double late = u.motion->position();
    QVERIFY2(late > 0.6 && late < 0.95, qPrintable(QString::number(late)));
    u.theme()->setStyleVariant(Theme::Material3Expressive);
    u.motion->setCheckState(Qt::PartiallyChecked);
    QCOMPARE(u.motion->markValue(), (late - 0.5) * 2.0);
    QCOMPARE(u.motion->boxValue(), 1.0);
    QCOMPARE(u.motion->sideValue(), 1.0);
    QCOMPARE(u.motion->morphValue(), 0.0);

    // from the check to the dash, half the way: the check is drawn back
    Scene v(materialThree, Qt::Checked);
    v.motion->setCheckState(Qt::PartiallyChecked);
    v.stepped.step(0);
    v.stepped.step(80);
    const double morph = v.motion->position();
    QVERIFY2(morph > 0.05 && morph < 0.5, qPrintable(QString::number(morph)));
    v.theme()->setStyleVariant(Theme::Material3Expressive);
    v.motion->setCheckState(Qt::Checked);
    QCOMPARE(v.motion->morphValue(), morph);
    QCOMPARE(v.motion->markValue(), 1.0);
}

void tst_CheckBoxSpring::destroyedOnTheWay()
{
    Scene s(expressive);
    s.motion->setCheckState(Qt::Checked);
    s.stepped.step(0);
    s.stepped.step(30);
    QVERIFY(s.motion->usesSprings());
    s.motion.reset();
    s.stepped.step(16);
    s.stepped.step(600);

    Scene held(expressive, Qt::Checked);
    held.motion->setCheckState(Qt::Unchecked);
    held.stepped.step(0);
    held.stepped.step(30);
    held.motion.reset();
    held.stepped.step(200);
}

// With Material 3 a motion scheme changes nothing, and no spring is made
void tst_CheckBoxSpring::materialThreeHasNoSprings()
{
    Scene s(materialThree);
    ToggleMotion plain;
    plain.classBegin();
    plain.componentComplete();
    QSignalSpy spy(s.motion.get(), &ToggleMotion::springsChanged);
    for (Qt::CheckState state : { Qt::Checked, Qt::PartiallyChecked, Qt::Unchecked }) {
        s.motion->setCheckState(state);
        plain.setCheckState(state);
        s.stepped.step(0);
        for (int step : { 15, 45, 60, 79, 1, 100 }) {
            s.stepped.step(step);
            QCOMPARE(s.motion->position(), plain.position());
            QVERIFY(!s.motion->usesSprings());
            QCOMPARE(s.motion->markValue(), state != Qt::Unchecked ? 1.0 : 0.0);
            QCOMPARE(s.motion->morphValue(), state == Qt::PartiallyChecked ? 1.0 : 0.0);
        }
    }
    QCOMPARE(spy.count(), 0);
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(s.motion.get(), false));
}

static QList<QPointF> points(const QObject *indicator)
{
    QList<QPointF> result;
    const QVariant value = indicator->property("markPoints");
    if (value.canConvert<QList<QPointF>>())
        return value.value<QList<QPointF>>();
    for (const QVariant &point : value.toList())
        result.append(point.toPointF());
    return result;
}

static QByteArray controlScene(const char *more = "")
{
    return QByteArray("import QtQuick.Controls\n"
                      "Item { id: root; width: 100; height: 100\n"
                      "Theme.platform: Theme.MacOS\n"
                      "Theme.brightness: Theme.Light\n"
                      "Theme.styleVariant: Theme.Material3Expressive\n"
                      "CheckBox { objectName: \"checkBox\"; x: 50; y: 50; ")
            + more + " }\n}";
}

// The style's CheckBox: the fill, the side and the mark are drawn as the springs say, the
// mark from the begin of the way and not beyond its end
void tst_CheckBoxSpring::theCheckBoxOfTheStyle()
{
    SteppedScene stepped(controlScene());
    QVERIFY(stepped.isValid());
    QQuickItem *control = stepped.find(QStringLiteral("checkBox"));
    QVERIFY(control);
    QQuickItem *indicator = control->property("indicator").value<QQuickItem *>();
    QVERIFY(indicator);
    auto *motion = indicator->findChild<ToggleMotion *>();
    QVERIFY(motion);
    QVERIFY(!motion->usesSprings());
    QQuickItem *box = indicator->property("boxItem").value<QQuickItem *>();
    QQuickItem *side = indicator->property("sideItem").value<QQuickItem *>();
    QQuickItem *mark = indicator->property("checkItem").value<QQuickItem *>();
    QVERIFY(box && side && mark);
    QCOMPARE(box->property("color").value<QColor>().alpha(), 0);
    QVERIFY(!mark->isVisible());
    stepped.step(0);
    stepped.step(16);

    control->setProperty("checked", true);
    QVERIFY(motion->usesSprings());
    const SpringSimulation drawn(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation color(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    stepped.step(0);
    stepped.step(40);
    const double c = color.x(0.040);
    const double f = drawn.x(0.040);
    QVERIFY(f > 0.05 && f < 0.5);
    // primary #6750a4 from transparent black, by the source's Color.lerp
    const QColor fill = box->property("color").value<QColor>();
    QVERIFY2(qAbs(fill.alphaF() - c) < 0.003, qPrintable(fill.name(QColor::HexArgb)));
    QVERIFY2(qAbs(fill.redF() - c * 0x67 / 255.0) < 0.003, qPrintable(fill.name()));
    QVERIFY(qAbs(indicator->property("sideWidth").toReal() - 2.0 * (1.0 - c)) < 1e-9);
    QVERIFY(side->isVisible());
    QVERIFY(mark->isVisible());
    // the first stroke of the check, from its begin (checkbox.dart:830-837)
    const double origin = 11.0;
    const QPointF start(origin + 18 * 0.15, origin + 18 * 0.45);
    const QPointF mid(origin + 18 * 0.4, origin + 18 * 0.7);
    const QPointF end(origin + 18 * 0.85, origin + 18 * 0.25);
    QList<QPointF> line = points(indicator);
    QCOMPARE(line.size(), 2);
    QCOMPARE(line.at(0), start);
    QVERIFY(qAbs(line.at(1).x() - (start.x() + (mid.x() - start.x()) * 2.0 * f)) < 1e-9);
    const QColor stroke = indicator->property("checkColor").value<QColor>();
    QVERIFY2(qAbs(stroke.alphaF() - c) < 0.003, qPrintable(stroke.name(QColor::HexArgb)));

    // beyond 1 the mark ends at its end
    int beyond = 0;
    for (int i = 0; i < 400; ++i) {
        stepped.step(1);
        if (motion->markValue() > 1.0) {
            ++beyond;
            line = points(indicator);
            QCOMPARE(line.size(), 3);
            QCOMPARE(line.at(2), end);
        }
    }
    QVERIFY(beyond > 20);
    stepped.step(1500);
    stepped.step(16);
    QCOMPARE(box->property("color").value<QColor>(), QColor(0x67, 0x50, 0xa4));
    QVERIFY(!side->isVisible());
    QCOMPARE(points(indicator).at(2), end);

    // unchecked: the mark stays for 100 ms while its color fades, then it is gone
    control->setProperty("checked", false);
    const SpringSimulation out(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    stepped.step(0);
    stepped.step(40);
    QVERIFY(mark->isVisible());
    QCOMPARE(points(indicator).size(), 3);
    const QColor fading = indicator->property("checkColor").value<QColor>();
    QVERIFY2(qAbs(fading.alphaF() - out.x(0.040)) < 0.003,
             qPrintable(fading.name(QColor::HexArgb)));
    stepped.step(60);
    QVERIFY(points(indicator).isEmpty());
    QVERIFY(!mark->isVisible());
    stepped.step(1500);
    stepped.step(16);
    QCOMPARE(box->property("color").value<QColor>().alpha(), 0);
    QCOMPARE(indicator->property("sideWidth").toReal(), 2.0);

    // to the dash and half the way back: the dash is drawn back, then the check drawn
    control->setProperty("tristate", true);
    control->setProperty("checkState", int(Qt::PartiallyChecked));
    stepped.step(0);
    stepped.step(1500);
    stepped.step(16);
    QVERIFY(indicator->property("markIsDash").toBool());
    QCOMPARE(indicator->property("markT").toReal(), 1.0);
    control->setProperty("checkState", int(Qt::Checked));
    stepped.step(0);
    bool dash = true;
    double last = 1.0;
    for (int i = 0; i < 800; ++i) {
        stepped.step(1);
        const bool isDash = indicator->property("markIsDash").toBool();
        const double t = indicator->property("markT").toReal();
        QVERIFY(t <= 1.0);
        if (dash && !isDash) {
            // no step where the one gives way to the other
            QVERIFY2(last < 0.1 && t < 0.1,
                     qPrintable(QStringLiteral("%1 %2").arg(last).arg(t)));
            dash = false;
        }
        QVERIFY(dash || !isDash);
        last = t;
    }
    QVERIFY(!dash);
    QCOMPARE(indicator->property("markT").toReal(), 1.0);
}

// A disabled box has the fill and the side of its value at once (Checkbox.kt:568-585); its
// mark fades
void tst_CheckBoxSpring::disabledBoxHasItsColorsAtOnce()
{
    SteppedScene stepped(controlScene("enabled: false"));
    QVERIFY(stepped.isValid());
    QQuickItem *control = stepped.find(QStringLiteral("checkBox"));
    QQuickItem *indicator = control->property("indicator").value<QQuickItem *>();
    QQuickItem *box = indicator->property("boxItem").value<QQuickItem *>();
    stepped.step(0);
    stepped.step(16);
    control->setProperty("checked", true);
    const QColor active = indicator->property("activeColor").value<QColor>();
    QVERIFY(active.alpha() > 0);
    QCOMPARE(box->property("color").value<QColor>(), active);
    stepped.step(0);
    stepped.step(40);
    QCOMPARE(box->property("color").value<QColor>(), active);
    const SpringSimulation color(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    const QColor stroke = indicator->property("checkColor").value<QColor>();
    QVERIFY2(qAbs(stroke.alphaF() - color.x(0.040)) < 0.003,
             qPrintable(stroke.name(QColor::HexArgb)));
}

// The level goes back to Material 3 while a way of Material 3 Expressive runs, and the value
// changes then: the way that began with springs ends with springs, from what is shown and
// with the velocity it has. At rest the springs are gone, and the next way is Material 3's.
void tst_CheckBoxSpring::backToMaterialThreeOnTheWay()
{
    Scene s(expressive);
    s.motion->setCheckState(Qt::Checked);
    s.stepped.step(0);
    s.stepped.step(20);
    const SpringSimulation in(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    const SpringSimulation mark(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0, true);
    QCOMPARE(s.motion->boxValue(), in.x(0.020));
    s.theme()->setStyleVariant(Theme::Material3);
    s.motion->setCheckState(Qt::Unchecked);
    QVERIFY(s.motion->usesSprings());
    QCOMPARE(s.motion->boxValue(), in.x(0.020));
    QCOMPARE(s.motion->markValue(), mark.x(0.020));
    const SpringSimulation out(Springs::expressiveFastEffects, in.x(0.020), 0.0, in.dx(0.020),
                               true);
    s.stepped.step(16);
    QCOMPARE(s.motion->boxValue(), std::clamp(out.x(0.016), 0.0, 1.0));
    QCOMPARE(s.motion->markValue(), mark.x(0.020));
    s.stepped.step(1500);
    QCOMPARE(s.motion->boxValue(), 0.0);
    s.motion->setCheckState(Qt::Checked);
    QVERIFY(!s.motion->usesSprings());
}

// Checkbox.kt:568-585: a box that becomes enabled starts on the colors of its value
void tst_CheckBoxSpring::becomingEnabledIsAtOnce()
{
    SteppedScene stepped(controlScene("enabled: false"));
    QVERIFY(stepped.isValid());
    QQuickItem *control = stepped.find(QStringLiteral("checkBox"));
    QQuickItem *indicator = control->property("indicator").value<QQuickItem *>();
    QQuickItem *box = indicator->property("boxItem").value<QQuickItem *>();
    stepped.step(0);
    stepped.step(16);
    control->setProperty("checked", true);
    stepped.step(0);
    stepped.step(20);
    control->setProperty("enabled", true);
    // primary, whole, and it stays
    QCOMPARE(box->property("color").value<QColor>(), QColor(0x67, 0x50, 0xa4));
    QCOMPARE(indicator->property("sideWidth").toReal(), 0.0);
    stepped.step(8);
    QCOMPARE(box->property("color").value<QColor>(), QColor(0x67, 0x50, 0xa4));
    // and becoming disabled on a way
    control->setProperty("checked", false);
    stepped.step(0);
    stepped.step(20);
    control->setProperty("enabled", false);
    QCOMPARE(box->property("color").value<QColor>().alpha(), 0);
    control->setProperty("enabled", true);
    QCOMPARE(box->property("color").value<QColor>().alpha(), 0);
    QCOMPARE(indicator->property("sideWidth").toReal(), 2.0);
}

// The end of the mark follows its spring to the rest: no step of the drawn end is larger
// than the spring's own between two frames, in the standard scheme, which comes to its end
// slowly
void tst_CheckBoxSpring::markRunsToItsEndWithoutAStep()
{
    SteppedScene stepped(controlScene("Theme.motionScheme: Theme.StandardMotion"));
    QVERIFY(stepped.isValid());
    QQuickItem *control = stepped.find(QStringLiteral("checkBox"));
    QQuickItem *indicator = control->property("indicator").value<QQuickItem *>();
    auto *motion = indicator->findChild<ToggleMotion *>();
    stepped.step(0);
    stepped.step(16);
    control->setProperty("checked", true);
    const SpringSimulation drawn(Springs::standardDefaultSpatial, 0.0, 1.0, 0.0, true);
    stepped.step(0);
    const double origin = 11.0;
    const double midX = origin + 18 * 0.4;
    const double endX = origin + 18 * 0.85;
    for (int at = 8; at <= 480; at += 8) {
        stepped.step(8);
        const double f = std::min(1.0, drawn.x(at / 1000.0));
        QCOMPARE(motion->markValue(), drawn.x(at / 1000.0));
        const QList<QPointF> line = points(indicator);
        if (f < 0.5)
            continue;
        QCOMPARE(line.size(), 3);
        const double expected = midX + (endX - midX) * (f - 0.5) * 2.0;
        QVERIFY2(qAbs(line.at(2).x() - expected) < 1e-9,
                 qPrintable(QStringLiteral("%1 ms: %2, expected %3")
                                    .arg(at)
                                    .arg(line.at(2).x(), 0, 'g', 10)
                                    .arg(expected, 0, 'g', 10)));
    }
    QCOMPARE(points(indicator).at(2).x(), endX);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_CheckBoxSpring>(argc, argv);
}

#include "tst_checkboxspring.moc"
