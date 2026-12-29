// SPDX-License-Identifier: BSD-3-Clause
#include "../gesture/timedtouch.h"
#include "../ink/steppedscene.h"

#include "carousel/carouselflow.h"

#include <QtGui/QAccessible>
#include <QtGui/QPointingDevice>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtCore/QElapsedTimer>

#include <algorithm>
#include <cmath>
#include <optional>
#include <tuple>

using Material3::CarouselFlow;

// CarouselView on the test's own clock (ink/steppedscene.h): which items there are, their places,
// how it is scrolled and comes to rest, and what an item tells and takes. The lines named are
// those of carousel.dart of material_ui 1.14.0, its tests' those of carousel_test.dart. Where the
// items lie for each position is in tst_carouselgeometry.cpp.
class tst_CarouselView : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void defaults();
    void places_data();
    void places();
    void padding();
    void initialItem();
    void initialItemOfALateModel();
    void severalLargestWeights();
    void childrenComeAndGo();
    void childrenBesideAModel();
    void itemsWithALayer_data();
    void itemsWithALayer();
    void resized();
    void resizedFromNothing();
    void otherExtent();
    void otherWeights();

    void onlySeenItemsAreMade();
    void modelChangesBetweenTwoItems();
    void otherModel();
    void itemsAddedToAnAnimation_data();
    void itemsAddedToAnAnimation();
    void itemsAddedToAFling_data();
    void itemsAddedToAFling();
    void infinite();
    void infiniteBackAndForth();
    void infiniteTurned();

    void snaps_data();
    void snaps();
    void snapsWithVelocity_data();
    void snapsWithVelocity();
    void largestVelocity();
    void snapsAtTheEnd();
    void noSnapping();
    void finger();
    void restingFinger_data();
    void restingFinger();
    void flungByAFinger();
    void animateToItem();
    void animateToItemInfinite();
    void leadingItem();
    void animatedFromAHandler();
    void animatedFromAnItem_data();
    void animatedFromAnItem();
    void resizedOnTheWay();
    void toldByTheApp();

    void tap();
    void corners();
    void withoutSplash();
    void withoutSplashInModel();
    void ink();
    void pressOfAFinger();
    void pressOfAMouse();
    void keyboard();
    void focusIsLost();
    void told();
    void toldOnceShown();
    void stackedInOrder();
    void pictureOnPixels();
    void pictureFollowsAPage();

    void withoutShaders();
    void objects();
    void step();
};

static bool near(double a, double b, double tolerance = 0.01)
{
    return std::abs(a - b) <= tolerance;
}

static QPointingDevice *touchDevice()
{
    static QPointingDevice *touch = QTest::createTouchDevice();
    return touch;
}

// Draws a frame. No animation moves on: that is SteppedScene::step().
static void frame(const SteppedScene &scene)
{
    QQuickWindow *window = scene.root()->window();
    QSignalSpy spy(window, &QQuickWindow::afterAnimating);
    window->update();
    QVERIFY(spy.wait(5000));
    QCoreApplication::processEvents();
}

// A carousel without padding in 800 x 200, ten items named by their numbers
static QByteArray declared(const QByteArray &view, int count = 10, const QByteArray &item = {})
{
    return "Item { id: root; width: 800; height: 200; Theme.brightness: Theme.Light\n"
           "Theme.platform: Theme.Android; property int taps: 0; property int tappedItem: -1\n"
           "CarouselView { id: view; objectName: \"view\"; width: 800; height: 200\n"
            + QByteArray(view.contains("padding:") ? "" : "padding: 0\n")
            + "onTapped: index => { root.taps++; root.tappedItem = index }\n"
            + view + "\nRepeater { model: " + QByteArray::number(count)
            + "\nItem { id: item; required property int index; objectName: \"item\" + index\n"
            + item + " } } } }";
}

static QByteArray modelled(const QByteArray &view, const QByteArray &item = {})
{
    return "Item { id: root; width: 800; height: 200; Theme.brightness: Theme.Light\n"
           "Theme.platform: Theme.Android; property int made: 0; property int gone: 0\n"
           "property int taps: 0; property int tappedItem: -1\n"
           "function insertAt(at, name) { names.insert(at, { name: name }) }\n"
           "function removeAt(at) { names.remove(at) }\n"
           "function clear() { names.clear() }\n"
           "function fill(count) { for (let i = 0; i < count; ++i) names.append({ name: \"n\" + i "
           "}) }\n"
           "ListModel { id: names }\n"
           "CarouselView { id: view; objectName: \"view\"; width: 800; height: 200; padding: 0\n"
           "onTapped: index => { root.taps++; root.tappedItem = index }\n"
           "model: names\n"
            + view
            + "\ndelegate: Item { id: item; required property int index\n"
              "required property string name; objectName: name\n"
              "Component.onCompleted: root.made++\nComponent.onDestruction: root.gone++\n"
            + item + " } } }";
}

struct Carousel
{
    explicit Carousel(const SteppedScene &scene)
        : scene(scene), flow(scene.find<CarouselFlow>(QStringLiteral("view"))),
          flickable(flow->property("flickable").value<QQuickItem *>())
    {
        frame(scene);
        frame(scene);
    }

    bool isVertical() const { return flow->property("orientation").toInt() == Qt::Vertical; }
    double place() const
    {
        return flickable->property(isVertical() ? "contentY" : "contentX").toDouble();
    }
    void move(double place) const
    {
        flickable->setProperty(isVertical() ? "contentY" : "contentX", place);
    }
    // What is seen, from the left or from above: "2: 0 250, 3: 250 550"
    QString seen() const
    {
        QMap<double, QString> texts;
        const QList<QQuickItem *> items = flow->contents()->childItems();
        for (const QQuickItem *item : items) {
            if (!item->isVisible() || item->objectName().isEmpty())
                continue;
            const QRectF box = item->mapRectToItem(flow, item->boundingRect());
            const double at = isVertical() ? box.y() : box.x();
            const double length = isVertical() ? box.height() : box.width();
            QString name = item->objectName();
            name.remove(QStringLiteral("item"));
            texts.insert(at, QStringLiteral("%1: %2 %3").arg(name).arg(at).arg(length));
        }
        return texts.values().join(u", ");
    }
    // The button of the item that is seen at a place in the list
    QQuickItem *button(int row) const
    {
        const QList<QQuickItem *> buttons =
                flow->property("buttons").value<QQuickItem *>()->childItems();
        for (QQuickItem *button : buttons) {
            if (button->isVisible() && button->property("row").toInt() == row)
                return button;
        }
        return nullptr;
    }
    // Something in an item that is seen
    QQuickItem *inside(int row, const char *name) const
    {
        const QQuickItem *item = flow->itemAt(row);
        return item ? item->findChild<QQuickItem *>(QLatin1StringView(name)) : nullptr;
    }
    // Until it rests, at most two seconds
    void rest() const
    {
        frame(scene);
        double before = -1;
        for (int i = 0; i < 250 && before != place(); ++i) {
            before = place();
            const_cast<SteppedScene &>(scene).step(8);
            const_cast<SteppedScene &>(scene).step(8);
        }
        frame(scene);
    }

    const SteppedScene &scene;
    CarouselFlow *flow;
    QQuickItem *flickable;
};

#define SCENE(qml)                                                                            \
    SteppedScene scene(qml);                                                                  \
    QVERIFY(scene.isValid());                                                                 \
    const Carousel view(scene)

void tst_CarouselView::initTestCase()
{
    QAccessible::setActive(true);
}

// (:632-655)
void tst_CarouselView::defaults()
{
    SCENE("Item { width: 800; height: 200; Theme.brightness: Theme.Light\n"
          "CarouselView { objectName: \"view\"; width: 800; height: 200; itemExtent: 250\n"
          "Item { objectName: \"item0\" } } }");
    QCOMPARE(view.seen(), QStringLiteral("0: 4 242"));
    const QQuickItem *item = scene.find(QStringLiteral("item0"));
    QCOMPARE(item->y(), 4.0);
    QCOMPARE(item->height(), 192.0);
    QVERIFY(item->clip());
    QCOMPARE(view.flow->property("radius").toDouble(), 28.0);
    QCOMPARE(view.flow->property("elevation").toDouble(), 0.0);
    QCOMPARE(view.flow->property("backgroundColor").value<QColor>(), QColor(0xfe, 0xf7, 0xff));
    QCOMPARE(view.flow->property("overlayColor").value<QColor>(), QColor(0x1d, 0x1b, 0x20));
    QCOMPARE(view.flow->property("itemSnapping").toBool(), false);
    QCOMPARE(view.flow->property("consumeMaxWeight").toBool(), true);
    QCOMPARE(view.flow->property("enableSplash").toBool(), true);
    QCOMPARE(view.flow->property("infinite").toBool(), false);
    QCOMPARE(view.flow->count(), 1);
}

