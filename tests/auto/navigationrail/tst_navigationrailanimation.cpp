// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"
#include "navigationrail/navigationraildestinations.h"

#include <QtGui/QPointingDevice>
#include <QtGui/QWindow>

using Material3::NavigationRailDestinations;

// The NavigationRail at moments after its choice changed and after it was extended, on the
// test's own clock (ink/steppedscene.h).
//
// The source (navigation_rail.dart): the selection of each destination runs 200 ms (line 618;
// theme.dart:20), its indicator by it as in the NavigationBar (navigation_bar.dart:863-906); with
// NavigationRailLabelType.selected the label takes its height along Curves.easeInOut (lines
// 712-718, 849-919) and fades in an interval of the selection (lines 856-859). The extension
// runs 200 ms along Curves.easeInOut (lines 627-632), and the label beside the icon with it
// (lines 807-848). Nothing moves when the number of destinations changes (lines 443-447).
//
// The expected numbers of the curves were computed outside of this project's code
// (navigationbar/tst_navigationmotion.cpp).
class tst_NavigationRailAnimation : public QObject
{
    Q_OBJECT

private slots:
    void selecting_data();
    void selecting();
    void unselecting();
    void labelBelow_data();
    void labelBelow();
    void extending_data();
    void extending();
    void turnsAroundWhereItIs();
    void nothingMovesWhenMade();
    void nothingMovesWithAnotherNumber();
    void nothingMovesWithAnotherOrder_data();
    void nothingMovesWithAnotherOrder();
    void inkOfAFinger_data();
    void inkOfAFinger();
};

static QByteArray scene(const QByteArray &properties = {})
{
    return "Item { width: 360; height: 300\n"
           "NavigationRail { id: rail; objectName: \"rail\"; height: 300\n"
           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light\n"
            + properties
            + "NavigationRailDestination { objectName: \"first\"; text: \"Songs\" }\n"
              "NavigationRailDestination { objectName: \"second\"; text: \"Search\" }\n"
              "NavigationRailDestination { objectName: \"third\"; text: \"Queue\" } } }";
}

static QQuickItem *part(QQuickItem *item, const char *name)
{
    return item->property(name).value<QQuickItem *>();
}

// The indicator as drawn, in its destination; empty while it is not drawn
static QRectF indicatorOf(QQuickItem *destination)
{
    QQuickItem *indicator = part(destination, "indicatorItem");
    if (!indicator || !indicator->isVisible())
        return {};
    return indicator->mapRectToItem(destination,
                                    QRectF(0, 0, indicator->width(), indicator->height()));
}

// Lets the time pass and lays the column out, which the window does before it draws
static void pass(SteppedScene &scene, int milliseconds)
{
    scene.step(milliseconds);
    (void)scene.grab();
}

// Places and sizes come through the items' transforms in single precision
static bool near(qreal a, qreal b)
{
    return qAbs(a - b) < 1e-4;
}

// in whole 255ths (flutter 3.47.9: rendering/proxy_box.dart:1054)
static qreal drawnOpacity(qreal value)
{
    return qRound(value * 255.0) / 255.0;
}

void tst_NavigationRailAnimation::selecting_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<bool>("shown");
    QTest::addColumn<qreal>("scale");
    // the numbers of the bar at the same parts of its 500 ms
    QTest::newRow("0") << 0 << false << 0.4;
    QTest::newRow("20") << 20 << true << 0.456230292;
    QTest::newRow("40") << 40 << true << 0.780584951;
    QTest::newRow("100") << 100 << true << 0.970502396;
    QTest::newRow("200") << 200 << true << 1.0;
}

void tst_NavigationRailAnimation::selecting()
{
    QFETCH(int, milliseconds);
    QFETCH(bool, shown);
    QFETCH(qreal, scale);
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *second = scene.find(QStringLiteral("second"));
    QVERIFY(indicatorOf(second).isEmpty());
    scene.find(QStringLiteral("rail"))->setProperty("currentIndex", 1);
    scene.step(0);
    pass(scene, milliseconds);
    const QRectF indicator = indicatorOf(second);
    QCOMPARE(!indicator.isEmpty(), shown);
    if (!shown)
        return;
    QVERIFY2(near(indicator.width(), 56.0 * scale),
             qPrintable(QString::number(indicator.width(), 'g', 10)));
    QVERIFY(near(indicator.center().x(), 40.0));
    QCOMPARE(indicator.top(), 6.0);
    QCOMPARE(indicator.height(), 32.0);
}

