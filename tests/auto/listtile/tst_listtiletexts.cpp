// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtCore/QAbstractAnimation>
#include <QtCore/QPointer>

#include <cmath>

// The colors of a tile's title and subtitle while they go over to new ones, at moments, on the
// test's own clock (ink/steppedscene.h): an AnimatedDefaultTextStyle of 200 ms, linear
// (list_tile.dart:933-937, 949-953; constants.dart:39). The settled colors are in
// tst_listtile.qml.
class tst_ListTileTexts : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void selected_data() { addTiles(); }
    void selected();
    void enabled_data() { addTiles(); }
    void enabled();
    void turnsOnTheWay();
    void thereAndBackInOneStep();
    void enabledAndSelectedInOneStep();
    void fromRowToRow();
    void otherTexts_data();
    void otherTexts();
    void reusedRow_data();
    void reusedRow();
    void reusedOnTheWay();
    void firstPicture();
    void otherColors_data();
    void otherColors();
    void otherColorInTheSameStep();
    void notSeen_data();
    void notSeen();
    void hiddenBeforeThePicture();
    void hiddenOnTheWay();
    void hiddenWindow();
    void windowHiddenBeforeThePicture();
    void goesOnTheWay();
    void cost();

private:
    static void addTiles();
};

// Color.lerp (flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:424-456), written out
static QColor lerp(const QColor &a, const QColor &b, double t)
{
    const auto channel = [t](double from, double to) { return float(from * (1.0 - t) + to * t); };
    return QColor::fromRgbF(channel(a.redF(), b.redF()), channel(a.greenF(), b.greenF()),
                            channel(a.blueF(), b.blueF()), channel(a.alphaF(), b.alphaF()));
}

static bool same(const QColor &a, const QColor &b)
{
    const auto near = [](double x, double y) { return std::abs(x - y) < 0.0001; };
    return near(a.redF(), b.redF()) && near(a.greenF(), b.greenF()) && near(a.blueF(), b.blueF())
            && near(a.alphaF(), b.alphaF());
}

// A QQuickText keeps a color in 8 bits a channel
static bool drawnAs(const QQuickItem *tile, const char *part, const QColor &expected)
{
    const auto *text = tile->property(part).value<QQuickItem *>();
    if (!text)
        return true;
    const QColor color = text->property("color").value<QColor>();
    const auto near = [](int x, int y) { return std::abs(x - y) <= 1; };
    if (near(color.red(), expected.red()) && near(color.green(), expected.green())
        && near(color.blue(), expected.blue()) && near(color.alpha(), expected.alpha()))
        return true;
    qWarning().noquote() << part << "is" << color.name(QColor::HexArgb) << "and not"
                         << expected.name(QColor::HexArgb);
    return false;
}

static const char *titlePart(const QQuickItem *tile)
{
    return tile->inherits("QQuickItemDelegate") && tile->property("labelItem").isValid()
            ? "labelItem"
            : "titleItem";
}

// What the two texts show, against the first color for the title, the second for the subtitle
static bool shows(const QQuickItem *tile, const QColor &title, const QColor &subtitle)
{
    const auto *content = tile->property("contentItem").value<QQuickItem *>();
    if (!same(content->property("titleColor").value<QColor>(), title)
        || !same(content->property("subtitleColor").value<QColor>(), subtitle)) {
        qWarning() << "shown" << content->property("titleColor").value<QColor>()
                   << content->property("subtitleColor").value<QColor>() << "and not" << title
                   << subtitle;
        return false;
    }
    return drawnAs(tile, titlePart(tile), title) && drawnAs(tile, "subtitleItem", subtitle);
}

static int runningClocks()
{
    int count = 0;
    const auto animations = qApp->findChildren<QAbstractAnimation *>();
    for (const QAbstractAnimation *animation : animations)
        count += animation->state() == QAbstractAnimation::Running;
    return count;
}

// The colors a scene says its theme has, beside what it shows
static QByteArray page(const QByteArray &content)
{
    return "import QtQuick.Controls\n"
           "Rectangle { id: page; width: 360; height: 240; color: \"white\"\n"
           "property bool dark: false\n"
           "Theme.brightness: page.dark ? Theme.Dark : Theme.Light\n"
           "readonly property color onSurface: page.Theme.colorScheme.onSurface\n"
           "readonly property color onSurfaceVariant: page.Theme.colorScheme.onSurfaceVariant\n"
           "readonly property color primary: page.Theme.colorScheme.primary\n"
           "readonly property color secondary: page.Theme.colorScheme.secondary\n"
           "readonly property color disabled: page.dark ? \"#62ffffff\" : \"#61000000\"\n"
            + content + " }";
}