void tst_CarouselView::places_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<double>("place");
    QTest::addColumn<QString>("seen");

    QTest::newRow("extent") << QByteArray("itemExtent: 250") << 0.0
                            << "0: 0 250, 1: 250 250, 2: 500 250, 3: 750 50";
    QTest::newRow("extent, scrolled") << QByteArray("itemExtent: 250") << 40.0
                                      << "0: 0 210, 1: 210 250, 2: 460 250, 3: 710 90";
    QTest::newRow("weights") << QByteArray("flexWeights: [4, 3, 2, 1]") << 0.0
                             << "0: 0 320, 1: 320 240, 2: 560 160, 3: 720 80";
    QTest::newRow("weights win") << QByteArray("flexWeights: [7, 1]; itemExtent: 100") << 0.0
                                 << "0: 0 700, 1: 700 100";
    QTest::newRow("consumed") << QByteArray("flexWeights: [1, 2, 4, 2, 1]") << 720.0
                              << "7: 0 80, 8: 80 160, 9: 240 320";
    // carousel_test.dart:711, 748: from the other end, where the Flickable goes from 0 down
    QTest::newRow("reverse") << QByteArray("itemExtent: 250; reverse: true") << 0.0
                             << "3: 0 50, 2: 50 250, 1: 300 250, 0: 550 250";
    QTest::newRow("reverse, scrolled") << QByteArray("itemExtent: 250; reverse: true") << -40.0
                                       << "3: 0 90, 2: 90 250, 1: 340 250, 0: 590 210";
    QTest::newRow("mirrored") << QByteArray("itemExtent: 250; LayoutMirroring.enabled: true")
                              << 0.0 << "3: 0 50, 2: 50 250, 1: 300 250, 0: 550 250";
    QTest::newRow("mirrored and reverse")
            << QByteArray("itemExtent: 250; reverse: true; LayoutMirroring.enabled: true") << 0.0
            << "0: 0 250, 1: 250 250, 2: 500 250, 3: 750 50";
    QTest::newRow("vertical") << QByteArray("itemExtent: 60; orientation: Qt.Vertical") << 0.0
                              << "0: 0 60, 1: 60 60, 2: 120 60, 3: 180 20";
    QTest::newRow("vertical, mirrored, scrolled")
            << QByteArray("itemExtent: 60; orientation: Qt.Vertical\n"
                          "LayoutMirroring.enabled: true")
            << 10.0 << "0: 0 50, 1: 50 60, 2: 110 60, 3: 170 30";
    QTest::newRow("vertical, reverse")
            << QByteArray("flexWeights: [2, 1, 1]; orientation: Qt.Vertical; reverse: true")
            << 0.0 << "2: 0 50, 1: 50 50, 0: 100 100";
}

void tst_CarouselView::places()
{
    QFETCH(QByteArray, more);
    QFETCH(double, place);
    QFETCH(QString, seen);
    SCENE(declared(more));
    view.move(place);
    QCOMPARE(view.seen(), seen);
    frame(scene);
    QCOMPARE(view.seen(), seen);
}

void tst_CarouselView::padding()
{
    SCENE(declared("itemExtent: 400; padding: 10; topPadding: 0; leftPadding: 30"));
    QCOMPARE(view.seen(), QStringLiteral("0: 30 360, 1: 430 360"));
    const QQuickItem *item = view.flow->itemAt(0);
    QVERIFY(item);
    QCOMPARE(item->y(), 0.0);
    QCOMPARE(item->height(), 190.0);
    view.flow->setProperty("padding", 500);
    frame(scene);
    QCOMPARE(item->width(), 0.0);
}

void tst_CarouselView::initialItem()
{
    // carousel_test.dart:300: the item 5 is on the largest weight
    {
        SCENE(declared("flexWeights: [1, 8, 1]; initialItem: 5"));
        QCOMPARE(view.seen(), QStringLiteral("4: 0 80, 5: 80 640, 6: 720 80"));
        QCOMPARE(view.flow->leadingItem(), 4);
    }
    {
        SCENE(declared("itemExtent: 300; initialItem: 5"));
        QCOMPARE(view.seen(), QStringLiteral("5: 0 300, 6: 300 300, 7: 600 200"));
        // it is taken once
        view.flow->setProperty("initialItem", 1);
        frame(scene);
        QCOMPARE(view.place(), 1500.0);
    }
    {
        SCENE(declared("itemExtent: 300; initialItem: 50"));
        QCOMPARE(view.place(), 2200.0);
    }
    {
        SCENE(declared("itemExtent: 300; initialItem: 5; reverse: true"));
        QCOMPARE(view.seen(), QStringLiteral("7: 0 200, 6: 200 300, 5: 500 300"));
    }
}

void tst_CarouselView::initialItemOfALateModel()
{
    SCENE(modelled("itemExtent: 300; initialItem: 5"));
    QCOMPARE(view.flow->count(), 0);
    QMetaObject::invokeMethod(scene.root(), "fill", Q_ARG(QVariant, 10));
    frame(scene);
    QCOMPARE(view.flow->count(), 10);
    QCOMPARE(view.seen(), QStringLiteral("n5: 0 300, n6: 300 300, n7: 600 200"));
}

// The last item comes to the last of the largest weights, and rests there
void tst_CarouselView::severalLargestWeights()
{
    const QString end = QStringLiteral("7: 0 200, 8: 200 200, 9: 400 200");
    {
        SCENE(declared("flexWeights: [3, 3, 3, 2, 1]; itemSnapping: true"));
        view.flow->animateToItem(9, 0);
        QCOMPARE(view.place(), 1400.0);
        QCOMPARE(view.seen(), end);
        view.rest();
        QCOMPARE(view.place(), 1400.0);
        view.move(1330);
        view.rest();
        QCOMPARE(view.place(), 1400.0);
    }
    {
        SCENE(declared("flexWeights: [3, 3, 3, 2, 1]; initialItem: 9"));
        QCOMPARE(view.seen(), end);
    }
}

// The model wins
void tst_CarouselView::childrenBesideAModel()
{
    SCENE("Item { width: 800; height: 200\n"
          "CarouselView { objectName: \"view\"; width: 800; height: 200; padding: 0\n"
          "itemExtent: 300; model: 2; delegate: Item { required property int index\n"
          "objectName: \"row\" + index }\n"
          "Rectangle { objectName: \"child\"; width: 100; height: 100 } } }");
    QCOMPARE(view.seen(), QStringLiteral("row0: 0 300, row1: 300 300"));
    QVERIFY(!scene.find(QStringLiteral("child"))->isVisible());
    // and once there is none the children are the items
    view.flow->setProperty("model", QVariant());
    frame(scene);
    QCOMPARE(view.seen(), QStringLiteral("child: 0 300"));
}

// Qt puts what a layer draws beside its item: that is no item, and it is seen where the item is
void tst_CarouselView::itemsWithALayer_data()
{
    QTest::addColumn<bool>("model");
    QTest::addColumn<QByteArray>("layer");

    const QByteArray plain = "layer.enabled: true";
    const QByteArray effect = plain
            + "; layer.effect: ShaderEffect { objectName: \"effect\"; property var source }";
    const QByteArray named = plain
            + "; layer.samplerName: \"face\"\n"
              "layer.effect: ShaderEffect { objectName: \"effect\"; property var face }";
    for (const bool model : { false, true }) {
        const QByteArray kind = model ? "model" : "children";
        QTest::newRow((kind + ", plain").constData()) << model << plain;
        QTest::newRow((kind + ", effect").constData()) << model << effect;
        QTest::newRow((kind + ", other name").constData()) << model << named;
    }
}

void tst_CarouselView::itemsWithALayer()
{
    QFETCH(bool, model);
    QFETCH(QByteArray, layer);
    SCENE(model ? modelled("itemExtent: 300; Component.onCompleted: root.fill(5)", layer)
                : declared("itemExtent: 300", 5, layer));
    frame(scene);
    // what is seen that is no item, by its place
    const auto drawn = [&] {
        QList<double> places;
        const QList<QQuickItem *> items = view.flow->contents()->childItems();
        for (const QQuickItem *item : items) {
            if (item->isVisible()
                && (item->objectName() == "effect"
                    || (!layer.contains("effect") && item->inherits("QQuickShaderEffectSource"))))
                places.append(item->mapToItem(view.flow, QPointF()).x());
        }
        std::sort(places.begin(), places.end());
        return places;
    };
    QCOMPARE(view.flow->count(), 5);
    QCOMPARE(drawn(), (QList<double> { 0, 300, 600 }));
    view.move(400);
    frame(scene);
    QCOMPARE(view.flow->count(), 5);
    QCOMPARE(drawn(), (QList<double> { 0, 200, 500 }));
}

void tst_CarouselView::childrenComeAndGo()
{
    SCENE("Item { id: root; width: 800; height: 200; property int count: 10\n"
          "CarouselView { objectName: \"view\"; width: 800; height: 200; padding: 0\n"
          "itemExtent: 300\nRepeater { model: root.count\n"
          "Item { required property int index; objectName: \"item\" + index } } } }");
    QSignalSpy counts(view.flow, &CarouselFlow::countChanged);
    view.move(2200);
    QCOMPARE(view.seen(), QStringLiteral("7: 0 200, 8: 200 300, 9: 500 300"));
    scene.root()->setProperty("count", 4);
    frame(scene);
    QCOMPARE(view.flow->count(), 4);
    QCOMPARE(counts.count(), 1);
    QCOMPARE(view.place(), 400.0);
    QCOMPARE(view.seen(), QStringLiteral("1: 0 200, 2: 200 300, 3: 500 300"));
    scene.root()->setProperty("count", 0);
    frame(scene);
    QCOMPARE(view.seen(), QString());
    QCOMPARE(view.flow->leadingItem(), 0);
    scene.root()->setProperty("count", 2);
    frame(scene);
    QCOMPARE(view.seen(), QStringLiteral("0: 0 300, 1: 300 300"));
}

