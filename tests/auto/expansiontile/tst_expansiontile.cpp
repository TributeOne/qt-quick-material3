// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "expansiontile/expansionframe.h"

#include <QtCore/QAbstractAnimation>
#include <QtCore/QEasingCurve>
#include <QtCore/QPointer>
#include <QtCore/QScopeGuard>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtQuick/QQuickWindow>

#include <cmath>

using Material3::ExpansionFrame;

// ExpansionTile (expansion_tile.dart; flutter: widgets/expansible.dart): its size, its colors
// and its content closed, open and at moments between, on the test's own clock
// (ink/steppedscene.h); what is made and when; the taps, the keys and the focus; in a Card, in a
// Column and in a ListView. For assistive technology: tst_expansiontiletold.cpp.
class tst_ExpansionTile : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void closed_data() { addPlatforms(); }
    void closed();
    void open_data() { addPlatforms(); }
    void open();
    void curves();
    void opens();
    void closes();
    void turnsOnTheWay();
    void colors_data();
    void colors();
    void otherThemeOnTheWay();
    void disabled();
    void mirrored();
    void openWhenMade_data();
    void openWhenMade();
    void openedBeforeTheFirstPicture();
    void madeAndGone();
    void contentOfAnotherHeight();
    void otherContent();
    void withoutContent();
    void contentThatCloses();
    void otherWidth();
    void taps_data();
    void taps();
    void theAppsModel();
    void boundExpanded();
    void keys();
    void clippedPressesGoBelow();
    void removedByItsHandler();
    void notSeen_data();
    void notSeen();
    void hiddenOnTheWay();
    void removedOnTheWay();
    void thereAndBackInOneStep();
    void focusGoesToTheHeader_data();
    void focusGoesToTheHeader();
    void focusElsewhereStays();
    void inACard();
    void costInACard();
    void listDoesNotJump_data();
    void listDoesNotJump();
    void rowMadeAnew();
    void reusedRow();
    void reusedRowAfterARemoval();

private:
    static void addPlatforms();

    QPointingDevice *m_touch = nullptr;
};

static int runningClocks()
{
    int count = 0;
    const auto animations = qApp->findChildren<QAbstractAnimation *>();
    for (const QAbstractAnimation *animation : animations)
        count += animation->state() == QAbstractAnimation::Running;
    return count;
}

// The next frame is drawn, and what begins with it is on the clock
static void draw(SteppedScene &scene)
{
    scene.grab();
    scene.step(0);
}

static bool near(double a, double b, double tolerance = 0.01)
{
    if (std::abs(a - b) <= tolerance)
        return true;
    qWarning() << a << "and not" << b;
    return false;
}

static bool sameColor(const QColor &a, const QColor &b, int tolerance = 1)
{
    const auto close = [tolerance](int x, int y) { return std::abs(x - y) <= tolerance; };
    if (close(a.red(), b.red()) && close(a.green(), b.green()) && close(a.blue(), b.blue())
        && close(a.alpha(), b.alpha()))
        return true;
    qWarning().noquote() << a.name(QColor::HexArgb) << "and not" << b.name(QColor::HexArgb);
    return false;
}

// The curves as Qt solves them, exactly; the source ends its search within 0.001 of the time
static double easeIn(double t)
{
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment({ 0.42, 0.0 }, { 1.0, 1.0 }, { 1.0, 1.0 });
    return curve.valueForProgress(t);
}

static double easeOut(double t)
{
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment({ 0.0, 0.0 }, { 0.58, 1.0 }, { 1.0, 1.0 });
    return curve.valueForProgress(t);
}

static QColor mix(const QColor &a, const QColor &b, double t)
{
    const auto channel = [t](double from, double to) { return float(from + (to - from) * t); };
    return QColor::fromRgbF(channel(a.redF(), b.redF()), channel(a.greenF(), b.greenF()),
                            channel(a.blueF(), b.blueF()), channel(a.alphaF(), b.alphaF()));
}

static QByteArray page(const QByteArray &content, int height = 400)
{
    return "Rectangle { id: page; width: 360; height: " + QByteArray::number(height)
            + "; color: \"white\"\n"
              "property bool dark: false; property bool mac: false; property bool rtl: false\n"
              "property int made: 0; property int gone: 0\n"
              "property int toggles: 0; property int clicks: 0; property int taps: 0\n"
              "Theme.brightness: page.dark ? Theme.Dark : Theme.Light\n"
              "Theme.platform: page.mac ? Theme.MacOS : Theme.IOS\n"
              "LayoutMirroring.enabled: page.rtl; LayoutMirroring.childrenInherit: true\n"
              "readonly property color onSurface: page.Theme.colorScheme.onSurface\n"
              "readonly property color onSurfaceVariant: page.Theme.colorScheme.onSurfaceVariant\n"
              "readonly property color primary: page.Theme.colorScheme.primary\n"
              "readonly property color outline: page.Theme.colorScheme.outline\n"
            + content + " }";
}

// Rows that count themselves
static QByteArray rows(int count)
{
    return "Column { objectName: \"rows\"; Repeater { model: " + QByteArray::number(count)
            + "\nListTile { required property int index; width: parent.width\n"
              "title: \"Row \" + index; onClicked: ++page.taps\n"
              "Component.onCompleted: ++page.made; Component.onDestruction: ++page.gone } } }";
}

static QByteArray tile(const QByteArray &more = {}, const QByteArray &content = rows(3))
{
    return "ExpansionTile { objectName: \"tile\"; width: 360; title: \"Title\"\n"
           "subtitle: \"More\"; leading: Icon { name: \"album\" }\n"
           "onToggled: ++page.toggles\n"
           "onClicked: ++page.clicks\n"
            + more + "\ncontent: " + content + " }";
}