static const QByteArray listTile =
        "ListTile { objectName: \"tile\"; width: 360; title: \"Title\"; subtitle: \"More\" }";

static QColor color(const SteppedScene &scene, const char *name)
{
    return scene.root()->property(name).value<QColor>();
}

// A change is shown, and its fade is over
static void settle(SteppedScene &scene)
{
    scene.grab();
    scene.step(0);
    scene.step(201);
}

// The next frame is drawn, and what begins with it is on the clock
static void draw(SteppedScene &scene)
{
    scene.grab();
    scene.step(0);
}

// A clock whose last client went with the scene before stops with its next tick
void tst_ListTileTexts::init()
{
    QCoreApplication::processEvents();
    if (runningClocks() > 0)
        steppedAnimationDriver()->advanceBy(1);
    QCOMPARE(runningClocks(), 0);
}

void tst_ListTileTexts::addTiles()
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<QByteArray>("texts");
    QTest::addColumn<QByteArray>("selectedName");
    QTest::addColumn<QByteArray>("selectedRole");
    const QByteArray both = "title: \"Title\"; subtitle: \"More\"";
    QTest::newRow("ListTile") << QByteArray("ListTile") << both << QByteArray("selected")
                              << QByteArray("primary");
    QTest::newRow("ItemDelegate") << QByteArray("ItemDelegate") << QByteArray("text: \"Title\"")
                                  << QByteArray("highlighted") << QByteArray("primary");
    for (const QByteArray &type : { "SwitchListTile", "CheckboxListTile", "RadioListTile" })
        QTest::newRow(type) << type << both << QByteArray("selected") << QByteArray("secondary");
}

void tst_ListTileTexts::selected()
{
    QFETCH(QByteArray, type);
    QFETCH(QByteArray, texts);
    QFETCH(QByteArray, selectedName);
    QFETCH(QByteArray, selectedRole);
    SteppedScene scene(page(type + " { objectName: \"tile\"; width: 360; " + texts + " }"));
    QVERIFY(scene.isValid());
    auto *tile = scene.find("tile");
    draw(scene);
    const QColor title = color(scene, "onSurface");
    const QColor subtitle = color(scene, "onSurfaceVariant");
    const QColor chosen = color(scene, selectedRole);
    QVERIFY(shows(tile, title, subtitle));
    for (const bool on : { true, false }) {
        tile->setProperty(selectedName, on);
        // the first picture has the colors there were
        draw(scene);
        QVERIFY(shows(tile, on ? title : chosen, on ? subtitle : chosen));
        int time = 0;
        for (const int step : { 30, 50, 70, 45 }) {
            time += step;
            scene.step(step);
            const double t = on ? time / 200.0 : 1.0 - time / 200.0;
            QVERIFY(shows(tile, lerp(title, chosen, t), lerp(subtitle, chosen, t)));
        }
        scene.step(20);
        QVERIFY(shows(tile, on ? chosen : title, on ? chosen : subtitle));
    }
}

void tst_ListTileTexts::enabled()
{
    QFETCH(QByteArray, type);
    QFETCH(QByteArray, texts);
    SteppedScene scene(page("Item { objectName: \"parent\"; width: 360; height: 80\n" + type
                            + " { objectName: \"tile\"; width: 360; " + texts + " } }"));
    QVERIFY(scene.isValid());
    auto *tile = scene.find("tile");
    draw(scene);
    const QColor title = color(scene, "onSurface");
    const QColor subtitle = color(scene, "onSurfaceVariant");
    const QColor disabled = color(scene, "disabled");
    // the effective enabled: the tile's own, and that of an item around it
    for (QQuickItem *item : { tile, scene.find("parent") }) {
        item->setEnabled(false);
        draw(scene);
        QVERIFY(shows(tile, title, subtitle));
        scene.step(90);
        // black at 38 % for a disabled text: each component by itself, not premultiplied
        QVERIFY(shows(tile, lerp(title, disabled, 0.45), lerp(subtitle, disabled, 0.45)));
        scene.step(115);
        QVERIFY(shows(tile, disabled, disabled));
        item->setEnabled(true);
        draw(scene);
        scene.step(50);
        QVERIFY(shows(tile, lerp(disabled, title, 0.25), lerp(disabled, subtitle, 0.25)));
        scene.step(155);
        QVERIFY(shows(tile, title, subtitle));
    }
}

