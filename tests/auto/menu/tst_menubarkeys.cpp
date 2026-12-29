// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtQuick/QQuickWindow>

// Qt's own switch for the letters after a "&", which macOS has off (qkeysequence.cpp)
QT_BEGIN_NAMESPACE
void Q_GUI_EXPORT qt_set_sequence_auto_mnemonic(bool b);
QT_END_NAMESPACE

// The letters of a MenuBar that has the keys, as on the platforms that have accelerators
class tst_MenuBarKeys : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { qt_set_sequence_auto_mnemonic(true); }
    void letters_data();
    void letters();
    void cleanupTestCase() { qt_set_sequence_auto_mnemonic(false); }
};

void tst_MenuBarKeys::letters_data()
{
    QTest::addColumn<Qt::Key>("key");
    QTest::addColumn<QByteArray>("menu");
    QTest::addColumn<bool>("opens");
    QTest::newRow("of an item") << Qt::Key_V << QByteArray("view") << true;
    QTest::newRow("of a disabled item") << Qt::Key_H << QByteArray("help") << false;
    QTest::newRow("of an item without entries") << Qt::Key_E << QByteArray("empty") << false;
}

void tst_MenuBarKeys::letters()
{
    QFETCH(Qt::Key, key);
    QFETCH(QByteArray, menu);
    QFETCH(bool, opens);
    if (QGuiApplication::platformName() == QLatin1String("cocoa"))
        QSKIP("Qt shows this menu bar in the bar of the system");
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 400; height: 320\n"
                       "MenuBar { objectName: \"bar\"\n"
                       "Menu { title: \"&File\"; MenuItem { text: \"New\" } }\n"
                       "Menu { objectName: \"view\"; title: \"&View\"\n"
                       "MenuItem { text: \"All\" } }\n"
                       "Menu { objectName: \"empty\"; title: \"&Empty\" }\n"
                       "Menu { objectName: \"help\"; title: \"&Help\"; enabled: false\n"
                       "MenuItem { text: \"About\" } } } }");
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    scene.find(QStringLiteral("bar"))->forceActiveFocus();
    QTest::keyClick(window, key);
    scene.step(16);
    scene.step(16);
    const auto *opened = scene.find<QObject>(QString::fromLatin1(menu));
    QVERIFY(opened);
    QCOMPARE(opened->property("visible").toBool(), opens);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuBarKeys>(argc, argv);
}

#include "tst_menubarkeys.moc"