// The place in items stays, between two as well (:1817-1843)
void tst_CarouselView::resized()
{
    SCENE(declared("flexWeights: [1, 8, 1]"));
    view.move(280); // three and a half
    view.flow->setWidth(400);
    frame(scene);
    QCOMPARE(view.place(), 140.0);
    QCOMPARE(view.seen(), QStringLiteral("2: 0 20, 3: 20 180, 4: 200 180, 5: 380 20"));
    view.flow->setWidth(800);
    frame(scene);
    QCOMPARE(view.place(), 280.0);

    SteppedScene other(declared("itemExtent: 250; reverse: true"));
    const Carousel reversed(other);
    reversed.move(-375);
    const QString before = reversed.seen();
    reversed.flow->setWidth(600);
    frame(other);
    QCOMPARE(reversed.seen(), QStringLiteral("3: 0 225, 2: 225 250, 1: 475 125"));
    reversed.flow->setWidth(800);
    frame(other);
    QCOMPARE(reversed.seen(), before);
}

// carousel_test.dart:1640, and the item is still known when it had no size in between
void tst_CarouselView::resizedFromNothing()
{
    SCENE("Item { width: 800; height: 200\n"
          "CarouselView { objectName: \"view\"; width: 0; height: 200; padding: 0\n"
          "flexWeights: [1, 8, 1]; initialItem: 3\nRepeater { model: 10\n"
          "Item { required property int index; objectName: \"item\" + index } } } }");
    QCOMPARE(view.seen(), QString());
    view.flow->setWidth(800);
    frame(scene);
    const QString seen = QStringLiteral("2: 0 80, 3: 80 640, 4: 720 80");
    QCOMPARE(view.seen(), seen);
    view.flow->setWidth(0);
    frame(scene);
    view.flow->setWidth(800);
    frame(scene);
    QCOMPARE(view.seen(), seen);
}

// carousel_test.dart:1096
void tst_CarouselView::otherExtent()
{
    SCENE(declared("itemExtent: 250"));
    view.move(625);
    view.flow->setProperty("itemExtent", 400);
    frame(scene);
    QCOMPARE(view.seen(), QStringLiteral("2: 0 200, 3: 200 400, 4: 600 200"));
}

// carousel_test.dart:1047
void tst_CarouselView::otherWeights()
{
    SCENE(declared("flexWeights: [1, 8, 1]; initialItem: 5"));
    view.flow->setFlexWeights({ 1, 2, 4, 2, 1 });
    frame(scene);
    QCOMPARE(view.seen(), QStringLiteral("3: 0 80, 4: 80 160, 5: 240 320, 6: 560 160, 7: 720 80"));
    view.flow->setProperty("consumeMaxWeight", false);
    frame(scene);
    QCOMPARE(view.seen(), QStringLiteral("3: 0 80, 4: 80 160, 5: 240 320, 6: 560 160, 7: 720 80"));
    QTest::ignoreMessage(QtWarningMsg,
                         QRegularExpression(QStringLiteral("flexWeights takes numbers above 0")));
    view.flow->setFlexWeights({ 1, 0 });
    QCOMPARE(view.flow->flexWeights().size(), 5);
}

// carousel_test.dart:1699
void tst_CarouselView::onlySeenItemsAreMade()
{
    SCENE(modelled("itemExtent: 250; Component.onCompleted: root.fill(1000)"));
    QCOMPARE(scene.root()->property("made").toInt(), 4);
    QCOMPARE(view.seen(), QStringLiteral("n0: 0 250, n1: 250 250, n2: 500 250, n3: 750 50"));
    view.move(100 * 250);
    QCOMPARE(view.seen(),
             QStringLiteral("n100: 0 250, n101: 250 250, n102: 500 250, n103: 750 50"));
    QTRY_COMPARE(scene.root()->property("gone").toInt(), 4);
    QCOMPARE(scene.root()->property("made").toInt(), 8);
    // within the items it is on nothing is made
    view.move(100 * 250 + 50);
    view.move(100 * 250 + 90);
    QCOMPARE(scene.root()->property("made").toInt(), 8);
}

void tst_CarouselView::modelChangesBetweenTwoItems()
{
    SCENE(modelled("itemExtent: 300; Component.onCompleted: root.fill(10)"));
    view.move(750);
    QCOMPARE(view.seen(), QStringLiteral("n2: -50 200, n3: 150 300, n4: 450 300, n5: 750 200"));
    QQuickItem *third = view.flow->itemAt(3);
    QMetaObject::invokeMethod(scene.root(), "insertAt", Q_ARG(QVariant, 3),
                              Q_ARG(QVariant, QStringLiteral("new")));
    frame(scene);
    QCOMPARE(view.seen(), QStringLiteral("n2: -50 200, new: 150 300, n3: 450 300, n4: 750 200"));
    // the item that was there is still that one
    QCOMPARE(view.flow->itemAt(4), third);
    QCOMPARE(third->property("index").toInt(), 4);
    QMetaObject::invokeMethod(scene.root(), "removeAt", Q_ARG(QVariant, 2));
    frame(scene);
    QCOMPARE(view.seen(), QStringLiteral("new: -50 200, n3: 150 300, n4: 450 300, n5: 750 200"));
    for (int i = 0; i < 8; ++i)
        QMetaObject::invokeMethod(scene.root(), "removeAt", Q_ARG(QVariant, 0));
    frame(scene);
    QCOMPARE(view.seen(), QStringLiteral("n8: 0 300, n9: 300 300"));
    QMetaObject::invokeMethod(scene.root(), "clear");
    frame(scene);
    QCOMPARE(view.seen(), QString());
    // every one that is not seen is gone
    QTRY_COMPARE(scene.root()->property("gone").toInt(), scene.root()->property("made").toInt());
}

void tst_CarouselView::otherModel()
{
    SCENE("Item { id: root; width: 800; height: 200; property var names: [\"a\", \"b\"]\n"
          "CarouselView { objectName: \"view\"; width: 800; height: 200; padding: 0\n"
          "itemExtent: 300; model: root.names\n"
          "delegate: Item { required property string modelData; objectName: modelData } } }");
    QCOMPARE(view.seen(), QStringLiteral("a: 0 300, b: 300 300"));
    // as many as before
    scene.root()->setProperty("names", QStringList { QStringLiteral("c"), QStringLiteral("d") });
    frame(scene);
    QCOMPARE(view.seen(), QStringLiteral("c: 0 300, d: 300 300"));
    scene.root()->setProperty("names", QVariant());
    frame(scene);
    QCOMPARE(view.flow->count(), 0);
    QCOMPARE(view.seen(), QString());
}

// More items than before change nothing of where it is and goes. The places are the source's: read
// from its CarouselView (Flutter 3.47.9), whose list got an item more 100 ms after the start.
void tst_CarouselView::itemsAddedToAnAnimation_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<double>("sign");

    QTest::newRow("plain") << QByteArray() << 1.0;
    QTest::newRow("reverse") << QByteArray("; reverse: true") << -1.0;
    QTest::newRow("infinite") << QByteArray("; infinite: true") << 1.0;
    QTest::newRow("infinite, reverse") << QByteArray("; infinite: true; reverse: true") << -1.0;
}

void tst_CarouselView::itemsAddedToAnAnimation()
{
    QFETCH(QByteArray, more);
    QFETCH(double, sign);
    SCENE(modelled("itemExtent: 300" + more + "; Component.onCompleted: root.fill(10)"));
    const double start = view.place();
    const auto position = [&] { return sign * (view.place() - start); };
    view.flow->animateToItem(5);
    scene.step(0);
    scene.step(50);
    scene.step(50);
    QVERIFY2(near(position(), 864.4769, 0.05), qPrintable(QString::number(position())));
    QMetaObject::invokeMethod(scene.root(), "fill", Q_ARG(QVariant, 1));
    frame(scene);
    QCOMPARE(view.flow->count(), 11);
    QVERIFY2(near(position(), 864.4769, 0.05), qPrintable(QString::number(position())));
    scene.step(50);
    QVERIFY2(near(position(), 1202.9884, 0.05), qPrintable(QString::number(position())));
    view.rest();
    QCOMPARE(position(), 1500.0);
    QCOMPARE(view.flow->leadingItem(), 5);
}

void tst_CarouselView::itemsAddedToAFling_data()
{
    itemsAddedToAnAnimation_data();
}

