// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>
#include <QtCore/QRegularExpression>

#include <algorithm>
#include <memory>

using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// What moves in a Menu with Material 3 Expressive that is open, on the stepped clock: the
// corners, the container and the icon of an entry that is selected (compose material3:
// Menu.kt:2013-2020, 2069-2094), and the corners of a group that a mouse comes to and leaves
// (Menu.kt:286-307, 2289-2313).
class tst_MenuSelection : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void selected_data();
    void selected();
    void deselectedOnTheWay();
    void iconBesideAnother();
    void aloneInALayout();
    void nothingMovesUnseen();
    void levelBackOnTheWay();
    void destroyedOnTheWay();
    void groupHoveredAndLeft();
    void groupUnderAFinger();
    void groupKeepsItsCornersWhileClosing();
};

struct Menu
{
    explicit Menu(SteppedScene &scene) : scene(scene)
    {
        popup = scene.find<QObject>(QStringLiteral("menu"));
    }
    void open() const
    {
        QMetaObject::invokeMethod(popup, "open");
        scene.step(0);
        scene.step(1500);
        scene.step(0);
        scene.grab();
    }
    QQuickItem *at(int index) const { return item("itemAt", index); }
    QQuickItem *group(int index) const { return item("groupItemAt", index); }
    QQuickItem *item(const char *function, int index) const
    {
        QQuickItem *found = nullptr;
        QMetaObject::invokeMethod(popup, function, Q_RETURN_ARG(QQuickItem *, found),
                                  Q_ARG(int, index));
        return found;
    }

    SteppedScene &scene;
    QObject *popup = nullptr;
};

static QQuickItem *part(const QObject *of, const char *name)
{
    return of ? of->property(name).value<QQuickItem *>() : nullptr;
}

// The container of an entry, which the template's background holds
static QQuickItem *containerOf(const QObject *entry)
{
    QQuickItem *container = part(entry, "containerItem");
    return container ? container : part(entry, "background");
}

static double top(const QQuickItem *item)
{
    return item->property("topLeftRadius").toDouble();
}

static double bottom(const QQuickItem *item)
{
    return item->property("bottomRightRadius").toDouble();
}

static QByteArray sceneOf(const QByteArray &content, const QByteArray &theme = QByteArray())
{
    return "import QtQuick.Controls\n"
           "Item { width: 400; height: 500; Theme.styleVariant: Theme.Material3Expressive; " + theme
            + "\nMenu { objectName: \"menu\"; x: 20; y: 20\n" + content + "\n} }";
}

static const QByteArray two = "MenuItem { text: \"One\"; checkable: true }\n"
                              "MenuItem { text: \"Two\"; checkable: true }";

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

void tst_MenuSelection::selected_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spatial");
    QTest::addColumn<SpringDescription>("effects");
    QTest::newRow("expressive") << QByteArray() << Springs::expressiveFastSpatial
                                << Springs::expressiveFastEffects;
    QTest::newRow("standard") << QByteArray("Theme.motionScheme: Theme.StandardMotion")
                              << Springs::standardFastSpatial << Springs::standardFastEffects;
}

void tst_MenuSelection::selected()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    SteppedScene scene(sceneOf(two, theme));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QQuickItem *entry = menu.at(0);
    const QQuickItem *container = containerOf(entry);
    const double labelAt = part(entry, "labelItem")->mapToScene({}).x();
    QCOMPARE(top(container), 12.0);
    QCOMPARE(bottom(container), 4.0);
    entry->setProperty("checked", true);
    scene.step(0);
    const SpringSimulation shape(spatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation fade(effects, 0.0, 1.0, 0.0, true);
    const QColor group = menu.group(0)->property("color").value<QColor>();
    // tertiaryContainer of the light baseline scheme
    const QColor filled(0xff, 0xd8, 0xe4);
    double most = 0.0;
    int at = 0;
    for (int step : steps) {
        scene.step(step);
        at += step;
        const double progress = shape.x(at / 1000.0);
        const double share = std::clamp(fade.x(at / 1000.0), 0.0, 1.0);
        QCOMPARE(top(container), 12.0);
        // beyond the end too, as far as the spring goes
        QCOMPARE(bottom(container), 4.0 + 8.0 * progress);
        most = std::max(most, bottom(container));
        QCOMPARE(part(entry, "labelItem")->mapToScene({}).x() - labelAt, 20.0 * progress);
        QCOMPARE(part(entry, "iconItem")->parentItem()->opacity(), share);
        // from the color of the group to that of a selected entry, by the same share
        const QColor color = container->property("color").value<QColor>();
        QCOMPARE(color.alpha(), 255);
        const auto between = [share](float from, float to) { return from + (to - from) * share; };
        QVERIFY(qAbs(color.redF() - between(group.redF(), filled.redF())) < 0.003);
        QVERIFY(qAbs(color.greenF() - between(group.greenF(), filled.greenF())) < 0.003);
        QVERIFY(qAbs(color.blueF() - between(group.blueF(), filled.blueF())) < 0.003);
    }
    QCOMPARE(most > 12.0, theme.isEmpty());
    scene.step(1500);
    QCOMPARE(bottom(container), 12.0);
}