// From what is shown, and again in the whole time (flutter:
// widgets/implicit_animations.dart:387-411)
void tst_ListTileTexts::turnsOnTheWay()
{
    SteppedScene scene(page(listTile));
    auto *tile = scene.find("tile");
    draw(scene);
    const QColor title = color(scene, "onSurface");
    const QColor subtitle = color(scene, "onSurfaceVariant");
    const QColor primary = color(scene, "primary");
    tile->setProperty("selected", true);
    draw(scene);
    scene.step(120);
    tile->setProperty("selected", false);
    draw(scene);
    const QColor titleThen = lerp(title, primary, 0.6);
    const QColor subtitleThen = lerp(subtitle, primary, 0.6);
    QVERIFY(shows(tile, titleThen, subtitleThen));
    scene.step(100);
    QVERIFY(shows(tile, lerp(titleThen, title, 0.5), lerp(subtitleThen, subtitle, 0.5)));
    scene.step(90);
    QVERIFY(shows(tile, lerp(titleThen, title, 0.95), lerp(subtitleThen, subtitle, 0.95)));
    scene.step(15);
    QVERIFY(shows(tile, title, subtitle));
}

// The source compares what is built, once a frame
void tst_ListTileTexts::thereAndBackInOneStep()
{
    SteppedScene scene(page(listTile));
    auto *tile = scene.find("tile");
    draw(scene);
    const QColor title = color(scene, "onSurface");
    const QColor subtitle = color(scene, "onSurfaceVariant");
    const QColor primary = color(scene, "primary");
    tile->setProperty("selected", true);
    tile->setProperty("selected", false);
    draw(scene);
    QCOMPARE(runningClocks(), 0);
    tile->setProperty("selected", true);
    draw(scene);
    scene.step(80);
    tile->setProperty("selected", false);
    tile->setProperty("selected", true);
    draw(scene);
    scene.step(80);
    QVERIFY(shows(tile, lerp(title, primary, 0.8), lerp(subtitle, primary, 0.8)));
}

void tst_ListTileTexts::enabledAndSelectedInOneStep()
{
    SteppedScene scene(page(listTile));
    auto *tile = scene.find("tile");
    tile->setEnabled(false);
    settle(scene);
    const QColor disabled = color(scene, "disabled");
    const QColor primary = color(scene, "primary");
    QVERIFY(shows(tile, disabled, disabled));
    tile->setEnabled(true);
    tile->setProperty("selected", true);
    draw(scene);
    QVERIFY(shows(tile, disabled, disabled));
    scene.step(100);
    QVERIFY(shows(tile, lerp(disabled, primary, 0.5), lerp(disabled, primary, 0.5)));
    scene.step(105);
    QVERIFY(shows(tile, primary, primary));
}

// A view without a current item, which would stay out of the pool
static QByteArray list(const QByteArray &view, const QByteArray &delegate,
                       const QByteArray &more = {})
{
    return page("property int chosen: 3; property int reuses: 0\n"
                + view + " { objectName: \"view\"; anchors.fill: parent; reuseItems: true\n"
                         "cacheBuffer: 0; model: 60; currentIndex: -1; "
                + more + "\ndelegate: " + delegate + " }");
}

static QByteArray row(const QByteArray &title, const QByteArray &more = {})
{
    return "ListTile { required property int index; width: 360; title: " + title
            + "; subtitle: \"More\"; selected: index === page.chosen; " + more + " }";
}

static QList<QQuickItem *> tiles(const SteppedScene &scene)
{
    QList<QQuickItem *> found;
    const auto add = [&found](const auto &self, QQuickItem *item) -> void {
        if (item->property("leadingItem").isValid() && item->property("selected").isValid())
            found << item;
        const auto children = item->childItems();
        for (QQuickItem *child : children)
            self(self, child);
    };
    add(add, scene.root());
    return found;
}

