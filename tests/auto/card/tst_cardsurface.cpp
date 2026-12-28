// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QPointingDevice>

#include <cmath>

// What a press on a Card reaches, the ink of a row on it, and its shadow where the card is very
// high. The source's card takes no tap: its Material has no gesture recognizer (card.dart:
// 279-290), so a press on the bare surface goes to what is around the card.
class tst_CardSurface : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void barePressGoesOn();
    void outlineTakesNoPress();
    void rowsTakeTheirPress();
    void dragsTheList();
    void inkOnTheSurface();
    void shadowOfAHighCard();

private:
    QPointingDevice *m_touch = nullptr;
};

void tst_CardSurface::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    SteppedScene scene("Item { width: 10; height: 10 }");
    QVERIFY(scene.isValid());
    // not asserted: a real window that stays behind another one skips as it should
    (void)QTest::qWaitFor([] {
        return QGuiApplication::applicationState() == Qt::ApplicationActive;
    }, 1000);
}

// Two clicks of one test after the other are no double click
void tst_CardSurface::init()
{
    QTest::qWait(5);
}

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

static void tap(SteppedScene &scene, QPointingDevice *touch, QPoint position)
{
    QQuickWindow *window = scene.root()->window();
    QTest::touchEvent(window, touch).press(0, position, window);
    QTest::touchEvent(window, touch).release(0, position, window);
    scene.step(16);
}

static const QByteArray tappedCard =
        "Rectangle { id: scene; width: 300; height: 200; color: \"white\"\n"
        "Theme.brightness: Theme.Light; Theme.platform: Theme.IOS\n"
        "property int around: 0; property int rows: 0\n"
        "MouseArea { width: 300; height: 200; onClicked: ++scene.around\n"
        "Card { objectName: \"card\"; width: 300; height: 200; Column { width: parent.width\n"
        "ListTile { title: \"Row\"; width: parent.width; onClicked: ++scene.rows }\n"
        "ListTile { title: \"Shown\"; width: parent.width; interactive: false } } } } }";

void tst_CardSurface::barePressGoesOn()
{
    SteppedScene scene(tappedCard);
    QVERIFY(scene.isValid());
    scene.grab();
    const QQuickItem *card = scene.find("card");
    // the surface, a row that only shows something, and the margin
    const QPoint places[] = { { 150, 180 }, { 150, 90 }, { 1, 100 } };
    int expected = 0;
    for (const QPoint &place : places) {
        QVERIFY(!takesPress(card, place));
        tap(scene, m_touch, place);
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(scene.root()->property("around").toInt(), ++expected);
        QTest::qWait(5);
        QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, place);
        QCOMPARE(scene.root()->property("around").toInt(), ++expected);
        QTest::qWait(5);
    }
    QCOMPARE(scene.root()->property("rows").toInt(), 0);
}

// The outline lies over what is in the card and lets every press through (material.dart:943-949:
// a painter), on its line too
void tst_CardSurface::outlineTakesNoPress()
{
    SteppedScene scene(QByteArray(tappedCard)
                               .replace("objectName: \"card\";",
                                        "objectName: \"card\"; variant: Card.Outlined;"));
    QVERIFY(scene.isValid());
    scene.grab();
    QVERIFY(scene.find("card")->property("outlineItem").value<QQuickItem *>());
    // the row, at its middle and under the line at the left edge
    int rows = 0;
    for (const QPoint &place : { QPoint(150, 30), QPoint(4, 30) }) {
        tap(scene, m_touch, place);
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(scene.root()->property("rows").toInt(), ++rows);
        QTest::qWait(5);
    }
    // the surface, and the line at its lower edge
    int around = 0;
    for (const QPoint &place : { QPoint(150, 180), QPoint(150, 195) }) {
        QVERIFY(!takesPress(scene.find("card"), place));
        tap(scene, m_touch, place);
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(scene.root()->property("around").toInt(), ++around);
        QTest::qWait(5);
    }
}

