// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "searchbar/searchviewmotion.h"
#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtCore/QDebug>

#include <algorithm>

using Material3::SearchViewMotion;
using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;

// The search view of a SearchAnchor at moments of its way, on the test's own clock
// (ink/steppedscene.h). Material 3: 600 ms along easeInOutCubicEmphasized between the
// rectangles of the anchor and the view, the fades, a way that turns round (search_anchor.dart:
// 690-969, 1101-1122). Material 3 Expressive: the springs of Compose's contained and docked
// forms (compose material3: SearchBar.kt:1416-1419, 1460-1463, 3366-3515, 3519-3766). The numbers
// of the functions and springs themselves are tst_searchviewmotion.cpp's and the part spring's.
class tst_SearchAnchorMotion : public QObject
{
    Q_OBJECT

private slots:
    void docked();
    void fullScreen();
    void contentHasItsLastWidth();
    void closing();
    void closesIntoTheNewPlace();
    void openedWhileThePageIsCreated_data();
    void openedWhileThePageIsCreated();
    void turnsRoundHalfWay();
    void anchorFades();
    void containedOpening_data();
    void containedOpening();
    void containedClosing_data();
    void containedClosing();
    void contentFades();
    void dockedWithAGap_data();
    void dockedWithAGap();
    void expressiveTurnsRound();
    void materialThreeHasNoSpring();
    void destroyedOnTheWay();
};

namespace {

constexpr qreal tolerance = 1e-6;

struct View
{
    explicit View(const QByteArray &properties, const QByteArray &anchor = "x: 40; y: 30; width: 400")
        : scene("Item { id: root; width: 640; height: 600\n"
                "Theme.platform: Theme.MacOS\n"
                "function openView() { anchor.openView() }\n"
                "function closeView() { anchor.closeView() }\n"
                "SearchAnchor { id: anchor; objectName: \"anchor\"; " + anchor + "\n" + properties
                + "\nsuggestions: [\"one\", \"two\"]\n"
                  "delegate: Item { implicitWidth: 10; implicitHeight: 50 } } }")
        , anchor(scene.find(QStringLiteral("anchor")))
    {
    }
    void call(const char *function) const { QMetaObject::invokeMethod(scene.root(), function); }
    void open()
    {
        call("openView");
        scene.step(0);
    }
    void close()
    {
        call("closeView");
        scene.step(0);
    }
    QQuickItem *part(const char *name) const { return anchor->property(name).value<QQuickItem *>(); }
    QRectF rect(const char *name) const
    {
        QQuickItem *item = part(name);
        return item ? QRectF(item->mapToScene(QPointF(0, 0)), item->size()) : QRectF();
    }
    // The product of the opacities up to the window
    qreal opacity(const char *name) const
    {
        qreal opacity = 1;
        for (QQuickItem *item = part(name); item; item = item->parentItem())
            opacity *= item->opacity();
        return opacity;
    }
    QObject *popup() const { return anchor->property("popup").value<QObject *>(); }

    SteppedScene scene;
    QQuickItem *anchor;
};

bool same(const QRectF &a, const QRectF &b)
{
    return qAbs(a.x() - b.x()) < tolerance && qAbs(a.y() - b.y()) < tolerance
            && qAbs(a.width() - b.width()) < tolerance && qAbs(a.height() - b.height()) < tolerance;
}

qreal lerp(qreal from, qreal to, qreal share)
{
    return from + (to - from) * share;
}

void schemes()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("fast");
    QTest::addColumn<SpringDescription>("normal");
    QTest::newRow("expressive") << QByteArray("Theme.styleVariant: Theme.Material3Expressive")
                                << Springs::expressiveFastSpatial << Springs::expressiveDefaultSpatial;
    QTest::newRow("standard") << QByteArray("Theme.styleVariant: Theme.Material3Expressive; "
                                            "Theme.motionScheme: Theme.StandardMotion")
                              << Springs::standardFastSpatial << Springs::standardDefaultSpatial;
}

const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive";
const QRectF anchorRect(40, 30, 400, 56);

} // namespace

