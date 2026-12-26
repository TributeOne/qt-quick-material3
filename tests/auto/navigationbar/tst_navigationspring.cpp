// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "color/colormath.h"
#include "navigationbar/navigationmotion.h"
#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>

#include <algorithm>

using Material3::NavigationMotion;
using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// What moves in a destination of a NavigationBar of Material 3 Expressive, as numbers: the
// indicator's width and the places of the icon and the label by the fast spatial spring of
// the theme's motion scheme, the indicator's opacity, the label's opacity and the colors of
// the icon and the label by its default effects spring (compose material3:
// NavigationBar.kt:186-245, 278, 546, 556), where the destination of Material 3 has its 500 ms
// and its 100 ms. The numbers expected are those of the part's SpringSimulation for the
// springs of Springs, on the stepped clock (ink/steppedscene.h).
class tst_NavigationSpring : public QObject
{
    Q_OBJECT

private slots:
    void indicatorFollowsItsSprings_data();
    void indicatorFollowsItsSprings();
    void indicatorGrowsBeyondItsWidthAndNotBelowItsLeast();
    void restsOnTheEnds_data();
    void restsOnTheEnds();
    void turnsRoundWithItsVelocity();
    void layoutAndLabelOfOnlyShowSelected();
    void otherLabelBehaviorsDoNotMove();
    void colorsBlendByTheEffectsSpring();
    void iconChangesAtOnce();
    void madeSelectedIsThereAtOnce();
    void levelChangesAtRunTime();
    void levelChangesOnTheWay();
    void backToMaterialThreeOnTheWay();
    void materialThreeHasNoSprings();
    void theDestinationOfTheStyle();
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

// A destination at rest below an item with a theme, on the stepped clock
struct Scene
{
    explicit Scene(const char *theme, bool selected = false,
                   int labelBehavior = NavigationMotion::AlwaysShow)
        : stepped(QByteArray("Item { width: 20; height: 20; ") + theme + " }")
        , motion(stepped.root())
    {
        motion.classBegin();
        motion.setLabelBehavior(labelBehavior);
        motion.setSelected(selected);
        motion.componentComplete();
        motion.completed();
        stepped.step(0);
    }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(stepped.root(), false));
    }

    SteppedScene stepped;
    NavigationMotion motion;
};

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

void tst_NavigationSpring::indicatorFollowsItsSprings_data()
{
    schemes();
}