// As far as without them: a fling is Qt's, and the source's goes on too
void tst_CarouselView::itemsAddedToAFling()
{
    QFETCH(QByteArray, more);
    QFETCH(double, sign);
    double ends[2];
    for (int i = 0; i < 2; ++i) {
        SCENE(modelled("itemExtent: 300" + more + "; Component.onCompleted: root.fill(10)"));
        const double start = view.place();
        QMetaObject::invokeMethod(view.flickable, "flick", Q_ARG(double, -sign * 1500.0),
                                  Q_ARG(double, 0.0));
        for (int j = 0; j < 10; ++j)
            scene.step(16);
        const double before = view.place();
        QVERIFY(sign * (before - start) > 20);
        if (i == 1) {
            QMetaObject::invokeMethod(scene.root(), "fill", Q_ARG(QVariant, 2));
            frame(scene);
            QCOMPARE(view.flow->count(), 12);
            QCOMPARE(view.place(), before);
        }
        QVERIFY(view.flow->isMoving());
        for (int j = 0; j < 400 && view.flow->isMoving(); ++j)
            scene.step(16);
        QVERIFY(!view.flow->isMoving());
        ends[i] = sign * (view.place() - start);
        QVERIFY(ends[i] > 300);
    }
    QVERIFY2(near(ends[0], ends[1], 1.0),
             qPrintable(QStringLiteral("%1 %2").arg(ends[0]).arg(ends[1])));
}

// carousel_test.dart:2007: what is seen twice is made twice
void tst_CarouselView::infinite()
{
    SCENE(modelled("itemExtent: 200; infinite: true; Component.onCompleted: root.fill(3)"));
    QCOMPARE(view.seen(), QStringLiteral("n0: 0 200, n1: 200 200, n2: 400 200, n0: 600 200"));
    QCOMPARE(view.flow->leadingItem(), 0);
    QMetaObject::invokeMethod(scene.root(), "fill", Q_ARG(QVariant, 3));
    frame(scene);
    QCOMPARE(view.seen(), QStringLiteral("n0: 0 200, n1: 200 200, n2: 400 200, n0: 600 200"));
    QCOMPARE(view.flow->count(), 6);

    // a child cannot be seen twice: the second place stays empty
    SteppedScene other(declared("itemExtent: 300; infinite: true", 2));
    const Carousel children(other);
    QCOMPARE(children.seen(), QStringLiteral("0: 0 300, 1: 300 300"));
    children.move(children.place() + 300);
    QCOMPARE(children.seen(), QStringLiteral("1: 0 300, 0: 300 300"));
}

// It never comes to an end, and a rest takes it back to the middle without a change to be seen
void tst_CarouselView::infiniteBackAndForth()
{
    SCENE(modelled("itemExtent: 200; infinite: true; Component.onCompleted: root.fill(5)"));
    const double middle = view.place();
    QVERIFY(middle >= 1e6);
    view.move(middle - 10);
    QCOMPARE(view.seen(),
             QStringLiteral("n4: 0 10, n0: 10 200, n1: 210 200, n2: 410 200, n3: 610 190"));
    QCOMPARE(view.flow->leadingItem(), 4);
    view.move(middle + 3010);
    const QString seen = view.seen();
    frame(scene);
    QCOMPARE(view.place(), middle + 10);
    QCOMPARE(view.seen(), seen);
    view.move(middle);
    QCOMPARE(view.seen(), QStringLiteral("n0: 0 200, n1: 200 200, n2: 400 200, n3: 600 200"));
}

void tst_CarouselView::infiniteTurned()
{
    SCENE(modelled("itemExtent: 300; initialItem: 2; Component.onCompleted: root.fill(5)"));
    QCOMPARE(view.place(), 600.0);
    view.flow->setProperty("infinite", true);
    frame(scene);
    const QString seen = QStringLiteral("n2: 0 300, n3: 300 300, n4: 600 200");
    QCOMPARE(view.seen(), seen);
    view.flow->setProperty("infinite", false);
    frame(scene);
    QCOMPARE(view.seen(), seen);
    QCOMPARE(view.place(), 600.0);
}

// The scroll as the source's goes from these places without a finger: read from its CarouselView
// every 50 ms (Flutter 3.47.9)
void tst_CarouselView::snaps_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<double>("from");
    QTest::addColumn<QList<double>>("places");

    const QList<double> back { 84.7360, 60.8745, 41.0107, 26.8290, 17.3009, 11.0758 };
    const QList<double> on { 181.3696, 214.7756, 242.5850, 262.4394, 275.7787, 284.4939 };
    QTest::newRow("back") << QByteArray() << 100.0 << back;
    QTest::newRow("on") << QByteArray() << 160.0 << on;
    QTest::newRow("on, reverse") << QByteArray("reverse: true") << 160.0 << on;
    QTest::newRow("on, vertical") << QByteArray("orientation: Qt.Vertical") << 160.0 << on;
}

void tst_CarouselView::snaps()
{
    QFETCH(QByteArray, more);
    QFETCH(double, from);
    QFETCH(QList<double>, places);
    SCENE("Item { width: 800; height: 800; Theme.platform: Theme.Android\n"
          "CarouselView { objectName: \"view\"; width: 800\n"
          "height: 800; itemExtent: 300; itemSnapping: true\n"
          + more + "\nRepeater { model: 8; Item {} } } }");
    const bool reverse = more.contains("reverse");
    const auto position = [&] { return reverse ? -view.place() : view.place(); };
    // as a scroller of the app's that lets go
    view.flow->setMoving(true);
    view.move(reverse ? -from : from);
    view.flow->setMoving(false);
    scene.step(0);
    for (const double place : std::as_const(places)) {
        scene.step(50);
        QVERIFY2(near(position(), place), qPrintable(QString::number(position())));
    }
    view.rest();
    QCOMPARE(position(), from < 150 ? 0.0 : 300.0);
}

// A Flickable that a test drags and lets go at any velocity
class HeldFlickable : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(qreal contentX MEMBER m_x NOTIFY contentXChanged)
    Q_PROPERTY(qreal contentY MEMBER m_y NOTIFY contentYChanged)
    Q_PROPERTY(qreal contentWidth MEMBER m_width)
    Q_PROPERTY(qreal contentHeight MEMBER m_height)
    Q_PROPERTY(qreal leftMargin MEMBER m_left)
    Q_PROPERTY(qreal topMargin MEMBER m_top)
    Q_PROPERTY(bool dragging MEMBER m_held)
    Q_PROPERTY(bool moving MEMBER m_held)

public:
    // The finger is its own, not of the view it stands in for
    HeldFlickable() { setAcceptTouchEvents(true); }

    void hold(bool held)
    {
        m_held = held;
        emit draggingHorizontallyChanged();
    }

signals:
    void contentXChanged();
    void contentYChanged();
    void draggingHorizontallyChanged();
    void draggingVerticallyChanged();
    void movingHorizontallyChanged();
    void movingVerticallyChanged();
    void movementStarted();

protected:
    void touchEvent(QTouchEvent *event) override { event->accept(); }

private:
    qreal m_x = 0;
    qreal m_y = 0;
    qreal m_width = 0;
    qreal m_height = 0;
    qreal m_left = 0;
    qreal m_top = 0;
    bool m_held = false;
};

static constexpr QPointF otherFinger(400.0, 700.0);
static ulong flingTime = 1000;
static constexpr char tooBusy[] = "The machine is too busy for a lift within 40 ms.";

// Lets the content go with that velocity, against which the finger moves: whether it did so without
// a rest. A quicker way before makes it far enough for a fling (gesture/scrollfling.h): on iOS and
// macOS, which look at the last three ways, those are as fast as that; elsewhere it is the end of a
// parabola, which the fit finds. Another finger stays on it until the test takes it away: with two
// the carousel rests from the place that is seen, which the test has set, and not by the finger's
// way.
static bool fling(QQuickWindow *window, const QByteArray &platform, double velocity)
{
    const ulong time = flingTime += 1000;
    const bool apple = platform == "IOS" || platform == "MacOS";
    const double far = velocity > 0 ? 30.0 : -30.0;
    const auto at = [&](int step) {
        const double before = (9 - step) / 9.0;
        const double more = !apple ? far * before * before : step < 6 ? far : 0.0;
        return QPointF(400.0 + velocity * 8 * (9 - step) / 1000 + more, 400.0);
    };
    const TimedFinger other { QEventPoint::Stationary, otherFinger, 1 };
    touchAt(window, time, QList<TimedFinger> { { QEventPoint::Pressed, otherFinger, 1 } });
    touchAt(window, time, { other, { QEventPoint::Pressed, at(0) } });
    QElapsedTimer sinceMove;
    for (int i = 1; i <= 9; ++i) {
        sinceMove.start();
        touchAt(window, time + ulong(8 * i), { other, { QEventPoint::Updated, at(i) } });
    }
    touchAt(window, time + 72, { other, { QEventPoint::Released, at(9) } });
    return sinceMove.elapsed() <= 40;
}

