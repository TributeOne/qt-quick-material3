// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "color/colormath.h"
#include "radio/radiolook.h"
#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"
#include "toggle/togglemotion.h"

#include <QtQml/qqml.h>
#include <QtTest/QSignalSpy>

#include <algorithm>
#include <memory>

using Material3::RadioLook;
using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;
using Material3::ToggleMotion;

// What moves in a radio button of Material 3 Expressive, as numbers: the dot's radius by the
// fast spatial spring of the theme's motion scheme and the color of the ring and the dot by
// its default effects spring (compose material3: RadioButton.kt:105-121, 156-158), where the
// radio button of Material 3 has 200 ms and its curves. The numbers expected are those of the
// part's SpringSimulation for the springs of Springs, on the stepped clock
// (ink/steppedscene.h).
class tst_RadioSpring : public QObject
{
    Q_OBJECT

private slots:
    void followsItsSprings_data();
    void followsItsSprings();
    void dotGoesBeyondItsRadiusAndNotBelowNone();
    void restsOnTheEnds_data();
    void restsOnTheEnds();
    void turnsRoundWithItsVelocity();
    void madeCheckedIsThereAtOnce();
    void levelChangesAtRunTime();
    void levelChangesOnTheWay();
    void destroyedOnTheWay();
    void backToMaterialThreeOnTheWay();
    void becomingEnabledIsAtOnce();
    void materialThreeHasNoSprings();
    void disabledButtonHasItsColorAtOnce();
    void theRadioButtonOfTheStyle();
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
    QTest::newRow("expressive") << QByteArray(expressive) << Springs::expressiveFastSpatial
                                << Springs::expressiveDefaultEffects;
    QTest::newRow("standard") << QByteArray(expressiveStandard) << Springs::standardFastSpatial
                              << Springs::standardDefaultEffects;
}

// A radio button's picture in an item with a theme, on the stepped clock
struct Scene
{
    explicit Scene(const char *theme, bool checked = false, const char *more = "")
        : stepped(QByteArray("Item { width: 60; height: 60; Theme.brightness: Theme.Light; ")
                  + theme + "; RadioIndicator { objectName: \"look\"; checked: "
                  + (checked ? "true" : "false") + "; " + more + " } }")
        , look(stepped.find<RadioLook>(QStringLiteral("look")))
    {
        stepped.step(0);
    }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(stepped.root(), false));
    }
    const ToggleMotion *motion() const { return look->motion(); }
    double dotRadius() const { return look->dotItem() ? look->dotItem()->width() / 2.0 : 0.0; }
    QColor mixed(double share) const
    {
        const auto colors = look->colorScheme();
        return Material3::mixColors(RadioLook::fillColor(colors, true, false, false, false),
                                    RadioLook::fillColor(colors, true, true, false, false),
                                    share);
    }

    SteppedScene stepped;
    RadioLook *look;
};

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

void tst_RadioSpring::followsItsSprings_data()
{
    schemes();
}