// The indicator that was chosen is drawn for the 100 ms of its fade
void tst_NavigationRailAnimation::unselecting()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *first = scene.find(QStringLiteral("first"));
    QCOMPARE(indicatorOf(first), QRectF(12, 6, 56, 32));
    scene.find(QStringLiteral("rail"))->setProperty("currentIndex", -1);
    scene.step(0);
    pass(scene, 20);
    QVERIFY(near(indicatorOf(first).width(), 56.0 * 0.999299247));
    pass(scene, 79);
    QVERIFY(!indicatorOf(first).isEmpty());
    pass(scene, 1);
    QVERIFY(indicatorOf(first).isEmpty());
}

void tst_NavigationRailAnimation::labelBelow_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("share");
    QTest::addColumn<qreal>("opacity");
    QTest::addColumn<qreal>("otherShare");
    QTest::addColumn<qreal>("otherOpacity");
    QTest::newRow("0") << 0 << 0.0 << 0.0 << 1.0 << 1.0;
    QTest::newRow("50") << 50 << 0.12868531 << 0.0 << 0.87131469 << 0.0;
    QTest::newRow("80") << 80 << 0.33298552 << 0.3 << 0.66701448 << 0.0;
    QTest::newRow("100") << 100 << 0.5 << 0.5 << 0.5 << 0.0;
    QTest::newRow("150") << 150 << 0.87131469 << 1.0 << 0.12868531 << 0.0;
    QTest::newRow("200") << 200 << 1.0 << 1.0 << 0.0 << 0.0;
}

// NavigationRail.Selected: the icon box, 4 and the label's 16 by their share, 12
// (navigation_rail.dart:862-916)
void tst_NavigationRailAnimation::labelBelow()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, share);
    QFETCH(qreal, opacity);
    QFETCH(qreal, otherShare);
    QFETCH(qreal, otherOpacity);
    SteppedScene scene(::scene("labelType: NavigationRail.Selected\n"));
    QVERIFY(scene.isValid());
    scene.find(QStringLiteral("rail"))->setProperty("currentIndex", 1);
    scene.step(0);
    pass(scene, milliseconds);
    const auto check = [](QQuickItem *destination, qreal share, qreal opacity) {
        QVERIFY2(near(destination->height(), 32.0 + 20.0 * share + 12.0),
                 qPrintable(QString::number(destination->height(), 'g', 10)));
        QQuickItem *label = part(destination, "labelItem");
        QVERIFY(near(label->mapToItem(destination, QPointF()).y(), 32.0 + 4.0 * share));
        QVERIFY2(near(label->opacity(), drawnOpacity(opacity)),
                 qPrintable(QString::number(label->opacity(), 'g', 10)));
    };
    check(scene.find(QStringLiteral("second")), share, opacity);
    check(scene.find(QStringLiteral("first")), otherShare, otherOpacity);
}

void tst_NavigationRailAnimation::extending_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("progress");
    QTest::newRow("0") << 0 << 0.0;
    QTest::newRow("50") << 50 << 0.12868531;
    QTest::newRow("80") << 80 << 0.33298552;
    QTest::newRow("150") << 150 << 0.87131469;
    QTest::newRow("200") << 200 << 1.0;
}

// The rail between its 80 and its 256, the label fading in by the first quarter of the
// progress (navigation_rail.dart:808-822)
void tst_NavigationRailAnimation::extending()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, progress);
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *rail = scene.find(QStringLiteral("rail"));
    QQuickItem *second = scene.find(QStringLiteral("second"));
    rail->setProperty("extended", true);
    scene.step(0);
    pass(scene, milliseconds);
    QVERIFY(near(rail->property("extendedProgress").toReal(), progress));
    QVERIFY2(near(rail->width(), 80.0 + 176.0 * progress),
             qPrintable(QString::number(rail->width(), 'g', 10)));
    QVERIFY(near(second->width(), rail->width()));
    QQuickItem *label = part(second, "labelItem");
    QCOMPARE(label != nullptr, progress > 0.0);
    if (label) {
        QCOMPARE(label->mapToItem(second, QPointF()), QPointF(80, 14));
        QVERIFY(near(label->opacity(), drawnOpacity(qMin(1.0, progress / 0.25))));
    }
}