// Where it is every 50 ms after a finger has left it at that place with that velocity. Nothing
// where the machine was too late for a finger that does not rest, that often.
static std::optional<QList<double>> letGo(const QByteArray &platform, double from, double velocity,
                                          int times = 6, int attempts = 20)
{
    QList<double> places;
    SteppedScene scene("Item { width: 800; height: 800; Theme.platform: Theme." + platform
                       + "\nCarouselView { objectName: \"view\"; width: 800; height: 800\n"
                         "itemExtent: 300; itemSnapping: true\nRepeater { model: 8; Item {} } } }");
    if (!scene.isValid())
        return places;
    frame(scene);
    auto *flow = scene.find<CarouselFlow>(QStringLiteral("view"));
    HeldFlickable flickable;
    flickable.setParentItem(scene.root());
    flow->setView(&flickable);
    flow->setWidth(799); // laid out anew, with this one
    frame(scene);
    flow->setWidth(800);
    frame(scene);
    flickable.hold(true);
    flickable.setProperty("contentX", from);
    // It has the size of the carousel since that was laid out. Where the finger comes down on it,
    // however fast it is:
    flickable.setSize(QSizeF(1e5, 800));
    flickable.setX(-5e4);
    QQuickWindow *window = scene.root()->window();
    const bool inTime = velocity == 0.0 || fling(window, platform, velocity);
    flickable.hold(false);
    if (velocity != 0.0)
        touchAt(window, flingTime + 72,
                QList<TimedFinger> { { QEventPoint::Released, otherFinger, 1 } });
    if (!inTime) {
        flow->setView(nullptr);
        return attempts > 1 ? letGo(platform, from, velocity, times, attempts - 1) : std::nullopt;
    }
    scene.step(0);
    for (int i = 0; i < times; ++i) {
        scene.step(50);
        places.append(flickable.property("contentX").toDouble());
    }
    flow->setView(nullptr);
    return places;
}

// The springs are the platforms', and from which velocity on it goes to the next item: read from
// the source as above
void tst_CarouselView::snapsWithVelocity_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<double>("from");
    QTest::addColumn<double>("velocity");
    QTest::addColumn<QList<double>>("places");

    const QList<double> back { 84.7360, 60.8745, 41.0107, 26.8290, 17.3009, 11.0758 };
    const QList<double> on { 144.5527, 191.8195, 228.1459, 253.3149, 269.9984, 280.8273 };
    const QList<double> down { 328.3433, 316.8687, 310.3381, 306.4416, 304.0502, 302.5589 };
    for (const char *platform : { "Android", "Linux", "Windows", "Fuchsia", "IOS" }) {
        const QByteArray name(platform);
        QTest::newRow((name + ", at rest").constData()) << name << 100.0 << 0.0 << back;
        QTest::newRow((name + ", on").constData()) << name << 100.0 << 600.0 << on;
        QTest::newRow((name + ", back").constData()) << name << 350.0 << -600.0 << down;
    }
    QTest::newRow("Android, slowly") << QByteArray("Android") << 100.0 << 75.0
                                     << QList<double> { 132.28, 179.95, 219.25, 247.21, 265.97,
                                                        278.22 };
    QTest::newRow("IOS, too slowly") << QByteArray("IOS") << 100.0 << 75.0 << back;
    const QList<double> macBack { 83.25, 60.09, 41.95, 29.04, 20.05, 13.84 };
    QTest::newRow("MacOS, at rest") << QByteArray("MacOS") << 100.0 << 0.0 << macBack;
    QTest::newRow("MacOS, too slowly") << QByteArray("MacOS") << 100.0 << 75.0 << macBack;
    QTest::newRow("MacOS, at rest, on")
            << QByteArray("MacOS") << 160.0 << 0.0
            << QList<double> { 183.45, 215.87, 241.27, 259.34, 271.92, 280.62 };
    QTest::newRow("MacOS, on")
            << QByteArray("MacOS") << 100.0 << 600.0
            << QList<double> { 145.02, 189.91, 223.45, 247.07, 263.46, 274.78 };
}

void tst_CarouselView::snapsWithVelocity()
{
    QFETCH(QByteArray, platform);
    QFETCH(double, from);
    QFETCH(double, velocity);
    QFETCH(QList<double>, places);
    const std::optional<QList<double>> found = letGo(platform, from, velocity);
    if (!found)
        QSKIP(tooBusy);
    QCOMPARE(found->size(), places.size());
    for (qsizetype i = 0; i < places.size(); ++i) {
        QVERIFY2(near(found->at(i), places.at(i)),
                 qPrintable(QString::number(found->at(i), 'f', 4)));
    }
}

void tst_CarouselView::largestVelocity()
{
    for (const auto &[platform, velocity, other, same] :
         { std::tuple("Android", 20000, 8000, true), std::tuple("IOS", 20000, 8000, true),
           std::tuple("MacOS", 20000, 8000, false), std::tuple("MacOS", 90000, 64000, true) }) {
        const std::optional<QList<double>> places = letGo(platform, 100, velocity, 2);
        const std::optional<QList<double>> others = letGo(platform, 100, other, 2);
        if (!places || !others)
            QSKIP(tooBusy);
        QCOMPARE(places->size(), 2);
        if (same)
            QCOMPARE(*places, *others);
        else
            QVERIFY(*places != *others);
    }
}

// The last place is not on an item: it stays there (:1564-1567)
void tst_CarouselView::snapsAtTheEnd()
{
    SCENE(declared("itemExtent: 300; itemSnapping: true"));
    view.move(2200);
    view.rest();
    QCOMPARE(view.place(), 2200.0);
    view.move(2150);
    view.rest();
    QCOMPARE(view.place(), 2100.0);
}

void tst_CarouselView::noSnapping()
{
    SCENE(declared("itemExtent: 300"));
    view.move(130);
    view.rest();
    QCOMPARE(view.place(), 130.0);
}

// Moves a finger that was down for a while, 20 a step, and lets it go
static void drag(SteppedScene &scene, QPoint from, int steps, int each, int milliseconds)
{
    QQuickWindow *window = scene.root()->window();
    QTest::touchEvent(window, touchDevice()).press(0, from, window);
    for (int i = 0; i < steps; ++i) {
        from.rx() += each;
        QTest::qWait(milliseconds);
        QTest::touchEvent(window, touchDevice()).move(0, from, window);
        frame(scene);
        scene.step(16);
    }
    QTest::touchEvent(window, touchDevice()).release(0, from, window);
}

// A finger that rested for more than 40 ms before its lift has no velocity, and the nearest item is
// taken (flutter: gestures/velocity_tracker.dart:142, 181, 350, 423). Read from the source on
// Android, iOS and macOS, for a drag to the place 100 in steps of 20 every 16 ms: lifted after 0,
// 30 and 40 ms it rests at 300, after 41, 60, 90 and 300 ms at 0. The clock is the real one, as
// the source's: at most 40 ms are counted from before the last move, more than that from after it,
// and a lift that this program came to too late says nothing and is tried again.
void tst_CarouselView::restingFinger_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("vertical");
    QTest::addColumn<int>("rested");
    for (const char *platform : { "Android", "IOS", "MacOS" }) {
        for (const bool vertical : { false, true }) {
            for (const int rested : { 0, 30, 40, 41, 60, 90, 300 }) {
                QTest::addRow("%s, %s, %d ms", platform, vertical ? "vertical" : "horizontal",
                              rested)
                        << QByteArray(platform) << vertical << rested;
            }
        }
    }
}

