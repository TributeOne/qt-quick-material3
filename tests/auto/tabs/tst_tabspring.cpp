// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "color/colormath.h"
#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "tabs/tabmotion.h"
#include "tabs/tabstrip.h"
#include "theme/theme.h"

#include <QtQml/QQmlProperty>
#include <QtQml/qqml.h>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

#include <algorithm>
#include <cmath>

using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::TabMotion;
using Material3::TabPosition;
using Material3::TabSpan;
using Material3::TabStrip;
using Material3::Theme;

// What moves in a TabBar of Material 3 Expressive, as numbers: the indicator's left end and
// its width, and the place of a bar that scrolls, by the default spatial spring of the
// theme's motion scheme, the color of the tab that is chosen by its default effects spring
// and that of the tab that was by its fast one (compose material3: TabRow.kt:405-406,
// 524-527, 680-749, 1140-1160, Tab.kt:269-292), where the bar of Material 3 has 300 ms along
// its curve. The numbers expected are those of the part's SpringSimulation for the springs of
// Springs, on the stepped clock (ink/steppedscene.h).
class tst_TabSpring : public QObject
{
    Q_OBJECT

private slots:
    void indicatorFollowsItsSprings_data();
    void indicatorFollowsItsSprings();
    void indicatorGoesBeyondItsRest();
    void restsOnTheRestOfTheTab_data();
    void restsOnTheRestOfTheTab();
    void turnsRoundWithItsVelocity();
    void colorsFadeInAndOut_data();
    void colorsFadeInAndOut();
    void colorOfATabLeftOnItsWayIn();
    void scrollsByTheSpring_data();
    void scrollsByTheSpring();
    void scrollStaysBetweenTheEnds();
    void pagesTakingOverMakeNoStep();
    void mirroredBar();
    void tabChangesItsWidthOnTheWay();
    void tabLeavesOnTheWay();
    void levelChangesAtRunTime();
    void levelChangesOnTheWay();
    void destroyedOnTheWay();
    void backToMaterialThreeOnTheWay();
    void materialThreeHasNoSprings();
};

static constexpr qreal tolerance = 0.001;

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const qreal a = (actual);                                                             \
        const qreal e = (expected);                                                           \
        QVERIFY2(std::abs(a - e) < tolerance,                                                 \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a).arg(e)));                \
    } while (false)

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive; ";
static const QByteArray expressiveStandard =
        "Theme.styleVariant: Theme.Material3Expressive; "
        "Theme.motionScheme: Theme.StandardMotion; ";
static const QByteArray materialThree = "Theme.motionScheme: Theme.StandardMotion; ";

static void schemes()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spatial");
    QTest::addColumn<SpringDescription>("effects");
    QTest::addColumn<SpringDescription>("fastEffects");
    QTest::newRow("expressive") << expressive << Springs::expressiveDefaultSpatial
                                << Springs::expressiveDefaultEffects
                                << Springs::expressiveFastEffects;
    QTest::newRow("standard") << expressiveStandard << Springs::standardDefaultSpatial
                              << Springs::standardDefaultEffects
                              << Springs::standardFastEffects;
}

static QByteArray tabQml(const QByteArray &text)
{
    return "TabButton { text: \"" + text + "\" }\n";
}

static const QByteArray fourTabs =
        tabQml("Artists") + tabQml("All the albums") + tabQml("Tracks") + tabQml("Lists");

static QByteArray manyTabs()
{
    QByteArray tabs;
    for (int i = 0; i < 12; ++i)
        tabs += tabQml(i % 2 ? "Tab number " + QByteArray::number(i) : QByteArray("T"));
    return tabs;
}

static QByteArray barQml(const QByteArray &theme, const QByteArray &properties = {},
                         const QByteArray &tabs = fourTabs)
{
    return "Item { width: 400; height: 200\n" + theme
            + "\nTabBar { objectName: \"bar\"; width: 400; " + properties + "\n" + tabs + "} }";
}

// Draws a frame. No animation moves on: that is SteppedScene::step().
static void frame(const SteppedScene &scene)
{
    QQuickWindow *window = scene.root()->window();
    QSignalSpy spy(window, &QQuickWindow::afterAnimating);
    window->update();
    QVERIFY(spy.wait(5000));
    QCoreApplication::processEvents();
}