void tst_RadioSpring::followsItsSprings()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    Scene s(theme.constData());
    QVERIFY(s.look);
    QVERIFY(!s.motion()->usesSprings());
    s.look->setChecked(true);
    QVERIFY(s.motion()->usesSprings());
    QCOMPARE(s.dotRadius(), 0.0);
    QCOMPARE(s.look->color(), s.mixed(0.0));

    const SpringSimulation dot(spatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation color(effects, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    int at = 0;
    for (int step : steps) {
        s.stepped.step(step);
        at += step;
        QCOMPARE(s.motion()->markValue(), dot.x(at / 1000.0));
        QCOMPARE(s.dotRadius(), 4.5 * dot.x(at / 1000.0));
        QCOMPARE(s.look->color(), s.mixed(color.x(at / 1000.0)));
        QCOMPARE(s.look->dotItem()->property("color").value<QColor>(), s.look->color());
    }
    s.stepped.step(1500);

    s.look->setChecked(false);
    const SpringSimulation back(spatial, 1.0, 0.0, 0.0, true);
    const SpringSimulation fade(effects, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    at = 0;
    for (int step : steps) {
        s.stepped.step(step);
        at += step;
        QCOMPARE(s.dotRadius(), 4.5 * std::max(0.0, back.x(at / 1000.0)));
        QCOMPARE(s.look->color(), s.mixed(fade.x(at / 1000.0)));
    }
}

// Nothing keeps the dot below its radius (RadioButton.kt:105-110); below none there is no
// dot (:156-158)
void tst_RadioSpring::dotGoesBeyondItsRadiusAndNotBelowNone()
{
    Scene s(expressive);
    s.look->setChecked(true);
    s.stepped.step(0);
    double widest = 0.0;
    for (int i = 0; i < 600; ++i) {
        s.stepped.step(1);
        widest = std::max(widest, s.dotRadius());
    }
    // exp(-pi ratio / sqrt(1 - ratio^2)) of the way, the damping ratio 0.6
    QVERIFY2(widest > 4.5 * 1.0940 && widest < 4.5 * 1.0949,
             qPrintable(QString::number(widest, 'g', 10)));
    QCOMPARE(s.dotRadius(), 4.5);

    s.look->setChecked(false);
    s.stepped.step(0);
    double lowest = 1.0;
    int hidden = 0;
    for (int i = 0; i < 600; ++i) {
        s.stepped.step(1);
        lowest = std::min(lowest, s.motion()->markValue());
        QVERIFY(s.dotRadius() >= 0.0);
        if (s.motion()->markValue() < 0.0) {
            ++hidden;
            QVERIFY(!s.look->dotItem()->isVisible());
        }
    }
    QVERIFY2(lowest < -0.0940 && lowest > -0.0949, qPrintable(QString::number(lowest, 'g', 10)));
    QVERIFY(hidden > 20);
    QCOMPARE(s.dotRadius(), 0.0);
}

void tst_RadioSpring::restsOnTheEnds_data()
{
    schemes();
}

void tst_RadioSpring::restsOnTheEnds()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    Scene s(theme.constData());
    s.look->setChecked(true);
    s.stepped.step(0);
    const int done = SpringMotion::restTime(spatial, 0.0, 1.0, 0.0);
    const int faded = SpringMotion::restTime(effects, 0.0, 1.0, 0.0);
    QVERIFY2(done > faded && done < 700, qPrintable(QStringLiteral("%1 %2").arg(done).arg(faded)));
    for (int i = 0; i < done - 1; ++i)
        s.stepped.step(1);
    QVERIFY(s.dotRadius() != 4.5);
    QCOMPARE(s.look->color(), s.mixed(1.0));
    s.stepped.step(1);
    QCOMPARE(s.dotRadius(), 4.5);
    QSignalSpy spy(s.motion(), &ToggleMotion::springsChanged);
    s.stepped.step(100);
    s.stepped.step(100);
    QCOMPARE(spy.count(), 0);
}

void tst_RadioSpring::turnsRoundWithItsVelocity()
{
    Scene s(expressive);
    s.look->setChecked(true);
    s.stepped.step(0);
    s.stepped.step(40);
    const SpringSimulation dot(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation color(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    QCOMPARE(s.dotRadius(), 4.5 * dot.x(0.040));
    s.look->setChecked(false);
    // from what is shown
    QCOMPARE(s.dotRadius(), 4.5 * dot.x(0.040));
    QCOMPARE(s.look->color(), s.mixed(color.x(0.040)));
    const SpringSimulation back(Springs::expressiveFastSpatial, dot.x(0.040), 0.0, dot.dx(0.040),
                                true);
    const SpringSimulation fade(Springs::expressiveDefaultEffects, color.x(0.040), 0.0,
                                color.dx(0.040), true);
    s.stepped.step(8);
    QCOMPARE(s.dotRadius(), 4.5 * back.x(0.008));
    // it still grows for a moment
    QVERIFY(s.dotRadius() > 4.5 * dot.x(0.040));
    QCOMPARE(s.look->color(), s.mixed(std::clamp(fade.x(0.008), 0.0, 1.0)));
    s.stepped.step(1500);
    QCOMPARE(s.dotRadius(), 0.0);
    QCOMPARE(s.look->color(), s.mixed(0.0));
}

void tst_RadioSpring::madeCheckedIsThereAtOnce()
{
    Scene s(expressive, true);
    QVERIFY(!s.motion()->usesSprings());
    QCOMPARE(s.dotRadius(), 4.5);
    QCOMPARE(s.look->color(), s.mixed(1.0));
}

void tst_RadioSpring::levelChangesAtRunTime()
{
    Scene s(materialThree);
    Scene m(materialThree);
    s.look->setChecked(true);
    m.look->setChecked(true);
    QVERIFY(!s.motion()->usesSprings());
    s.stepped.step(0);
    s.stepped.step(120);
    QCOMPARE(s.dotRadius(), m.dotRadius());
    QVERIFY(s.dotRadius() > 0.5 && s.dotRadius() < 4.0);
    s.stepped.step(300);

    s.theme()->setStyleVariant(Theme::Material3Expressive);
    QCOMPARE(s.dotRadius(), 4.5);
    s.look->setChecked(false);
    m.look->setChecked(false);
    QVERIFY(s.motion()->usesSprings());
    const SpringSimulation back(Springs::standardFastSpatial, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(24);
    QCOMPARE(s.dotRadius(), 4.5 * back.x(0.024));
    s.stepped.step(900);

    s.theme()->setMotionScheme(Theme::ExpressiveMotion);
    s.look->setChecked(true);
    m.look->setChecked(true);
    const SpringSimulation dot(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(40);
    QCOMPARE(s.dotRadius(), 4.5 * dot.x(0.040));
    s.stepped.step(1500);

    s.theme()->setStyleVariant(Theme::Material3);
    s.look->setChecked(false);
    m.look->setChecked(false);
    QVERIFY(!s.motion()->usesSprings());
    s.stepped.step(0);
    for (int step : { 15, 45, 60, 79, 1, 100 }) {
        s.stepped.step(step);
        QCOMPARE(s.dotRadius(), m.dotRadius());
        QCOMPARE(s.look->color(), m.look->color());
    }
    QCOMPARE(s.dotRadius(), 0.0);
}

// The level changes while the dot of Material 3 is on its way, and the value changes then:
// the springs begin with the dot and the color that are shown
void tst_RadioSpring::levelChangesOnTheWay()
{
    Scene s(materialThree);
    s.look->setChecked(true);
    s.stepped.step(0);
    s.stepped.step(120);
    const double t = s.look->dotPosition();
    QVERIFY2(t > 0.1 && t < 0.9, qPrintable(QString::number(t)));
    const QColor shown = s.look->color();
    s.theme()->setStyleVariant(Theme::Material3Expressive);
    s.look->setChecked(false);
    QVERIFY(s.motion()->usesSprings());
    QCOMPARE(s.dotRadius(), 4.5 * t);
    QCOMPARE(s.look->color(), shown);
    const SpringSimulation back(Springs::standardFastSpatial, t, 0.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(24);
    QCOMPARE(s.dotRadius(), 4.5 * back.x(0.024));
}

void tst_RadioSpring::destroyedOnTheWay()
{
    auto s = std::make_unique<Scene>(expressive);
    s->look->setChecked(true);
    s->stepped.step(0);
    s->stepped.step(30);
    QVERIFY(s->motion()->usesSprings());
    delete s->look;
    s->stepped.step(16);
    s->stepped.step(600);
}

void tst_RadioSpring::materialThreeHasNoSprings()
{
    Scene s(materialThree);
    Scene plain("opacity: 1");
    for (bool checked : { true, false }) {
        s.look->setChecked(checked);
        plain.look->setChecked(checked);
        s.stepped.step(0);
        for (int step : { 15, 45, 60, 79, 1, 100 }) {
            s.stepped.step(step);
            QCOMPARE(s.dotRadius(), 4.5 * s.look->dotPosition());
            QCOMPARE(s.dotRadius(), plain.dotRadius());
            QCOMPARE(s.look->color(), plain.look->color());
            QVERIFY(!s.motion()->usesSprings());
        }
    }
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(s.motion(), false));
}

// RadioButton.kt:112-121
void tst_RadioSpring::disabledButtonHasItsColorAtOnce()
{
    Scene s(expressive, false, "enabled: false");
    const QColor disabled = s.look->color();
    s.look->setChecked(true);
    QCOMPARE(s.look->color(), disabled);
    const SpringSimulation dot(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(40);
    QCOMPARE(s.look->color(), disabled);
    QCOMPARE(s.dotRadius(), 4.5 * dot.x(0.040));
}

// The style's RadioButton: the dot of the button that is chosen grows by the spring, that of
// the one that was chosen shrinks
void tst_RadioSpring::theRadioButtonOfTheStyle()
{
    SteppedScene stepped("import QtQuick.Controls\n"
                         "Column {\n"
                         "    width: 200; height: 200\n"
                         "    Theme.styleVariant: Theme.Material3Expressive\n"
                         "    RadioButton { objectName: \"first\"; checked: true }\n"
                         "    RadioButton { objectName: \"second\" }\n"
                         "}");
    QVERIFY(stepped.isValid());
    QQuickItem *first = stepped.find(QStringLiteral("first"));
    QQuickItem *second = stepped.find(QStringLiteral("second"));
    QVERIFY(first && second);
    auto *on = qobject_cast<RadioLook *>(first->property("indicator").value<QQuickItem *>());
    auto *off = qobject_cast<RadioLook *>(second->property("indicator").value<QQuickItem *>());
    QVERIFY(on && off);
    stepped.step(0);
    stepped.step(16);
    QVERIFY(!off->dotItem());
    QCOMPARE(on->dotItem()->width(), 9.0);

    second->setProperty("checked", true);
    QVERIFY(off->motion()->usesSprings());
    QVERIFY(on->motion()->usesSprings());
    const SpringSimulation grow(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation shrink(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0, true);
    stepped.step(0);
    stepped.step(40);
    QVERIFY(off->dotItem());
    QCOMPARE(off->dotItem()->width(), 9.0 * grow.x(0.040));
    QCOMPARE(on->dotItem()->width(), 9.0 * shrink.x(0.040));
    stepped.step(1500);
    QCOMPARE(off->dotItem()->width(), 9.0);
    QVERIFY(!on->dotItem()->isVisible());
}

// The level goes back to Material 3 while a way of Material 3 Expressive runs, and the value
// changes then: the way that began with springs ends with springs, from what is shown and
// with the velocity it has. At rest the springs are gone, and the next way is Material 3's.
void tst_RadioSpring::backToMaterialThreeOnTheWay()
{
    Scene s(expressive);
    s.look->setChecked(true);
    s.stepped.step(0);
    s.stepped.step(40);
    const SpringSimulation dot(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    QCOMPARE(s.dotRadius(), 4.5 * dot.x(0.040));
    s.theme()->setStyleVariant(Theme::Material3);
    s.look->setChecked(false);
    QVERIFY(s.motion()->usesSprings());
    QCOMPARE(s.dotRadius(), 4.5 * dot.x(0.040));
    const SpringSimulation back(Springs::expressiveFastSpatial, dot.x(0.040), 0.0, dot.dx(0.040),
                                true);
    s.stepped.step(8);
    QCOMPARE(s.dotRadius(), 4.5 * back.x(0.008));
    s.stepped.step(1500);
    QCOMPARE(s.dotRadius(), 0.0);
    s.look->setChecked(true);
    QVERIFY(!s.motion()->usesSprings());
}

// RadioButton.kt:112-121: a button that becomes enabled starts on the color of its value
void tst_RadioSpring::becomingEnabledIsAtOnce()
{
    Scene s(expressive, false, "enabled: false");
    s.look->setChecked(true);
    s.stepped.step(0);
    s.stepped.step(20);
    s.look->setEnabled(true);
    QCOMPARE(s.look->color(), s.mixed(1.0));
    s.stepped.step(8);
    QCOMPARE(s.look->color(), s.mixed(1.0));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_RadioSpring>(argc, argv);
}

#include "tst_radiospring.moc"