static QQuickItem *tileAt(const SteppedScene &scene, int index)
{
    const auto all = tiles(scene);
    for (QQuickItem *tile : all) {
        if (tile->property("index").toInt() == index)
            return tile;
    }
    return nullptr;
}

void tst_ListTileTexts::fromRowToRow()
{
    SteppedScene scene(list("ListView", row("\"Row \" + index")));
    QVERIFY(scene.isValid());
    scene.root()->setProperty("chosen", 1);
    settle(scene);
    const QColor title = color(scene, "onSurface");
    const QColor subtitle = color(scene, "onSurfaceVariant");
    const QColor primary = color(scene, "primary");
    auto *from = tileAt(scene, 1);
    auto *to = tileAt(scene, 2);
    QVERIFY(shows(from, primary, primary));
    scene.root()->setProperty("chosen", 2);
    draw(scene);
    scene.step(60);
    QVERIFY(shows(from, lerp(primary, title, 0.3), lerp(primary, subtitle, 0.3)));
    QVERIFY(shows(to, lerp(title, primary, 0.3), lerp(subtitle, primary, 0.3)));
    QCOMPARE(runningClocks(), 1);
}

void tst_ListTileTexts::otherTexts_data()
{
    QTest::addColumn<QByteArray>("name");
    QTest::addColumn<bool>("textFirst");
    for (const QByteArray &name : { "title", "subtitle" }) {
        QTest::addRow("%s, then selected", name.constData()) << name << true;
        QTest::addRow("selected, then %s", name.constData()) << name << false;
    }
}

// A row that gets other content shows its colors at once, whichever change comes first
void tst_ListTileTexts::otherTexts()
{
    QFETCH(QByteArray, name);
    QFETCH(bool, textFirst);
    SteppedScene scene(page(listTile));
    auto *tile = scene.find("tile");
    draw(scene);
    const QColor primary = color(scene, "primary");
    for (const bool on : { true, false }) {
        if (textFirst)
            tile->setProperty(name, on ? "Other" : "Another");
        tile->setProperty("selected", on);
        if (!textFirst)
            tile->setProperty(name, on ? "Other" : "Another");
        draw(scene);
        QVERIFY(shows(tile, on ? primary : color(scene, "onSurface"),
                      on ? primary : color(scene, "onSurfaceVariant")));
        QCOMPARE(runningClocks(), 0);
    }
    // in the middle of a fade too
    tile->setProperty("selected", true);
    draw(scene);
    scene.step(60);
    tile->setProperty(name, "Last");
    draw(scene);
    QVERIFY(shows(tile, primary, primary));
    // and the next change is one of the state again
    tile->setProperty("selected", false);
    draw(scene);
    scene.step(100);
    QVERIFY(shows(tile, lerp(primary, color(scene, "onSurface"), 0.5),
                  lerp(primary, color(scene, "onSurfaceVariant"), 0.5)));
}

void tst_ListTileTexts::reusedRow_data()
{
    QTest::addColumn<QByteArray>("source");
    const QByteArray count = "ListView.onReused: ++page.reuses";
    const QByteArray inside = "required property int index; width: 360; height: 72";
    const auto child = [](const QByteArray &title) {
        return "ListTile { width: 360; property int index: parent.index; title: " + title
                + "; subtitle: \"More\"; selected: index === page.chosen }";
    };
    for (const bool equal : { false, true }) {
        const QByteArray title = equal ? "\"Row\"" : "\"Row \" + index";
        const char *titles = equal ? "equal titles" : "different titles";
        QTest::addRow("a tile, %s", titles) << list("ListView", row(title, count));
        QTest::addRow("a tile in an Item, %s", titles)
                << list("ListView", "Item { " + inside + "; " + count + "\n" + child(title) + " }");
        QTest::addRow("a tile in a Column, %s", titles)
                << list("ListView",
                        "Column { " + inside + "; " + count + "\n" + child(title)
                                + "\nDivider { width: 360 } }");
        QTest::addRow("a GridView, %s", titles)
                << list("GridView", row(title, "GridView.onReused: ++page.reuses"),
                        "cellWidth: 360; cellHeight: 72");
    }
}

