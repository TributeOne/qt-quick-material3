// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtQuick/QQuickWindow>
#include <QtTest/QTest>

using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;

// Submenus of a menu of Material 3 Expressive on the stepped clock (ink/steppedscene.h): a submenu
// comes and goes by the springs of every menu of that level, is in its place although the menu it
// belongs to is still scaled when it opens, and is shown until its fade has ended.
class tst_SubmenuSpring : public QObject
{
    Q_OBJECT

private slots:
    void scaledFromItsEntry();
    void besideAnEntryThatIsStillScaled();
    void openedAgainAfterLeft();
    void closesWithItsMenuUntilTheFadesEnd();
    void materialThreeComesAndGoesAtOnce();
};

static QByteArray submenuScene(const QByteArray &variant)
{
    return "import QtQuick.Controls\n"
           "Item { id: root; width: 480; height: 320\n"
           "function openMenu() { menu.popup(anchor, 0, 0) }\n"
           "function enter() { menu.currentIndex = 1 }\n"
           "function closeMenu() { menu.close() }\n"
           "Item { id: anchor; x: 16; y: 16; width: 40; height: 40 }\n"
           "Menu { id: menu; objectName: \"menu\"\n"
           "Theme.platform: Theme.MacOS; Theme.styleVariant: "
            + variant
            + "\nMenuItem { objectName: \"item0\"; text: \"Item 1\" }\n"
              "Menu { objectName: \"sub\"; title: \"Sub\"\n"
              "MenuItem { objectName: \"subItem0\"; text: \"Item 2\" }\n"
              "MenuItem { objectName: \"subItem1\"; text: \"Item 3\" }\n"
              "} } }";
}

struct SubmenuScene
{
    explicit SubmenuScene(const QByteArray &variant) : scene(submenuScene(variant)) { }

    void call(const char *function)
    {
        QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
        scene.step(0);
        // the opening of a submenu waits for the end of what is running
        QCoreApplication::processEvents();
        scene.step(0);
    }
    QObject *menu() const { return scene.find<QObject>(QStringLiteral("menu")); }
    QObject *sub() const { return scene.find<QObject>(QStringLiteral("sub")); }
    static QQuickItem *surface(const QObject *menu)
    {
        return menu->property("background").value<QQuickItem *>();
    }
    // where the menu is drawn without its scale: the template moves the popup while the entry it
    // belongs to is scaled, and the menu's own shift takes that back
    static QPointF place(const QObject *menu)
    {
        const auto *content = menu->property("contentItem").value<QQuickItem *>();
        return content->parentItem()->position() + menu->property("shiftBy").toPointF();
    }
    static bool visible(const QObject *menu) { return menu->property("visible").toBool(); }
    static QRectF box(const QQuickItem *item)
    {
        return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
    }
    void compareBeside() const
    {
        const auto *entry = sub()->property("entry").value<QQuickItem *>();
        QVERIFY(entry);
        const QRectF at = box(entry);
        const QRectF first = box(scene.find<QQuickItem>(QStringLiteral("subItem0")));
        QVERIFY2(qAbs(first.left() - at.right()) < 0.01 && qAbs(first.top() - at.top()) < 0.01,
                 qPrintable(QStringLiteral("(%1, %2) is not beside (%3, %4)")
                                    .arg(first.left()).arg(first.top())
                                    .arg(at.right()).arg(at.top())));
    }

    SteppedScene scene;
};

// By the spring of every menu, beyond its size too, from the point of its edge that is level with
// the middle of its entry (compose material3: Menu.kt:1897-1908, 2216-2242)
void tst_SubmenuSpring::scaledFromItsEntry()
{
    SubmenuScene s("Theme.Material3Expressive");
    QVERIFY(s.scene.isValid());
    s.call("openMenu");
    s.scene.step(1500);
    s.scene.step(0);
    s.call("enter");
    QVERIFY(s.visible(s.sub()));
    const QObject *scaling = s.sub()->property("scaling").value<QObject *>();
    QVERIFY(scaling);
    const QQuickItem *drawn =
            s.sub()->property("contentItem").value<QQuickItem *>()->parentItem();
    const QRectF entry = s.box(s.sub()->property("entry").value<QQuickItem *>());
    const QPointF still(entry.right(), entry.center().y());
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const int rest = SpringMotion::restTime(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0);
    int beyond = 0;
    for (int i = 1; i <= rest + 20; ++i) {
        s.scene.step(1);
        const double expected = i < rest ? 0.8 + 0.2 * size.x(i / 1000.0) : 1.0;
        QVERIFY2(qAbs(scaling->property("xScale").toDouble() - expected) < 1e-5
                         && qAbs(scaling->property("yScale").toDouble() - expected) < 1e-5,
                 qPrintable(QStringLiteral("%1 instead of %2 at %3 ms")
                                    .arg(scaling->property("xScale").toDouble())
                                    .arg(expected).arg(i)));
        const QPointF now = drawn->mapToScene(still - s.place(s.sub()));
        QVERIFY2(qAbs(now.x() - still.x()) < 0.01 && qAbs(now.y() - still.y()) < 0.01,
                 qPrintable(QStringLiteral("moved to (%1, %2) at %3 ms")
                                    .arg(now.x()).arg(now.y()).arg(i)));
        beyond += expected > 1.0;
    }
    QVERIFY(beyond > 20);
}