// The bar of a scene and what it draws
struct Bar
{
    explicit Bar(const SteppedScene &scene)
        : item(scene.find(QStringLiteral("bar")))
        , strip(item ? item->property("strip").value<TabStrip *>() : nullptr)
    {
    }

    QQuickItem *tab(int index) const
    {
        QQuickItem *tab = nullptr;
        QMetaObject::invokeMethod(item, "itemAt", Q_RETURN_ARG(QQuickItem *, tab),
                                  Q_ARG(int, index));
        return tab;
    }
    int count() const { return item->property("count").toInt(); }
    void choose(int index) const { item->setProperty("currentIndex", index); }
    QQuickItem *indicator() const { return item->property("indicatorItem").value<QQuickItem *>(); }
    QQuickItem *view() const { return item->property("contentItem").value<QQuickItem *>(); }
    qreal contentX() const { return view()->property("contentX").toReal(); }
    static QColor color(const QQuickItem *tab)
    {
        return tab->property("labelItem").value<QQuickItem *>()->property("color").value<QColor>();
    }
    QRectF rect(const QQuickItem *part) const
    {
        return part->mapRectToItem(item, QRectF(0, 0, part->width(), part->height()));
    }
    TabSpan drawn() const
    {
        const QRectF box = rect(indicator());
        return { box.left(), box.right() };
    }
    // Where the indicator rests below each tab, from where the tabs and labels are drawn
    QList<TabSpan> rests(bool secondary) const
    {
        QList<TabSpan> rests;
        for (int i = 0; i < count(); ++i) {
            QQuickItem *label = tab(i)->property("labelItem").value<QQuickItem *>();
            const QRectF box = rect(secondary ? tab(i) : label);
            rests << (secondary ? TabSpan { box.left(), box.right() }
                                : TabMotion::labelIndicator({ box.left(), box.right() }));
        }
        return rests;
    }

    QQuickItem *item;
    TabStrip *strip;
};

static QColor schemeColor(const QQuickItem *item, const QString &name)
{
    return QQmlProperty::read(item, QStringLiteral("Theme.colorScheme.") + name, qmlContext(item))
            .value<QColor>();
}

static Theme *themeOf(const SteppedScene &scene)
{
    return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(scene.root(), false));
}

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

void tst_TabSpring::indicatorFollowsItsSprings_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spatial");
    QTest::addColumn<bool>("secondary");
    QTest::newRow("expressive") << expressive << Springs::expressiveDefaultSpatial << false;
    QTest::newRow("standard") << expressiveStandard << Springs::standardDefaultSpatial << false;
    QTest::newRow("expressive, secondary")
            << expressive << Springs::expressiveDefaultSpatial << true;
}

// The left end and the width, each by the spring from where it rests below the one tab to
// where it rests below the other (TabRow.kt:698-730)
void tst_TabSpring::indicatorFollowsItsSprings()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(bool, secondary);
    SteppedScene scene(barQml(theme, secondary ? "variant: TabBar.Secondary" : ""));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QVERIFY(bar.strip);
    QVERIFY(!bar.strip->usesSprings());
    const QList<TabSpan> rests = bar.rests(secondary);
    COMPARE_NEAR(bar.drawn().left, rests.at(0).left);
    bar.choose(3);
    frame(scene);
    QVERIFY(bar.strip->usesSprings());
    COMPARE_NEAR(bar.drawn().left, rests.at(0).left);
    const SpringSimulation left(spatial, rests.at(0).left, rests.at(3).left, 0.0, true);
    const SpringSimulation width(spatial, rests.at(0).width(), rests.at(3).width(), 0.0, true);
    scene.step(0);
    int at = 0;
    for (int step : steps) {
        scene.step(step);
        at += step;
        COMPARE_NEAR(bar.drawn().left, left.x(at / 1000.0));
        COMPARE_NEAR(bar.drawn().width(), width.x(at / 1000.0));
    }
}

// Nothing keeps the indicator between the two tabs: the expressive spring takes it beyond
void tst_TabSpring::indicatorGoesBeyondItsRest()
{
    SteppedScene scene(barQml(expressive));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QList<TabSpan> rests = bar.rests(false);
    bar.choose(2);
    frame(scene);
    scene.step(0);
    double furthest = 0.0;
    for (int i = 0; i < 800; ++i) {
        scene.step(1);
        furthest = std::max(furthest, bar.drawn().left);
    }
    const double way = rests.at(2).left - rests.at(0).left;
    QVERIFY(way > 100.0);
    // exp(-pi ratio / sqrt(1 - ratio^2)) of the way, the damping ratio 0.8
    const double beyond = (furthest - rests.at(2).left) / way;
    QVERIFY2(beyond > 0.014 && beyond < 0.016, qPrintable(QString::number(beyond, 'g', 10)));
}

