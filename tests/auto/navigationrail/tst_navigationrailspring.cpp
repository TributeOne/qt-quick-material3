// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "color/colormath.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtGui/QColor>

#include <algorithm>

using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;

// The NavigationRail of Material 3 Expressive: the indicator's width and the label's share by the
// fast spatial spring of the theme's motion scheme, the indicator's and the label's opacity and
// the icon's color by its default effects spring (compose material3: NavigationRail.kt:189-216,
// 235-246, 289, 551-553, 562, 704), between the sizes and places of navigation_rail.dart. The
// springs themselves: navigationbar/tst_navigationspring.cpp, for both of the components.
class tst_NavigationRailSpring : public QObject
{
    Q_OBJECT

private slots:
    void selecting_data();
    void selecting();
    void extensionStaysTheSources();
    void nothingMovesWithAnotherNumber();
};

static QByteArray scene(const QByteArray &properties)
{
    return "Item { width: 360; height: 300; Theme.styleVariant: Theme.Material3Expressive\n"
           "NavigationRail { objectName: \"rail\"; height: 300\n"
            + properties
            + "NavigationRailDestination { objectName: \"first\"; text: \"Songs\" }\n"
              "NavigationRailDestination { objectName: \"second\"; text: \"Search\" }\n"
              "NavigationRailDestination { objectName: \"third\"; text: \"Queue\" } } }";
}

static QQuickItem *part(QQuickItem *item, const char *name)
{
    return item->property(name).value<QQuickItem *>();
}

// Lets the time pass and lays the column out, which the window does before it draws
static void pass(SteppedScene &scene, int milliseconds)
{
    scene.step(milliseconds);
    (void)scene.grab();
}

static bool near(qreal a, qreal b)
{
    return qAbs(a - b) < 1e-4;
}

void tst_NavigationRailSpring::selecting_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spatial");
    QTest::addColumn<SpringDescription>("effects");
    QTest::newRow("expressive") << QByteArray() << Springs::expressiveFastSpatial
                                << Springs::expressiveDefaultEffects;
    QTest::newRow("standard") << QByteArray("Theme.motionScheme: Theme.StandardMotion\n")
                              << Springs::standardFastSpatial << Springs::standardDefaultEffects;
}

void tst_NavigationRailSpring::selecting()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    SteppedScene scene(::scene("labelType: NavigationRail.Selected\n" + theme));
    QVERIFY(scene.isValid());
    QQuickItem *first = scene.find(QStringLiteral("first"));
    QQuickItem *second = scene.find(QStringLiteral("second"));
    const auto iconColor = [](QQuickItem *destination) {
        return part(destination, "iconItem")->property("color").value<QColor>();
    };
    const QColor chosen = iconColor(first);
    const QColor other = iconColor(second);
    scene.find(QStringLiteral("rail"))->setProperty("currentIndex", 1);
    scene.step(0);
    const SpringSimulation size(spatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation alpha(effects, 0.0, 1.0, 0.0, true);
    int elapsed = 0;
    for (const int step : { 16, 17, 33, 50, 60 }) {
        pass(scene, step);
        elapsed += step;
        const double sizeNow = std::max(0.0, size.x(elapsed / 1000.0));
        const double alphaNow = std::clamp(alpha.x(elapsed / 1000.0), 0.0, 1.0);
        QQuickItem *indicator = part(second, "indicatorItem");
        QVERIFY(indicator);
        const QRectF drawn = indicator->mapRectToItem(second, QRectF(0, 0, 56, 32));
        QVERIFY2(near(drawn.width(), 56.0 * (0.4 + 0.6 * sizeNow)),
                 qPrintable(QString::number(drawn.width(), 'g', 10)));
        QCOMPARE(indicator->opacity(), alphaNow);
        QVERIFY2(near(second->height(), 44.0 + 20.0 * sizeNow),
                 qPrintable(QString::number(second->height(), 'g', 10)));
        QVERIFY(near(part(second, "labelItem")->opacity(), qRound(alphaNow * 255.0) / 255.0));
        QCOMPARE(iconColor(second), Material3::mixColors(other, chosen, alphaNow));
    }
    pass(scene, 2000);
    QCOMPARE(second->height(), 64.0);
    QCOMPARE(first->height(), 44.0);
    QCOMPARE(iconColor(second), chosen);
    QCOMPARE(iconColor(first), other);
}

// Compose's NavigationRail has no extended form: it stays along Curves.easeInOut in 200 ms
void tst_NavigationRailSpring::extensionStaysTheSources()
{
    SteppedScene scene(::scene({}));
    QVERIFY(scene.isValid());
    QQuickItem *rail = scene.find(QStringLiteral("rail"));
    rail->setProperty("extended", true);
    scene.step(0);
    pass(scene, 80);
    QVERIFY(near(rail->property("extendedProgress").toReal(), 0.33298552));
    pass(scene, 120);
    QCOMPARE(rail->width(), 256.0);
}

void tst_NavigationRailSpring::nothingMovesWithAnotherNumber()
{
    SteppedScene scene(::scene("labelType: NavigationRail.Selected\n"));
    QVERIFY(scene.isValid());
    QQuickItem *second = scene.find(QStringLiteral("second"));
    scene.find(QStringLiteral("rail"))->setProperty("currentIndex", 1);
    scene.step(0);
    pass(scene, 16);
    QVERIFY(second->height() < 64.0);
    scene.find(QStringLiteral("third"))->setParentItem(nullptr);
    pass(scene, 0);
    QCOMPARE(second->height(), 64.0);
    QCOMPARE(part(second, "indicatorItem")->opacity(), 1.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_NavigationRailSpring>(argc, argv);
}

#include "tst_navigationrailspring.moc"