#define SAME(actual, expected)                                                                 \
    do {                                                                                       \
        const QRectF a = (actual);                                                             \
        const QRectF e = (expected);                                                           \
        QVERIFY2(same(a, e), qPrintable(QDebug::toString(a) + " expected " + QDebug::toString(e))); \
    } while (false)
#define NEAR(actual, expected)                                                                 \
    do {                                                                                       \
        const double a = (actual);                                                             \
        const double e = (expected);                                                           \
        QVERIFY2(qAbs(a - e) < tolerance,                                                      \
                 qPrintable(QStringLiteral("%1 expected %2").arg(a, 0, 'g', 12).arg(e, 0, 'g', 12))); \
    } while (false)

void tst_SearchAnchorMotion::docked()
{
    View view("");
    view.open();
    int before = 0;
    for (const int time : { 50, 100, 150, 300, 599 }) {
        view.scene.step(time - before);
        before = time;
        const qreal t = time / 600.0;
        const qreal curved = SearchViewMotion::curved(t, false);
        SAME(view.rect("viewItem"),
             SearchViewMotion::between(anchorRect, QRectF(40, 30, 400, 400), curved));
        const qreal whole = SearchViewMotion::viewOpacity(t, false);
        NEAR(view.opacity("viewItem"), whole);
        NEAR(view.opacity("headerItem"), whole * SearchViewMotion::iconsOpacity(curved, false));
        NEAR(view.opacity("dividerItem"), whole * SearchViewMotion::iconsOpacity(curved, false)
                     * SearchViewMotion::dividerOpacity(curved, false));
        NEAR(view.opacity("suggestionsItem"), whole * SearchViewMotion::iconsOpacity(curved, false)
                     * SearchViewMotion::listOpacity(curved, false));
        QVERIFY(!view.popup()->property("opened").toBool());
    }
    view.scene.step(20);
    SAME(view.rect("viewItem"), QRectF(40, 30, 400, 400));
    QCOMPARE(view.opacity("suggestionsItem"), 1.0);
    QVERIFY(view.popup()->property("opened").toBool());
}

// The page has the window's size all the way and goes from the anchor's corner to the window's
void tst_SearchAnchorMotion::fullScreen()
{
    View view("isFullScreen: true");
    view.open();
    view.scene.step(150);
    const qreal rest = 1.0 - SearchViewMotion::curved(0.25, false);
    SAME(view.rect("viewItem"), QRectF(40 * rest, 30 * rest, 640, 600));
    view.scene.step(500);
    SAME(view.rect("viewItem"), QRectF(0, 0, 640, 600));
}

// 1248-1254: what is in the view does not grow with it
void tst_SearchAnchorMotion::contentHasItsLastWidth()
{
    View view("", "x: 100; y: 30\nItem { width: 40; height: 40 }");
    view.open();
    view.scene.step(100);
    QVERIFY(view.rect("viewItem").width() < 359.0);
    NEAR(view.rect("headerItem").width(), 360.0);
    NEAR(view.rect("dividerItem").width(), 360.0);
}

void tst_SearchAnchorMotion::closing()
{
    View view("");
    view.open();
    view.scene.step(700);
    view.close();
    view.scene.step(150);
    const qreal curved = SearchViewMotion::curved(0.75, true);
    SAME(view.rect("viewItem"),
         SearchViewMotion::between(anchorRect, QRectF(40, 30, 400, 400), curved));
    NEAR(view.opacity("viewItem"), SearchViewMotion::viewOpacity(0.75, true));
    NEAR(view.opacity("dividerItem"), SearchViewMotion::viewOpacity(0.75, true)
                 * SearchViewMotion::iconsOpacity(curved, true)
                 * SearchViewMotion::dividerOpacity(curved, true));
    view.scene.step(440);
    QVERIFY(view.part("viewItem"));
    view.scene.step(20);
    QVERIFY(!view.part("viewItem"));
}