// A selected row is scrolled out, and its item comes back as one that is not selected, or the
// other way round: no picture has a color on the way
void tst_ListTileTexts::reusedRow()
{
    QFETCH(QByteArray, source);
    SteppedScene scene(source);
    QVERIFY(scene.isValid());
    auto *view = scene.find("view");
    draw(scene);
    const QColor title = color(scene, "onSurface");
    const QColor subtitle = color(scene, "onSurfaceVariant");
    const QColor primary = color(scene, "primary");
    QVERIFY(tiles(scene).size() >= 4);
    int selectedSeen = 0;
    const auto settled = [&] {
        const auto all = tiles(scene);
        for (const QQuickItem *tile : all) {
            const bool chosen = tile->property("selected").toBool();
            selectedSeen += chosen;
            if (!shows(tile, chosen ? primary : title, chosen ? primary : subtitle))
                return false;
        }
        return true;
    };
    for (const int step : { 60, -60 }) {
        for (int i = 0; i < 20; ++i) {
            view->setProperty("contentY", view->property("contentY").toReal() + step);
            scene.grab();
            QVERIFY(settled());
            scene.step(16);
            QVERIFY(settled());
        }
    }
    QVERIFY(selectedSeen > 0);
    QVERIFY(scene.root()->property("reuses").toInt() > 5);
}

// The same titles and the same state, so that only the view tells that it is another row
void tst_ListTileTexts::reusedOnTheWay()
{
    SteppedScene scene(list("ListView",
                            "Item { required property int index; width: 360; height: 72\n"
                            "ListView.onReused: ++page.reuses\n"
                            "ListTile { width: 360; title: \"Row\"; subtitle: \"More\"\n"
                            "property int index: parent.index\n"
                            "selected: page.chosen < 0 } }"));
    QVERIFY(scene.isValid());
    auto *view = scene.find("view");
    draw(scene);
    const QColor primary = color(scene, "primary");
    const auto before = tiles(scene);
    scene.root()->setProperty("chosen", -1);
    draw(scene);
    scene.step(60);
    for (int i = 0; i < 10; ++i) {
        view->setProperty("contentY", view->property("contentY").toReal() + 100);
        draw(scene);
    }
    QVERIFY(scene.root()->property("reuses").toInt() >= before.size());
    for (const QQuickItem *tile : before)
        QVERIFY(shows(tile, primary, primary));
    scene.step(1);
    QCOMPARE(runningClocks(), 0);
}

// The state that a tile gets after it was made, and before it is drawn, as a ListView tells
// isCurrentItem to a new row
void tst_ListTileTexts::firstPicture()
{
    SteppedScene scene(page("ListView { objectName: \"view\"; anchors.fill: parent; model: 60\n"
                            "currentIndex: 1; delegate: ListTile { required property int index\n"
                            "width: 360; title: \"Row\"; selected: ListView.isCurrentItem } }"));
    QVERIFY(scene.isValid());
    const QColor primary = color(scene, "primary");
    const auto settled = [&scene, primary](int index) {
        const auto all = tiles(scene);
        for (const QQuickItem *tile : all) {
            const bool chosen = tile->property("index").toInt() == index;
            if (!shows(tile, chosen ? primary : color(scene, "onSurface"),
                       chosen ? primary : color(scene, "onSurfaceVariant")))
                return false;
        }
        return runningClocks() == 0;
    };
    draw(scene);
    QVERIFY(settled(1));

    // a tile that is made while the window draws
    QQmlComponent component(qmlEngine(scene.root()));
    component.setData("import Material3\nListTile { title: \"Title\"; width: 360 }", QUrl());
    std::unique_ptr<QObject> made(component.create());
    auto *tile = qobject_cast<QQuickItem *>(made.get());
    QVERIFY(tile);
    tile->setParentItem(scene.root());
    tile->setProperty("selected", true);
    draw(scene);
    QVERIFY(shows(tile, primary, primary));
    QCOMPARE(runningClocks(), 0);
}

void tst_ListTileTexts::otherColors_data()
{
    QTest::addColumn<bool>("onTheWay");
    QTest::newRow("at rest") << false;
    QTest::newRow("on the way") << true;
}