// The width from 0.4 of it to the whole by the size's progress (navigation_bar.dart:866-870
// with NavigationBar.kt:242-245, 556), the opacity by the alpha's (NavigationBar.kt:236-239,
// 278)
void tst_NavigationSpring::indicatorFollowsItsSprings()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    Scene s(theme.constData());
    QVERIFY(!s.motion.usesSprings());
    QVERIFY(!s.motion.isIndicatorShown());
    QCOMPARE(s.motion.indicatorOpacity(), 1.0);
    s.motion.setSelected(true);
    QVERIFY(s.motion.usesSprings());
    QCOMPARE(s.motion.indicatorScale(), 0.4);
    QCOMPARE(s.motion.indicatorOpacity(), 0.0);
    QVERIFY(!s.motion.isIndicatorShown());

    const SpringSimulation size(spatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation alpha(effects, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    int elapsed = 0;
    for (int step : steps) {
        s.stepped.step(step);
        elapsed += step;
        QCOMPARE(s.motion.indicatorScale(), 0.4 + 0.6 * size.x(elapsed / 1000.0));
        QCOMPARE(s.motion.indicatorOpacity(), alpha.x(elapsed / 1000.0));
        QVERIFY(s.motion.isIndicatorShown());
    }
    s.stepped.step(1500);
    QVERIFY(!s.motion.isIndicatorShown() == false);

    s.motion.setSelected(false);
    const SpringSimulation sizeBack(spatial, 1.0, 0.0, 0.0, true);
    const SpringSimulation alphaBack(effects, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    elapsed = 0;
    for (int step : steps) {
        s.stepped.step(step);
        elapsed += step;
        QCOMPARE(s.motion.indicatorScale(),
                 0.4 + 0.6 * std::max(0.0, sizeBack.x(elapsed / 1000.0)));
        QCOMPARE(s.motion.indicatorOpacity(), alphaBack.x(elapsed / 1000.0));
        QVERIFY(s.motion.isIndicatorShown());
    }
}

// The expressive spring goes a tenth beyond: the indicator is wider than its 64 for a moment.
// Below 0 the progress is 0 (NavigationBar.kt:556), so the indicator is never narrower than
// its least.
void tst_NavigationSpring::indicatorGrowsBeyondItsWidthAndNotBelowItsLeast()
{
    Scene s(expressive);
    s.motion.setSelected(true);
    s.stepped.step(0);
    double widest = 0.0;
    double mostOpaque = 0.0;
    for (int i = 0; i < 600; ++i) {
        s.stepped.step(1);
        widest = std::max(widest, s.motion.indicatorScale());
        mostOpaque = std::max(mostOpaque, s.motion.indicatorOpacity());
    }
    QVERIFY2(widest > 1.0 + 0.6 * 0.0940 && widest < 1.0 + 0.6 * 0.0949,
             qPrintable(QString::number(widest, 'g', 10)));
    QCOMPARE(mostOpaque, 1.0);

    s.motion.setSelected(false);
    const SpringSimulation back(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    double narrowest = 1.0;
    double lowestSpring = 1.0;
    for (int elapsed = 1; elapsed <= 300; ++elapsed) {
        s.stepped.step(1);
        narrowest = std::min(narrowest, s.motion.indicatorScale());
        lowestSpring = std::min(lowestSpring, back.x(elapsed / 1000.0));
    }
    QVERIFY2(lowestSpring < -0.09, qPrintable(QString::number(lowestSpring, 'g', 10)));
    QCOMPARE(narrowest, 0.4);
}

void tst_NavigationSpring::restsOnTheEnds_data()
{
    schemes();
}

// On the ends themselves, and the clock stops with the last of the springs and the source's
// 500 ms
void tst_NavigationSpring::restsOnTheEnds()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    Scene s(theme.constData());
    s.motion.setSelected(true);
    const int last = std::max({ SpringMotion::restTime(spatial, 0.0, 1.0, 0.0),
                                SpringMotion::restTime(effects, 0.0, 1.0, 0.0), 500 });
    s.stepped.step(0);
    for (int i = 0; i < last; ++i)
        s.stepped.step(1);
    QCOMPARE(s.motion.indicatorScale(), 1.0);
    QCOMPARE(s.motion.indicatorOpacity(), 1.0);
    QVERIFY(s.motion.isIndicatorShown());

    s.motion.setSelected(false);
    const int gone = SpringMotion::restTime(effects, 1.0, 0.0, 0.0);
    QVERIFY2(gone > 100 && gone < 400, qPrintable(QString::number(gone)));
    s.stepped.step(0);
    for (int i = 0; i < gone - 1; ++i)
        s.stepped.step(1);
    QVERIFY(s.motion.isIndicatorShown());
    QVERIFY(s.motion.indicatorOpacity() > 0.0);
    s.stepped.step(1);
    // an opacity of exactly 0: the indicator is no longer drawn
    QCOMPARE(s.motion.indicatorOpacity(), 0.0);
    QVERIFY(!s.motion.isIndicatorShown());
    s.stepped.step(1500);
    QCOMPARE(s.motion.indicatorScale(), 0.4);
}

void tst_NavigationSpring::turnsRoundWithItsVelocity()
{
    Scene s(expressive);
    s.motion.setSelected(true);
    s.stepped.step(0);
    s.stepped.step(48);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation alpha(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    const double place = size.x(0.048);
    const double velocity = size.dx(0.048);
    QVERIFY(velocity > 5.0);
    s.motion.setSelected(false);
    QCOMPARE(s.motion.indicatorScale(), 0.4 + 0.6 * place);
    const SpringSimulation back(Springs::expressiveFastSpatial, place, 0.0, velocity, true);
    const SpringSimulation alphaBack(Springs::expressiveDefaultEffects, alpha.x(0.048), 0.0,
                                     alpha.dx(0.048), true);
    s.stepped.step(0);
    s.stepped.step(4);
    QCOMPARE(s.motion.indicatorScale(), 0.4 + 0.6 * back.x(0.004));
    // still wider for a moment
    QVERIFY(s.motion.indicatorScale() > 0.4 + 0.6 * place);
    s.stepped.step(40);
    QCOMPARE(s.motion.indicatorScale(), 0.4 + 0.6 * std::max(0.0, back.x(0.044)));
    QCOMPARE(s.motion.indicatorOpacity(), std::clamp(alphaBack.x(0.044), 0.0, 1.0));
}

// NavigationBar.OnlyShowSelected: the icon and the label move by the size's progress, which
// is not below 0 and may be above 1 (NavigationBar.kt:556, 687), and the label fades by the
// alpha's (NavigationBar.kt:546)
void tst_NavigationSpring::layoutAndLabelOfOnlyShowSelected()
{
    Scene s(expressive, false, NavigationMotion::OnlyShowSelected);
    QCOMPARE(s.motion.layoutValue(), 0.0);
    QCOMPARE(s.motion.labelValue(), 0.0);
    s.motion.setSelected(true);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation alpha(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    int elapsed = 0;
    double highest = 0.0;
    for (int step : { 8, 8, 9, 16, 33, 1, 25, 39, 61 }) {
        s.stepped.step(step);
        elapsed += step;
        QCOMPARE(s.motion.layoutValue(), size.x(elapsed / 1000.0));
        QCOMPARE(s.motion.labelValue(), alpha.x(elapsed / 1000.0));
        highest = std::max(highest, s.motion.layoutValue());
    }
    QVERIFY2(highest > 1.09, qPrintable(QString::number(highest)));
    s.stepped.step(1500);
    QCOMPARE(s.motion.layoutValue(), 1.0);
    QCOMPARE(s.motion.labelValue(), 1.0);

    s.motion.setSelected(false);
    const SpringSimulation back(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0, true);
    const SpringSimulation alphaBack(Springs::expressiveDefaultEffects, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    double lowest = 1.0;
    for (elapsed = 1; elapsed <= 200; ++elapsed) {
        s.stepped.step(1);
        QCOMPARE(s.motion.layoutValue(), std::max(0.0, back.x(elapsed / 1000.0)));
        QCOMPARE(s.motion.labelValue(), alphaBack.x(elapsed / 1000.0));
        lowest = std::min(lowest, s.motion.layoutValue());
    }
    QCOMPARE(lowest, 0.0);
    s.stepped.step(1500);
    QCOMPARE(s.motion.layoutValue(), 0.0);
    QCOMPARE(s.motion.labelValue(), 0.0);
}

void tst_NavigationSpring::otherLabelBehaviorsDoNotMove()
{
    for (int behavior : { int(NavigationMotion::AlwaysShow), int(NavigationMotion::AlwaysHide) }) {
        Scene s(expressive, false, behavior);
        const double value = behavior == NavigationMotion::AlwaysShow ? 1.0 : 0.0;
        s.motion.setSelected(true);
        s.stepped.step(0);
        for (int step : { 8, 40, 90 }) {
            s.stepped.step(step);
            QCOMPARE(s.motion.layoutValue(), value);
            QCOMPARE(s.motion.labelValue(), value);
        }
    }
}

// animateColorAsState of the icon's and the label's color by DefaultEffects
// (NavigationBar.kt:186-209): from the color it has to the one of its state, by the same
// number as the indicator's opacity; the arithmetic is the source's Color.lerp
void tst_NavigationSpring::colorsBlendByTheEffectsSpring()
{
    Scene s(expressive);
    const QColor unselected(0x49, 0x45, 0x4f);
    const QColor selected(0x1d, 0x19, 0x2b);
    QVERIFY(!s.motion.blends());
    s.motion.setSelected(true);
    QVERIFY(s.motion.blends());
    QCOMPARE(s.motion.blend(unselected, selected), unselected);
    const SpringSimulation alpha(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    int elapsed = 0;
    for (int step : { 8, 24, 40, 60 }) {
        s.stepped.step(step);
        elapsed += step;
        QCOMPARE(s.motion.blend(unselected, selected),
                 Material3::mixColors(unselected, selected, alpha.x(elapsed / 1000.0)));
    }
    s.stepped.step(1500);
    QVERIFY(!s.motion.blends());
    QVERIFY(s.motion.isForwardOrCompleted());

    s.motion.setSelected(false);
    QVERIFY(s.motion.blends());
    QCOMPARE(s.motion.blend(unselected, selected), selected);
    s.stepped.step(0);
    s.stepped.step(1500);
    QVERIFY(!s.motion.blends());
    QVERIFY(!s.motion.isForwardOrCompleted());
}

// Which icon a destination has is the app's in Compose, by its state: at once
void tst_NavigationSpring::iconChangesAtOnce()
{
    Scene s(expressive);
    s.motion.setSelected(true);
    QVERIFY(s.motion.isForwardOrCompleted());
    s.motion.setSelected(false);
    QVERIFY(!s.motion.isForwardOrCompleted());
}

void tst_NavigationSpring::madeSelectedIsThereAtOnce()
{
    Scene s(expressive, true, NavigationMotion::OnlyShowSelected);
    QVERIFY(!s.motion.usesSprings());
    QVERIFY(s.motion.isIndicatorShown());
    QCOMPARE(s.motion.indicatorScale(), 1.0);
    QCOMPARE(s.motion.indicatorOpacity(), 1.0);
    QCOMPARE(s.motion.layoutValue(), 1.0);
    QCOMPARE(s.motion.labelValue(), 1.0);
    QVERIFY(!s.motion.blends());
}

// The level and the scheme are asked when a way begins
void tst_NavigationSpring::levelChangesAtRunTime()
{
    Scene s(materialThree, false, NavigationMotion::OnlyShowSelected);
    Scene m(materialThree, false, NavigationMotion::OnlyShowSelected);
    s.motion.setSelected(true);
    m.motion.setSelected(true);
    QVERIFY(!s.motion.usesSprings());
    s.stepped.step(0);
    s.stepped.step(120);
    QCOMPARE(s.motion.indicatorScale(), m.motion.indicatorScale());
    s.stepped.step(600);

    s.theme()->setStyleVariant(Theme::Material3Expressive);
    QCOMPARE(s.motion.indicatorScale(), 1.0);
    s.motion.setSelected(false);
    m.motion.setSelected(false);
    QVERIFY(s.motion.usesSprings());
    const SpringSimulation back(Springs::standardFastSpatial, 1.0, 0.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(40);
    QCOMPARE(s.motion.layoutValue(), back.x(0.040));
    s.stepped.step(1500);

    s.theme()->setMotionScheme(Theme::ExpressiveMotion);
    s.motion.setSelected(true);
    m.motion.setSelected(true);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(40);
    QCOMPARE(s.motion.layoutValue(), size.x(0.040));
    s.stepped.step(1500);

    s.theme()->setStyleVariant(Theme::Material3);
    s.motion.setSelected(false);
    m.motion.setSelected(false);
    QVERIFY(!s.motion.usesSprings());
    s.stepped.step(0);
    for (int step : { 15, 45, 60, 80, 150, 149, 1, 100 }) {
        s.stepped.step(step);
        QCOMPARE(s.motion.indicatorScale(), m.motion.indicatorScale());
        QCOMPARE(s.motion.isIndicatorShown(), m.motion.isIndicatorShown());
        QCOMPARE(s.motion.layoutValue(), m.motion.layoutValue());
        QCOMPARE(s.motion.labelValue(), m.motion.layoutValue());
        QCOMPARE(s.motion.indicatorOpacity(), 1.0);
        QVERIFY(!s.motion.blends());
    }
    QVERIFY(!s.motion.isIndicatorShown());
}

// The level changes while the indicator of Material 3 is on its way, and the choice changes
// then: the springs begin with the width that is shown, not with that of an end
void tst_NavigationSpring::levelChangesOnTheWay()
{
    Scene s(materialThree);
    s.motion.setSelected(true);
    s.stepped.step(0);
    s.stepped.step(180);
    const double shown = s.motion.indicatorScale();
    QVERIFY2(shown > 0.5 && shown < 0.95, qPrintable(QString::number(shown)));
    QVERIFY(s.motion.isIndicatorShown());
    s.theme()->setStyleVariant(Theme::Material3Expressive);
    s.motion.setSelected(false);
    QVERIFY(s.motion.usesSprings());
    QCOMPARE(s.motion.indicatorScale(), shown);
    // the indicator of Material 3 is whole while it is shown
    QCOMPARE(s.motion.indicatorOpacity(), 1.0);
    const SpringSimulation back(Springs::standardFastSpatial, (shown - 0.4) / 0.6, 0.0, 0.0, true);
    s.stepped.step(0);
    s.stepped.step(24);
    QCOMPARE(s.motion.indicatorScale(), 0.4 + 0.6 * std::max(0.0, back.x(0.024)));
    s.stepped.step(1500);
    QVERIFY(!s.motion.isIndicatorShown());

    // one that is not shown begins with none
    Scene t(materialThree, true);
    t.motion.setSelected(false);
    t.stepped.step(0);
    t.stepped.step(150);
    QVERIFY(!t.motion.isIndicatorShown());
    t.theme()->setStyleVariant(Theme::Material3Expressive);
    const double scale = t.motion.indicatorScale();
    t.motion.setSelected(true);
    QCOMPARE(t.motion.indicatorOpacity(), 0.0);
    QCOMPARE(t.motion.indicatorScale(), scale);
}

// With Material 3 a motion scheme changes nothing, and no spring is made
void tst_NavigationSpring::materialThreeHasNoSprings()
{
    Scene s(materialThree, false, NavigationMotion::OnlyShowSelected);
    NavigationMotion plain;
    plain.classBegin();
    plain.setLabelBehavior(NavigationMotion::OnlyShowSelected);
    plain.componentComplete();
    plain.completed();
    QCoreApplication::processEvents();
    for (bool selected : { true, false }) {
        s.motion.setSelected(selected);
        plain.setSelected(selected);
        s.stepped.step(0);
        for (int step : { 15, 45, 60, 80, 150, 149, 1, 100 }) {
            s.stepped.step(step);
            QCOMPARE(s.motion.indicatorScale(), plain.indicatorScale());
            QCOMPARE(s.motion.isIndicatorShown(), plain.isIndicatorShown());
            QCOMPARE(s.motion.layoutValue(), plain.layoutValue());
            QCOMPARE(s.motion.labelValue(), plain.layoutValue());
            QCOMPARE(s.motion.indicatorOpacity(), 1.0);
            QVERIFY(!s.motion.blends());
            QVERIFY(!s.motion.usesSprings());
        }
    }
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(&s.motion, false));
}

// A NavigationBar in a scene: the indicator of the destination that is chosen is drawn as
// wide and as opaque as the springs say, and the colors are on their way
void tst_NavigationSpring::theDestinationOfTheStyle()
{
    SteppedScene stepped(
            "Item {\n"
            "    width: 400; height: 100\n"
            "    Theme.styleVariant: Theme.Material3Expressive\n"
            "    NavigationBar {\n"
            "        objectName: \"bar\"\n"
            "        width: 400\n"
            "        NavigationDestination { objectName: \"first\"; text: \"One\"; "
            "icon.name: \"home\" }\n"
            "        NavigationDestination { objectName: \"second\"; text: \"Two\"; "
            "icon.name: \"search\" }\n"
            "    }\n"
            "}");
    QVERIFY(stepped.isValid());
    QQuickItem *bar = stepped.find(QStringLiteral("bar"));
    QQuickItem *first = stepped.find(QStringLiteral("first"));
    QQuickItem *second = stepped.find(QStringLiteral("second"));
    QVERIFY(bar && first && second);
    stepped.step(0);
    stepped.step(16);
    auto *motion = second->findChild<NavigationMotion *>();
    QVERIFY(motion);
    QVERIFY(!motion->usesSprings());
    QVERIFY(!second->property("indicatorItem").value<QQuickItem *>());
    QQuickItem *icon = second->property("iconItem").value<QQuickItem *>();
    QVERIFY(icon);
    const QColor unselected = icon->property("color").value<QColor>();
    const QColor selected = first->property("iconItem").value<QQuickItem *>()
                                    ->property("color").value<QColor>();
    QVERIFY(unselected != selected);

    bar->setProperty("currentIndex", 1);
    QVERIFY(motion->usesSprings());
    const SpringSimulation alpha(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    stepped.step(0);
    stepped.step(40);
    QQuickItem *indicator = second->property("indicatorItem").value<QQuickItem *>();
    QVERIFY(indicator);
    QCOMPARE(indicator->opacity(), alpha.x(0.040));
    QCOMPARE(icon->property("color").value<QColor>(),
             Material3::mixColors(unselected, selected, alpha.x(0.040)));
    stepped.step(1500);
    stepped.step(16);
    QCOMPARE(indicator->opacity(), 1.0);
    QCOMPARE(icon->property("color").value<QColor>(), selected);
    // the one that was chosen has lost its indicator
    QVERIFY(!first->property("indicatorItem").value<QQuickItem *>());
    QVERIFY(!motion->isIndicatorShown() == false);
}

// The level goes back to Material 3 while a way of Material 3 Expressive runs, and the value
// changes then: the way that began with springs ends with springs, from what is shown and
// with the velocity it has. At rest the springs are gone, and the next way is Material 3's.
void tst_NavigationSpring::backToMaterialThreeOnTheWay()
{
    Scene s(expressive);
    s.motion.setSelected(true);
    s.stepped.step(0);
    s.stepped.step(40);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const double shown = s.motion.indicatorScale();
    QCOMPARE(shown, 0.4 + 0.6 * size.x(0.040));
    s.theme()->setStyleVariant(Theme::Material3);
    s.motion.setSelected(false);
    QVERIFY(s.motion.usesSprings());
    QCOMPARE(s.motion.indicatorScale(), shown);
    const SpringSimulation back(Springs::expressiveFastSpatial, size.x(0.040), 0.0,
                                size.dx(0.040), true);
    s.stepped.step(8);
    QCOMPARE(s.motion.indicatorScale(), 0.4 + 0.6 * std::max(0.0, back.x(0.008)));
    s.stepped.step(1500);
    QVERIFY(!s.motion.isIndicatorShown());
    s.motion.setSelected(true);
    QVERIFY(!s.motion.usesSprings());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_NavigationSpring>(argc, argv);
}

#include "tst_navigationspring.moc"