// Where it lies, whoever made it
static QQuickItem *itemNamed(QQuickItem *in, const QString &name)
{
    if (in->objectName() == name)
        return in;
    const auto children = in->childItems();
    for (QQuickItem *child : children) {
        if (QQuickItem *found = itemNamed(child, name))
            return found;
    }
    return nullptr;
}

static ExpansionFrame *frame(const SteppedScene &scene)
{
    return qobject_cast<ExpansionFrame *>(itemNamed(scene.root(), QStringLiteral("tile")));
}

static QColor color(const SteppedScene &scene, const char *name)
{
    return scene.root()->property(name).value<QColor>();
}

static int count(const SteppedScene &scene, const char *name)
{
    return scene.root()->property(name).toInt();
}

static QQuickItem *part(const QQuickItem *item, const char *name)
{
    return item->property(name).value<QQuickItem *>();
}

// The content, which the box has as its only child
static QQuickItem *made(const ExpansionFrame *tile)
{
    return tile->bodyItem() ? tile->bodyItem()->childItems().value(0) : nullptr;
}

static void tap(SteppedScene &scene, QPointingDevice *touch, const QQuickItem *item)
{
    QQuickWindow *window = scene.root()->window();
    const QPoint at = item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
    QTest::touchEvent(window, touch).press(0, at, window);
    QTest::touchEvent(window, touch).release(0, at, window);
    // the next one is no second tap of a double tap
    QTest::qWait(5);
}

void tst_ExpansionTile::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    SteppedScene scene("Item { width: 10; height: 10 }");
    QVERIFY(scene.isValid());
    (void)QTest::qWaitFor([] {
        return QGuiApplication::applicationState() == Qt::ApplicationActive;
    }, 1000);
}