// At once, and what fades ends with it. Different from the source, which fades every color.
void tst_ListTileTexts::otherColors()
{
    QFETCH(bool, onTheWay);
    SteppedScene scene(page(listTile));
    auto *tile = scene.find("tile");
    draw(scene);
    const auto begin = [&](bool selected) {
        if (!onTheWay)
            return;
        tile->setProperty("selected", selected);
        draw(scene);
        scene.step(70);
        QCOMPARE(runningClocks(), 1);
    };
    const auto settled = [&](const QColor &title, const QColor &subtitle) {
        if (!shows(tile, title, subtitle))
            return false;
        draw(scene);
        scene.step(20);
        return shows(tile, title, subtitle) && runningClocks() == 0;
    };
    begin(true);
    begin(false);
    tile->setProperty("textColor", QColor("#123456"));
    QVERIFY(settled("#123456", "#123456"));
    tile->setProperty("textColor", QColor());
    QVERIFY(settled(color(scene, "onSurface"), color(scene, "onSurfaceVariant")));
    begin(true);
    begin(false);
    const QColor light = color(scene, "onSurface");
    scene.root()->setProperty("dark", true);
    QVERIFY(color(scene, "onSurface") != light);
    QVERIFY(settled(color(scene, "onSurface"), color(scene, "onSurfaceVariant")));
}

// What an app binds to the state as well is the color that the fade ends with
void tst_ListTileTexts::otherColorInTheSameStep()
{
    SteppedScene scene(page(listTile));
    auto *tile = scene.find("tile");
    draw(scene);
    const QColor title = color(scene, "onSurface");
    tile->setProperty("selected", true);
    tile->setProperty("selectedColor", QColor("#ff0000"));
    draw(scene);
    scene.step(100);
    QVERIFY(shows(tile, lerp(title, "#ff0000", 0.5),
                  lerp(color(scene, "onSurfaceVariant"), "#ff0000", 0.5)));
}

void tst_ListTileTexts::notSeen_data()
{
    QTest::addColumn<QByteArray>("around");
    QTest::newRow("hidden") << QByteArray("parent: page; visible: false");
    QTest::newRow("without a window") << QByteArray("parent: null");
}

void tst_ListTileTexts::notSeen()
{
    QFETCH(QByteArray, around);
    // an item without a parent has the brightness of the system, not that of the page
    SteppedScene scene(page("property Item kept: Item { Theme.brightness: Theme.Light; " + around
                            + "\n" + listTile + " }"));
    QVERIFY(scene.isValid());
    auto *kept = scene.root()->property("kept").value<QQuickItem *>();
    auto *tile = kept->childItems().constFirst();
    draw(scene);
    const QColor primary = color(scene, "primary");
    tile->setProperty("selected", true);
    QVERIFY(shows(tile, primary, primary));
    QCOMPARE(runningClocks(), 0);
    kept->setParentItem(scene.root());
    kept->setVisible(true);
    draw(scene);
    QVERIFY(shows(tile, primary, primary));
    QCOMPARE(runningClocks(), 0);
}

void tst_ListTileTexts::hiddenBeforeThePicture()
{
    SteppedScene scene(page(listTile));
    auto *tile = scene.find("tile");
    draw(scene);
    const QColor primary = color(scene, "primary");
    tile->setProperty("selected", true);
    tile->setVisible(false);
    draw(scene);
    QCOMPARE(runningClocks(), 0);
    tile->setVisible(true);
    draw(scene);
    QVERIFY(shows(tile, primary, primary));
    QCOMPARE(runningClocks(), 0);
}

void tst_ListTileTexts::hiddenOnTheWay()
{
    // its own brightness: without a parent it has that of the system, not that of the page
    SteppedScene scene(page("ListTile { objectName: \"tile\"; width: 360; title: \"Title\"\n"
                            "subtitle: \"More\"; Theme.brightness: Theme.Light }"));
    auto *tile = scene.find("tile");
    draw(scene);
    const QColor primary = color(scene, "primary");
    for (const bool item : { true, false }) {
        tile->setProperty("selected", true);
        draw(scene);
        scene.step(50);
        if (item)
            tile->setVisible(false);
        else
            tile->setParentItem(nullptr);
        QVERIFY(shows(tile, primary, primary));
        scene.step(10);
        QCOMPARE(runningClocks(), 0);
        tile->setVisible(true);
        tile->setParentItem(scene.root());
        tile->setProperty("title", item ? "Two" : "Three");
        tile->setProperty("selected", false);
        draw(scene);
    }
}