void tst_CarouselView::restingFinger()
{
    QFETCH(QByteArray, platform);
    QFETCH(bool, vertical);
    QFETCH(int, rested);
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene("Item { width: 800; height: 800; Theme.platform: Theme." + platform
                           + "\nCarouselView { objectName: \"view\"; width: 800; height: 800\n"
                             "orientation: "
                           + (vertical ? "Qt.Vertical" : "Qt.Horizontal")
                           + "; itemExtent: 300; itemSnapping: true\n"
                             "Repeater { model: 10; Item {} } } }");
        QVERIFY(scene.isValid());
        const Carousel view(scene);
        QQuickWindow *window = scene.root()->window();
        QPoint at(700, 700);
        QElapsedTimer beforeMove;
        QElapsedTimer afterMove;
        QTest::touchEvent(window, touchDevice()).press(0, at, window);
        while (view.place() < 100 && at.x() > 0 && at.y() > 0) {
            QTest::qWait(2);
            (vertical ? at.ry() : at.rx()) -= 20;
            beforeMove.start();
            QTest::touchEvent(window, touchDevice()).move(0, at, window);
            frame(scene);
            afterMove.start();
        }
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(view.flow->isDragging());
        QCOMPARE(view.place(), 100.0);
        // told as soon as it is asked for
        qint64 asked = 0;
        connect(view.flow, &CarouselFlow::draggingChanged, scene.root(),
                [&] { asked = beforeMove.elapsed(); });
        // the lift takes most of a millisecond itself
        while (rested > 40 ? afterMove.elapsed() < rested : beforeMove.elapsed() < rested - 1) { }
        QTest::touchEvent(window, touchDevice()).release(0, at, window);
        if (rested <= 40 && asked > 40)
            continue;
        QVERIFY(!view.flow->isDragging());
        view.rest();
        QCOMPARE(view.place(), rested > 40 ? 0.0 : 300.0);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

void tst_CarouselView::finger()
{
    SCENE(declared("itemExtent: 300; itemSnapping: true"));
    QQuickWindow *window = scene.root()->window();
    QPoint at(700, 100);
    QTest::touchEvent(window, touchDevice()).press(0, at, window);
    for (int i = 0; i < 12; ++i) {
        at.rx() -= 20;
        QTest::touchEvent(window, touchDevice()).move(0, at, window);
        frame(scene);
        scene.step(16);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(view.flow->isDragging());
    const double dragged = view.place();
    QVERIFY2(dragged > 180 && dragged < 260, qPrintable(QString::number(dragged)));
    QTest::touchEvent(window, touchDevice()).release(0, at, window);
    view.rest();
    QCOMPARE(view.place(), 300.0);
    QCOMPARE(view.flow->leadingItem(), 1);
    // the drag was no tap
    QCOMPARE(scene.root()->property("taps").toInt(), 0);
}

// A quick finger goes to the next one, also from less than half an item (:1544-1550)
void tst_CarouselView::flungByAFinger()
{
    SCENE(declared("itemExtent: 300; itemSnapping: true"));
    drag(scene, QPoint(700, 100), 5, -20, 5);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(view.place() < 150);
    view.rest();
    QCOMPARE(view.place(), 300.0);
}

// Along Curves.ease in 300 ms (:1983-1987), read from the source as above
void tst_CarouselView::animateToItem()
{
    SCENE(declared("itemExtent: 300", 8));
    view.flow->animateToItem(4);
    scene.step(0);
    for (const double place : { 266.3103, 691.5815, 962.3907, 1110.0375, 1180.2710 }) {
        scene.step(50);
        QVERIFY2(near(view.place(), place, 0.05), qPrintable(QString::number(view.place())));
    }
    scene.step(50);
    QCOMPARE(view.place(), 1200.0);
    view.flow->animateToItem(100, 0);
    QCOMPARE(view.place(), 1600.0);
    view.flow->animateToItem(1, 100);
    scene.step(0);
    scene.step(100);
    QCOMPARE(view.place(), 300.0);
    // the one on the largest weight
    SteppedScene other(declared("flexWeights: [1, 8, 1]"));
    const Carousel weights(other);
    weights.flow->animateToItem(6, 0);
    QCOMPARE(weights.seen(), QStringLiteral("5: 0 80, 6: 80 640, 7: 720 80"));
}

// Always on (carousel_test.dart:2415)
void tst_CarouselView::animateToItemInfinite()
{
    SCENE(modelled("itemExtent: 200; infinite: true; Component.onCompleted: root.fill(5)"));
    const double middle = view.place();
    view.flow->animateToItem(3, 0);
    QCOMPARE(view.place(), middle + 600);
    view.flow->animateToItem(2, 100);
    scene.step(0);
    scene.step(50);
    QVERIFY(view.place() > middle + 700);
    scene.step(50);
    // 1400 on, and that is a cycle and 400
    QCOMPARE(view.place(), middle + 400);
    QCOMPARE(view.seen(), QStringLiteral("n2: 0 200, n3: 200 200, n4: 400 200, n0: 600 200"));
}

void tst_CarouselView::leadingItem()
{
    SCENE(declared("flexWeights: [1, 8, 1]"));
    QSignalSpy spy(view.flow, &CarouselFlow::leadingItemChanged);
    view.move(80);
    QCOMPARE(view.flow->leadingItem(), 0);
    view.move(159);
    QCOMPARE(spy.count(), 0);
    view.move(160);
    QCOMPARE(view.flow->leadingItem(), 1);
    QCOMPARE(spy.count(), 1);
}

// Who hears of a step may send it elsewhere, and what moves it is still at that step
void tst_CarouselView::animatedFromAHandler()
{
    SCENE(declared("itemExtent: 300; property bool turned: false\n"
                   "onLeadingItemChanged: if (leadingItem === 2 && !turned) {\n"
                   "turned = true; animateToItem(0) }"));
    view.flow->animateToItem(5);
    view.rest();
    QVERIFY(view.flow->property("turned").toBool());
    QCOMPARE(view.place(), 0.0);
}

// So may an item that is made, or that gets its size, while the others do not have theirs
void tst_CarouselView::animatedFromAnItem_data()
{
    QTest::addColumn<QByteArray>("item");

    const QByteArray go = "if (!view.sent && index === 12) { view.sent = true\n"
                          "view.animateToItem(1, 0) }";
    QTest::newRow("made") << QByteArray("Component.onCompleted: { root.made++; " + go + " }");
    QTest::newRow("sized") << QByteArray("onWidthChanged: { " + go + " }");
    QTest::newRow("taken up") << QByteArray("onParentChanged: { " + go + " }");
}

void tst_CarouselView::animatedFromAnItem()
{
    QFETCH(QByteArray, item);
    SCENE("Item { id: root; width: 800; height: 200; property int made: 0\n"
          "CarouselView { id: view; objectName: \"view\"; width: 800; height: 200; padding: 0\n"
          "property bool sent: false; itemExtent: 100; model: 100\n"
          "delegate: Item { required property int index; objectName: \"item\" + index\n"
          + item + " } } }");
    // six others come with it
    QVERIFY(!view.flow->property("sent").toBool());
    view.move(650);
    QVERIFY(view.flow->property("sent").toBool());
    QCOMPARE(view.place(), 100.0);
    const QString seen =
            QStringLiteral("1: 0 100, 2: 100 100, 3: 200 100, 4: 300 100, 5: 400 100, "
                           "6: 500 100, 7: 600 100, 8: 700 100");
    QCOMPARE(view.seen(), seen);
    QCOMPARE(view.flow->leadingItem(), 1);
    frame(scene);
    QCOMPARE(view.seen(), seen);
}

void tst_CarouselView::resizedOnTheWay()
{
    SCENE(declared("flexWeights: [1, 8, 1]"));
    view.flow->animateToItem(5);
    scene.step(0);
    scene.step(100);
    view.flow->setWidth(400);
    view.rest();
    QCOMPARE(view.seen(), QStringLiteral("4: 0 40, 5: 40 320, 6: 360 40"));

    SteppedScene other(declared("flexWeights: [1, 8, 1]; itemSnapping: true"));
    const Carousel snapping(other);
    snapping.move(110);
    frame(other);
    other.step(50);
    snapping.flow->setWidth(400);
    snapping.rest();
    QCOMPARE(snapping.place(), 40.0);
}

void tst_CarouselView::toldByTheApp()
{
    SCENE(declared("itemExtent: 300; itemSnapping: true; flickable.interactive: false"));
    QSignalSpy taken(view.flow, &CarouselFlow::contentTaken);
    view.flow->setDragging(true);
    view.flow->setMoving(true);
    view.move(130);
    view.rest();
    QCOMPARE(view.place(), 130.0);
    view.flow->animateToItem(3, 0); // a finger has it
    QCOMPARE(view.place(), 130.0);
    view.flow->setDragging(false);
    view.move(160);
    view.rest();
    QCOMPARE(view.place(), 160.0);
    QCOMPARE(taken.count(), 0);
    view.flow->animateToItem(3, 0);
    QCOMPARE(taken.count(), 1);
    QCOMPARE(view.place(), 900.0);
}

static void click(const SteppedScene &scene, int x, int y)
{
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, QPoint(x, y));
    QCoreApplication::processEvents();
}

static const char row[] =
        "property int clicks: 0\n"
        "MouseArea { width: 50; height: 50; onClicked: item.clicks++ }";

// carousel_test.dart:137, 1317: the item under the ink hears nothing
void tst_CarouselView::tap()
{
    SCENE(declared("itemExtent: 300", 10, row));
    view.move(300);
    click(scene, 310, 10);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(scene.root()->property("taps").toInt(), 1);
    QCOMPARE(scene.root()->property("tappedItem").toInt(), 2);
    QCOMPARE(view.flow->itemAt(2)->property("clicks").toInt(), 0);
    // in the padding there is no item
    view.flow->setProperty("padding", 20);
    frame(scene);
    click(scene, 310, 100);
    QCOMPARE(scene.root()->property("taps").toInt(), 1);
}

// The corners an item is cut to are not the item's: as the clip of the source's Material
void tst_CarouselView::corners()
{
    SCENE(declared("itemExtent: 300", 10,
                   "property int clicks: 0; property int pressed: 0\n"
                   "readonly property bool hovered: hover.hovered\n"
                   "HoverHandler { id: hover }\nTapHandler { onTapped: item.clicks++ }\n"
                   "MouseArea { width: 20; height: 20; onPressed: item.pressed++ }"));
    QQuickWindow *window = scene.root()->window();
    const auto hovered = [&](QPoint at) {
        QTest::mouseMove(window, at + QPoint(1, 0));
        QTest::mouseMove(window, at);
        QCoreApplication::processEvents();
        return view.button(1)->property("mouseHovered").toBool();
    };
    // 28 round: 4 from both edges is outside, 12 is inside
    click(scene, 304, 4);
    click(scene, 596, 196);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(scene.root()->property("taps").toInt(), 0);
    QVERIFY(!hovered(QPoint(304, 4)));
    click(scene, 312, 12);
    QCOMPARE(scene.root()->property("tappedItem").toInt(), 1);
    QVERIFY(hovered(QPoint(312, 12)));

    // and nothing in the item has heard of any of them
    const QQuickItem *item = view.flow->itemAt(1);
    QCOMPARE(item->property("clicks").toInt(), 0);
    QCOMPARE(item->property("pressed").toInt(), 0);

    // nor are they the item's when it hears first
    view.flow->setProperty("enableSplash", false);
    frame(scene);
    click(scene, 596, 196);
    QCOMPARE(item->property("clicks").toInt(), 0);
    QTest::mouseMove(window, QPoint(596, 196));
    QVERIFY(!item->property("hovered").toBool());
    click(scene, 588, 188);
    QCOMPARE(item->property("clicks").toInt(), 1);
    QTest::mouseMove(window, QPoint(588, 188));
    QVERIFY(item->property("hovered").toBool());

    // where nothing is cut they are the item's
    view.flow->setProperty("itemClip", false);
    frame(scene);
    click(scene, 596, 196);
    QCOMPARE(item->property("clicks").toInt(), 2);
    view.flow->setProperty("itemClip", true);
    view.flow->setProperty("radius", 0);
    frame(scene);
    click(scene, 596, 196);
    QCOMPARE(item->property("clicks").toInt(), 3);
}

// carousel_test.dart:1344, 1373
void tst_CarouselView::withoutSplash()
{
    SCENE(declared("itemExtent: 300; enableSplash: false", 10, row));
    click(scene, 310, 10);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(view.flow->itemAt(1)->property("clicks").toInt(), 1);
    QCOMPARE(scene.root()->property("taps").toInt(), 0);
    click(scene, 400, 100);
    QCOMPARE(scene.root()->property("taps").toInt(), 1);
    QCOMPARE(scene.root()->property("tappedItem").toInt(), 1);
    // no ink, and no focus
    QCOMPARE(view.button(1)->property("background").value<QQuickItem *>(), nullptr);
    QCOMPARE(view.button(1)->property("focusPolicy").toInt(), int(Qt::NoFocus));
    // changed while it stands
    view.flow->setProperty("enableSplash", true);
    frame(scene);
    click(scene, 310, 10);
    QCOMPARE(view.flow->itemAt(1)->property("clicks").toInt(), 1);
    QCOMPARE(scene.root()->property("taps").toInt(), 2);
}

void tst_CarouselView::withoutSplashInModel()
{
    SCENE(modelled("itemExtent: 300; enableSplash: false; Component.onCompleted: root.fill(9)",
                   row));
    view.move(600);
    click(scene, 310, 10);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(view.flow->itemAt(3)->property("clicks").toInt(), 1);
    click(scene, 400, 100);
    QCOMPARE(scene.root()->property("tappedItem").toInt(), 3);
}

void tst_CarouselView::ink()
{
    SCENE(declared("itemExtent: 300"));
    QCOMPARE(view.button(1)->property("background").value<QQuickItem *>(), nullptr);
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(400, 90));
    QTest::mouseMove(window, QPoint(400, 100));
    QCoreApplication::processEvents();
    if (!view.button(1)->property("mouseHovered").toBool())
        QSKIP("The window is not active.");
    auto *ink = view.button(1)->property("background").value<QQuickItem *>();
    QVERIFY(ink);
    auto *layer = ink->property("stateLayer").value<QQuickItem *>();
    QVERIFY(layer->property("hovered").toBool());
    QCOMPARE(layer->property("radius").toDouble(), 28.0);
    QCOMPARE(layer->property("hoverOpacity").toDouble(), 0.08);
    QCOMPARE(layer->property("color").value<QColor>(),
             view.flow->property("overlayColor").value<QColor>());
    QCOMPARE(ink->size(), QSizeF(300, 200));
    view.flow->setProperty("itemClip", false);
    frame(scene);
    QCOMPARE(layer->property("radius").toDouble(), 0.0);
    QVERIFY(!view.flow->itemAt(1)->clip());
}