// A clock whose last client went with the scene before stops with its next tick
void tst_ExpansionTile::init()
{
    QCoreApplication::processEvents();
    // the first tick of one that was just started has no time in it
    for (int i = 0; i < 2 && runningClocks() > 0; ++i)
        steppedAnimationDriver()->advanceBy(1);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionTile::addPlatforms()
{
    QTest::addColumn<bool>("mac");
    QTest::addColumn<int>("header"); // the ListTile of two lines (list_tile.dart:1499-1506)
    QTest::newRow("ios") << false << 72;
    QTest::newRow("macos") << true << 64;
}

// The header with the room of the two lines, which are transparent (expansion_tile.dart:750)
void tst_ExpansionTile::closed()
{
    QFETCH(bool, mac);
    QFETCH(int, header);
    SteppedScene scene(page(tile()));
    QVERIFY(scene.isValid());
    scene.root()->setProperty("mac", mac);
    draw(scene);
    auto *tile = frame(scene);
    QCOMPARE(tile->height(), header + 2.0);
    QCOMPARE(tile->header(), part(tile, "headerItem"));
    QCOMPARE(tile->header()->position(), QPointF(0, 1));
    QCOMPARE(tile->header()->size(), QSizeF(360, header));
    QCOMPARE(tile->bodyItem(), nullptr);
    QCOMPARE(count(scene, "made"), 0);
    QCOMPARE(runningClocks(), 0);

    const auto *arrow = part(tile->header(), "trailingItem");
    QVERIFY(arrow);
    QCOMPARE(arrow->property("name").toString(), QStringLiteral("expand_more"));
    QCOMPARE(arrow->rotation(), 0.0);
    const QImage image = scene.grab();
    for (const double y : { 0.5, header + 1.5 })
        QCOMPARE(SteppedScene::colorAt(image, 5, y), QColor(Qt::white));

    tile->setProperty("subtitle", QString());
    draw(scene);
    QCOMPARE(tile->height(), header - 16 + 2.0);
    tile->setProperty("dense", true);
    draw(scene);
    QCOMPARE(tile->height(), header - 24 + 2.0);
}

void tst_ExpansionTile::open()
{
    QFETCH(bool, mac);
    QFETCH(int, header);
    SteppedScene scene(page(tile("expanded: true")));
    QVERIFY(scene.isValid());
    scene.root()->setProperty("mac", mac);
    draw(scene);
    auto *tile = frame(scene);
    const double row = header - 16;
    QCOMPARE(tile->height(), header + 3 * row + 2);
    QVERIFY(tile->bodyItem());
    QCOMPARE(tile->bodyItem()->position(), QPointF(0, header + 1));
    QCOMPARE(tile->bodyItem()->size(), QSizeF(360, 3 * row));
    QVERIFY(tile->bodyItem()->clip()); // expansible.dart:466
    QCOMPARE(made(tile)->position(), QPointF(0, 0));
    QCOMPARE(made(tile)->size(), QSizeF(360, 3 * row));
    QCOMPARE(part(tile->header(), "trailingItem")->rotation(), 180.0);
    // the lines lie at the very top and the very bottom, over the whole width
    const QImage image = scene.grab();
    const QColor outline = color(scene, "outline");
    for (const double x : { 0.5, 180.0, 359.5 }) {
        QCOMPARE(SteppedScene::colorAt(image, x, 0.5), outline);
        QCOMPARE(SteppedScene::colorAt(image, x, tile->height() - 0.5), outline);
        QCOMPARE(SteppedScene::colorAt(image, x, 1.5), QColor(Qt::white));
        QCOMPARE(SteppedScene::colorAt(image, x, tile->height() - 1.5), QColor(Qt::white));
        QCOMPARE(SteppedScene::colorAt(image, x, tile->height() + 0.5), QColor(Qt::white));
    }
}

void tst_ExpansionTile::curves()
{
    QCOMPARE(ExpansionFrame::shareAt(0.0), 0.0);
    QCOMPARE(ExpansionFrame::shareAt(1.0), 1.0);
    QCOMPARE(ExpansionFrame::lineShareAt(0.0), 0.0);
    QCOMPARE(ExpansionFrame::lineShareAt(1.0), 1.0);
    for (int i = 1; i < 20; ++i) {
        const double t = i / 20.0;
        QVERIFY(near(ExpansionFrame::shareAt(t), easeIn(t), 0.003));
        QVERIFY(near(ExpansionFrame::lineShareAt(t), easeOut(t), 0.003));
        // and they are two
        QVERIFY(ExpansionFrame::lineShareAt(t) > ExpansionFrame::shareAt(t));
    }
}

// What a tile of 3 rows of 56 shows at a value of its controller
static bool shows(SteppedScene &scene, double value)
{
    const auto *tile = frame(scene);
    const double share = easeIn(value);
    const double full = 3 * 56;
    if (!tile->bodyItem() || !near(tile->height(), 74 + full * share, 0.6)
        || !near(tile->bodyItem()->height(), tile->height() - 74, 0.001)
        // it stands in the middle of what is shown of it (expansible.dart:467), at its whole
        // height
        || !near(made(tile)->y(), (tile->bodyItem()->height() - full) / 2, 0.001)
        || made(tile)->height() != full)
        return false;
    const auto *header = tile->header();
    const auto *arrow = part(header, "trailingItem");
    const auto *leading = part(header, "leadingItem");
    const QColor icons = mix(color(scene, "onSurfaceVariant"), color(scene, "primary"), share);
    if (!near(arrow->rotation(), 180 * share, 0.6)
        || !sameColor(arrow->property("color").value<QColor>(), icons)
        || !sameColor(leading->property("color").value<QColor>(), icons))
        return false;
    // Color.lerp from a transparent black, over white
    const QColor line = mix(QColor(0, 0, 0, 0), color(scene, "outline"), easeOut(value));
    const QColor seen = mix(Qt::white, QColor::fromRgbF(line.redF(), line.greenF(), line.blueF()),
                            line.alphaF());
    return sameColor(SteppedScene::colorAt(scene.grab(), 5, 0.5), seen, 2);
}

void tst_ExpansionTile::opens()
{
    SteppedScene scene(page(tile()));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tap(scene, m_touch, tile->header());
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(tile->isExpanded());
    QCOMPARE(count(scene, "made"), 3);
    QVERIFY(shows(scene, 0.0));
    scene.step(0);
    int time = 0;
    for (const int step : { 30, 50, 70, 45 }) {
        time += step;
        scene.step(step);
        QVERIFY(shows(scene, time / 200.0));
        QCOMPARE(runningClocks(), 1);
    }
    const double before = tile->height();
    scene.step(10);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(tile->height(), 74.0 + 168);
    // the last step is no jump: the curve ends steeply, 1 ms of it is 1.45
    QVERIFY(tile->height() - before < 8);
    QVERIFY(shows(scene, 1.0));
    QCOMPARE(count(scene, "made"), 3);
}

void tst_ExpansionTile::closes()
{
    SteppedScene scene(page(tile("expanded: true")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tap(scene, m_touch, tile->header());
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!tile->isExpanded());
    scene.step(0);
    int time = 0;
    for (const int step : { 30, 50, 70, 45 }) {
        time += step;
        scene.step(step);
        // the same curves on the way back: the source gives no reverse curve
        QVERIFY(shows(scene, 1.0 - time / 200.0));
    }
    QCOMPARE(count(scene, "gone"), 0);
    scene.step(10);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(tile->height(), 74.0);
    QCOMPARE(tile->bodyItem(), nullptr);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(count(scene, "gone"), 3);
    QCOMPARE(part(tile->header(), "trailingItem")->rotation(), 0.0);
}

void tst_ExpansionTile::turnsOnTheWay()
{
    SteppedScene scene(page(tile()));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tap(scene, m_touch, tile->header());
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(0);
    scene.step(140);
    QVERIFY(shows(scene, 0.7));
    tap(scene, m_touch, tile->header());
    QVERIFY(!tile->isExpanded());
    QVERIFY(shows(scene, 0.7));
    scene.step(40);
    QVERIFY(shows(scene, 0.5));
    tap(scene, m_touch, tile->header());
    QVERIFY(tile->isExpanded());
    scene.step(60);
    QVERIFY(shows(scene, 0.8));
    // the same rows all the time
    QCOMPARE(count(scene, "made"), 3);
    QCOMPARE(count(scene, "gone"), 0);
    scene.step(45);
    QCOMPARE(tile->height(), 74.0 + 168);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionTile::colors_data()
{
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

// onSurface for both texts, also open (generated/expansion_tile_defaults_m3.g.dart:18, 24): the
// list tile theme's text color is that of the subtitle too (list_tile.dart:883-885)
void tst_ExpansionTile::colors()
{
    QFETCH(bool, dark);
    SteppedScene scene(page(tile()));
    QVERIFY(scene.isValid());
    scene.root()->setProperty("dark", dark);
    draw(scene);
    auto *tile = frame(scene);
    for (const bool open : { false, true }) {
        tile->setExpanded(open);
        draw(scene);
        scene.step(205);
        for (const char *text : { "titleItem", "subtitleItem" })
            QCOMPARE(part(tile->header(), text)->property("color").value<QColor>(),
                     color(scene, "onSurface"));
        for (const char *icon : { "leadingItem", "trailingItem" })
            QCOMPARE(part(tile->header(), icon)->property("color").value<QColor>(),
                     color(scene, open ? "primary" : "onSurfaceVariant"));
    }
    if (!dark) {
        scene.root()->setProperty("dark", true);
        QCOMPARE(part(tile->header(), "trailingItem")->property("color").value<QColor>(),
                 color(scene, "primary"));
        QCOMPARE(SteppedScene::colorAt(scene.grab(), 5, 0.5), color(scene, "outline"));
    }
}

void tst_ExpansionTile::otherThemeOnTheWay()
{
    SteppedScene scene(page(tile()));
    QVERIFY(scene.isValid());
    draw(scene);
    frame(scene)->setExpanded(true);
    scene.step(0);
    scene.step(100);
    QVERIFY(shows(scene, 0.5));
    scene.root()->setProperty("dark", true);
    const QColor icons =
            mix(color(scene, "onSurfaceVariant"), color(scene, "primary"), easeIn(0.5));
    const auto *arrow = part(frame(scene)->header(), "trailingItem");
    QVERIFY(sameColor(arrow->property("color").value<QColor>(), icons));
}

// ThemeData.disabledColor for the texts and the icons (list_tile.dart:869-895), no tap; the app
// can open it
void tst_ExpansionTile::disabled()
{
    SteppedScene scene(page(tile("enabled: false")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    const QColor disabled("#61000000");
    tap(scene, m_touch, tile->header());
    QVERIFY(!tile->isExpanded());
    QCOMPARE(count(scene, "clicks"), 0);
    tile->setExpanded(true);
    draw(scene);
    scene.step(205);
    QCOMPARE(tile->height(), 74.0 + 168);
    for (const char *name : { "titleItem", "subtitleItem", "leadingItem", "trailingItem" })
        QVERIFY(sameColor(part(tile->header(), name)->property("color").value<QColor>(),
                          disabled));
}

void tst_ExpansionTile::mirrored()
{
    SteppedScene scene(page(tile("expanded: true")));
    QVERIFY(scene.isValid());
    draw(scene);
    const auto *header = frame(scene)->header();
    // without the half turn of the arrow, which mapToItem() would count
    const auto xOf = [header](const char *name) {
        const QQuickItem *item = part(header, name);
        return header->mapFromItem(item->parentItem(), item->position()).x();
    };
    QCOMPARE(xOf("leadingItem"), 16.0);
    QCOMPARE(xOf("trailingItem"), 360.0 - 24 - 24);
    scene.root()->setProperty("rtl", true);
    draw(scene);
    QCOMPARE(xOf("leadingItem"), 360.0 - 16 - 24);
    QCOMPARE(xOf("trailingItem"), 24.0);
    // the direction reaches what the tile makes
    QVERIFY(made(frame(scene))->childItems().constFirst()->property("mirrored").toBool());
}

void tst_ExpansionTile::openWhenMade_data()
{
    QTest::addColumn<bool>("bound");
    QTest::newRow("written") << false;
    QTest::newRow("from the model, the app has it") << true;
}

// A tile that is open when it is made shows 100 rows in its first picture, made once
void tst_ExpansionTile::openWhenMade()
{
    QFETCH(bool, bound);
    const QByteArray one = bound ? QByteArray("expandable: false; expanded: model.open")
                                 : QByteArray("expanded: true");
    SteppedScene scene(page("Column { width: 360; Repeater {\n"
                            "model: ListModel { ListElement { open: true } }\n"
                            + tile(one, rows(100)) + " } }"));
    QVERIFY(scene.isValid());
    QCOMPARE(runningClocks(), 0);
    auto *tile = frame(scene);
    QVERIFY(tile);
    QCOMPARE(count(scene, "made"), 100);
    QCOMPARE(tile->height(), 74.0 + 5600);
    QCOMPARE(part(tile->header(), "trailingItem")->rotation(), 180.0);
    QCOMPARE(SteppedScene::colorAt(scene.grab(), 5, 0.5), color(scene, "outline"));
    scene.step(300);
    QCOMPARE(count(scene, "made"), 100);
    QCOMPARE(count(scene, "gone"), 0);
    QCOMPARE(count(scene, "toggles"), 0);
    QCOMPARE(tile->height(), 74.0 + 5600);
}

// What the app sets right after a tile was made is shown at once too: nobody saw it closed
void tst_ExpansionTile::openedBeforeTheFirstPicture()
{
    SteppedScene scene(
            page("Loader { id: loader; active: false; sourceComponent: " + tile() + " }"));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *loader = scene.root()->childItems().constFirst();
    loader->setProperty("active", true);
    auto *tile = frame(scene);
    QVERIFY(tile);
    tile->setExpanded(true);
    QCOMPARE(tile->height(), 74.0 + 168);
    draw(scene);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(count(scene, "made"), 3);
    // from the first picture on a change moves
    tile->setExpanded(false);
    QCOMPARE(runningClocks(), 1);
    scene.step(0);
}

// maintainState false: made with every opening, gone with every closing
void tst_ExpansionTile::madeAndGone()
{
    SteppedScene scene(page(tile()));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    const auto objects = [tile] { return tile->findChildren<QObject *>().size(); };
    const auto before = objects();
    for (int round = 1; round <= 3; ++round) {
        tile->setExpanded(true);
        draw(scene);
        scene.step(205);
        QCOMPARE(count(scene, "made"), 3 * round);
        tile->setExpanded(false);
        draw(scene);
        scene.step(205);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCOMPARE(count(scene, "gone"), 3 * round);
        QCOMPARE(tile->bodyItem(), nullptr);
        QCOMPARE(objects(), before);
    }
}

// What changes in the content changes the tile at once
void tst_ExpansionTile::contentOfAnotherHeight()
{
    SteppedScene scene(page(tile("property int high: 100", "Item { implicitHeight: tile.high }")
                                    .replace("objectName: \"tile\"",
                                             "id: tile; objectName: \"tile\"")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tile->setExpanded(true);
    scene.step(0);
    scene.step(100);
    const double share = easeIn(0.5);
    QVERIFY(near(tile->height(), 74 + 100 * share, 0.4));
    tile->setProperty("high", 200);
    QVERIFY(near(tile->height(), 74 + 200 * share, 0.8));
    scene.step(105);
    QCOMPARE(tile->height(), 274.0);
    tile->setProperty("high", 30);
    QCOMPARE(tile->height(), 104.0);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionTile::otherContent()
{
    SteppedScene scene(page("property Component other: Component { Item { implicitHeight: 40 } }\n"
                            + tile("expanded: true")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tile->setContent(scene.root()->property("other").value<QQmlComponent *>());
    QCOMPARE(tile->height(), 74.0 + 40);
    tile->setContent(nullptr);
    QCOMPARE(tile->height(), 74.0);
    QCOMPARE(tile->bodyItem(), nullptr);
}

void tst_ExpansionTile::withoutContent()
{
    SteppedScene scene(
            page("ExpansionTile { objectName: \"tile\"; width: 360; title: \"Title\" }"));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tap(scene, m_touch, tile->header());
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(tile->isExpanded());
    scene.step(205);
    scene.step(5);
    QCOMPARE(tile->height(), 58.0);
    QCOMPARE(part(tile->header(), "trailingItem")->rotation(), 180.0);
    QCOMPARE(runningClocks(), 0);
}

// The content closes the tile while it is made
void tst_ExpansionTile::contentThatCloses()
{
    SteppedScene scene(page(tile("id: tile",
                                 "Item { implicitHeight: 50\n"
                                 "Component.onCompleted: tile.expanded = false }")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tile->setExpanded(true);
    QVERIFY(!tile->isExpanded());
    QCOMPARE(tile->bodyItem(), nullptr);
    draw(scene);
    scene.step(50);
    QCOMPARE(tile->height(), 74.0);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionTile::otherWidth()
{
    SteppedScene scene(page(tile("expanded: true")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tile->setWidth(200);
    draw(scene);
    QCOMPARE(tile->header()->width(), 200.0);
    QCOMPARE(tile->bodyItem()->width(), 200.0);
    QCOMPARE(made(tile)->width(), 200.0);
    QCOMPARE(made(tile)->childItems().constFirst()->width(), 200.0);
}

void tst_ExpansionTile::taps_data()
{
    QTest::addColumn<bool>("finger");
    QTest::newRow("finger") << true;
    QTest::newRow("mouse") << false;
}

// toggled() and then clicked(), as Qt's buttons tell it; a write of the app tells neither
void tst_ExpansionTile::taps()
{
    QFETCH(bool, finger);
    SteppedScene scene(page(tile()));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    const QPoint at(180, 30);
    for (int round = 1; round <= 2; ++round) {
        if (finger)
            tap(scene, m_touch, tile->header());
        else
            QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, at);
        QTest::qWait(5);
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(tile->isExpanded(), round == 1);
        QCOMPARE(count(scene, "toggles"), round);
        QCOMPARE(count(scene, "clicks"), round);
    }
    tile->setExpanded(true);
    QCOMPARE(count(scene, "toggles"), 2);
    QCOMPARE(count(scene, "clicks"), 2);
    // a row is tapped, not the tile
    draw(scene);
    scene.step(205);
    tap(scene, m_touch, made(tile));
    QCOMPARE(count(scene, "taps"), 1);
    QCOMPARE(count(scene, "clicks"), 2);
}

// expandable: false: the tap is told, and what is shown is the app's model
void tst_ExpansionTile::theAppsModel()
{
    SteppedScene scene(page("property bool open: false\n"
                            + tile("expandable: false; expanded: page.open")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tap(scene, m_touch, tile->header());
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(count(scene, "clicks"), 1);
    QCOMPARE(count(scene, "toggles"), 0);
    QVERIFY(!tile->isExpanded());
    QCOMPARE(runningClocks(), 0);
    for (const bool open : { true, false, true }) {
        scene.root()->setProperty("open", open);
        QCOMPARE(tile->isExpanded(), open);
        scene.step(0);
        scene.step(100);
        QVERIFY(shows(scene, 0.5));
        scene.step(105);
        QCOMPARE(tile->height(), open ? 74.0 + 168 : 74.0);
        tap(scene, m_touch, tile->header());
        QCOMPARE(tile->isExpanded(), open);
    }
    QCOMPARE(count(scene, "clicks"), 4);
}

// A tap writes expanded as a check box writes checked: a binding of the app stays and speaks
// again with its next change
void tst_ExpansionTile::boundExpanded()
{
    SteppedScene scene(page("property bool open: false\n" + tile("expanded: page.open")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tap(scene, m_touch, tile->header());
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(tile->isExpanded());
    scene.root()->setProperty("open", true);
    QVERIFY(tile->isExpanded());
    scene.root()->setProperty("open", false);
    QVERIFY(!tile->isExpanded());
}

void tst_ExpansionTile::keys()
{
    SteppedScene scene(page(tile()));
    QVERIFY(scene.isValid());
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    const auto restore = qScopeGuard([hints, before] { hints->setTabFocusBehavior(before); });
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);
    draw(scene);
    auto *tile = frame(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(tile->header()->hasActiveFocus());
    QVERIFY(tile->header()->property("visualFocus").toBool());
    bool open = false;
    for (const Qt::Key key : { Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter }) {
        QTest::keyClick(window, key);
        open = !open;
        QCOMPARE(tile->isExpanded(), open);
        // the focus goes on showing
        QVERIFY(tile->header()->property("visualFocus").toBool());
    }
    scene.step(0);
    scene.step(205);
    // from the header into the content, and back
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(tile->bodyItem()->isAncestorOf(window->activeFocusItem()));
    QTest::keyClick(window, Qt::Key_Backtab);
    QVERIFY(tile->header()->hasActiveFocus());
}

// What is clipped away of the content takes no press
void tst_ExpansionTile::clippedPressesGoBelow()
{
    SteppedScene scene(page("property int below: 0\n"
                            "MouseArea { anchors.fill: parent; onClicked: ++page.below }\n"
                            + tile()));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tile->setExpanded(true);
    scene.step(0);
    scene.step(60);
    const int y = int(tile->height()) + 20;
    QVERIFY(y < 74 + 168);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, { 180, y });
    QCOMPARE(count(scene, "below"), 1);
    QCOMPARE(count(scene, "taps"), 0);
}

void tst_ExpansionTile::removedByItsHandler()
{
    SteppedScene scene(page("Loader { id: loader; sourceComponent: "
                            + tile().replace("++page.toggles",
                                             "{ ++page.toggles; loader.active = false }")
                            + " }"));
    QVERIFY(scene.isValid());
    draw(scene);
    QPointer<ExpansionFrame> tile = frame(scene);
    tap(scene, m_touch, tile->header());
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(count(scene, "toggles"), 1);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!tile);
    scene.step(20);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionTile::notSeen_data()
{
    QTest::addColumn<QByteArray>("around");
    QTest::newRow("hidden") << QByteArray("parent: page; visible: false");
    QTest::newRow("without a window") << QByteArray("parent: null");
    QTest::newRow("below the window") << QByteArray("parent: page; y: 400");
    QTest::newRow("scrolled out") << QByteArray("parent: list; y: -300");
    QTest::newRow("clipped away") << QByteArray("parent: box; y: 20");
}

// Nobody sees the change: no clock, and the end is there
void tst_ExpansionTile::notSeen()
{
    QFETCH(QByteArray, around);
    // an item without a parent has the brightness of the system, not that of the page
    SteppedScene scene(page("Item { id: list; width: 360; height: 300; y: 50 }\n"
                            "Item { id: box; width: 360; height: 10; clip: true }\n"
                            "property Item kept: Item { width: 360; height: 300\n"
                            "Theme.brightness: Theme.Light; Theme.platform: Theme.IOS; "
                            + around + "\n" + tile() + " }"));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *kept = scene.root()->property("kept").value<QQuickItem *>();
    auto *tile = qobject_cast<ExpansionFrame *>(kept->childItems().constFirst());
    QVERIFY(tile);
    for (const bool open : { true, false, true }) {
        tile->setExpanded(open);
        QCOMPARE(runningClocks(), 0);
        QCOMPARE(tile->bodyItem() != nullptr, open);
        QCOMPARE(part(tile->header(), "trailingItem")->rotation(), open ? 180.0 : 0.0);
    }
    kept->setParentItem(scene.root());
    kept->setY(0);
    kept->setVisible(true);
    draw(scene);
    QCOMPARE(tile->height(), 74.0 + 168);
    QCOMPARE(runningClocks(), 0);
    // and one that is seen moves
    tile->setExpanded(false);
    QCOMPARE(runningClocks(), 1);
    scene.step(0);
}

void tst_ExpansionTile::hiddenOnTheWay()
{
    SteppedScene scene(page(tile("Theme.brightness: Theme.Light; Theme.platform: Theme.IOS")));
    QVERIFY(scene.isValid());
    auto *tile = frame(scene);
    draw(scene);
    for (const bool item : { true, false }) {
        tile->setExpanded(true);
        scene.step(0);
        scene.step(50);
        if (item)
            tile->setVisible(false);
        else
            tile->setParentItem(nullptr);
        QCOMPARE(tile->height(), 74.0 + 168);
        scene.step(10);
        QCOMPARE(runningClocks(), 0);
        tile->setExpanded(false);
        QCOMPARE(tile->height(), 74.0);
        tile->setVisible(true);
        tile->setParentItem(scene.root());
        draw(scene);
    }
}

void tst_ExpansionTile::removedOnTheWay()
{
    // as an app removes it
    SteppedScene scene(page("Loader { objectName: \"loader\"; sourceComponent: " + tile() + " }"));
    QVERIFY(scene.isValid());
    draw(scene);
    QPointer<ExpansionFrame> tile = frame(scene);
    tile->setExpanded(true);
    scene.step(0);
    scene.step(50);
    QCOMPARE(runningClocks(), 1);
    // the bindings of the content read nothing that has gone
    QTest::failOnWarning();
    scene.find(QStringLiteral("loader"))->setProperty("active", false);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!tile);
    QCOMPARE(count(scene, "gone"), 3);
    scene.step(10);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionTile::thereAndBackInOneStep()
{
    SteppedScene scene(page(tile()));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    tile->setExpanded(true);
    tile->setExpanded(false);
    QCOMPARE(tile->height(), 74.0);
    QCOMPARE(tile->bodyItem(), nullptr);
    scene.step(0);
    scene.step(10);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionTile::focusGoesToTheHeader_data()
{
    QTest::addColumn<QByteArray>("around");
    QTest::addColumn<bool>("atOnce");
    QTest::newRow("on the page") << QByteArray() << false;
    QTest::newRow("in a focus scope")
            << QByteArray("FocusScope { focus: true; width: 360; height: 400\n") << false;
    QTest::newRow("at once") << QByteArray() << true;
}

void tst_ExpansionTile::focusGoesToTheHeader()
{
    QFETCH(QByteArray, around);
    QFETCH(bool, atOnce);
    const QByteArray field = "Column { TextField { objectName: \"field\"; width: 200 } }";
    SteppedScene scene(page(around + tile("expanded: true", field)
                            + (around.isEmpty() ? "" : "}")));
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    draw(scene);
    auto *tile = frame(scene);
    auto *input = made(tile)->childItems().constFirst();
    input->forceActiveFocus();
    QVERIFY(input->hasActiveFocus());
    if (atOnce)
        tile->setY(1000);
    tile->setExpanded(false);
    if (!atOnce) {
        scene.step(0);
        scene.step(100);
        // while it is there it keeps it
        QVERIFY(input->hasActiveFocus());
        scene.step(105);
    }
    QVERIFY(tile->header()->hasActiveFocus());
    QCOMPARE(window->activeFocusItem(), tile->header());
}

void tst_ExpansionTile::focusElsewhereStays()
{
    SteppedScene scene(page(tile("expanded: true")
                            + "\nTextField { objectName: \"other\"; y: 300; width: 200 }"));
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    draw(scene);
    scene.find("other")->forceActiveFocus();
    frame(scene)->setExpanded(false);
    scene.step(0);
    scene.step(205);
    QVERIFY(scene.find("other")->hasActiveFocus());
}

static const QByteArray cardWithATile =
        "Column { width: 360; Card { objectName: \"card\"; width: parent.width; topInset: 4\n"
        "Column { width: parent.width\n"
        "ListTile { width: parent.width; title: \"First\" }\n"
        "RadioListTile { width: parent.width; title: \"One\"; checked: true }\n"
        "RadioListTile { width: parent.width; title: \"Two\" }\n"
        "ExpansionTile { objectName: \"tile\"; width: parent.width; title: \"Title\"\n"
        "content: Column { Repeater { model: 5; ListTile { dense: true; width: parent.width\n"
        "title: \"Track\"; Component.onCompleted: ++page.made } } } } } }\n"
        "Rectangle { objectName: \"after\"; width: 360; height: 10 } }";

// A tile in a card with rows before it: the lines reach over the surface, and the card, its
// shadow and what is below follow in every picture, without a step at the end
void tst_ExpansionTile::inACard()
{
    SteppedScene scene(page(cardWithATile, 700));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    const auto *card = scene.find("card");
    const auto *after = scene.find("after");
    const auto *surface = part(card, "background");
    const auto *shadow = surface->childItems().constFirst();
    const double closed = 8 + 3 * 56 + 58;
    QCOMPARE(card->height(), closed);
    tile->setExpanded(true);
    scene.step(0);
    double last = card->height();
    const double rows = 5 * 48;
    int time = 0;
    const auto together = [&] {
        scene.grab();
        return near(card->height(), closed + tile->height() - 58, 0.001)
                && near(surface->height(), card->height() - 8, 0.001)
                && near(shadow->height(), surface->height(), 0.001)
                && near(after->y(), card->height(), 0.001);
    };
    while (time < 200) {
        scene.step(8);
        time += 8;
        QVERIFY(together());
        // the curve's steepest end goes 1.73 of the way in the whole time, 8 ms of it 0.07
        QVERIFY(card->height() > last && card->height() - last < 0.08 * rows);
        last = card->height();
    }
    QCOMPARE(card->height(), closed + rows);
    QCOMPARE(runningClocks(), 0);
    const QImage image = scene.grab();
    const double top = tile->mapToScene({}).y();
    for (const double x : { 4.5, 180.0, 355.5 }) {
        QCOMPARE(SteppedScene::colorAt(image, x, top + 0.5), color(scene, "outline"));
    }
    QCOMPARE(SteppedScene::colorAt(image, 180, top + 1.5),
             part(card, "background")->property("color").value<QColor>());
    tile->setExpanded(false);
    scene.step(0);
    for (time = 0; time < 200; time += 8) {
        scene.step(8);
        QVERIFY(together());
        QVERIFY(card->height() < last && last - card->height() < 0.08 * rows);
        last = card->height();
    }
    QCOMPARE(card->height(), closed);
}

class Counter : public QObject
{
    Q_OBJECT

public:
    int count = 0;

public slots:
    void add() { ++count; }
};

// On the way no row is laid out anew, moved or made, and no text: only the tile, the card and
// what is below change. At rest there is no clock and nothing that waits for one.
void tst_ExpansionTile::costInACard()
{
    SteppedScene scene(page(cardWithATile, 700));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *tile = frame(scene);
    auto *card = scene.find("card");
    const auto objects = [card] { return card->findChildren<QObject *>().size(); };
    const auto atRest = objects();
    tile->setExpanded(true);
    draw(scene);
    scene.step(8);
    draw(scene);

    Counter lines;
    Counter moves;
    int texts = 0;
    const auto items = card->findChildren<QQuickItem *>();
    for (const QQuickItem *item : items) {
        if (item->inherits("QQuickText") && item->window()) {
            ++texts;
            QVERIFY(connect(item, SIGNAL(lineLaidOut(QQuickTextLine*)), &lines, SLOT(add())));
        }
    }
    QVERIFY(texts > 8);
    const auto rows = made(tile)->childItems();
    for (const QQuickItem *row : rows) {
        for (const char *signal :
             { SIGNAL(yChanged()), SIGNAL(heightChanged()), SIGNAL(widthChanged()) })
            QVERIFY(connect(row, signal, &moves, SLOT(add())));
    }
    Counter heights;
    QVERIFY(connect(card, SIGNAL(heightChanged()), &heights, SLOT(add())));
    const auto before = objects();
    for (int i = 1; i <= 20; ++i) {
        scene.step(9);
        scene.grab();
        QCOMPARE(heights.count, i);
    }
    QCOMPARE(lines.count, 0);
    QCOMPARE(moves.count, 0);
    QCOMPARE(objects(), before);
    QCOMPARE(count(scene, "made"), 5);
    scene.step(20);
    QCOMPARE(runningClocks(), 0);
    tile->setExpanded(false);
    scene.step(0);
    scene.step(205);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(objects(), atRest);
    // the counter counts
    card->setWidth(200);
    draw(scene);
    QVERIFY(lines.count > 0);
}

// 30 tiles, each with the state of its row
static QByteArray list(const QByteArray &more = {})
{
    return page("property var open: ({})\n"
                "function setOpen(index, on) { const all = Object.assign({}, page.open)\n"
                "all[index] = on; page.open = all }\n"
                "ListView { objectName: \"view\"; anchors.fill: parent; clip: true; model: 30\n"
                "cacheBuffer: 0; currentIndex: -1; "
                + more
                + "\ndelegate: ExpansionTile { required property int index; width: 360\n"
                  "objectName: \"tile\" + index; title: \"Group\"; expandable: false\n"
                  "expanded: page.open[index] ?? false\n"
                  "onClicked: page.setOpen(index, !expanded)\n"
                  "content: " + rows(4) + " } }");
}

static ExpansionFrame *tileAt(const SteppedScene &scene, int index)
{
    const auto *view = scene.find("view");
    const auto items = part(view, "contentItem")->childItems();
    for (QQuickItem *item : items) {
        if (item->isVisible() && item->property("index").isValid()
            && item->property("index").toInt() == index)
            return qobject_cast<ExpansionFrame *>(item);
    }
    return nullptr;
}

static void setOpen(const SteppedScene &scene, int index, bool on)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "setOpen", QVariant(index), QVariant(on)));
}

void tst_ExpansionTile::listDoesNotJump_data()
{
    QTest::addColumn<int>("contentY");
    QTest::addColumn<int>("index");
    QTest::newRow("at the beginning") << 0 << 2;
    QTest::newRow("in the middle") << 500 << 10;
    // 8 begins at 464
    QTest::newRow("the first one, half seen") << 490 << 8;
}

// The tile grows downwards: where the view stands and what is above stays, what is below moves
// with it
void tst_ExpansionTile::listDoesNotJump()
{
    QFETCH(int, contentY);
    QFETCH(int, index);
    SteppedScene scene(list());
    QVERIFY(scene.isValid());
    draw(scene);
    auto *view = scene.find("view");
    view->setProperty("contentY", contentY);
    draw(scene);
    auto *tile = tileAt(scene, index);
    QVERIFY(tile);
    const double top = tile->mapToScene({}).y();
    for (const bool open : { true, false }) {
        setOpen(scene, index, open);
        scene.step(0);
        for (int time = 0; time < 210; time += 10) {
            scene.step(10);
            scene.grab();
            QVERIFY(near(tile->mapToScene({}).y(), top, 0.01));
            QCOMPARE(view->property("contentY").toReal(), qreal(contentY));
            if (const auto *next = tileAt(scene, index + 1))
                QVERIFY(near(next->mapToScene({}).y(), top + tile->height(), 0.01));
        }
        QCOMPARE(tile->height(), open ? 58.0 + 4 * 56 : 58.0);
    }
}

// A row that was scrolled out is another item when it comes back, and is open in its first
// picture
void tst_ExpansionTile::rowMadeAnew()
{
    SteppedScene scene(list());
    QVERIFY(scene.isValid());
    draw(scene);
    auto *view = scene.find("view");
    setOpen(scene, 1, true);
    scene.step(0);
    scene.step(205);
    QCOMPARE(count(scene, "made"), 4);
    view->setProperty("contentY", 1200);
    draw(scene);
    QVERIFY(!tileAt(scene, 1));
    view->setProperty("contentY", 0);
    draw(scene);
    QVERIFY(tileAt(scene, 1));
    QCOMPARE(tileAt(scene, 1)->height(), 58.0 + 4 * 56);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(count(scene, "made"), 8);
}

// The item of an open row becomes that of a closed one and the other way round: no picture has
// it on the way
void tst_ExpansionTile::reusedRow()
{
    SteppedScene scene(list("reuseItems: true"));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *view = scene.find("view");
    setOpen(scene, 1, true);
    setOpen(scene, 12, true);
    scene.step(0);
    scene.step(205);
    int open = 0;
    for (const int step : { 60, -60 }) {
        for (int i = 0; i < 20; ++i) {
            view->setProperty("contentY", view->property("contentY").toReal() + step);
            scene.grab();
            for (int index = 0; index < 30; ++index) {
                const auto *tile = tileAt(scene, index);
                if (!tile)
                    continue;
                QCOMPARE(tile->isExpanded(), index == 1 || index == 12);
                QCOMPARE(tile->height(), tile->isExpanded() ? 58.0 + 4 * 56 : 58.0);
                open += tile->isExpanded();
            }
            scene.step(16);
            QCOMPARE(runningClocks(), 0);
        }
    }
    QVERIFY(open > 10);
}

// The item of a removed row stands where it was seen when another row gets it
void tst_ExpansionTile::reusedRowAfterARemoval()
{
    SteppedScene scene(page("property int reuses: 0\n"
                            "function fill() {\n"
                            "for (let i = 0; i < 30; ++i) groups.append({ open: i === 1 }) }\n"
                            "function drop() { groups.remove(1) }\n"
                            "ListModel { id: groups }\n"
                            "ListView { objectName: \"view\"; anchors.fill: parent; clip: true\n"
                            "model: groups; cacheBuffer: 0; currentIndex: -1; reuseItems: true\n"
                            "delegate: ExpansionTile { required property int index\n"
                            "required property bool open; width: 360; title: \"Group\"\n"
                            "expandable: false; expanded: open; content: " + rows(4) + "\n"
                            "ListView.onReused: ++page.reuses } }"));
    QVERIFY(scene.isValid());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "fill"));
    draw(scene);
    QCOMPARE(tileAt(scene, 1)->height(), 58.0 + 4 * 56);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "drop"));
    scene.grab();
    QVERIFY(count(scene, "reuses") > 0);
    for (const int step : { 0, 30 }) {
        int seen = 0;
        for (int index = 0; index < 29; ++index) {
            if (const auto *tile = tileAt(scene, index)) {
                QCOMPARE(tile->height(), 58.0);
                ++seen;
            }
        }
        QVERIFY(seen >= 6);
        scene.step(0);
        scene.step(step);
        scene.grab();
    }
    QCOMPARE(runningClocks(), 0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ExpansionTile>(argc, argv);
}

#include "tst_expansiontile.moc"