void tst_TabSpring::restsOnTheRestOfTheTab_data()
{
    schemes();
}

// On the rest itself, and then the bar has no springs any more: at rest it is the bar of the
// other level
void tst_TabSpring::restsOnTheRestOfTheTab()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    SteppedScene scene(barQml(theme));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QList<TabSpan> rests = bar.rests(false);
    bar.choose(1);
    frame(scene);
    scene.step(0);
    const int done = std::max(SpringMotion::restTime(spatial, rests.at(0).left, rests.at(1).left,
                                                     0.0),
                              SpringMotion::restTime(spatial, rests.at(0).width(),
                                                     rests.at(1).width(), 0.0));
    QVERIFY2(done > 300 && done < 1200, qPrintable(QString::number(done)));
    for (int i = 0; i < done - 1; ++i)
        scene.step(1);
    QVERIFY(bar.strip->usesSprings());
    scene.step(1);
    QVERIFY(!bar.strip->usesSprings());
    QCOMPARE(bar.strip->indicatorX(),
             bar.strip->mapFromItem(bar.item, { rests.at(1).left, 0 }).x());
    COMPARE_NEAR(bar.drawn().left, rests.at(1).left);
    COMPARE_NEAR(bar.drawn().right, rests.at(1).right);
    QSignalSpy spy(bar.strip, &TabStrip::indicatorChanged);
    scene.step(100);
    scene.step(100);
    QCOMPARE(spy.count(), 0);
}

// Another tab is chosen on the way: both springs go on from where they are with the velocity
// they have
void tst_TabSpring::turnsRoundWithItsVelocity()
{
    SteppedScene scene(barQml(expressive));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QList<TabSpan> rests = bar.rests(false);
    bar.choose(3);
    frame(scene);
    scene.step(0);
    scene.step(80);
    const SpringSimulation left(Springs::expressiveDefaultSpatial, rests.at(0).left,
                                rests.at(3).left, 0.0, true);
    const SpringSimulation width(Springs::expressiveDefaultSpatial, rests.at(0).width(),
                                 rests.at(3).width(), 0.0, true);
    const TabSpan shown = bar.drawn();
    COMPARE_NEAR(shown.left, left.x(0.080));
    bar.choose(0);
    frame(scene);
    // from what is shown
    COMPARE_NEAR(bar.drawn().left, shown.left);
    COMPARE_NEAR(bar.drawn().right, shown.right);
    const SpringSimulation back(Springs::expressiveDefaultSpatial, left.x(0.080),
                                rests.at(0).left, left.dx(0.080), true);
    const SpringSimulation narrow(Springs::expressiveDefaultSpatial, width.x(0.080),
                                  rests.at(0).width(), width.dx(0.080), true);
    scene.step(16);
    COMPARE_NEAR(bar.drawn().left, back.x(0.016));
    COMPARE_NEAR(bar.drawn().width(), narrow.x(0.016));
    // it still goes on for a moment
    QVERIFY(bar.drawn().left > shown.left);
    scene.step(2000);
    COMPARE_NEAR(bar.drawn().left, rests.at(0).left);
}

void tst_TabSpring::colorsFadeInAndOut_data()
{
    schemes();
}

// Tab.kt:274-290: in by the default effects spring, out by the fast one
void tst_TabSpring::colorsFadeInAndOut()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, effects);
    QFETCH(SpringDescription, fastEffects);
    SteppedScene scene(barQml(theme));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QColor rest = schemeColor(bar.item, QStringLiteral("onSurfaceVariant"));
    const QColor chosen = schemeColor(bar.item, QStringLiteral("primary"));
    bar.choose(2);
    frame(scene);
    const SpringSimulation in(effects, 0.0, 1.0, 0.0, true);
    const SpringSimulation out(fastEffects, 1.0, 0.0, 0.0, true);
    scene.step(0);
    int at = 0;
    for (int step : steps) {
        scene.step(step);
        at += step;
        QCOMPARE(Bar::color(bar.tab(2)).rgba(),
                 Material3::mixColors(rest, chosen, in.x(at / 1000.0)).rgba());
        QCOMPARE(Bar::color(bar.tab(0)).rgba(),
                 Material3::mixColors(rest, chosen, out.x(at / 1000.0)).rgba());
        QCOMPARE(Bar::color(bar.tab(1)), rest);
        QCOMPARE(Bar::color(bar.tab(3)), rest);
    }
    scene.step(2000);
    QCOMPARE(Bar::color(bar.tab(2)), chosen);
    QCOMPARE(Bar::color(bar.tab(0)), rest);
}