void tst_NavigationRailAnimation::turnsAroundWhereItIs()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *rail = scene.find(QStringLiteral("rail"));
    rail->setProperty("extended", true);
    scene.step(0);
    pass(scene, 80);
    rail->setProperty("extended", false);
    scene.step(0);
    QVERIFY(near(rail->property("extendedProgress").toReal(), 0.33298552));
    pass(scene, 30);
    QVERIFY(near(rail->property("extendedProgress").toReal(), 0.12868531));
    pass(scene, 50);
    QCOMPARE(rail->property("extendedProgress").toReal(), 0.0);
    QCOMPARE(rail->width(), 80.0);
}

// initState (navigation_rail.dart:614-636)
void tst_NavigationRailAnimation::nothingMovesWhenMade()
{
    SteppedScene scene(::scene("extended: true; currentIndex: 2\n"));
    QVERIFY(scene.isValid());
    QQuickItem *rail = scene.find(QStringLiteral("rail"));
    QCOMPARE(rail->property("extendedProgress").toReal(), 1.0);
    QCOMPARE(rail->width(), 256.0);
    QCOMPARE(indicatorOf(scene.find(QStringLiteral("third"))), QRectF(12, 6, 56, 32));
    QVERIFY(indicatorOf(scene.find(QStringLiteral("first"))).isEmpty());
}

// "No animated segue if the length of the items list changes" (navigation_rail.dart:443-447)
void tst_NavigationRailAnimation::nothingMovesWithAnotherNumber()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *rail = scene.find(QStringLiteral("rail"));
    QQuickItem *first = scene.find(QStringLiteral("first"));
    QQuickItem *second = scene.find(QStringLiteral("second"));
    QQuickItem *third = scene.find(QStringLiteral("third"));
    rail->setProperty("currentIndex", 1);
    rail->setProperty("extended", true);
    scene.step(0);
    pass(scene, 20);
    QVERIFY(indicatorOf(second).width() < 56.0);
    third->setParentItem(nullptr);
    pass(scene, 0);
    QCOMPARE(rail->property("count").toInt(), 2);
    QCOMPARE(rail->property("extendedProgress").toReal(), 1.0);
    QCOMPARE(indicatorOf(second), QRectF(12, 6, 56, 32));
    QVERIFY(indicatorOf(first).isEmpty());
    // a choice in the same moment
    third->setParentItem(second->parentItem());
    rail->setProperty("currentIndex", 2);
    scene.step(0);
    QCOMPARE(indicatorOf(third), QRectF(12, 6, 56, 32));
    QVERIFY(indicatorOf(second).isEmpty());
    // and in the next one it moves again
    QCoreApplication::processEvents();
    rail->setProperty("currentIndex", 0);
    scene.step(0);
    pass(scene, 20);
    QVERIFY(near(indicatorOf(first).width(), 56.0 * 0.456230292));
}

void tst_NavigationRailAnimation::nothingMovesWithAnotherOrder_data()
{
    QTest::addColumn<QByteArray>("change");
    QTest::addColumn<QString>("chosen");
    QTest::addColumn<qreal>("progress");
    // and 20 ms after that
    QTest::addColumn<qreal>("later");
    // the number changes, so the extension ends too (navigation_rail.dart:443-447)
    QTest::newRow("one before the choice") << QByteArray("insert") << QStringLiteral("a") << 1.0
                                           << 1.0;
    QTest::newRow("one before the choice gone") << QByteArray("remove") << QStringLiteral("After")
                                                << 1.0 << 1.0;
    // the order alone does not, so it goes on
    QTest::newRow("moved") << QByteArray("move") << QStringLiteral("a") << 0.33298552
                          << 0.5;
}

