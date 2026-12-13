// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

// What is seen of a menu's entries is made when the menu opens for the first time: that opening
// shows, step by step, what every later one shows.
class tst_FirstOpening : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void madeWhenOpened();
    void insertedWhileOpen();
    void outsideAMenu();
    void ownLook();
    void widthBefore_data();
    void widthBefore();
    void alignedToTheRight();
    void sameEveryTime_data();
    void sameEveryTime();
};

static const QByteArray menuQml =
        "Item { width: 400; height: 500\n"
        "Menu { objectName: \"menu\"; x: 20; y: 20\n"
        "MenuItem { objectName: \"first\"; text: \"Rename\" }\n"
        "MenuItem { text: \"A longer entry that is wider\" }\n"
        "MenuItem { text: \"Delete\"; enabled: false }\n"
        "} }";

static QObject *menuOf(const SteppedScene &scene)
{
    for (QObject *object : scene.root()->findChildren<QObject *>()) {
        if (object->objectName() == QLatin1String("menu"))
            return object;
    }
    return nullptr;
}

static QQuickItem *entryAt(QObject *menu, int index)
{
    QQuickItem *item = nullptr;
    QMetaObject::invokeMethod(menu, "itemAt", Q_RETURN_ARG(QQuickItem *, item), Q_ARG(int, index));
    return item;
}

static QQuickItem *part(const QQuickItem *entry, const char *name)
{
    return entry->property(name).value<QQuickItem *>();
}

void tst_FirstOpening::initTestCase()
{
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene first("Item { width: 100; height: 100 }");
    QVERIFY(first.isValid());
    QTest::qWait(50);
}

void tst_FirstOpening::madeWhenOpened()
{
    SteppedScene scene(menuQml);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    QVERIFY(menu);
    scene.step(100);
    // the entries are there, with all an app asks of them
    QCOMPARE(menu->property("count").toInt(), 3);
    for (int i = 0; i < 3; ++i) {
        QQuickItem *entry = entryAt(menu, i);
        QVERIFY(entry);
        QVERIFY(!part(entry, "contentItem"));
        QVERIFY(!part(entry, "background"));
        QCOMPARE(entry->implicitHeight(), 48.0);
    }
    QCOMPARE(entryAt(menu, 0)->property("text").toString(), QStringLiteral("Rename"));

    QMetaObject::invokeMethod(menu, "open");
    for (int i = 0; i < 3; ++i) {
        QVERIFY(part(entryAt(menu, i), "labelItem"));
        QVERIFY(part(entryAt(menu, i), "background"));
    }
    const QQuickItem *label = part(entryAt(menu, 0), "labelItem");
    scene.step(0);
    scene.step(300);
    QMetaObject::invokeMethod(menu, "close");
    scene.step(0);
    scene.step(300);
    QMetaObject::invokeMethod(menu, "open");
    QCOMPARE(part(entryAt(menu, 0), "labelItem"), label);
}

void tst_FirstOpening::insertedWhileOpen()
{
    SteppedScene scene("Item { id: root; width: 400; height: 500\n"
                       "function add() { menu.addItem(entry.createObject(root)) }\n"
                       "Component { id: entry; MenuItem { text: \"Later\" } }\n"
                       "Menu { id: menu; objectName: \"menu\"; MenuItem { text: \"First\" } } }");
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    QMetaObject::invokeMethod(menu, "open");
    scene.step(0);
    scene.step(300);
    QMetaObject::invokeMethod(scene.root(), "add");
    QCOMPARE(menu->property("count").toInt(), 2);
    QVERIFY(part(entryAt(menu, 1), "labelItem"));
}

void tst_FirstOpening::outsideAMenu()
{
    SteppedScene scene("Item { width: 200; height: 100\n"
                       "MenuItem { objectName: \"entry\"; text: \"Alone\" } }");
    QVERIFY(scene.isValid());
    const auto *entry = scene.find(QStringLiteral("entry"));
    QVERIFY(part(entry, "labelItem"));
    QVERIFY(entry->width() > 24);
}

// An app's own content stays, also with a width of its own made of both parts, and an entry
// it hides by a height of 0 stays without one
void tst_FirstOpening::ownLook()
{
    SteppedScene scene("Item { width: 400; height: 500\n"
                       "Menu { objectName: \"menu\"\n"
                       "MenuItem { id: own; text: \"Own\"\n"
                       "implicitWidth: Math.min(280, Math.max(implicitBackgroundWidth,"
                       " implicitContentWidth + leftPadding + rightPadding))\n"
                       "contentItem: Rectangle { objectName: \"own\"; implicitWidth: 180;"
                       " implicitHeight: 20 } }\n"
                       "MenuItem { property bool offered: false; text: \"Hidden\"; visible: offered;"
                       " height: offered ? implicitHeight : 0 } } }");
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    QQuickItem *entry = entryAt(menu, 0);
    QQuickItem *hidden = entryAt(menu, 1);
    QCOMPARE(entry->implicitWidth(), 204.0);
    QCOMPARE(hidden->height(), 0.0);
    QCOMPARE(hidden->property("text").toString(), QStringLiteral("Hidden"));
    QMetaObject::invokeMethod(menu, "open");
    scene.step(0);
    scene.step(300);
    QCOMPARE(part(entry, "contentItem")->objectName(), QStringLiteral("own"));
    QVERIFY(!part(entry, "labelItem"));
    QVERIFY(part(entry, "background"));
    QCOMPARE(entry->implicitWidth(), 204.0);
    QCOMPARE(menu->property("width").toReal(), 224.0);
    QCOMPARE(hidden->height(), 0.0);
    QVERIFY(!hidden->isVisible());
}