// A window that draws nothing now: the colors are right when it draws again
void tst_ListTileTexts::hiddenWindow()
{
    SteppedScene scene(page(listTile));
    auto *tile = scene.find("tile");
    draw(scene);
    const QColor primary = color(scene, "primary");
    QQuickWindow *window = scene.root()->window();
    window->hide();
    QTRY_VERIFY(!window->isExposed());
    tile->setProperty("selected", true);
    QVERIFY(shows(tile, primary, primary));
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    draw(scene);
    QVERIFY(shows(tile, primary, primary));
    QCOMPARE(runningClocks(), 0);
}

// A window that is hidden between the change and its picture: the fade comes with the first
// one that is drawn, and ends where it should
void tst_ListTileTexts::windowHiddenBeforeThePicture()
{
    SteppedScene scene(page(listTile));
    auto *tile = scene.find("tile");
    draw(scene);
    const QColor primary = color(scene, "primary");
    QQuickWindow *window = scene.root()->window();
    tile->setProperty("selected", true);
    window->hide();
    QTRY_VERIFY(!window->isExposed());
    scene.step(300);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    draw(scene);
    scene.step(205);
    QVERIFY(shows(tile, primary, primary));
    QCOMPARE(runningClocks(), 0);
}

void tst_ListTileTexts::goesOnTheWay()
{
    SteppedScene scene(page(listTile));
    QPointer<QQuickItem> tile = scene.find("tile");
    draw(scene);
    tile->setProperty("selected", true);
    draw(scene);
    scene.step(50);
    QCOMPARE(runningClocks(), 1);
    delete tile.data();
    scene.step(10);
    QCOMPARE(runningClocks(), 0);

    // in a handler of one of its steps
    QQmlComponent component(qmlEngine(scene.root()));
    component.setData("import QtQuick\nimport Material3\nListTile { id: tile; title: \"Title\"\n"
                      "property int times: 0\nConnections { target: tile.contentItem\n"
                      "function onTitleColorChanged() {\n"
                      "if (tile.selected && ++tile.times === 1) tile.title = \"Other\" } } }",
                      QUrl());
    std::unique_ptr<QObject> made(component.create());
    auto *other = qobject_cast<QQuickItem *>(made.get());
    QVERIFY(other);
    other->setParentItem(scene.root());
    draw(scene);
    other->setProperty("selected", true);
    draw(scene);
    scene.step(50);
    // the other title ends it there
    QVERIFY(shows(other, color(scene, "primary"), color(scene, "primary")));
    QCOMPARE(other->property("times").toInt(), 2);
    scene.step(10);
    QCOMPARE(runningClocks(), 0);
}

class Counter : public QObject
{
    Q_OBJECT

public:
    int count = 0;

public slots:
    void add() { ++count; }
};

// A tile at rest has nothing for a fade, and a fade moves nothing but the two colors
void tst_ListTileTexts::cost()
{
    SteppedScene scene(page(listTile));
    auto *tile = scene.find("tile");
    auto *content = tile->property("contentItem").value<QQuickItem *>();
    draw(scene);
    const auto objects = [tile] { return tile->findChildren<QObject *>().size(); };
    const auto before = objects();
    QCOMPARE(runningClocks(), 0);

    Counter lines;
    auto *title = tile->property("titleItem").value<QQuickItem *>();
    auto *subtitle = tile->property("subtitleItem").value<QQuickItem *>();
    for (const QQuickItem *text : { title, subtitle })
        QVERIFY(connect(text, SIGNAL(lineLaidOut(QQuickTextLine*)), &lines, SLOT(add())));
    // the counter counts
    tile->setWidth(300);
    draw(scene);
    QVERIFY(lines.count > 0);
    lines.count = 0;
    Counter colors;
    QVERIFY(connect(content, SIGNAL(titleColorChanged()), &colors, SLOT(add())));

    tile->setProperty("selected", true);
    draw(scene);
    QCOMPARE(runningClocks(), 1);
    for (int i = 1; i <= 10; ++i) {
        scene.step(19);
        QCOMPARE(colors.count, i);
        scene.grab();
    }
    scene.step(15);
    QCOMPARE(colors.count, 11);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(lines.count, 0);
    QCOMPARE(objects(), before);
    scene.step(50);
    QCOMPARE(colors.count, 11);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ListTileTexts>(argc, argv);
}

#include "tst_listtiletexts.moc"