// Left gives the keys back at once. A submenu that a mouse opens again while it fades leaves them
// with the menu, also when it closes the next time (Qt 6.11.3: qquickpopup.cpp,
// hadActiveFocusBeforeExitTransition).
void tst_SubmenuSpring::openedAgainAfterLeft()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { id: root; width: 480; height: 320\n"
                       "function openMenu() { menu.popup(root, 16, 16) }\n"
                       "Menu { id: menu; objectName: \"menu\"\n"
                       "Theme.platform: Theme.MacOS; Theme.styleVariant: Theme.Material3Expressive\n"
                       "Menu { objectName: \"sub\"; title: \"Sub\"\n"
                       "MenuItem { objectName: \"plain\"; text: \"Item 1\" }\n"
                       "Menu { objectName: \"third\"; title: \"Third\"\n"
                       "MenuItem { objectName: \"deep\"; text: \"Item 2\" } } } } }");
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    if (!QTest::qWaitForWindowActive(window))
        QSKIP("A real window that is not the active one of the desktop: no keys reach it");
    const auto settle = [&] {
        scene.step(0);
        scene.step(0);
        scene.step(1500);
        scene.step(0);
    };
    const auto press = [&](Qt::Key key) {
        QTest::keyClick(window, key);
        settle();
    };
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openMenu"));
    settle();
    const QObject *sub = scene.find<QObject>(QStringLiteral("sub"));
    const QObject *third = scene.find<QObject>(QStringLiteral("third"));
    press(Qt::Key_Down);
    press(Qt::Key_Right);
    press(Qt::Key_Down);
    press(Qt::Key_Right);
    QVERIFY(scene.find(QStringLiteral("deep"))->hasActiveFocus());
    const auto *entry = third->property("entry").value<QQuickItem *>();
    QVERIFY(entry);

    QTest::keyClick(window, Qt::Key_Left);
    const bool atOnce = entry->hasActiveFocus();
    scene.step(0);
    scene.step(16);
    QVERIFY(third->property("closing").toBool());
    const QPoint middle = SubmenuScene::box(entry).center().toPoint();
    QTest::mouseMove(window, middle - QPoint(1, 0));
    QTest::mouseMove(window, middle);
    scene.step(0);
    scene.step(0);
    QVERIFY(!third->property("closing").toBool());
    settle();
    QVERIFY(third->property("opened").toBool());
    QVERIFY(entry->hasActiveFocus());

    press(Qt::Key_Up);
    QVERIFY(!SubmenuScene::visible(third));
    QVERIFY(SubmenuScene::visible(sub));
    QVERIFY(scene.find(QStringLiteral("plain"))->hasActiveFocus());
    QVERIFY(atOnce);
}

void tst_SubmenuSpring::besideAnEntryThatIsStillScaled()
{
    SubmenuScene s("Theme.Material3Expressive");
    QVERIFY(s.scene.isValid());
    s.call("openMenu");
    s.scene.step(24);
    s.call("enter");
    QVERIFY(s.visible(s.sub()));
    s.scene.step(1500);
    s.scene.step(0);
    QVERIFY(s.sub()->property("opened").toBool());
    s.compareBeside();
}

void tst_SubmenuSpring::closesWithItsMenuUntilTheFadesEnd()
{
    SubmenuScene s("Theme.Material3Expressive");
    QVERIFY(s.scene.isValid());
    s.call("openMenu");
    s.scene.step(1500);
    s.call("enter");
    s.scene.step(1500);
    s.scene.step(0);
    s.compareBeside();
    const QObject *sub = s.sub();
    const QPointF place = s.place(sub);
    s.call("closeMenu");
    // both go by the fade (compose material3: Menu.kt:1884-1908)
    const int gone = SpringMotion::restTime(Springs::expressiveFastEffects, 1.0, 0.0, 0.0);
    for (int at = 1; at < gone; ++at) {
        s.scene.step(1);
        QVERIFY2(s.surface(sub)->isVisible() && s.surface(s.menu())->isVisible(),
                 qPrintable(QStringLiteral("a surface is gone at %1 ms").arg(at)));
        const QPointF now = s.place(sub);
        QVERIFY2(qAbs(now.x() - place.x()) < 0.01 && qAbs(now.y() - place.y()) < 0.01,
                 qPrintable(QStringLiteral("moved at %1 ms").arg(at)));
    }
    s.scene.step(1);
    s.scene.step(0);
    QVERIFY(!s.visible(sub));
    QVERIFY(!s.visible(s.menu()));
}

// The source's animated is false (menu_anchor.dart: SubmenuButton)
void tst_SubmenuSpring::materialThreeComesAndGoesAtOnce()
{
    SubmenuScene s("Theme.Material3");
    QVERIFY(s.scene.isValid());
    s.call("openMenu");
    s.scene.step(300);
    s.scene.step(0);
    s.call("enter");
    QVERIFY(s.visible(s.sub()));
    QCOMPARE(s.sub()->property("motionTime").toDouble(), 1.0);
    QCOMPARE(s.sub()->property("opacity").toDouble(), 1.0);
    s.compareBeside();
    s.call("closeMenu");
    QVERIFY(!s.visible(s.sub()));
    // the popup menu it belongs to fades as before
    QVERIFY(s.visible(s.menu()));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SubmenuSpring>(argc, argv);
}

#include "tst_submenuspring.moc"