static bool inkIsPressed(const Carousel &view, int index)
{
    auto *ink = view.button(index)->property("background").value<QQuickItem *>();
    auto *layer = ink ? ink->property("pressLayer").value<QQuickItem *>() : nullptr;
    return layer && layer->property("pressed").toBool();
}

// A finger's tap competes with the scrolling: the ink begins at the tap's deadline, 100 ms (flutter:
// gestures/tap.dart:343-345, gestures/constants.dart:14), or with the lift, never in a scroll
void tst_CarouselView::pressOfAFinger()
{
    SCENE(declared("itemExtent: 300"));
    QQuickWindow *window = scene.root()->window();
    QTest::touchEvent(window, touchDevice()).press(0, QPoint(400, 100), window);
    frame(scene);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(view.button(1)->property("down").toBool());
    QVERIFY(!inkIsPressed(view, 1));
    scene.step(90);
    QVERIFY(!inkIsPressed(view, 1));
    scene.step(16);
    QVERIFY(inkIsPressed(view, 1));
    QTest::touchEvent(window, touchDevice()).release(0, QPoint(400, 100), window);
    QVERIFY(!inkIsPressed(view, 1));
    QCOMPARE(scene.root()->property("taps").toInt(), 1);
    // a short tap shows its ripple with the lift
    auto *ink = view.button(1)->property("background").value<QQuickItem *>();
    QSignalSpy pressed(ink->property("pressLayer").value<QQuickItem *>(), SIGNAL(pressedChanged()));
    QTest::touchEvent(window, touchDevice()).press(0, QPoint(400, 100), window);
    scene.step(48);
    QCOMPARE(pressed.size(), 0);
    QTest::touchEvent(window, touchDevice()).release(0, QPoint(400, 100), window);
    QCOMPARE(pressed.size(), 2);
    QCOMPARE(scene.root()->property("taps").toInt(), 2);
    // a scroll that begins before the deadline shows none
    drag(scene, QPoint(400, 100), 12, -10, 1);
    QCOMPARE(pressed.size(), 2);
    QCOMPARE(scene.root()->property("taps").toInt(), 2);
}