// The index names another destination then, which has the whole indicator and the whole label at
// once, and the one that had them has nothing
void tst_NavigationRailAnimation::nothingMovesWithAnotherOrder()
{
    QFETCH(QByteArray, change);
    QFETCH(QString, chosen);
    QFETCH(qreal, progress);
    QFETCH(qreal, later);
    for (const bool labels : { false, true }) {
        SteppedScene scene("Item { id: root; width: 360; height: 400\n"
                           "function insert() { names.insert(0, { name: \"new\" }) }\n"
                           "function remove() { names.remove(0) }\n"
                           "function move() { names.move(0, 1, 1); rail.forceLayout() }\n"
                           "ListModel { id: names; ListElement { name: \"a\" }\n"
                           "ListElement { name: \"b\" } }\n"
                           "NavigationRail { id: rail; objectName: \"rail\"; height: 400\n"
                           "currentIndex: 2; Theme.platform: Theme.MacOS\n"
                           + QByteArray(labels ? "labelType: NavigationRail.Selected\n" : "")
                           + "NavigationRailDestination { text: \"Before\" }\n"
                             "Repeater { model: names; NavigationRailDestination {\n"
                             "required property string name; text: name } }\n"
                             "NavigationRailDestination { text: \"After\" } } }");
        QVERIFY(scene.isValid());
        QQuickItem *rail = scene.find(QStringLiteral("rail"));
        auto *column = qobject_cast<NavigationRailDestinations *>(part(rail, "tabListItem"));
        QVERIFY(column);
        QCOMPARE(column->currentItem()->property("text").toString(), QStringLiteral("b"));
        rail->setProperty("extended", true);
        scene.step(0);
        pass(scene, 80);
        QVERIFY(QMetaObject::invokeMethod(scene.root(), change.constData()));
        for (const int milliseconds : { 0, 0, 20 }) {
            if (milliseconds == 0)
                QVERIFY(near(column->extendedProgress(), progress));
            pass(scene, milliseconds);
            QCOMPARE(column->currentIndex(), 2);
            QCOMPARE(column->currentItem()->property("text").toString(), chosen);
            for (int i = 0; i < column->count(); ++i) {
                QQuickItem *destination = column->itemAt(i);
                const QRectF whole = labels ? QRectF(12, 0, 56, 32) : QRectF(12, 6, 56, 32);
                QCOMPARE(indicatorOf(destination), i == 2 ? whole : QRectF());
                if (labels)
                    QCOMPARE(destination->height(), i == 2 ? 64.0 : 44.0);
            }
        }
        QVERIFY(near(column->extendedProgress(), later));
        // and after it a choice moves again
        rail->setProperty("currentIndex", 0);
        scene.step(0);
        pass(scene, 20);
        QVERIFY(near(indicatorOf(column->itemAt(0)).width(), 56.0 * 0.456230292));
    }
}

static QPointingDevice *touchDevice()
{
    static QPointingDevice *device = QTest::createTouchDevice();
    return device;
}

void tst_NavigationRailAnimation::inkOfAFinger_data()
{
    QTest::addColumn<bool>("scrolls");
    QTest::newRow("at once") << false;
    QTest::newRow("after the deadline in a rail that scrolls") << true;
}

// The rail has no tooltip, so nothing competes with a finger's tap but the drag of a rail that
// scrolls (flutter 3.47.9: gestures/tap.dart:212, gestures/constants.dart:14)
void tst_NavigationRailAnimation::inkOfAFinger()
{
    QFETCH(bool, scrolls);
    SteppedScene scene(::scene("scrollable: true\n"));
    QVERIFY(scene.isValid());
    if (scrolls)
        scene.find(QStringLiteral("rail"))->setHeight(120);
    scene.step(0);
    auto *layer = scene.find(QStringLiteral("second"))
                          ->findChild<QQuickItem *>(QStringLiteral("pressLayer"));
    QVERIFY(layer);
    QWindow *window = scene.root()->window();
    QTest::touchEvent(window, touchDevice()).press(0, QPoint(40, 70), window);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(layer->property("pressed").toBool(), !scrolls);
    pass(scene, 100);
    QVERIFY(layer->property("pressed").toBool());
    QTest::touchEvent(window, touchDevice()).release(0, QPoint(40, 70), window);
    scene.step(0);
    QCOMPARE(scene.find(QStringLiteral("rail"))->property("currentIndex").toInt(), 1);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_NavigationRailAnimation>(argc, argv);
}

#include "tst_navigationrailanimation.moc"