// 803-806: the rectangles are taken anew at closing
void tst_SearchAnchorMotion::closesIntoTheNewPlace()
{
    View view("");
    view.open();
    view.scene.step(700);
    // a frame with the anchor where it was, before it moves
    view.scene.grab();
    view.anchor->setX(140);
    view.anchor->setWidth(420);
    view.scene.step(16);
    // the popup follows with the next frame that is drawn
    view.scene.grab();
    SAME(view.rect("viewItem"), QRectF(40, 30, 400, 400));
    view.close();
    view.scene.step(300);
    SAME(view.rect("viewItem"),
         SearchViewMotion::between(QRectF(140, 30, 420, 56), QRectF(140, 30, 420, 400),
                                   SearchViewMotion::curved(0.5, true)));
}

void tst_SearchAnchorMotion::openedWhileThePageIsCreated_data()
{
    QTest::addColumn<QByteArray>("page");
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<QRectF>("bar");
    const QByteArray item = "Item { anchors.fill: parent; Component.onCompleted: found.openView();"
                            " property alias found: anchor\n";
    const QByteArray anchor = "SearchAnchor { id: anchor; objectName: \"anchor\"; width: 400;"
                              " suggestions: [\"one\"];"
                              " delegate: Item { implicitWidth: 10; implicitHeight: 50 } }";
    const QByteArray above = "Rectangle { implicitWidth: 100; implicitHeight: 70 }\n";
    const QByteArray plain = item + "SearchAnchor { id: anchor; objectName: \"anchor\"; x: 40; y: 30;"
                             " width: 400 } }";
    const QByteArray column = item + "Column { x: 40; y: 30; spacing: 10\n" + above + anchor + " } }";
    const QByteArray layout = item + "ColumnLayout { x: 40; y: 30; spacing: 10\n" + above
            + QByteArray(anchor).replace("width: 400", "Layout.preferredWidth: 400") + " } }";
    for (const QByteArray &theme : { QByteArray(), expressive }) {
        const char *level = theme.isEmpty() ? "Material 3" : "Expressive";
        QTest::addRow("%s, a place of its own", level) << plain << theme << anchorRect;
        QTest::addRow("%s, second in a Column", level)
                << column << theme << QRectF(40, 110, 400, 56);
        QTest::addRow("%s, second in a ColumnLayout", level)
                << layout << theme << QRectF(40, 110, 400, 56);
    }
}

// 777-796: the source takes the rectangle of the anchor that is laid out. openView() in the
// Component.onCompleted of the page comes before the anchor's own completion and before a
// positioner has placed it; the first frame has the finished bar's place and size all the same
void tst_SearchAnchorMotion::openedWhileThePageIsCreated()
{
    QFETCH(QByteArray, page);
    QFETCH(QByteArray, theme);
    QFETCH(QRectF, bar);
    SteppedScene scene("import QtQuick.Layouts\nItem { width: 640; height: 600\n"
                       "Theme.platform: Theme.MacOS\n"
                       + theme + "\nproperty alias shown: loader.active\n"
                       "Loader { id: loader; anchors.fill: parent; active: false\n"
                       "sourceComponent: " + page + " } }");
    QVERIFY(scene.isValid());
    scene.root()->setProperty("shown", true);
    scene.grab();
    auto *anchor = scene.find(QStringLiteral("anchor"));
    QVERIFY(anchor);
    QVERIFY(anchor->property("isOpen").toBool());
    const auto rect = [anchor](const char *part) {
        auto *item = anchor->property(part).value<QQuickItem *>();
        return item ? QRectF(item->mapToScene(QPointF(0, 0)), item->size()) : QRectF();
    };
    SAME(rect("barItem"), bar);
    if (!theme.isEmpty()) {
        SAME(rect("headerItem"), bar);
        return;
    }
    SAME(rect("viewItem"), bar);
    scene.step(0);
    scene.step(150);
    scene.grab();
    SAME(rect("viewItem"),
         SearchViewMotion::between(bar, QRectF(bar.topLeft(), QSizeF(400, 400)),
                                   SearchViewMotion::curved(0.25, false)));
}