// Back on its way: the corners from where they are and from rest, as the origin's shape does
// (buttons/cornershapemotion.h); the color and the icon turn with the velocity they have
void tst_MenuSelection::deselectedOnTheWay()
{
    SteppedScene scene(sceneOf(two));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QQuickItem *entry = menu.at(0);
    const QQuickItem *container = containerOf(entry);
    const double labelAt = part(entry, "labelItem")->mapToScene({}).x();
    entry->setProperty("checked", true);
    scene.step(0);
    scene.step(40);
    const SpringSimulation there(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const double p = there.x(0.040);
    entry->setProperty("checked", false);
    scene.step(0);
    QCOMPARE(bottom(container), 4.0 + 8.0 * p);
    const SpringSimulation corners(Springs::expressiveFastSpatial, 1.0 - p, 1.0, 0.0, true);
    const SpringSimulation icon(Springs::expressiveFastSpatial, p, 0.0, there.dx(0.040), true);
    int last = 0;
    for (int at : { 8, 24, 60 }) {
        scene.step(at - last);
        last = at;
        QCOMPARE(bottom(container), 12.0 - 8.0 * corners.x(at / 1000.0));
        QCOMPARE(part(entry, "labelItem")->mapToScene({}).x() - labelAt,
                 20.0 * std::max(0.0, icon.x(at / 1000.0)));
    }
    scene.step(1500);
    QCOMPARE(bottom(container), 4.0);
    QCOMPARE(container->property("color").value<QColor>().alpha(), 0);
    QVERIFY(!part(entry, "iconItem"));
}

// With an icon of its own the selected one is there at once (Menu.kt:2084-2088)
void tst_MenuSelection::iconBesideAnother()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"One\"; checkable: true; icon.name: \"edit\";"
                               " selectedIcon: \"done\" } MenuItem { text: \"Two\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QQuickItem *entry = menu.at(0);
    const double labelAt = part(entry, "labelItem")->mapToScene({}).x();
    QCOMPARE(part(entry, "iconItem")->property("name").toString(), QStringLiteral("edit"));
    entry->setProperty("checked", true);
    scene.step(0);
    scene.step(8);
    QCOMPARE(part(entry, "iconItem")->property("name").toString(), QStringLiteral("done"));
    QCOMPARE(part(entry, "iconItem")->parentItem()->opacity(), 1.0);
    QCOMPARE(part(entry, "labelItem")->mapToScene({}).x(), labelAt);
}

// An entry outside of a menu whose layout gives it its implicit width, which the icon that comes
// changes: the width moves with it, and no binding goes round in a circle (init())
void tst_MenuSelection::aloneInALayout()
{
    SteppedScene scene("import QtQuick.Layouts\n"
                       "Item { width: 300; height: 100\n"
                       "Theme.styleVariant: Theme.Material3Expressive\n"
                       "RowLayout { MenuItem { objectName: \"entry\"; text: \"One\"\n"
                       "checkable: true } } }");
    QVERIFY(scene.isValid());
    QQuickItem *entry = scene.find(QStringLiteral("entry"));
    QVERIFY(entry);
    scene.step(16);
    scene.grab();
    const double narrow = entry->width();
    for (const bool checked : { true, false }) {
        entry->setProperty("checked", checked);
        scene.step(0);
        scene.step(24);
        scene.grab();
        QVERIFY(entry->width() > narrow && entry->width() < narrow + 20);
        scene.step(1500);
        scene.grab();
        QCOMPARE(entry->width(), checked ? narrow + 20 : narrow);
    }
}

void tst_MenuSelection::nothingMovesUnseen()
{
    SteppedScene scene(sceneOf(two));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QMetaObject::invokeMethod(menu.popup, "close");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    menu.at(0)->setProperty("checked", true);
    QMetaObject::invokeMethod(menu.popup, "open");
    scene.step(0);
    QCOMPARE(bottom(containerOf(menu.at(0))), 12.0);
}

