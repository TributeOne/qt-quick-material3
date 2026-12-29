// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QPointingDevice>

// The first input of a page is a finger, on an item of the app's own that opens a menu: what has
// the focus in the menu does not show it (ink_well.dart:1185-1191). Every scene has an engine of
// its own, in which nothing has asked for the pointer yet (ink/pointerwatch.h).
class tst_MenuFinger : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void theFirstInput_data();
    void theFirstInput();

private:
    QPointingDevice *m_touch = nullptr;
};

void tst_MenuFinger::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    // the first scene of a program sees the application become active
    SteppedScene scene("Item { width: 100; height: 100 }");
    QVERIFY(scene.isValid());
}

void tst_MenuFinger::theFirstInput_data()
{
    // What is on the page, how the tap opens it, and what has the focus then
    QTest::addColumn<QByteArray>("page");
    QTest::addColumn<QByteArray>("open");
    QTest::addColumn<QByteArray>("focused");
    const QByteArray anchor = "MenuAnchor { id: anchor; x: 16; y: 100\n"
                              "menu: Menu { id: menu\n"
                              "MenuItem { id: first; text: \"Item 1\" }\n"
                              "Menu { id: sub; title: \"Sub\"\n"
                              "MenuItem { id: subFirst; text: \"Item 2\" } } }\n"
                              "Item { width: 80; height: 40 } }\n";
    QTest::newRow("a menu of an anchor")
            << anchor << QByteArray("anchor.open(); menu.currentIndex = 0") << QByteArray("first");
    QTest::newRow("its submenu")
            << anchor
            << QByteArray("anchor.open(); menu.currentIndex = 1; sub.popup(); sub.currentIndex = 0")
            << QByteArray("subFirst");
    QTest::newRow("an entry that comes with the tap")
            << QByteArray("MenuAnchor { id: anchor; x: 16; y: 100; menu: Menu { id: menu }\n"
                          "Component { id: entry; MenuItem { text: \"Item 1\" } }\n"
                          "Item { width: 80; height: 40 } }\n")
            << QByteArray("menu.addItem(entry.createObject(null)); anchor.open(); "
                          "menu.currentIndex = 0")
            << QByteArray("menu.itemAt(0)");
    QTest::newRow("a bar") << QByteArray("MenuBar { id: bar; y: 100\n"
                                         "Menu { title: \"File\"; MenuItem { text: \"New\" } } }\n")
                           << QByteArray("bar.itemAt(0).triggered()")
                           << QByteArray("bar.itemAt(0)");
}

void tst_MenuFinger::theFirstInput()
{
    QFETCH(QByteArray, page);
    QFETCH(QByteArray, open);
    QFETCH(QByteArray, focused);
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { id: root; width: 400; height: 320\n"
                       "Theme.platform: Theme.MacOS; Theme.styleVariant: Theme.Material3\n"
                       "function ink() { return " + focused + ".background }\n"
                       "function has() { return ink().focused }\n"
                       "function shows() { return ink().focusShown }\n"
                       + page
                       + "MouseArea { width: 80; height: 80; onClicked: { " + open + " } } }");
    QVERIFY(scene.isValid());
    if (qstrcmp(QTest::currentDataTag(), "a bar") == 0
        && QGuiApplication::platformName() == QLatin1String("cocoa")) {
        QSKIP("Qt shows this menu bar in the bar of the system");
    }
    const auto ask = [&](const char *function) {
        QVariant answer;
        QMetaObject::invokeMethod(scene.root(), function, Q_RETURN_ARG(QVariant, answer));
        return answer;
    };
    QQuickWindow *window = scene.root()->window();
    QTest::touchEvent(window, m_touch).press(0, QPoint(40, 40), window);
    QTest::touchEvent(window, m_touch).release(0, QPoint(40, 40), window);
    scene.step(16);
    scene.step(16);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(ask("has"), QVariant(true));
    QCOMPARE(ask("shows"), QVariant(false));
    // and is not hidden for another reason
    QTest::keyClick(window, Qt::Key_Shift);
    QCOMPARE(ask("shows"), QVariant(true));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuFinger>(argc, argv);
}

#include "tst_menufinger.moc"
