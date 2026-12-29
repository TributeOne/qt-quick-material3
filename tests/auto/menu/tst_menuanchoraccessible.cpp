// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtGui/QAccessible>
#include <QtTest/QTest>

// What MenuBar and the entries of a menu anchor tell assistive technology: roles, names, states and
// the shortcut beside the name of an entry.
class tst_MenuAnchorAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QAccessible::setActive(true); }
    void entries();
    void bar();
};

static QAccessibleInterface *of(const SteppedScene &scene, const char *name)
{
    return QAccessible::queryAccessibleInterface(scene.find<QObject>(QString::fromLatin1(name)));
}

void tst_MenuAnchorAccessible::entries()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 400; height: 320\n"
                       "function openMenu() { anchor.open() }\n"
                       "MenuAnchor { id: anchor; x: 16; y: 16\n"
                       "menu: Menu { objectName: \"menu\"\n"
                       "MenuItem { objectName: \"save\"; action: Action { text: \"&Save\"; shortcut: \"F5\" } }\n"
                       "MenuItem { objectName: \"check\"; text: \"Hidden\"; checkable: true; checked: true }\n"
                       "MenuItem { objectName: \"off\"; text: \"Off\"; enabled: false }\n"
                       "}\nItem { width: 40; height: 40 } } }");
    QVERIFY(scene.isValid());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openMenu"));
    scene.step(0);
    scene.step(0);

    QAccessibleInterface *save = of(scene, "save");
    QVERIFY(save);
    QCOMPARE(save->role(), QAccessible::MenuItem);
    QCOMPARE(save->text(QAccessible::Name), QStringLiteral("Save"));
    QStringList texts;
    for (int i = 0; i < save->childCount(); ++i) {
        if (save->child(i)->role() == QAccessible::StaticText)
            texts << save->child(i)->text(QAccessible::Name);
    }
    QCOMPARE(texts, QStringList { QStringLiteral("F5") });

    QAccessibleInterface *check = of(scene, "check");
    QVERIFY(check);
    QCOMPARE(check->text(QAccessible::Name), QStringLiteral("Hidden"));
    QVERIFY(check->state().checkable);
    QVERIFY(check->state().checked);
    for (int i = 0; i < check->childCount(); ++i)
        QVERIFY(check->child(i)->role() != QAccessible::CheckBox);

    QAccessibleInterface *off = of(scene, "off");
    QVERIFY(off);
    QVERIFY(off->state().disabled);
}

void tst_MenuAnchorAccessible::bar()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 400; height: 320\n"
                       "property Item item: bar.itemAt(0)\n"
                       "MenuBar { id: bar; objectName: \"bar\"\n"
                       "Menu { title: \"&File\"; MenuItem { text: \"New\" } } } }");
    QVERIFY(scene.isValid());
    if (QGuiApplication::platformName() == QLatin1String("cocoa"))
        QSKIP("Qt shows this menu bar in the bar of the system");
    QAccessibleInterface *bar = of(scene, "bar");
    QVERIFY(bar);
    QCOMPARE(bar->role(), QAccessible::MenuBar);
    QAccessibleInterface *item = QAccessible::queryAccessibleInterface(
            scene.root()->property("item").value<QQuickItem *>());
    QVERIFY(item);
    QCOMPARE(item->role(), QAccessible::MenuItem);
    QCOMPARE(item->text(QAccessible::Name), QStringLiteral("File"));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuAnchorAccessible>(argc, argv);
}

#include "tst_menuanchoraccessible.moc"
