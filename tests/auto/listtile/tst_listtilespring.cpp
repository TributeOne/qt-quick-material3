// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "color/colormath.h"
#include "listtile/listtiletexts.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>

#include <algorithm>

using Material3::ListTileTexts;
using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// The colors of the texts of a ListTile of Material 3 Expressive on the stepped clock
// (ink/steppedscene.h): from the colors shown to those of the state by the default effects
// spring of the theme's motion scheme (compose material3: ListItem.kt:1503, 1518-1536), where
// the tile of Material 3 has 200 ms. The numbers expected are those of the part's
// SpringSimulation for the springs of Springs.
class tst_ListTileSpring : public QObject
{
    Q_OBJECT

private slots:
    void colorsByTheDefaultEffectsSpring_data();
    void colorsByTheDefaultEffectsSpring();
    void changedOnTheWayGoesOnFromTheColorsShown();
    void levelChangesAtRunTime();
    void backToMaterialThreeOnTheWay();
    void destroyedOnTheWay();
    void materialThreeHasItsDuration();
};

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive; ";
static const QByteArray expressiveStandard =
        "Theme.styleVariant: Theme.Material3Expressive; "
        "Theme.motionScheme: Theme.StandardMotion; ";
static const QByteArray materialThree = "Theme.motionScheme: Theme.StandardMotion; ";

// A tile in a scene and the colors of its texts
struct Tile
{
    explicit Tile(const QByteArray &theme)
        : scene("Rectangle { id: page; width: 360; height: 240; color: \"white\"\n"
                "Theme.brightness: Theme.Light; " + theme
                + "\nreadonly property color onSurface: page.Theme.colorScheme.onSurface\n"
                  "readonly property color primary: page.Theme.colorScheme.primary\n"
                  "ListTile { objectName: \"tile\"; width: 360; title: \"Title\"; "
                  "subtitle: \"More\" } }")
        , item(scene.find(QStringLiteral("tile")))
        , texts(item ? item->findChild<ListTileTexts *>() : nullptr)
    {
        draw();
    }
    // The next frame is drawn, and what begins with it is on the clock
    void draw()
    {
        scene.grab();
        scene.step(0);
    }
    void select(bool selected)
    {
        item->setProperty("selected", selected);
        draw();
    }
    QColor title() const { return texts->titleColor(); }
    QColor named(const char *name) const { return scene.root()->property(name).value<QColor>(); }
    QColor mixed(double share) const
    {
        return Material3::mixColors(named("onSurface"), named("primary"),
                                    std::clamp(share, 0.0, 1.0));
    }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(scene.root(), false));
    }

    SteppedScene scene;
    QQuickItem *item;
    ListTileTexts *texts;
};

void tst_ListTileSpring::colorsByTheDefaultEffectsSpring_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("effects");
    QTest::newRow("expressive") << expressive << Springs::expressiveDefaultEffects;
    QTest::newRow("standard") << expressiveStandard << Springs::standardDefaultEffects;
}

void tst_ListTileSpring::colorsByTheDefaultEffectsSpring()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, effects);
    Tile t(theme);
    QVERIFY(t.item && t.texts);
    QCOMPARE(t.title(), t.named("onSurface"));
    t.select(true);
    QCOMPARE(t.title(), t.named("onSurface"));
    const SpringSimulation fade(effects, 0.0, 1.0, 0.0, true);
    int at = 0;
    for (int step : { 8, 8, 9, 16, 33, 1, 25 }) {
        t.scene.step(step);
        at += step;
        QCOMPARE(t.title(), t.mixed(fade.x(at / 1000.0)));
    }
    t.scene.step(1500);
    QCOMPARE(t.title(), t.named("primary"));
    // at rest nothing is on the clock for it any more
    const QColor rest = t.title();
    t.scene.step(100);
    QCOMPARE(t.title(), rest);
}

// Another state on the way: from the colors that are shown, at rest
void tst_ListTileSpring::changedOnTheWayGoesOnFromTheColorsShown()
{
    Tile t(expressive);
    t.select(true);
    t.scene.step(24);
    const QColor shown = t.title();
    QVERIFY(shown != t.named("onSurface") && shown != t.named("primary"));
    t.select(false);
    QCOMPARE(t.title(), shown);
    const SpringSimulation fade(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    t.scene.step(16);
    QCOMPARE(t.title(), Material3::mixColors(shown, t.named("onSurface"), fade.x(0.016)));
    t.scene.step(1500);
    QCOMPARE(t.title(), t.named("onSurface"));
}

void tst_ListTileSpring::levelChangesAtRunTime()
{
    Tile t(materialThree);
    t.select(true);
    t.scene.step(100);
    const QColor shown = t.title();
    QCOMPARE(shown, t.mixed(0.5));
    // on the way: the spring begins with what is shown
    t.theme()->setStyleVariant(Theme::Material3Expressive);
    t.select(false);
    QCOMPARE(t.title(), shown);
    const SpringSimulation fade(Springs::standardDefaultEffects, 0.0, 1.0, 0.0, true);
    t.scene.step(16);
    QCOMPARE(t.title(), Material3::mixColors(shown, t.named("onSurface"), fade.x(0.016)));
    t.scene.step(1500);
    t.theme()->setStyleVariant(Theme::Material3);
    t.select(true);
    t.scene.step(100);
    QCOMPARE(t.title(), t.mixed(0.5));
}

// A way that began with the spring ends with it
void tst_ListTileSpring::backToMaterialThreeOnTheWay()
{
    Tile t(expressive);
    t.select(true);
    t.scene.step(24);
    const QColor shown = t.title();
    t.theme()->setStyleVariant(Theme::Material3);
    t.select(false);
    QCOMPARE(t.title(), shown);
    const SpringSimulation fade(Springs::expressiveDefaultEffects, 0.0, 1.0, 0.0, true);
    t.scene.step(16);
    QCOMPARE(t.title(), Material3::mixColors(shown, t.named("onSurface"), fade.x(0.016)));
    t.scene.step(1500);
    QCOMPARE(t.title(), t.named("onSurface"));
    t.select(true);
    t.scene.step(100);
    QCOMPARE(t.title(), t.mixed(0.5));
}

void tst_ListTileSpring::destroyedOnTheWay()
{
    Tile t(expressive);
    t.select(true);
    t.scene.step(24);
    delete t.item;
    t.scene.step(16);
    t.scene.step(600);
}

void tst_ListTileSpring::materialThreeHasItsDuration()
{
    Tile t(materialThree);
    t.select(true);
    int at = 0;
    for (int step : { 30, 50, 70, 45 }) {
        t.scene.step(step);
        at += step;
        QCOMPARE(t.title(), t.mixed(at / 200.0));
    }
    t.scene.step(20);
    QCOMPARE(t.title(), t.named("primary"));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ListTileSpring>(argc, argv);
}

#include "tst_listtilespring.moc"