// The level goes back while the corners are on their way: the entry has the other look at once
void tst_MenuSelection::levelBackOnTheWay()
{
    SteppedScene scene(sceneOf(two));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    menu.at(0)->setProperty("checked", true);
    scene.step(0);
    scene.step(24);
    qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(scene.root()))
            ->setStyleVariant(Theme::Material3);
    scene.step(8);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(400);
    QVERIFY(!part(menu.at(0), "iconItem"));
    QCOMPARE(menu.at(0)->height(), 48.0);
}

void tst_MenuSelection::destroyedOnTheWay()
{
    SteppedScene scene(sceneOf(two));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    menu.at(0)->setProperty("checked", true);
    scene.step(0);
    scene.step(24);
    delete menu.at(0);
    scene.step(24);
    scene.grab();
    scene.step(600);
    QCOMPARE(menu.popup->property("count").toInt(), 1);
}

static const QByteArray groups = "MenuGroup { MenuItem { text: \"One\" } MenuItem { text: \"Two\" } }\n"
                                 "MenuGroup { MenuItem { text: \"Three\" } }";

// Hovered and left again a group has 8 on all corners, and those of its place when it is
// hovered again. One the mouse never was on keeps them.
void tst_MenuSelection::groupHoveredAndLeft()
{
    SteppedScene scene(sceneOf(groups));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(390, 490));
    menu.open();
    const QQuickItem *first = menu.group(0);
    const QQuickItem *second = menu.group(1);
    QCOMPARE(top(first), 16.0);
    QTest::mouseMove(window, QPoint(60, 50));
    scene.step(0);
    scene.step(400);
    QCOMPARE(top(first), 16.0);
    QTest::mouseMove(window, QPoint(60, 60));
    QTest::mouseMove(window, QPoint(60, 150));
    scene.step(0);
    const SpringSimulation shape(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    scene.step(40);
    QCOMPARE(top(first), 16.0 - 8.0 * shape.x(0.040));
    QCOMPARE(bottom(first), 8.0);
    QCOMPARE(bottom(second), 16.0);
    scene.step(1500);
    QCOMPARE(top(first), 8.0);
    QTest::mouseMove(window, QPoint(60, 50));
    scene.step(0);
    scene.step(1500);
    QCOMPARE(top(first), 16.0);
    QCOMPARE(bottom(second), 8.0);
    // out of the menu
    QTest::mouseMove(window, QPoint(390, 490));
    scene.step(0);
    scene.step(1500);
    QCOMPARE(top(first), 8.0);
    // the next opening begins without a hover
    QMetaObject::invokeMethod(menu.popup, "close");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    menu.open();
    QCOMPARE(top(menu.group(0)), 16.0);
    QCOMPARE(bottom(menu.group(1)), 16.0);
}

void tst_MenuSelection::groupUnderAFinger()
{
    SteppedScene scene(sceneOf(groups));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QQuickWindow *window = scene.root()->window();
    std::unique_ptr<QPointingDevice> finger(QTest::createTouchDevice());
    QTest::touchEvent(window, finger.get()).press(0, QPoint(60, 50));
    scene.step(16);
    QTest::touchEvent(window, finger.get()).move(0, QPoint(60, 150));
    scene.step(400);
    QCOMPARE(top(menu.group(0)), 16.0);
    QTest::touchEvent(window, finger.get()).release(0, QPoint(390, 490));
    scene.step(400);
    QCOMPARE(top(menu.group(0)), 16.0);
}

// A click on an entry closes the menu under the mouse: the group it is on is no group that was
// left. What the pointer does while the menu closes is not the menu's any more.
void tst_MenuSelection::groupKeepsItsCornersWhileClosing()
{
    SteppedScene scene(sceneOf(groups));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(60, 45));
    QTest::mouseMove(window, QPoint(60, 50));
    scene.step(400);
    QCOMPARE(top(menu.group(0)), 16.0);
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(60, 50));
    scene.step(0);
    for (int i = 0; i < 6; ++i) {
        scene.step(12);
        QVERIFY(menu.popup->property("visible").toBool());
        QCOMPARE(top(menu.group(0)), 16.0);
        QCOMPARE(bottom(menu.group(1)), 16.0);
    }
}

void tst_MenuSelection::init()
{
    QTest::failOnWarning(QRegularExpression(QStringLiteral("TypeError|ReferenceError|Binding loop")));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuSelection>(argc, argv);
}

#include "tst_menuselection.moc"