void tst_CarouselView::pressOfAMouse()
{
    SCENE(declared("itemExtent: 300"));
    QTest::mousePress(scene.root()->window(), Qt::LeftButton, {}, QPoint(400, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(inkIsPressed(view, 1));
    QTest::mouseRelease(scene.root()->window(), Qt::LeftButton, {}, QPoint(400, 100));
    QVERIFY(!inkIsPressed(view, 1));
}

void tst_CarouselView::keyboard()
{
    SCENE(declared("itemExtent: 300; initialItem: 4"));
    QQuickWindow *window = scene.root()->window();
    const auto press = [&](Qt::Key key) {
        QTest::keyClick(window, key);
        QCoreApplication::processEvents();
    };
    press(Qt::Key_Tab);
    if (!window->activeFocusItem())
        QSKIP("The window is not active.");
    QCOMPARE(window->activeFocusItem(), view.button(4));
    QVERIFY(view.button(4)->property("visualFocus").toBool());
    press(Qt::Key_Tab);
    QCOMPARE(window->activeFocusItem(), view.button(5));
    press(Qt::Key_Return);
    QCOMPARE(scene.root()->property("tappedItem").toInt(), 5);
    press(Qt::Key_Right);
    QCOMPARE(window->activeFocusItem(), view.button(6));
    // the last one that is seen: it stays, and nothing scrolls
    press(Qt::Key_Right);
    QCOMPARE(window->activeFocusItem(), view.button(6));
    QCOMPARE(view.place(), 1200.0);
    press(Qt::Key_Left);
    press(Qt::Key_Space);
    QCOMPARE(scene.root()->property("tappedItem").toInt(), 5);
    QCOMPARE(scene.root()->property("taps").toInt(), 2);
    press(Qt::Key_Down);
    QCOMPARE(window->activeFocusItem(), view.button(5));
    // backwards, the buttons have been used for others: the order is that of the items
    view.move(900);
    QCOMPARE(window->activeFocusItem(), view.button(5));
    press(Qt::Key_Backtab);
    QCOMPARE(window->activeFocusItem(), view.button(4));
    press(Qt::Key_Backtab);
    QCOMPARE(window->activeFocusItem(), view.button(3));
    // mirrored
    view.flow->setProperty("reverse", true);
    frame(scene);
    press(Qt::Key_Left);
    QCOMPARE(window->activeFocusItem(), view.button(4));
}

// The focus goes with the item that is scrolled out, not to the one that has its button then
void tst_CarouselView::focusIsLost()
{
    SCENE(declared("itemExtent: 300; enableSplash: true", 10,
                   "TextInput { objectName: \"input\" + item.index; width: 50; height: 20 }"));
    QQuickWindow *window = scene.root()->window();
    QTest::keyClick(window, Qt::Key_Tab);
    if (!window->activeFocusItem())
        QSKIP("The window is not active.");
    view.move(1200);
    QVERIFY(!qobject_cast<QQuickItem *>(window->activeFocusItem())
            || !window->activeFocusItem()->property("row").isValid());
    auto *input = view.inside(4, "input4");
    QVERIFY(input);
    input->forceActiveFocus();
    QVERIFY(input->hasActiveFocus());
    view.move(1300);
    QVERIFY(input->hasActiveFocus());
    view.move(0);
    QVERIFY(!input->hasActiveFocus());
}

// One button to an item that says its texts, as the source's node says them
void tst_CarouselView::told()
{
    SCENE(declared("itemExtent: 300", 3,
                   "Text { id: label; objectName: \"label\" + item.index\n"
                   "text: \"Item \" + item.index }\n"
                   "Text { y: 20; text: \"Sub\" }\nText { visible: false; text: \"hidden\" }"));
    const auto said = [&](int row) {
        return QAccessible::queryAccessibleInterface(view.button(row));
    };
    QCOMPARE(said(1)->text(QAccessible::Name), QStringLiteral("Item 1\nSub"));
    QCOMPARE(said(1)->role(), QAccessible::Button);
    QCOMPARE(said(1)->rect().size(), QSize(300, 200));
    view.inside(1, "label1")->setProperty("text", QStringLiteral("Other"));
    QCOMPARE(said(1)->text(QAccessible::Name), QStringLiteral("Other\nSub"));
    said(2)->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(scene.root()->property("tappedItem").toInt(), 2);

    SteppedScene other(declared("itemExtent: 300", 3,
                                "Accessible.role: Accessible.Graphic\n"
                                "Accessible.name: \"Cover \" + index; Text { text: \"x\" }"));
    const Carousel named(other);
    QCOMPARE(QAccessible::queryAccessibleInterface(named.button(0))->text(QAccessible::Name),
             QStringLiteral("Cover 0"));
}

// What is on a page that is hidden at first has its name once the page is shown, and a text that
// comes and goes in an item is one that is said and is not
void tst_CarouselView::toldOnceShown()
{
    SCENE("Item { width: 800; height: 200\n"
          "Item { objectName: \"page\"; anchors.fill: parent; visible: false\n"
          "CarouselView { objectName: \"view\"; width: 800; height: 200; itemExtent: 300\n"
          "Repeater { model: 3\nItem { id: item; required property int index\n"
          "Text { text: \"Item \" + item.index }\n"
          "Text { objectName: \"more\" + item.index; visible: false; text: \"More\" } } } } } }");
    scene.find(QStringLiteral("page"))->setVisible(true);
    frame(scene);
    const auto name = [&](int row) {
        return QAccessible::queryAccessibleInterface(view.button(row))->text(QAccessible::Name);
    };
    QVERIFY(view.button(1));
    QCOMPARE(name(0), QStringLiteral("Item 0"));
    QCOMPARE(name(1), QStringLiteral("Item 1"));
    QQuickItem *more = view.inside(1, "more1");
    QVERIFY(more);
    more->setVisible(true);
    frame(scene);
    QCOMPARE(name(1), QStringLiteral("Item 1\nMore"));
    scene.find(QStringLiteral("page"))->setVisible(false);
    more->setVisible(false);
    scene.find(QStringLiteral("page"))->setVisible(true);
    frame(scene);
    QCOMPARE(name(1), QStringLiteral("Item 1"));
}

// The shadow of an item falls on those before it, whichever picture it has got from a scroll
void tst_CarouselView::stackedInOrder()
{
    SCENE(declared("itemExtent: 250; elevation: 6"));
    const auto order = [&] {
        QStringList places;
        const QList<QQuickItem *> pictures =
                view.flow->property("pictures").value<QQuickItem *>()->childItems();
        for (const QQuickItem *picture : pictures) {
            if (picture->isVisible())
                places.append(QString::number(picture->x()));
        }
        return places.join(u' ');
    };
    QCOMPARE(order(), QStringLiteral("0 250 500 750"));
    view.move(1000);
    QCOMPARE(order(), QStringLiteral("0 250 500 750"));
    view.move(750);
    QCOMPARE(order(), QStringLiteral("0 250 500 750"));
    view.move(40);
    QCOMPARE(order(), QStringLiteral("0 210 460 710"));
}

// The picture of the items begins on a pixel wherever the carousel is, also when only the page
// around it moves, and keeps its size
void tst_CarouselView::pictureOnPixels()
{
    SCENE("Item { width: 800; height: 200\nItem { objectName: \"page\"\n"
          "CarouselView { objectName: \"view\"; width: 300; height: 100.5; itemExtent: 100\n"
          "Item {} } } }");
    const auto rect = [&] { return view.flow->pictureRect(); };
    const double ratio = scene.root()->window()->effectiveDevicePixelRatio();
    QCOMPARE(rect().topLeft(), QPointF(0, 0));
    const QSize texture = view.flow->pictureTexture();
    QVERIFY(texture.width() >= 300 * ratio && texture.height() >= 100.5 * ratio);
    QCOMPARE(rect().size() * ratio, QSizeF(texture));
    auto *page = scene.find(QStringLiteral("page"));
    page->setPosition(QPointF(10 + 0.3 / ratio, -20 - 0.4 / ratio));
    frame(scene);
    QVERIFY(near(rect().x(), -0.3 / ratio, 1e-6));
    QVERIFY(near(rect().y(), -0.6 / ratio, 1e-6));
    QCOMPARE(view.flow->pictureTexture(), texture);
    page->setPosition(QPointF(10, 3));
    frame(scene);
    QCOMPARE(rect().topLeft(), QPointF(0, 0));
}

// In a window that is shown and draws, with nothing told by the test: in the very frame in which
// the page around it has moved, the picture has the origin for that place. Asked when the items
// are about to be handed to the renderer, on the way of an animation as a scroll is one.
void tst_CarouselView::pictureFollowsAPage()
{
    SCENE("Item { width: 800; height: 200\n"
          "Item { objectName: \"page\"\n"
          "NumberAnimation on y { from: 0; to: -97.3; duration: 1000 }\n"
          "CarouselView { objectName: \"view\"; width: 300; height: 100; itemExtent: 100\n"
          "Item {} } } }");
    QQuickWindow *window = scene.root()->window();
    const double ratio = window->effectiveDevicePixelRatio();
    auto *page = scene.find(QStringLiteral("page"));
    int frames = 0;
    int between = 0;
    double most = 0;
    connect(window, &QQuickWindow::beforeSynchronizing, page, [&] {
        const double pixels = page->y() * ratio;
        const double beyond = pixels - std::floor(pixels);
        most = std::max(most, std::abs(-view.flow->pictureRect().y() * ratio - beyond));
        ++frames;
        between += beyond > 0.01 && beyond < 0.99;
    }, Qt::DirectConnection);
    for (int i = 0; i < 40; ++i) {
        scene.step(16);
        frame(scene);
    }
    QVERIFY2(frames >= 40 && between >= 30,
             qPrintable(QStringLiteral("%1 %2").arg(frames).arg(between)));
    QVERIFY2(most < 0.002, qPrintable(QString::number(most)));
}

// The software renderer has no shaders: the items are drawn as they are, cut to rectangles
void tst_CarouselView::withoutShaders()
{
    SCENE(declared("itemExtent: 300; backgroundColor: \"black\"", 10,
                   "Rectangle { x: -20; width: 400; height: 200; color: \"red\" }"));
    if (scene.drawsShaders())
        QSKIP("This window draws with the graphics card.");
    QVERIFY(!view.flow->property("cutsItems").toBool());
    const QImage image = const_cast<SteppedScene &>(scene).grab();
    QCOMPARE(SteppedScene::colorAt(image, 450, 100), QColor(Qt::red));
    QCOMPARE(SteppedScene::colorAt(image, 301, 1), QColor(Qt::red));
}

static int objectsBelow(const QObject *object)
{
    return int(object->findChildren<QObject *>().size());
}

// What there is for an item that is seen, and that a scroll through all of them leaves as much
void tst_CarouselView::objects()
{
    SCENE(modelled("itemExtent: 250; Component.onCompleted: root.fill(1000)"));
    // so many as are ever seen
    view.move(120);
    view.move(249);
    frame(scene);
    QTest::qWait(0);
    const int before = objectsBelow(view.flow);
    const QObject *picture =
            view.flow->property("pictures").value<QQuickItem *>()->childItems().first();
    qInfo() << "objects of the carousel" << before << "of a picture" << objectsBelow(picture) + 1
            << "of a button" << objectsBelow(view.button(1)) + 1;
    for (int i = 0; i < 400; ++i)
        view.move(249 + i * 613.7);
    view.move(249);
    frame(scene);
    QTRY_COMPARE(objectsBelow(view.flow), before);
}

// The time of a step of a scroll, told only: what it is depends on the machine
void tst_CarouselView::step()
{
    for (const QByteArray &more : { QByteArray("itemExtent: 100"),
                                    QByteArray("flexWeights: [1, 2, 3, 2, 1, 1, 1, 1]") }) {
        SCENE(modelled(more + "; Component.onCompleted: root.fill(1000)",
                       "Rectangle { anchors.fill: parent; color: \"teal\" }"));
        QElapsedTimer timer;
        constexpr int steps = 5000;
        const double start = view.place();
        // within the items it is on, and over many of them, 7 a step
        timer.start();
        for (int i = 0; i < steps; ++i)
            view.move(start + 10 + i % 50);
        const double within = timer.nsecsElapsed() / 1000.0 / steps;
        timer.restart();
        for (int i = 0; i < steps; ++i)
            view.move(start + i * 7);
        const double over = timer.nsecsElapsed() / 1000.0 / steps;
        qInfo() << more << "microseconds a step within the items" << within << "over the items"
                << over;
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_CarouselView>(argc, argv);
}

#include "tst_carouselview.moc"