// A tab that is left while its color comes in goes out from the color it has, and the one
// that was left before goes on
void tst_TabSpring::colorOfATabLeftOnItsWayIn()
{
    SteppedScene scene(barQml(expressive));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QColor rest = schemeColor(bar.item, QStringLiteral("onSurfaceVariant"));
    const QColor chosen = schemeColor(bar.item, QStringLiteral("primary"));
    bar.choose(1);
    frame(scene);
    scene.step(0);
    scene.step(24);
    const SpringSimulation in(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    const SpringSimulation out(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    const QColor second = Bar::color(bar.tab(1));
    const QColor first = Bar::color(bar.tab(0));
    QCOMPARE(second.rgba(), Material3::mixColors(rest, chosen, in.x(0.024)).rgba());
    bar.choose(3);
    frame(scene);
    QCOMPARE(Bar::color(bar.tab(1)), second);
    QCOMPARE(Bar::color(bar.tab(0)), first);
    QCOMPARE(Bar::color(bar.tab(3)), rest);
    const SpringSimulation leave(Springs::expressiveFastEffects, in.x(0.024), 0.0, in.dx(0.024),
                                 true);
    scene.step(16);
    QCOMPARE(Bar::color(bar.tab(1)).rgba(),
             Material3::mixColors(rest, chosen, std::clamp(leave.x(0.016), 0.0, 1.0)).rgba());
    QCOMPARE(Bar::color(bar.tab(0)).rgba(),
             Material3::mixColors(rest, chosen, out.x(0.040)).rgba());
    QCOMPARE(Bar::color(bar.tab(3)).rgba(), Material3::mixColors(rest, chosen, in.x(0.016)).rgba());
    scene.step(2000);
    QCOMPARE(Bar::color(bar.tab(3)), chosen);
    QCOMPARE(Bar::color(bar.tab(1)), rest);
    QCOMPARE(Bar::color(bar.tab(0)), rest);
}

void tst_TabSpring::scrollsByTheSpring_data()
{
    schemes();
}

// animateScrollTo() by the default spatial spring (TabRow.kt:525, 1140-1160), to the place
// the source has for the tab
void tst_TabSpring::scrollsByTheSpring()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    SteppedScene scene(barQml(theme, "scrollable: true", manyTabs()));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const qreal start = bar.contentX();
    // the place of the other level, which has the same ends
    SteppedScene plain(barQml(materialThree, "scrollable: true", manyTabs()));
    frame(plain);
    const Bar other(plain);
    other.choose(6);
    frame(plain);
    plain.step(0);
    plain.step(400);
    frame(plain);
    const qreal rest = other.contentX();
    QVERIFY(std::abs(rest - start) > 100);

    bar.choose(6);
    frame(scene);
    const SpringSimulation roll(spatial, start, rest, 0.0, true);
    scene.step(0);
    int at = 0;
    for (int step : steps) {
        scene.step(step);
        at += step;
        COMPARE_NEAR(bar.contentX(), roll.x(at / 1000.0));
    }
    scene.step(2000);
    scene.step(16);
    QCOMPARE(bar.contentX(), rest);
}

// The view does not go beyond its ends, as a scroll state takes no more than it has
void tst_TabSpring::scrollStaysBetweenTheEnds()
{
    SteppedScene scene(barQml(expressive, "scrollable: true", manyTabs()));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const qreal first = bar.contentX();
    bar.choose(11);
    frame(scene);
    scene.step(0);
    double furthest = first;
    for (int i = 0; i < 1000; ++i) {
        scene.step(1);
        furthest = std::max(furthest, bar.contentX());
    }
    const qreal last = bar.contentX();
    QVERIFY(last > first + 100);
    QCOMPARE(furthest, last);
    bar.choose(0);
    frame(scene);
    scene.step(0);
    double least = last;
    for (int i = 0; i < 1000; ++i) {
        scene.step(1);
        least = std::min(least, bar.contentX());
    }
    QCOMPARE(bar.contentX(), first);
    QCOMPARE(least, first);
}

// Pages under a finger take the bar while its springs are on their way: the indicator goes
// on from where it is, to where the pages have it, and nothing steps
void tst_TabSpring::pagesTakingOverMakeNoStep()
{
    SteppedScene scene(barQml(expressive, "variant: TabBar.Secondary"));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QList<TabSpan> rests = bar.rests(true);
    bar.choose(2);
    frame(scene);
    scene.step(0);
    scene.step(60);
    const TabSpan shown = bar.drawn();
    QVERIFY(shown.left > rests.at(0).left + 5 && shown.left < rests.at(2).left - 5);
    bar.strip->follow(1.5);
    COMPARE_NEAR(bar.drawn().left, shown.left);
    COMPARE_NEAR(bar.drawn().right, shown.right);
    QVERIFY(bar.strip->usesSprings());
    // on from where it is with the velocity it has, to where the pages have it
    const SpringSimulation toTab(Springs::expressiveDefaultSpatial, rests.at(0).left,
                                 rests.at(2).left, 0.0, true);
    const SpringSimulation toPages(Springs::expressiveDefaultSpatial, toTab.x(0.060),
                                   (rests.at(1).left + rests.at(2).left) / 2, toTab.dx(0.060),
                                   true);
    scene.step(8);
    COMPARE_NEAR(bar.drawn().left, toPages.x(0.008));
    scene.step(2000);
    // where the pages have it: half the way between the second and the third tab
    COMPARE_NEAR(bar.drawn().left, (rests.at(1).left + rests.at(2).left) / 2);
    QVERIFY(!bar.strip->usesSprings());
    bar.strip->follow(1.25);
    COMPARE_NEAR(bar.drawn().left, rests.at(1).left + (rests.at(2).left - rests.at(1).left) / 4);
    QVERIFY(!bar.strip->usesSprings());
}

// In a bar from right to left the indicator goes between the rests of that layout
void tst_TabSpring::mirroredBar()
{
    SteppedScene scene(barQml(expressive + "LayoutMirroring.enabled: true; "
                                           "LayoutMirroring.childrenInherit: true; "));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QVERIFY(bar.item->property("mirrored").toBool());
    const QList<TabSpan> rests = bar.rests(false);
    QVERIFY(rests.at(0).left > rests.at(3).left + 100);
    COMPARE_NEAR(bar.drawn().left, rests.at(0).left);
    bar.choose(3);
    frame(scene);
    const SpringSimulation left(Springs::expressiveDefaultSpatial, rests.at(0).left,
                                rests.at(3).left, 0.0, true);
    const SpringSimulation width(Springs::expressiveDefaultSpatial, rests.at(0).width(),
                                 rests.at(3).width(), 0.0, true);
    scene.step(0);
    int at = 0;
    for (int step : steps) {
        scene.step(step);
        at += step;
        COMPARE_NEAR(bar.drawn().left, left.x(at / 1000.0));
        COMPARE_NEAR(bar.drawn().width(), width.x(at / 1000.0));
    }
    scene.step(2000);
    COMPARE_NEAR(bar.drawn().left, rests.at(3).left);
    COMPARE_NEAR(bar.drawn().right, rests.at(3).right);
}

// The label of the chosen tab gets longer on the way: the springs go on to the new rest
// from where they are, with the velocity they have (TabRow.kt:707-709, 723-725)
void tst_TabSpring::tabChangesItsWidthOnTheWay()
{
    SteppedScene scene(barQml(expressive));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QList<TabSpan> rests = bar.rests(false);
    bar.choose(3);
    frame(scene);
    scene.step(0);
    scene.step(80);
    const SpringSimulation left(Springs::expressiveDefaultSpatial, rests.at(0).left,
                                rests.at(3).left, 0.0, true);
    const SpringSimulation width(Springs::expressiveDefaultSpatial, rests.at(0).width(),
                                 rests.at(3).width(), 0.0, true);
    const TabSpan shown = bar.drawn();
    bar.tab(3)->setProperty("text", QStringLiteral("Lists and more"));
    frame(scene);
    const QList<TabSpan> wider = bar.rests(false);
    QVERIFY(wider.at(3).width() > rests.at(3).width() + 20);
    COMPARE_NEAR(bar.drawn().left, shown.left);
    COMPARE_NEAR(bar.drawn().right, shown.right);
    const SpringSimulation on(Springs::expressiveDefaultSpatial, left.x(0.080), wider.at(3).left,
                              left.dx(0.080), true);
    const SpringSimulation grow(Springs::expressiveDefaultSpatial, width.x(0.080),
                                wider.at(3).width(), width.dx(0.080), true);
    scene.step(16);
    COMPARE_NEAR(bar.drawn().left, on.x(0.016));
    COMPARE_NEAR(bar.drawn().width(), grow.x(0.016));
    scene.step(2000);
    COMPARE_NEAR(bar.drawn().left, wider.at(3).left);
    COMPARE_NEAR(bar.drawn().right, wider.at(3).right);
}

// A tab leaves on the way: the bar rests at once, as that of Material 3, and has no springs
void tst_TabSpring::tabLeavesOnTheWay()
{
    SteppedScene scene(barQml(expressive));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    bar.choose(3);
    frame(scene);
    scene.step(0);
    scene.step(80);
    QVERIFY(bar.strip->usesSprings());
    QQuickItem *second = bar.tab(1);
    QVERIFY(QMetaObject::invokeMethod(bar.item, "removeItem", Q_ARG(QQuickItem *, second)));
    frame(scene);
    frame(scene);
    QVERIFY(!bar.strip->usesSprings());
    QCOMPARE(bar.count(), 3);
    const QList<TabSpan> rests = bar.rests(false);
    COMPARE_NEAR(bar.drawn().left, rests.at(2).left);
    COMPARE_NEAR(bar.drawn().right, rests.at(2).right);
    const TabSpan rest = bar.drawn();
    scene.step(0);
    scene.step(40);
    COMPARE_NEAR(bar.drawn().left, rest.left);
    const QColor chosen = schemeColor(bar.item, QStringLiteral("primary"));
    QCOMPARE(Bar::color(bar.tab(2)), chosen);
}

// The level and the scheme are asked when a tab is chosen
void tst_TabSpring::levelChangesAtRunTime()
{
    SteppedScene scene(barQml(materialThree));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QList<TabSpan> rests = bar.rests(false);
    bar.choose(1);
    frame(scene);
    QVERIFY(!bar.strip->usesSprings());
    scene.step(0);
    scene.step(400);

    themeOf(scene)->setStyleVariant(Theme::Material3Expressive);
    frame(scene);
    QVERIFY(!bar.strip->usesSprings());
    bar.choose(2);
    frame(scene);
    QVERIFY(bar.strip->usesSprings());
    const SpringSimulation standard(Springs::standardDefaultSpatial, rests.at(1).left,
                                    rests.at(2).left, 0.0, true);
    scene.step(0);
    scene.step(40);
    COMPARE_NEAR(bar.drawn().left, standard.x(0.040));
    scene.step(2000);

    themeOf(scene)->setMotionScheme(Theme::ExpressiveMotion);
    bar.choose(0);
    frame(scene);
    const SpringSimulation bouncy(Springs::expressiveDefaultSpatial, rests.at(2).left,
                                  rests.at(0).left, 0.0, true);
    scene.step(0);
    scene.step(40);
    COMPARE_NEAR(bar.drawn().left, bouncy.x(0.040));
    scene.step(2000);

    themeOf(scene)->setStyleVariant(Theme::Material3);
    bar.choose(3);
    frame(scene);
    QVERIFY(!bar.strip->usesSprings());
    scene.step(0);
    scene.step(100);
    const TabPosition at { TabMotion::valueAt(0, 3, 100), 3, 0, true };
    const TabSpan span = TabMotion::elasticIndicator(rests, at, false);
    COMPARE_NEAR(bar.drawn().left, span.left);
    COMPARE_NEAR(bar.drawn().right, span.right);
}

// The level changes while the bar of Material 3 is on its way, and another tab is chosen
// then: the springs begin with the indicator and the colors that are shown
void tst_TabSpring::levelChangesOnTheWay()
{
    SteppedScene scene(barQml(materialThree));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QList<TabSpan> rests = bar.rests(false);
    bar.choose(3);
    frame(scene);
    scene.step(0);
    scene.step(120);
    const TabSpan shown = bar.drawn();
    QVERIFY(shown.left > rests.at(0).left + 5 && shown.left < rests.at(3).left - 5);
    const QColor first = Bar::color(bar.tab(0));
    const QColor last = Bar::color(bar.tab(3));
    themeOf(scene)->setStyleVariant(Theme::Material3Expressive);
    frame(scene);
    bar.choose(1);
    frame(scene);
    QVERIFY(bar.strip->usesSprings());
    COMPARE_NEAR(bar.drawn().left, shown.left);
    COMPARE_NEAR(bar.drawn().right, shown.right);
    QCOMPARE(Bar::color(bar.tab(0)), first);
    QCOMPARE(Bar::color(bar.tab(3)), last);
    const SpringSimulation left(Springs::standardDefaultSpatial, shown.left, rests.at(1).left,
                                0.0, true);
    scene.step(0);
    scene.step(24);
    COMPARE_NEAR(bar.drawn().left, left.x(0.024));
    scene.step(2000);
    COMPARE_NEAR(bar.drawn().left, rests.at(1).left);
    const QColor rest = schemeColor(bar.item, QStringLiteral("onSurfaceVariant"));
    QCOMPARE(Bar::color(bar.tab(0)), rest);
    QCOMPARE(Bar::color(bar.tab(3)), rest);
}

void tst_TabSpring::destroyedOnTheWay()
{
    SteppedScene scene(barQml(expressive, "scrollable: true", manyTabs()));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    bar.choose(7);
    frame(scene);
    scene.step(0);
    scene.step(40);
    QVERIFY(bar.strip->usesSprings());
    delete bar.item;
    scene.step(16);
    scene.step(600);
}

// With Material 3 a motion scheme changes nothing, and no spring is made
void tst_TabSpring::materialThreeHasNoSprings()
{
    SteppedScene scene(barQml(materialThree));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QList<TabSpan> rests = bar.rests(false);
    const QColor rest = schemeColor(bar.item, QStringLiteral("onSurfaceVariant"));
    const QColor chosen = schemeColor(bar.item, QStringLiteral("primary"));
    bar.choose(2);
    frame(scene);
    scene.step(0);
    int at = 0;
    for (int step : { 15, 45, 60, 80, 99 }) {
        scene.step(step);
        at += step;
        QVERIFY(!bar.strip->usesSprings());
        const TabPosition position { TabMotion::valueAt(0, 2, at), 2, 0, true };
        const TabSpan span = TabMotion::elasticIndicator(rests, position, false);
        COMPARE_NEAR(bar.drawn().left, span.left);
        COMPARE_NEAR(bar.drawn().right, span.right);
        QCOMPARE(Bar::color(bar.tab(2)).rgba(),
                 Material3::mixColors(rest, chosen, TabMotion::valueAt(0, 2, at) / 2).rgba());
    }
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(bar.strip, false));
}

