// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>

#include <algorithm>
#include <cmath>

using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// The hint of a SearchBar of Material 3 Expressive on the stepped clock
// (ink/steppedscene.h): its opacity is 1 with the focus and in an empty bar and 0 in a bar
// without the focus that has a text, by the slow effects spring of the theme's motion scheme
// when a bar without the focus is emptied, and it is not shown while the bar has a text
// (compose material3: internal/TextFieldImpl.kt:127-132, 186-190, 2046-2071, the placeholder
// of the text field in Compose's search bar), where the bar of Material 3 has 20 ms. Nothing
// else of the bar moves by a spring.
class tst_SearchBarSpring : public QObject
{
    Q_OBJECT

private slots:
    void emptiedWithoutTheFocusFadesInSlowly_data();
    void emptiedWithoutTheFocusFadesInSlowly();
    void emptiedWithTheFocusIsBackAtOnce();
    void turnsRoundWithItsVelocity();
    void levelChangesOnTheWay();
    void backToMaterialThreeOnTheWay();
    void destroyedOnTheWay();
    void materialThreeHasNoSpring();
};

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive; ";
static const QByteArray expressiveStandard =
        "Theme.styleVariant: Theme.Material3Expressive; "
        "Theme.motionScheme: Theme.StandardMotion; ";
static const QByteArray materialThree = "Theme.motionScheme: Theme.StandardMotion; ";

// A search bar in a scene and its hint
struct Bar
{
    explicit Bar(const QByteArray &theme, const QByteArray &text = "a")
        : scene("Item { width: 400; height: 120; " + theme
                + "\nSearchBar { objectName: \"bar\"; x: 20; y: 20; width: 360; "
                  "placeholderText: \"Search\"; text: \"" + text + "\" } }")
        , item(scene.find(QStringLiteral("bar")))
        , hint(item ? item->property("hintItem").value<QQuickItem *>() : nullptr)
    {
        scene.step(0);
        scene.step(16);
    }
    void type(const QString &text) const { item->setProperty("text", text); }
    bool hasSpring() const { return !item->findChildren<SpringMotion *>().isEmpty(); }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(scene.root(), false));
    }

    SteppedScene scene;
    QQuickItem *item;
    QQuickItem *hint;
};

// Only where a spring is sent on from where another one has it: the slow effects spring of
// Springs (800, 56.568542494923804) is critically damped but for the rounding of its
// numbers, the simulation takes the overdamped solution with two nearly equal roots for it
// as the source's does, and that one is off its own start by about 1e-9 at the time 0. The
// simulation is the source's on purpose.
#define COMPARE_AT_A_RETARGET(actual, expected)                                               \
    do {                                                                                      \
        const double a = (actual);                                                            \
        const double e = (expected);                                                          \
        QVERIFY2(std::abs(a - e) < 1e-6,                                                      \
                 qPrintable(QStringLiteral("%1, expected %2")                                 \
                                    .arg(a, 0, 'g', 10)                                       \
                                    .arg(e, 0, 'g', 10)));                                    \
    } while (false)

void tst_SearchBarSpring::emptiedWithoutTheFocusFadesInSlowly_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("slow");
    QTest::newRow("expressive") << expressive << Springs::expressiveSlowEffects;
    QTest::newRow("standard") << expressiveStandard << Springs::standardSlowEffects;
}

void tst_SearchBarSpring::emptiedWithoutTheFocusFadesInSlowly()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, slow);
    Bar bar(theme);
    QVERIFY(bar.item && bar.hint);
    QVERIFY(!bar.hint->isVisible());
    QVERIFY(!bar.hasSpring());
    QVERIFY(!bar.item->hasActiveFocus());
    bar.type(QString());
    QVERIFY(bar.hasSpring());
    const SpringSimulation in(slow, 0.0, 1.0, 0.0, true);
    bar.scene.step(0);
    int at = 0;
    for (int step : { 8, 8, 9, 16, 33 }) {
        bar.scene.step(step);
        at += step;
        QVERIFY(bar.hint->isVisible());
        QCOMPARE(bar.hint->opacity(), std::clamp(in.x(at / 1000.0), 0.0, 1.0));
    }
    bar.scene.step(1500);
    QCOMPARE(bar.hint->opacity(), 1.0);
    // a text: the hint is not shown, at once
    bar.type(QStringLiteral("b"));
    QVERIFY(!bar.hint->isVisible());
}

// Compose's phase stays the focused one, in which the placeholder has all of its opacity
void tst_SearchBarSpring::emptiedWithTheFocusIsBackAtOnce()
{
    Bar bar(expressive);
    bar.item->forceActiveFocus();
    if (!bar.item->hasActiveFocus())
        QSKIP("The window of the scene has no focus.");
    bar.scene.step(0);
    bar.scene.step(400);
    QVERIFY(!bar.hint->isVisible());
    bar.type(QString());
    QVERIFY(bar.hint->isVisible());
    QCOMPARE(bar.hint->opacity(), 1.0);
    bar.scene.step(0);
    bar.scene.step(8);
    QCOMPARE(bar.hint->opacity(), 1.0);
    bar.type(QStringLiteral("b"));
    QVERIFY(!bar.hint->isVisible());
    bar.scene.step(0);
    bar.scene.step(8);
    bar.type(QString());
    QVERIFY(bar.hint->isVisible());
    QCOMPARE(bar.hint->opacity(), 1.0);
}