void tst_FirstOpening::widthBefore_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("font");
    QTest::newRow("short") << QStringLiteral("Rename") << QString();
    QTest::newRow("kerning") << QStringLiteral("AVATAR To. Wave") << QString();
    QTest::newRow("space at the end") << QStringLiteral("Rename ") << QString();
    QTest::newRow("two lines") << QStringLiteral("One\\nAnother, longer one") << QString();
    QTest::newRow("accents") << QString::fromUtf8("L\u00f6schen, na\u00efve \u65e5\u672c\u8a9e") << QString();
    QTest::newRow("empty") << QString() << QString();
    QTest::newRow("larger") << QStringLiteral("Rename") << QStringLiteral("font.pixelSize: 21");
    QTest::newRow("bold") << QStringLiteral("Rename it") << QStringLiteral("font.bold: true");
    QTest::newRow("wider than a menu")
            << QStringLiteral("An entry that says a lot more than has room in the widest menu")
            << QString();
}

// The sizes an app reads before the first opening are those of later ones
void tst_FirstOpening::widthBefore()
{
    QFETCH(QString, text);
    QFETCH(QString, font);
    SteppedScene scene("Item { width: 400; height: 500\n"
                       "Menu { objectName: \"menu\"; MenuItem { text: \"" + text.toUtf8() + "\"; "
                       + font.toUtf8() + " } MenuItem { text: \"I\" } } }");
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    QQuickItem *entry = entryAt(menu, 0);
    QVERIFY(!part(entry, "labelItem"));
    const qreal implicitWidth = entry->implicitWidth();
    const qreal menuImplicitWidth = menu->property("implicitWidth").toReal();
    const qreal menuWidth = menu->property("width").toReal();
    QMetaObject::invokeMethod(menu, "open");
    scene.step(0);
    scene.step(300);
    QVERIFY(part(entry, "labelItem"));
    QCOMPARE(entry->implicitWidth(), implicitWidth);
    QCOMPARE(menu->property("implicitWidth").toReal(), menuImplicitWidth);
    QCOMPARE(menu->property("width").toReal(), menuWidth);
    QCOMPARE_GE(menuWidth, 112.0);
}

// The common way to open a menu below a button with both right edges in one line
void tst_FirstOpening::alignedToTheRight()
{
    SteppedScene scene(
            "Item { width: 600; height: 500\n"
            "function show() { menu.popup(button, button.width - menu.width, button.height) }\n"
            "Item { id: button; x: 450; y: 20; width: 60; height: 40 }\n"
            "Menu { id: menu; objectName: \"menu\"; MenuItem { text: \"A rather long entry here\" } } }");
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    for (int opening = 0; opening < 2; ++opening) {
        QMetaObject::invokeMethod(scene.root(), "show");
        scene.step(0);
        scene.step(300);
        QCOMPARE_GT(menu->property("width").toReal(), 112.0);
        // the parent is the button, 60 wide
        QCOMPARE(menu->property("x").toReal() + menu->property("width").toReal(), 60.0);
        QMetaObject::invokeMethod(menu, "close");
        scene.step(0);
        scene.step(400);
    }
}

void tst_FirstOpening::sameEveryTime_data()
{
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

void tst_FirstOpening::sameEveryTime()
{
    QFETCH(bool, dark);
    QByteArray qml = menuQml;
    if (dark)
        qml.replace("height: 500\n", "height: 500; Theme.brightness: Theme.Dark\n");
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    QList<QVariantList> frames[2];
    QList<QImage> pictures[2];
    for (QList<QVariantList> &opening : frames) {
        const auto index = &opening - frames;
        const auto record = [&] {
            QVariantList values;
            for (const char *name : { "x", "y", "width", "height", "opacity", "implicitWidth" })
                values << menu->property(name);
            for (int i = 0; i < 3; ++i) {
                const QQuickItem *entry = entryAt(menu, i);
                const QQuickItem *label = part(entry, "labelItem");
                values << entry->opacity() << entry->size() << label->size()
                       << label->mapToScene({ 0, 0 }) << label->property("color");
            }
            opening << values;
            pictures[index] << scene.grab();
        };
        QMetaObject::invokeMethod(menu, "open");
        record();
        scene.step(0);
        for (int time = 0; time < 320; time += 20) {
            scene.step(20);
            record();
        }
        QMetaObject::invokeMethod(menu, "close");
        scene.step(0);
        scene.step(400);
        scene.step(0);
        QVERIFY(!menu->property("visible").toBool());
    }
    QCOMPARE(frames[0].size(), frames[1].size());
    for (qsizetype frame = 0; frame < frames[0].size(); ++frame) {
        // Qt gives a popup the opacity 1 when it has closed, so the second opening begins with
        // that until its first step; nothing of it is seen then, and the pictures are equal
        if (frame > 0)
            QCOMPARE(frames[0].at(frame), frames[1].at(frame));
        QVERIFY2(pictures[0].at(frame) == pictures[1].at(frame),
                 qPrintable(QStringLiteral("picture %1").arg(frame)));
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_FirstOpening>(argc, argv);
}

#include "tst_firstopening.moc"