void tst_CardSurface::rowsTakeTheirPress()
{
    SteppedScene scene(tappedCard);
    QVERIFY(scene.isValid());
    scene.grab();
    tap(scene, m_touch, { 150, 30 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(scene.root()->property("rows").toInt(), 1);
    QCOMPARE(scene.root()->property("around").toInt(), 0);
}

// A finger on the bare card drags the list it is in
void tst_CardSurface::dragsTheList()
{
    SteppedScene scene("ListView { objectName: \"list\"; width: 300; height: 200; model: 20\n"
                       "Theme.brightness: Theme.Light\n"
                       "delegate: Card { width: 300; height: 120 } }");
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    QPoint at(150, 150);
    QTest::touchEvent(window, m_touch).press(0, at, window);
    for (int i = 0; i < 10; ++i) {
        // a Flickable asks the time between the events
        QTest::qWait(10);
        at.ry() -= 8;
        QTest::touchEvent(window, m_touch).move(0, at, window);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(scene.root()->property("dragging").toBool());
    QVERIFY(scene.root()->property("contentY").toReal() > 20);
    QTest::touchEvent(window, m_touch).release(0, at, window);
}

// The row's hover and press are drawn over the card's color (list_tile.dart: the InkWell paints
// on the Material of the card): black at 4 % for the hover (theme_data.dart:565)
void tst_CardSurface::inkOnTheSurface()
{
    SteppedScene scene(tappedCard);
    QVERIFY(scene.isValid());
    const QColor surface("#f7f2fa"); // surfaceContainerLow (color_scheme.dart)
    QCOMPARE(SteppedScene::colorAt(scene.grab(), 250, 12), surface);
    if (!scene.drawsShaders())
        QSKIP("drawn by shaders, which the software renderer leaves out");
    QTest::mouseMove(scene.root()->window(), { 150, 30 });
    scene.step(200);
    const QColor hovered = SteppedScene::colorAt(scene.grab(), 250, 12);
    QVERIFY2(std::abs(hovered.red() - 237) <= 1 && std::abs(hovered.green() - 232) <= 1,
             qPrintable(hovered.name()));
    QTest::mousePress(scene.root()->window(), Qt::LeftButton, {}, { 150, 30 });
    scene.step(225);
    SKIP_IF_ACTIVATION_LOST(scene);
    const QColor pressed = SteppedScene::colorAt(scene.grab(), 250, 12);
    QVERIFY2(pressed.lightness() < hovered.lightness() - 5, qPrintable(pressed.name()));
    // the other row and the surface beside it stay
    QCOMPARE(SteppedScene::colorAt(scene.grab(), 250, 90), surface);
    QTest::mouseRelease(scene.root()->window(), Qt::LeftButton, {}, { 150, 30 });
}

// The shadow is one item as large as the card: its lower end looks the same at any height
void tst_CardSurface::shadowOfAHighCard()
{
    SteppedScene scene("Rectangle { width: 300; height: 60; color: \"white\"\n"
                       "Theme.brightness: Theme.Light\n"
                       "Card { objectName: \"card\"; width: 300\n"
                       "anchors.bottom: parent.bottom } }");
    QVERIFY(scene.isValid());
    if (!scene.drawsShaders())
        QSKIP("drawn by shaders, which the software renderer leaves out");
    QQuickItem *card = scene.find("card");
    card->setHeight(100);
    const QImage low = scene.grab();
    QVERIFY(SteppedScene::colorAt(low, 150, 57) != QColor(Qt::white));
    for (const double height : { 1000.0, 10000.0, 40000.0 }) {
        card->setHeight(height);
        const QImage high = scene.grab();
        QCOMPARE(high.size(), low.size());
        int worst = 0;
        for (int y = 0; y < low.height(); ++y) {
            for (int x = 0; x < low.width(); ++x) {
                const int difference = qGray(low.pixel(x, y)) - qGray(high.pixel(x, y));
                worst = std::max(worst, std::abs(difference));
            }
        }
        QVERIFY2(worst <= 1, qPrintable(QStringLiteral("%1 at %2").arg(worst).arg(height)));
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_CardSurface>(argc, argv);
}

#include "tst_cardsurface.moc"