// A text and none again while the hint comes: on from where it is, with its velocity
void tst_SearchBarSpring::turnsRoundWithItsVelocity()
{
    Bar bar(expressive);
    bar.type(QString());
    bar.scene.step(0);
    bar.scene.step(24);
    const SpringSimulation in(Springs::expressiveSlowEffects, 0.0, 1.0, 0.0, true);
    QCOMPARE(bar.hint->opacity(), in.x(0.024));
    bar.type(QStringLiteral("b"));
    QVERIFY(!bar.hint->isVisible());
    const SpringSimulation out(Springs::expressiveFastEffects, in.x(0.024), 0.0, in.dx(0.024),
                               true);
    bar.scene.step(8);
    bar.type(QString());
    QVERIFY(bar.hint->isVisible());
    COMPARE_AT_A_RETARGET(bar.hint->opacity(), std::clamp(out.x(0.008), 0.0, 1.0));
    const SpringSimulation again(Springs::expressiveSlowEffects, out.x(0.008), 1.0,
                                 out.dx(0.008), true);
    bar.scene.step(8);
    COMPARE_AT_A_RETARGET(bar.hint->opacity(), std::clamp(again.x(0.008), 0.0, 1.0));
}

// The level changes while the hint of Material 3 comes, and the bar gets the focus then: the
// spring begins with what is shown
void tst_SearchBarSpring::levelChangesOnTheWay()
{
    Bar bar(materialThree);
    bar.type(QString());
    QVERIFY(!bar.hasSpring());
    bar.scene.step(0);
    bar.scene.step(10);
    const double shown = bar.hint->opacity();
    QVERIFY2(shown > 0.1 && shown < 0.9, qPrintable(QString::number(shown)));
    bar.theme()->setStyleVariant(Theme::Material3Expressive);
    bar.item->forceActiveFocus();
    if (!bar.item->hasActiveFocus())
        QSKIP("The window of the scene has no focus.");
    QVERIFY(bar.hasSpring());
    COMPARE_AT_A_RETARGET(bar.hint->opacity(), shown);
    // an empty bar that gets the focus: the slow one
    const SpringSimulation in(Springs::standardSlowEffects, shown, 1.0, 0.0, true);
    bar.scene.step(0);
    bar.scene.step(16);
    COMPARE_AT_A_RETARGET(bar.hint->opacity(), in.x(0.016));
    bar.scene.step(1500);
    QCOMPARE(bar.hint->opacity(), 1.0);
}

// The level goes back to Material 3 while the spring runs, and the bar changes then: the
// way that began with the spring ends with it; at rest the 20 ms have the hint again
void tst_SearchBarSpring::backToMaterialThreeOnTheWay()
{
    Bar bar(expressive);
    bar.type(QString());
    bar.scene.step(0);
    bar.scene.step(24);
    const SpringSimulation in(Springs::expressiveSlowEffects, 0.0, 1.0, 0.0, true);
    QCOMPARE(bar.hint->opacity(), in.x(0.024));
    bar.theme()->setStyleVariant(Theme::Material3);
    bar.item->forceActiveFocus();
    if (!bar.item->hasActiveFocus())
        QSKIP("The window of the scene has no focus.");
    QCOMPARE(bar.hint->opacity(), in.x(0.024));
    bar.scene.step(8);
    // the focus of an empty bar changes no end: the spring goes on
    QCOMPARE(bar.hint->opacity(), in.x(0.032));
    bar.scene.step(1500);
    QCOMPARE(bar.hint->opacity(), 1.0);
    bar.item->setFocus(false);
    bar.type(QStringLiteral("b"));
    bar.scene.step(0);
    bar.scene.step(20);
    bar.type(QString());
    bar.scene.step(0);
    bar.scene.step(10);
    // the 20 ms of Material 3
    QVERIFY(bar.hint->opacity() > 0.1 && bar.hint->opacity() < 0.9);
    bar.scene.step(10);
    QCOMPARE(bar.hint->opacity(), 1.0);
}

void tst_SearchBarSpring::destroyedOnTheWay()
{
    Bar bar(expressive);
    bar.type(QString());
    bar.scene.step(0);
    bar.scene.step(16);
    QVERIFY(bar.hasSpring());
    delete bar.item;
    bar.scene.step(16);
    bar.scene.step(600);
}

void tst_SearchBarSpring::materialThreeHasNoSpring()
{
    Bar bar(materialThree);
    bar.type(QString());
    bar.scene.step(0);
    bar.scene.step(20);
    QCOMPARE(bar.hint->opacity(), 1.0);
    bar.type(QStringLiteral("b"));
    QVERIFY(!bar.hint->isVisible());
    bar.item->forceActiveFocus();
    bar.type(QString());
    bar.scene.step(0);
    bar.scene.step(20);
    QCOMPARE(bar.hint->opacity(), 1.0);
    QVERIFY(!bar.hasSpring());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SearchBarSpring>(argc, argv);
}

#include "tst_searchbarspring.moc"