// A way that turns round keeps the curve it began with, takes the time it has gone, and does not
// jump
void tst_SearchAnchorMotion::turnsRoundHalfWay()
{
    View view("");
    view.open();
    view.scene.step(150);
    const QRectF before = view.rect("viewItem");
    const qreal opacity = view.opacity("viewItem");
    view.close();
    SAME(view.rect("viewItem"), before);
    NEAR(view.opacity("viewItem"), opacity);
    view.scene.step(50);
    SAME(view.rect("viewItem"),
         SearchViewMotion::between(anchorRect, QRectF(40, 30, 400, 400),
                                   SearchViewMotion::curved(100 / 600.0, false)));
    // and round again
    view.open();
    view.scene.step(100);
    SAME(view.rect("viewItem"),
         SearchViewMotion::between(anchorRect, QRectF(40, 30, 400, 400),
                                   SearchViewMotion::curved(200 / 600.0, false)));
    view.close();
    view.scene.step(190);
    QVERIFY(view.part("viewItem"));
    view.scene.step(20);
    QVERIFY(!view.part("viewItem"));
}

// 681-686: 150 ms, linearly
void tst_SearchAnchorMotion::anchorFades()
{
    View view("");
    QQuickItem *bar = view.part("barItem");
    view.open();
    view.scene.step(75);
    NEAR(bar->parentItem()->opacity(), 0.5);
    view.scene.step(80);
    QCOMPARE(bar->parentItem()->opacity(), 0.0);
    view.close();
    view.scene.step(75);
    NEAR(bar->parentItem()->opacity(), 0.5);
}

void tst_SearchAnchorMotion::containedOpening_data()
{
    schemes();
}

void tst_SearchAnchorMotion::containedOpening()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, fast);
    View view("isFullScreen: true", "x: 40; y: 100; width: 400; " + theme);
    view.open();
    const SpringSimulation spring(fast, 0, 1, 0);
    int before = 0;
    for (const int time : { 32, 80, 160, 240, 400 }) {
        view.scene.step(time - before);
        before = time;
        // at its end once the spring rests (SpringSimulation::isDone, SpringMotion)
        const qreal value = spring.isDone(time / 1000.0) ? 1.0 : spring.x(time / 1000.0);
        const qreal share = std::clamp(value, 0.0, 1.0);
        SAME(view.rect("viewItem"), QRectF(0, 0, 640, 600));
        NEAR(view.opacity("viewItem"), share);
        // width and middle follow the spring beyond its end, the top does not
        const qreal width = lerp(400, 624, value);
        SAME(view.rect("headerItem"),
             QRectF(lerp(240, 320, value) - width / 2, lerp(100, 4, share), width, 56));
        NEAR(view.opacity("headerItem"), 1.0);
        QCOMPARE(view.part("barItem")->parentItem()->opacity(), 1.0);
    }
    view.scene.step(2000);
    view.scene.step(16);
    SAME(view.rect("headerItem"), QRectF(8, 4, 624, 56));
    QVERIFY(view.popup()->property("opened").toBool());
}

void tst_SearchAnchorMotion::containedClosing_data()
{
    schemes();
}

void tst_SearchAnchorMotion::containedClosing()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, fast);
    View view("isFullScreen: true", "x: 40; y: 100; width: 400; " + theme);
    view.open();
    view.scene.step(2000);
    view.scene.step(16);
    view.close();
    view.scene.step(64);
    const SpringSimulation spring(fast, 1, 0, 0);
    NEAR(view.opacity("viewItem"), std::clamp(spring.x(0.064), 0.0, 1.0));
    view.scene.step(2000);
    view.scene.step(16);
    QVERIFY(!view.part("viewItem"));
}

// SearchBar.kt:3972-3982
void tst_SearchAnchorMotion::contentFades()
{
    View view("isFullScreen: true; " + expressive);
    view.open();
    view.scene.step(50);
    NEAR(view.part("suggestionsItem")->parentItem()->parentItem()->opacity(), 0.0);
    view.scene.step(50);
    const qreal half = view.part("suggestionsItem")->parentItem()->parentItem()->opacity();
    QVERIFY(half > 0.1 && half < 0.9);
    view.scene.step(50);
    QCOMPARE(view.part("suggestionsItem")->parentItem()->parentItem()->opacity(), 1.0);
}

