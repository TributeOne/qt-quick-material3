// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QPointingDevice>

// The presses on a ListTile and an ItemDelegate with interactive: false, the source's tile
// without onTap and onLongPress, which has no gesture recognizer (list_tile.dart:987-990,
// ink_well.dart:1349-1376): no item of the tile accepts a press, so a scroller finds nothing
// there that competes with its drag. In a modal popup such a press reaches nothing below it.
class tst_ListTilePress : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void acceptsNoPress_data();
    void acceptsNoPress();
    void handlerOnTheTile_data();
    void handlerOnTheTile();
    void staysInAModalPopup_data();
    void staysInAModalPopup();
};

// Whether a visible and enabled item at or in the given one accepts a press at a point of
// the scene
static bool takesPress(const QQuickItem *item, QPointF scenePosition)
{
    if (!item->isVisible() || !item->isEnabled())
        return false;
    if (item->contains(item->mapFromScene(scenePosition))
        && (item->acceptTouchEvents() || item->acceptedMouseButtons() != Qt::NoButton))
        return true;
    const QList<QQuickItem *> children = item->childItems();
    for (const QQuickItem *child : children) {
        if (takesPress(child, scenePosition))
            return true;
    }
    return false;
}

static QByteArray tileScene(const QByteArray &tile, const QByteArray &inside = {})
{
    return "import QtQuick.Controls\n"
           "Item { id: scene; width: 360; height: 240\n"
           "property int clicks: 0; property int taps: 0\n"
            + tile + " { objectName: \"tile\"; width: 360\n"
            + (tile == "ListTile" ? "title" : "text") + ": \"Playlist\"\n"
            + "onClicked: ++scene.clicks\n" + inside + "} }";
}

static void click(SteppedScene &scene, QPointingDevice *touch, QPoint position)
{
    QQuickWindow *window = scene.root()->window();
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, position);
    scene.step(16);
    // apart, so that the two are no double click
    QTest::qWait(5);
    QTest::touchEvent(window, touch).press(0, position, window);
    QTest::touchEvent(window, touch).release(0, position, window);
    scene.step(16);
}

static void addTiles()
{
    QTest::addColumn<QByteArray>("type");
    QTest::newRow("ListTile") << QByteArray("ListTile");
    QTest::newRow("ItemDelegate") << QByteArray("ItemDelegate");
}

// The application becomes active with its first window: a scene that is the first one counts
// that as a lost activation, and what it tests would be skipped
void tst_ListTilePress::initTestCase()
{
    SteppedScene scene("Item { width: 10; height: 10 }");
    QVERIFY(scene.isValid());
    // not asserted: a real window that stays behind another one skips as it should
    (void)QTest::qWaitFor([] {
        return QGuiApplication::applicationState() == Qt::ApplicationActive;
    }, 1000);
}

void tst_ListTilePress::acceptsNoPress_data()
{
    addTiles();
}

void tst_ListTilePress::acceptsNoPress()
{
    QFETCH(QByteArray, type);
    SteppedScene scene(tileScene(type));
    QVERIFY(scene.isValid());
    QPointingDevice *touch = QTest::createTouchDevice();
    QQuickItem *tile = scene.find(QStringLiteral("tile"));
    QVERIFY(tile);
    // on the title and beside it
    const QPointF places[] = { { 30, 28 }, { 300, 28 } };
    for (int round = 0; round < 2; ++round) {
        tile->setProperty("interactive", true);
        for (const QPointF &place : places)
            QVERIFY(takesPress(tile, place));
        scene.root()->setProperty("clicks", 0);
        click(scene, touch, { 300, 28 });
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(scene.root()->property("clicks").toInt(), 2);

        tile->setProperty("interactive", false);
        for (const QPointF &place : places)
            QVERIFY(!takesPress(tile, place));
        click(scene, touch, { 300, 28 });
        QCOMPARE(scene.root()->property("clicks").toInt(), 2);
    }
}

void tst_ListTilePress::handlerOnTheTile_data()
{
    addTiles();
}

// An app's handler on the tile gets its taps, and the tile is not clicked by them, though
// the handler makes it accept the mouse
void tst_ListTilePress::handlerOnTheTile()
{
    QFETCH(QByteArray, type);
    SteppedScene scene(tileScene(type, "interactive: false\n"
                                       "TapHandler { onTapped: ++scene.taps }\n"));
    QVERIFY(scene.isValid());
    QPointingDevice *touch = QTest::createTouchDevice();
    click(scene, touch, { 300, 28 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(scene.root()->property("taps").toInt(), 2);
    QCOMPARE(scene.root()->property("clicks").toInt(), 0);
    QVERIFY(!scene.find(QStringLiteral("tile"))->property("down").toBool());
}

void tst_ListTilePress::staysInAModalPopup_data()
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<QByteArray>("popup");
    for (const char *type : { "ListTile", "ItemDelegate" }) {
        for (const char *popup : { "Dialog", "BottomSheet" })
            QTest::addRow("%s in a %s", type, popup) << QByteArray(type) << QByteArray(popup);
    }
}

// The press goes on to what lies behind the tile, which in a popup is the popup: the page
// below gets nothing, and the popup stays open
void tst_ListTilePress::staysInAModalPopup()
{
    QFETCH(QByteArray, type);
    QFETCH(QByteArray, popup);
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { id: scene; width: 360; height: 320\n"
                       "property int presses: 0\n"
                       "function openPopup() { popup.open() }\n"
                       "MouseArea { anchors.fill: parent; onPressed: ++scene.presses }\n"
                       + popup + " { id: popup; objectName: \"popup\"\n"
                       + type + " { objectName: \"tile\"; interactive: false\n"
                       "width: popup.availableWidth; implicitWidth: 200 } } }");
    QVERIFY(scene.isValid());
    QPointingDevice *touch = QTest::createTouchDevice();
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openPopup"));
    scene.step(0);
    scene.step(1000);
    auto *opened = scene.find<QObject>(QStringLiteral("popup"));
    QVERIFY(opened->property("opened").toBool());
    auto *tile = opened->findChild<QQuickItem *>(QStringLiteral("tile"));
    if (!tile) {
        // the content of a popup is a child of the window's overlay
        const QList<QQuickItem *> items = scene.root()->window()->findChildren<QQuickItem *>();
        for (QQuickItem *item : items) {
            if (item->objectName() == QLatin1String("tile"))
                tile = item;
        }
    }
    QVERIFY(tile);
    const QPoint place = tile->mapToScene({ tile->width() / 2, tile->height() / 2 }).toPoint();
    click(scene, touch, place);
    scene.step(1000);
    QCOMPARE(scene.root()->property("presses").toInt(), 0);
    QVERIFY(opened->property("opened").toBool());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ListTilePress>(argc, argv);
}

#include "tst_listtilepress.moc"