// The level goes back to Material 3 while a way of Material 3 Expressive runs, and the value
// changes then: the way that began with springs ends with springs, from what is shown and
// with the velocity it has. At rest the springs are gone, and the next way is Material 3's.
void tst_TabSpring::backToMaterialThreeOnTheWay()
{
    SteppedScene scene(barQml(expressive));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QList<TabSpan> rests = bar.rests(false);
    bar.choose(3);
    frame(scene);
    scene.step(0);
    scene.step(80);
    const SpringSimulation left(Springs::expressiveDefaultSpatial, rests.at(0).left,
                                rests.at(3).left, 0.0, true);
    const TabSpan shown = bar.drawn();
    COMPARE_NEAR(shown.left, left.x(0.080));
    themeOf(scene)->setStyleVariant(Theme::Material3);
    bar.choose(0);
    frame(scene);
    QVERIFY(bar.strip->usesSprings());
    COMPARE_NEAR(bar.drawn().left, shown.left);
    COMPARE_NEAR(bar.drawn().right, shown.right);
    const SpringSimulation back(Springs::expressiveDefaultSpatial, left.x(0.080),
                                rests.at(0).left, left.dx(0.080), true);
    scene.step(16);
    COMPARE_NEAR(bar.drawn().left, back.x(0.016));
    scene.step(2000);
    QVERIFY(!bar.strip->usesSprings());
    COMPARE_NEAR(bar.drawn().left, rests.at(0).left);
    bar.choose(2);
    frame(scene);
    QVERIFY(!bar.strip->usesSprings());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TabSpring>(argc, argv);
}

#include "tst_tabspring.moc"