void tst_SearchAnchorMotion::dockedWithAGap_data()
{
    schemes();
}

void tst_SearchAnchorMotion::dockedWithAGap()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, normal);
    QFETCH(SpringDescription, fast);
    View view(theme);
    view.open();
    const SpringSimulation spring(normal, 0, 1, 0);
    int before = 0;
    // Where the suggestions begin to slide, and when: with the picture after the one that
    // brought them
    qreal from = 0;
    int since = -1;
    for (const int time : { 32, 96, 160, 200, 320 }) {
        view.scene.step(time - before);
        before = time;
        const qreal value = spring.x(time / 1000.0);
        SAME(view.rect("headerItem"), anchorRect);
        // half of the window with the field; the two rows are 100
        const qreal unrolled = lerp(56, 300, std::max(value, 0.0)) - 58;
        // from a tenth of the way on
        NEAR(view.rect("viewItem").height(), value > 0.1 ? std::clamp(unrolled, 0.0, 100.0) : 0.0);
        NEAR(view.rect("viewItem").y(), 88.0);
        if (from < 0 && since < 0)
            since = time;
        if (value > 0.1 && from == 0) {
            from = -std::clamp(unrolled, 0.0, 100.0) / 2;
            QVERIFY(from < 0);
        }
        if (from < 0) {
            const SpringSimulation in(normal, from, 0, 0);
            const double slid = since < 0 ? 0 : (time - since) / 1000.0;
            NEAR(view.rect("suggestionsItem").y(), 88.0 + (in.isDone(slid) ? 0.0 : in.x(slid)));
        }
    }
    view.scene.step(2000);
    view.scene.step(16);
    SAME(view.rect("viewItem"), QRectF(40, 88, 400, 100));
    NEAR(view.rect("suggestionsItem").y(), 88.0);
    view.close();
    view.scene.step(16);
    // what is in it slides out by the fast spring, half of the height it had in the first picture
    // of the way back
    NEAR(view.rect("suggestionsItem").y() - view.rect("viewItem").y(), 0.0);
    const SpringSimulation out(fast, 0, -view.rect("viewItem").height() / 2, 0);
    view.scene.step(32);
    NEAR(view.rect("suggestionsItem").y() - view.rect("viewItem").y(), out.x(0.032));
    view.scene.step(2000);
    view.scene.step(16);
    QVERIFY(!view.part("viewItem"));
}

void tst_SearchAnchorMotion::expressiveTurnsRound()
{
    View view("isFullScreen: true; " + expressive);
    view.open();
    view.scene.step(100);
    const SpringSimulation in(Springs::expressiveFastSpatial, 0, 1, 0);
    view.close();
    const SpringSimulation out(Springs::expressiveFastSpatial, in.x(0.1), 0, in.dx(0.1));
    view.scene.step(30);
    NEAR(view.opacity("viewItem"), std::clamp(out.x(0.03), 0.0, 1.0));
    view.open();
    view.scene.step(2000);
    view.scene.step(16);
    SAME(view.rect("headerItem"), QRectF(8, 4, 624, 56));
    QVERIFY(view.anchor->property("isOpen").toBool());
}

void tst_SearchAnchorMotion::materialThreeHasNoSpring()
{
    View view("");
    view.open();
    view.scene.step(700);
    view.close();
    view.scene.step(700);
    QVERIFY(view.anchor->findChildren<SpringMotion *>().isEmpty());
}

void tst_SearchAnchorMotion::destroyedOnTheWay()
{
    for (const QByteArray &theme : { QByteArray(), expressive }) {
        View view(theme);
        view.open();
        view.scene.step(50);
        delete view.anchor;
        view.scene.step(50);
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SearchAnchorMotion>(argc, argv);
}
#include "tst_searchanchormotion.moc"
