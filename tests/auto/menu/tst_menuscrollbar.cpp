// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtGui/QPointingDevice>
#include <QtQuick/QQuickWindow>

#include <cmath>

// The scroll bar of a menu whose entries do not fit. MA is menu_anchor.dart.
// - Of an anchor's menu, a bar's and every submenu: there on every platform as long as the menu is
//   open (MA:3787-3805), with the measures of the platform's scroll bar.
// - Of a popup menu: on the desktop while it scrolls or a mouse is near, on a phone never
//   (popup_menu.dart:784; app.dart:800-819).
// - Of a menu bar without room: while its row scrolls or a mouse is near.
// A menu whose entries fit has none, and one of Material 3 Expressive neither.
class tst_MenuScrollBar : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void stays_data();
    void stays();
    void notOnTheWay();
    void place_data();
    void place();
    void rightToLeft();
    void beginsAnew();
    void noneWithRoom_data();
    void noneWithRoom();
    void entriesThatCome();
    void ofAPopupMenu_data();
    void ofAPopupMenu();
    void expressive();
    void dragged();
    void draggedByAFinger();
    void pressedBeside();
    void pressedOnAndroid();
    void pointedAt();
    void keys();
    void notForAssistiveTechnology();
    void ofAMenuBar_data();
    void ofAMenuBar();
    void menuBarWithRoom();
    void underAnInset_data();
    void underAnInset();
    void menuBarUnderAnInset_data();
    void menuBarUnderAnInset();
    void plainBarUnderAnInset();
    void contentItemOfTheApp();

private:
    QPointingDevice *m_touch = nullptr;
};

enum Policy { AsNeeded, AlwaysOff, AlwaysOn };

// What a scroll bar shows is laid out with a frame, and begins to move there
struct FramedScene : SteppedScene
{
    // The driver goes on counting from scene to scene: the first step brings all of that at once
    explicit FramedScene(const QByteArray &qml) : SteppedScene(qml)
    {
        if (isValid())
            step(1);
    }

    void step(int milliseconds)
    {
        SteppedScene::step(milliseconds);
        grab();
        SteppedScene::step(0);
    }
};

// A window of 400 by 300 with a menu of twelve entries
struct Scene : FramedScene
{
    Scene(const QByteArray &kind, const QByteArray &platform, int entries = 12,
          const QByteArray &more = {})
        : FramedScene(source(kind, platform, entries, more))
    {
    }

    static QByteArray source(const QByteArray &kind, const QByteArray &platform, int entries,
                             const QByteArray &more)
    {
        const QByteArray list = "Repeater { model: root.entries; MenuItem { text: \"Entry\"\n"
                                "onTriggered: ++root.chosen } }";
        QByteArray menu;
        QByteArray open = "menu.popup(root, 16, 16)";
        if (kind == "popup") {
            menu = "Menu { id: menu; " + list + " }";
        } else if (kind == "anchor") {
            menu = "MenuAnchor { id: anchor; x: 16; y: 16; Item { width: 80; height: 40 }\n"
                   "menu: Menu { id: menu; " + list + " } }";
            open = "anchor.open()";
        } else if (kind == "slow anchor") {
            // an app's own transitions: the source's animated: true
            const QByteArray way = "Transition { NumberAnimation { target: menu\n"
                                   "property: \"openProgress\"; duration: 200; to: ";
            menu = "MenuAnchor { id: anchor; x: 16; y: 16; Item { width: 80; height: 40 }\n"
                   "menu: Menu { id: menu; enter: " + way + "1; from: 0 } }\nexit: " + way
                    + "0 } }\n" + list + " } }";
            open = "anchor.open()";
        } else if (kind == "submenu") {
            menu = "Menu { id: outer; Menu { id: menu; title: \"More\"; " + list + " } }";
            open = "outer.popup(root, 16, 16); outer.currentIndex = 0";
        } else {
            menu = "MenuBar { id: menuBar; Menu { id: menu; title: \"File\"; " + list + " } }";
            open = "menuBar.itemAt(0).triggered()";
        }
        return "import QtQuick.Controls\n"
               "Item { id: root; width: 400; height: 300\n"
               "property int entries: " + QByteArray::number(entries) + "\n"
               "property int chosen: 0\n"
               "Theme.brightness: Theme.Light; Theme.platform: Theme." + platform + "\n" + more
                + "\nfunction open() { " + open + " }\nfunction close() { menu.close() }\n"
                  "function mirror() { Overlay.overlay.LayoutMirroring.enabled = true\n"
                  "Overlay.overlay.LayoutMirroring.childrenInherit = true }\n"
                  "function theMenu() { return menu }\n"
                  "function theList() { return menu.contentItem }\n"
                  "function theBar() { return menu.contentItem.ScrollBar.vertical }\n"
                  "function isIgnored() { return theBar().Accessible.ignored }\n" + menu + " }";
    }

    void call(const char *function)
    {
        QVERIFY2(QMetaObject::invokeMethod(root(), function), function);
    }
    QVariant ask(const char *function) const
    {
        QVariant answer;
        QMetaObject::invokeMethod(root(), function, Q_RETURN_ARG(QVariant, answer));
        return answer;
    }
    QObject *menu() const { return ask("theMenu").value<QObject *>(); }
    QQuickItem *list() const { return ask("theList").value<QQuickItem *>(); }
    QQuickItem *bar() const { return ask("theBar").value<QQuickItem *>(); }
    QQuickItem *surface() const { return menu()->property("background").value<QQuickItem *>(); }
    int chosen() const { return root()->property("chosen").toInt(); }
    double contentY() const { return list()->property("contentY").toDouble(); }
    bool isOpen() const { return menu()->property("opened").toBool(); }

    // Opens the menu and waits until it rests
    void open()
    {
        call("open");
        settle();
    }
    void settle()
    {
        step(0);
        step(0);
        step(1500);
        step(0);
        step(400);
        step(0);
    }
};

static QQuickItem *thumb(const QQuickItem *bar)
{
    return bar->property("thumbItem").value<QQuickItem *>();
}

// Of a bar that has not been seen yet too
static double opacity(const QQuickItem *bar)
{
    return bar->isVisible() ? bar->property("background").value<QQuickItem *>()->opacity() : 0.0;
}

static QRectF rect(const QQuickItem *item)
{
    return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
}

#define COMPARE_NEAR(actual, expected)                                                        \
    QVERIFY2(std::abs((actual) - (expected)) < 0.01,                                          \
             qPrintable(QString::number(actual) + " instead of " + QString::number(expected)))

#define VERIFY_BAR(scene)                                                                     \
    QVERIFY((scene).isValid());                                                               \
    (scene).open();                                                                           \
    QVERIFY((scene).isOpen());                                                                \
    QVERIFY2((scene).bar(), "The menu has no scroll bar.");                                   \
    QVERIFY2(thumb((scene).bar()), "Its scroll bar has not been seen.")

void tst_MenuScrollBar::initTestCase()
{
    m_touch = QTest::createTouchDevice();
}

static void kindsAndPlatforms()
{
    QTest::addColumn<QByteArray>("kind");
    QTest::addColumn<QByteArray>("platform");
    for (const QByteArray kind : { "anchor", "submenu", "bar" }) {
        for (const QByteArray platform : { "MacOS", "IOS", "Android" })
            QTest::addRow("%s, %s", kind.constData(), platform.constData()) << kind << platform;
    }
}

#define SKIP_NATIVE_BAR(isBar)                                                                \
    if ((isBar) && QGuiApplication::platformName() == QLatin1String("cocoa"))                 \
    QSKIP("Qt shows this menu bar in the bar of the system")

void tst_MenuScrollBar::stays_data()
{
    kindsAndPlatforms();
}

// It comes when the menu has opened, in the time of the scroll bar's fade, and stays
void tst_MenuScrollBar::stays()
{
    QFETCH(const QByteArray, kind);
    QFETCH(const QByteArray, platform);
    SKIP_NATIVE_BAR(kind == "bar");
    Scene scene(kind, platform);
    QVERIFY(scene.isValid());
    scene.call("open");
    QVERIFY(!scene.bar() || opacity(scene.bar()) == 0.0);
    int waited = 0;
    for (; waited < 500 && (!scene.bar() || opacity(scene.bar()) == 0.0); waited += 10)
        scene.step(10);
    QVERIFY2(scene.bar(), "The menu has no scroll bar.");
    QVERIFY2(waited < 500, "Its scroll bar does not come.");
    QVERIFY(scene.isOpen());
    int took = 10;
    for (; took < 500 && opacity(scene.bar()) < 1.0; took += 10)
        scene.step(10);
    const int fade = platform == "IOS" ? 250 : 300; // material_ui: scrollbar.dart:17; cupertino_ui: 19
    QVERIFY2(std::abs(took - fade) <= 20, qPrintable(QString::number(took)));
    scene.step(5000);
    scene.step(5000);
    QCOMPARE(opacity(scene.bar()), 1.0);
    QCOMPARE(scene.bar()->property("policy").toInt(), int(AlwaysOn));
}

// In a menu that takes a time to open and to close it comes after the one and goes with the other
void tst_MenuScrollBar::notOnTheWay()
{
    Scene scene("slow anchor", "MacOS");
    QVERIFY(scene.isValid());
    scene.call("open");
    scene.step(0);
    scene.step(100);
    QVERIFY(scene.menu()->property("visible").toBool());
    QVERIFY(!scene.isOpen());
    QVERIFY(!scene.bar() || !thumb(scene.bar()));
    scene.settle();
    QVERIFY2(scene.bar(), "The menu has no scroll bar.");
    QCOMPARE(opacity(scene.bar()), 1.0);
    scene.call("close");
    scene.step(0);
    scene.step(150);
    QVERIFY(scene.menu()->property("visible").toBool());
    QCOMPARE_LT(opacity(scene.bar()), 1.0);
    QCOMPARE_GT(opacity(scene.bar()), 0.0);
}

void tst_MenuScrollBar::place_data()
{
    kindsAndPlatforms();
}

// Between the 8 above and below the entries, at the end of the surface
void tst_MenuScrollBar::place()
{
    QFETCH(const QByteArray, kind);
    QFETCH(const QByteArray, platform);
    SKIP_NATIVE_BAR(kind == "bar");
    Scene scene(kind, platform);
    VERIFY_BAR(scene);
    const QRectF surface = rect(scene.surface());
    const QRectF track = surface.adjusted(0, 8, 0, -8);
    const double content = scene.list()->property("contentHeight").toDouble();
    QVERIFY(content > track.height() + 50);
    // cupertino_ui: scrollbar.dart:16-33, 116; material_ui: scrollbar.dart:12-16, 336, 381-385
    const bool ios = platform == "IOS";
    const double thickness = ios ? 3 : platform == "Android" ? 4 : 8;
    const double beside = ios ? 3 : platform == "Android" ? 0 : 2;
    const double above = ios ? 3 : 0;
    const double way = track.height() - 2 * above;
    const double length = std::max(ios ? 36.0 : 48.0, way * track.height() / content);
    QRectF at = rect(thumb(scene.bar()));
    COMPARE_NEAR(at.width(), thickness);
    COMPARE_NEAR(at.right(), surface.right() - beside);
    COMPARE_NEAR(at.top(), track.top() + above);
    COMPARE_NEAR(at.height(), length);
    scene.list()->setProperty("contentY", content - track.height());
    scene.step(0);
    scene.step(0);
    at = rect(thumb(scene.bar()));
    COMPARE_NEAR(at.bottom(), track.bottom() - above);
    COMPARE_NEAR(at.height(), length);
    // the padding of the panel stands still, and so does the bar
    QCOMPARE(rect(scene.surface()), surface);
}

void tst_MenuScrollBar::rightToLeft()
{
    for (const QByteArray kind : { "anchor", "submenu" }) {
        Scene scene(kind, "MacOS");
        QVERIFY(scene.isValid());
        scene.call("mirror");
        VERIFY_BAR(scene);
        COMPARE_NEAR(rect(thumb(scene.bar())).left(), rect(scene.surface()).left() + 2);
    }
}

// A menu that closes takes its bar with it, and when it opens again the bar comes as at first
void tst_MenuScrollBar::beginsAnew()
{
    Scene scene("anchor", "MacOS");
    VERIFY_BAR(scene);
    const QQuickItem *bar = scene.bar();
    scene.call("close");
    scene.step(0);
    scene.step(0);
    QVERIFY(!scene.menu()->property("visible").toBool());
    QCOMPARE(opacity(bar), 0.0);
    scene.call("open");
    QCOMPARE(scene.bar(), bar);
    QCOMPARE(opacity(bar), 0.0);
    scene.step(0);
    QVERIFY(opacity(bar) < 0.5);
    scene.settle();
    QCOMPARE(opacity(bar), 1.0);
}

void tst_MenuScrollBar::noneWithRoom_data()
{
    QTest::addColumn<QByteArray>("kind");
    for (const QByteArray kind : { "popup", "anchor", "submenu", "bar" })
        QTest::newRow(kind.constData()) << kind;
}

// And the bar of a menu that scrolls takes nothing of its width
void tst_MenuScrollBar::noneWithRoom()
{
    QFETCH(const QByteArray, kind);
    SKIP_NATIVE_BAR(kind == "bar");
    Scene scene(kind, "MacOS", 3);
    QVERIFY(scene.isValid());
    scene.open();
    QVERIFY(scene.isOpen());
    QCOMPARE(scene.bar(), nullptr);
    const double width = scene.surface()->width();
    const double entry = scene.list()->property("contentWidth").toDouble();
    scene.call("close");
    scene.settle();
    QCOMPARE(scene.bar(), nullptr);
    Scene other(kind, "MacOS", 12);
    QVERIFY(other.isValid());
    other.open();
    QCOMPARE(other.surface()->width(), width);
    QCOMPARE(other.list()->property("contentWidth").toDouble(), entry);
}

void tst_MenuScrollBar::entriesThatCome()
{
    Scene scene("anchor", "MacOS", 3);
    QVERIFY(scene.isValid());
    scene.open();
    QCOMPARE(scene.bar(), nullptr);
    scene.root()->setProperty("entries", 12);
    scene.settle();
    QVERIFY2(scene.bar(), "The menu has no scroll bar.");
    QCOMPARE(opacity(scene.bar()), 1.0);
    // Qt's menu takes an item that comes into its list for an entry
    QCOMPARE(scene.menu()->property("count").toInt(), 12);
    scene.root()->setProperty("entries", 13);
    scene.settle();
    QCOMPARE(scene.menu()->property("count").toInt(), 13);
    scene.root()->setProperty("entries", 3);
    scene.settle();
    QCOMPARE(opacity(scene.bar()), 0.0);
}

void tst_MenuScrollBar::ofAPopupMenu_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("shown");
    QTest::newRow("macOS") << QByteArray("MacOS") << true;
    QTest::newRow("Windows") << QByteArray("Windows") << true;
    QTest::newRow("Linux") << QByteArray("Linux") << true;
    QTest::newRow("iOS") << QByteArray("IOS") << false;
    QTest::newRow("Android") << QByteArray("Android") << false;
}

// Its 8 above and below scroll with the entries, so the bar has all of the height
void tst_MenuScrollBar::ofAPopupMenu()
{
    QFETCH(const QByteArray, platform);
    QFETCH(const bool, shown);
    Scene scene("popup", platform);
    QVERIFY(scene.isValid());
    scene.open();
    QVERIFY(scene.isOpen());
    QVERIFY(!scene.bar() || !thumb(scene.bar()));
    scene.list()->setProperty("contentY", scene.contentY() + 20);
    scene.step(0);
    scene.step(0);
    scene.step(300);
    if (!shown) {
        QVERIFY(!scene.bar() || !thumb(scene.bar()));
        return;
    }
    QVERIFY2(scene.bar(), "The menu has no scroll bar.");
    QCOMPARE(opacity(scene.bar()), 1.0);
    const QRectF surface = rect(scene.surface());
    const double end = scene.list()->property("contentHeight").toDouble() + 8 - surface.height();
    scene.list()->setProperty("contentY", end);
    scene.step(0);
    scene.step(0);
    const QRectF at = rect(thumb(scene.bar()));
    COMPARE_NEAR(at.right(), surface.right() - 2);
    COMPARE_NEAR(at.bottom(), surface.bottom());
    // material_ui: scrollbar.dart:17-18
    scene.step(600);
    scene.step(0);
    scene.step(300);
    scene.step(0);
    QCOMPARE(opacity(scene.bar()), 0.0);
}

// Compose's menus have none (compose material3: Menu.kt:1863-1870, 1884-1911)
void tst_MenuScrollBar::expressive()
{
    for (const QByteArray kind : { "popup", "anchor", "submenu" }) {
        Scene scene(kind, "MacOS", 14, "Theme.styleVariant: Theme.Material3Expressive");
        QVERIFY(scene.isValid());
        scene.open();
        QVERIFY(scene.list()->property("interactive").toBool());
        scene.list()->setProperty("contentY", 20);
        scene.step(300);
        QCOMPARE(scene.bar(), nullptr);
    }
}

// The list goes as far as the thumb says (flutter 3.47.9: widgets/scrollbar.dart:1638-1705)
static double wayOf(const Scene &scene, double pixels)
{
    const QRectF bar = rect(scene.bar());
    const double above = scene.bar()->width() == 9 ? 3 : 0;
    return pixels * (scene.list()->property("contentHeight").toDouble() - bar.height())
            / (bar.height() - 2 * above - rect(thumb(scene.bar())).height());
}

void tst_MenuScrollBar::dragged()
{
    for (const QByteArray kind : { "anchor", "submenu" }) {
        Scene scene(kind, "MacOS");
        VERIFY_BAR(scene);
        QWindow *window = scene.root()->window();
        const QPoint at = rect(thumb(scene.bar())).center().toPoint();
        const double start = scene.contentY();
        QTest::mousePress(window, Qt::LeftButton, {}, at);
        QTest::mouseMove(window, at + QPoint(0, 20));
        QTest::mouseMove(window, at + QPoint(0, 40));
        COMPARE_NEAR(scene.contentY(), start + wayOf(scene, 40));
        QTest::mouseRelease(window, Qt::LeftButton, {}, at + QPoint(0, 40));
        scene.settle();
        QCOMPARE(scene.chosen(), 0);
        QVERIFY(scene.isOpen());
        COMPARE_NEAR(scene.contentY(), start + wayOf(scene, 40));
    }
}

void tst_MenuScrollBar::draggedByAFinger()
{
    for (const QByteArray platform : { "IOS", "MacOS" }) {
        Scene scene("anchor", platform);
        VERIFY_BAR(scene);
        QWindow *window = scene.root()->window();
        const QPoint at = rect(thumb(scene.bar())).center().toPoint();
        const double start = scene.contentY();
        const double way = wayOf(scene, 40);
        QTest::touchEvent(window, m_touch).press(0, at);
        scene.step(100); // before it iOS's does not have the thumb
        for (const int y : { 10, 20, 30, 40 }) {
            QTest::touchEvent(window, m_touch).move(0, at + QPoint(0, y));
            // Qt Quick gives a move of a finger on with the next frame
            QSignalSpy frames(scene.root()->window(), &QQuickWindow::afterAnimating);
            scene.root()->window()->update();
            (void)frames.wait(1000);
            scene.step(16);
        }
        COMPARE_NEAR(scene.contentY(), start + way);
        QTest::touchEvent(window, m_touch).release(0, at + QPoint(0, 40));
        scene.settle();
        COMPARE_NEAR(scene.contentY(), start + way);
        QCOMPARE(scene.chosen(), 0);
        QVERIFY(scene.isOpen());
    }
}

// On the track: a page, four fifths of the view, and no entry is chosen
void tst_MenuScrollBar::pressedBeside()
{
    Scene scene("anchor", "MacOS");
    VERIFY_BAR(scene);
    const double start = scene.contentY();
    const double most = scene.list()->property("contentHeight").toDouble() - scene.list()->height();
    const QPoint at(int(rect(thumb(scene.bar())).center().x()), int(rect(scene.bar()).bottom()) - 4);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, at);
    scene.settle();
    COMPARE_NEAR(scene.contentY(), start + std::min(most, 0.8 * scene.list()->height()));
    QCOMPARE(scene.chosen(), 0);
    QVERIFY(scene.isOpen());
}

// There the bar takes nothing (material_ui: scrollbar.dart:242-244): the entry is chosen
void tst_MenuScrollBar::pressedOnAndroid()
{
    Scene scene("anchor", "Android");
    VERIFY_BAR(scene);
    const QPoint at = rect(thumb(scene.bar())).center().toPoint();
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, at);
    scene.settle();
    QCOMPARE(scene.chosen(), 1);
    QVERIFY(!scene.isOpen());
}

// A mouse that comes to an entry beside the bar makes it the current one and scrolls nothing
void tst_MenuScrollBar::pointedAt()
{
    Scene scene("anchor", "MacOS");
    VERIFY_BAR(scene);
    const double start = scene.contentY();
    const QRectF bar = rect(scene.bar());
    const QPoint at(int(bar.left()) - 8, int(bar.bottom()) - 4);
    QTest::mouseMove(scene.root()->window(), at - QPoint(1, 0));
    QTest::mouseMove(scene.root()->window(), at);
    scene.settle();
    QCOMPARE_GT(scene.menu()->property("currentIndex").toInt(), 2);
    QCOMPARE(scene.contentY(), start);
}

// The keys go through the entries, bring them into view, and find nothing of the bar
void tst_MenuScrollBar::keys()
{
    Scene scene("anchor", "MacOS");
    VERIFY_BAR(scene);
    QWindow *window = scene.root()->window();
    QCOMPARE(scene.menu()->property("count").toInt(), 12);
    for (int i = 0; i < 12 && scene.menu()->property("currentIndex").toInt() < 11; ++i) {
        QTest::keyClick(window, Qt::Key_Down);
        scene.step(0);
    }
    QCOMPARE(scene.menu()->property("currentIndex").toInt(), 11);
    COMPARE_NEAR(scene.contentY(), scene.list()->property("contentHeight").toDouble()
                         - scene.list()->height());
    scene.step(0);
    COMPARE_NEAR(rect(thumb(scene.bar())).bottom(), rect(scene.bar()).bottom());
    QTest::keyClick(window, Qt::Key_Return);
    scene.settle();
    QCOMPARE(scene.chosen(), 1);
}

// The source's scroll bar has no semantics
void tst_MenuScrollBar::notForAssistiveTechnology()
{
    Scene scene("anchor", "MacOS");
    VERIFY_BAR(scene);
    QCOMPARE(scene.ask("isIgnored").toBool(), true);
}

static QByteArray menuBar(const QByteArray &platform, int width)
{
    return "import QtQuick.Controls\n"
           "Item { id: root; width: 400; height: 300\n"
           "Theme.brightness: Theme.Light; Theme.platform: Theme." + platform + "\n"
           "function theRow() { return menuBar.contentItem }\n"
           "function theBar() { return menuBar.contentItem.ScrollBar.horizontal }\n"
           "MenuBar { id: menuBar; objectName: \"menuBar\"; x: 20; y: 20\n"
           "width: " + QByteArray::number(width) + "\n"
           "Menu { title: \"File\"; MenuItem { text: \"New\" } }\n"
           "Menu { title: \"View\"; MenuItem { text: \"Zoom\" } }\n"
           "Menu { title: \"Help\"; MenuItem { text: \"About\" } } } }";
}

void tst_MenuScrollBar::ofAMenuBar_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::newRow("macOS") << QByteArray("MacOS");
    QTest::newRow("iOS") << QByteArray("IOS");
}

// The panel of a menu bar is never opened in the sense of MA:3787: its bar comes with the scrolling
// and goes, on every platform
void tst_MenuScrollBar::ofAMenuBar()
{
    QFETCH(const QByteArray, platform);
    SKIP_NATIVE_BAR(true);
    FramedScene scene(menuBar(platform, 120));
    QVERIFY(scene.isValid());
    const auto ask = [&scene](const char *function) {
        QVariant answer;
        QMetaObject::invokeMethod(scene.root(), function, Q_RETURN_ARG(QVariant, answer));
        return answer.value<QQuickItem *>();
    };
    scene.step(1000);
    const QQuickItem *bar = ask("theBar");
    QVERIFY2(bar, "The menu bar has no scroll bar.");
    QCOMPARE(thumb(bar), nullptr);
    QQuickItem *row = ask("theRow");
    const double most = row->property("contentWidth").toDouble() - row->width();
    QVERIFY(most > 10);
    row->setProperty("contentX", row->property("contentX").toDouble() + most);
    scene.step(0);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(bar), 1.0);
    const auto *menuBar = scene.find("menuBar");
    QCOMPARE(menuBar->property("count").toInt(), 3);
    const double margin = platform == "IOS" ? 3 : 2;
    const QRectF at = rect(thumb(bar));
    COMPARE_NEAR(at.height(), platform == "IOS" ? 3 : 8);
    COMPARE_NEAR(at.bottom(), rect(menuBar).bottom() - margin);
    COMPARE_NEAR(at.right(), rect(menuBar).right() - 4 - (platform == "IOS" ? 3 : 0));
    scene.step(1200);
    scene.step(0);
    scene.step(300);
    scene.step(0);
    QCOMPARE(opacity(bar), 0.0);
}

void tst_MenuScrollBar::menuBarWithRoom()
{
    SKIP_NATIVE_BAR(true);
    FramedScene scene(menuBar("MacOS", 360));
    QVERIFY(scene.isValid());
    QVariant answer;
    QMetaObject::invokeMethod(scene.root(), "theBar", Q_RETURN_ARG(QVariant, answer));
    const auto *bar = answer.value<QQuickItem *>();
    QTest::mouseMove(scene.root()->window(), { 60, 50 });
    scene.step(0);
    scene.step(1000);
    QVERIFY(!bar || !thumb(bar));
}

// The insets of a phone that lies on its side, on all four edges
static const QByteArray inset = "function inset() { Window.contentItem.SafeArea.additionalMargins = "
                                "({ left: 44, top: 40, right: 44, bottom: 34 }) }\n";

void tst_MenuScrollBar::underAnInset_data()
{
    QTest::addColumn<QByteArray>("kind");
    QTest::addColumn<QByteArray>("platform");
    QTest::newRow("anchor, macOS") << QByteArray("anchor") << QByteArray("MacOS");
    QTest::newRow("anchor, iOS") << QByteArray("anchor") << QByteArray("IOS");
    QTest::newRow("anchor, Android") << QByteArray("anchor") << QByteArray("Android");
    QTest::newRow("popup, macOS") << QByteArray("popup") << QByteArray("MacOS");
}

// A menu whose margins an app has set to 0 goes below the insets of the window, and its thumb
// reaches both ends all the same (MA:3731-3741; popup_menu.dart:1052-1057)
void tst_MenuScrollBar::underAnInset()
{
    QFETCH(const QByteArray, kind);
    QFETCH(const QByteArray, platform);
    Scene scene(kind, platform, 12,
                inset + "function edges() { menu.topMargin = 0; menu.bottomMargin = 0 }\n");
    QVERIFY(scene.isValid());
    scene.call("inset");
    scene.call("edges");
    scene.open();
    QVERIFY(scene.isOpen());
    const double above = platform == "IOS" ? 3 : 0;
    const double start = scene.contentY();
    scene.list()->setProperty("contentY", start + 20);
    scene.step(0);
    scene.step(0);
    QVERIFY2(scene.bar(), "The menu has no scroll bar.");
    const QRectF bar = rect(scene.bar());
    QCOMPARE_LT(bar.top(), 40.0);
    QCOMPARE_GT(bar.bottom(), 300.0 - 34.0);
    scene.list()->setProperty("contentY", start);
    scene.step(0);
    scene.step(0);
    QVERIFY2(thumb(scene.bar()), "Its scroll bar has not been seen.");
    COMPARE_NEAR(rect(thumb(scene.bar())).top(), bar.top() + above);
    const double below = kind == "popup" ? 8 : 0; // the 8 that scroll with the entries
    scene.list()->setProperty("contentY", scene.list()->property("contentHeight").toDouble() + below
                                      - scene.list()->height());
    scene.step(0);
    scene.step(0);
    COMPARE_NEAR(rect(thumb(scene.bar())).bottom(), bar.bottom() - above);
}

void tst_MenuScrollBar::menuBarUnderAnInset_data()
{
    ofAMenuBar_data();
}

// As wide as the window and at its lower edge
void tst_MenuScrollBar::menuBarUnderAnInset()
{
    QFETCH(const QByteArray, platform);
    SKIP_NATIVE_BAR(true);
    QByteArray menus;
    for (int i = 0; i < 12; ++i)
        menus += "Menu { title: \"File\"; MenuItem { text: \"New\" } }\n";
    FramedScene scene("import QtQuick.Controls\n"
                      "Item { id: root; width: 400; height: 300\n"
                      "Theme.brightness: Theme.Light; Theme.platform: Theme." + platform + "\n" + inset
                      + "function theRow() { return menuBar.contentItem }\n"
                        "function theBar() { return menuBar.contentItem.ScrollBar.horizontal }\n"
                        "MenuBar { id: menuBar; y: 300 - height; width: 400\n" + menus + "} }");
    QVERIFY(scene.isValid());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "inset"));
    const auto ask = [&scene](const char *function) {
        QVariant answer;
        QMetaObject::invokeMethod(scene.root(), function, Q_RETURN_ARG(QVariant, answer));
        return answer.value<QQuickItem *>();
    };
    scene.step(1000);
    const QQuickItem *bar = ask("theBar");
    QVERIFY2(bar, "The menu bar has no scroll bar.");
    QQuickItem *row = ask("theRow");
    const double start = row->property("contentX").toDouble();
    const double most = row->property("contentWidth").toDouble() - row->width();
    QCOMPARE_GT(most, 50.0);
    row->setProperty("contentX", start + most);
    scene.step(0);
    scene.step(0);
    QVERIFY2(thumb(bar), "Its scroll bar has not been seen.");
    const double beside = platform == "IOS" ? 3 : 0;
    COMPARE_NEAR(rect(thumb(bar)).right(), 396.0 - beside);
    COMPARE_NEAR(rect(thumb(bar)).bottom(), 300.0 - (platform == "IOS" ? 3 : 2));
    row->setProperty("contentX", start);
    scene.step(0);
    scene.step(0);
    COMPARE_NEAR(rect(thumb(bar)).left(), 4.0 + beside);
}

// Every other scroll bar keeps away from them (material_ui: scrollbar.dart:386)
void tst_MenuScrollBar::plainBarUnderAnInset()
{
    FramedScene scene("import QtQuick.Controls\n"
                      "Item { width: 400; height: 300\n"
                      "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n" + inset
                      + "Flickable { id: list; objectName: \"list\"; anchors.fill: parent\n"
                        "contentHeight: 900\n"
                        "ScrollBar.vertical: ScrollBar { objectName: \"bar\"\n"
                        "policy: ScrollBar.AlwaysOn } } }");
    QVERIFY(scene.isValid());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "inset"));
    scene.step(0);
    scene.step(400);
    const auto *bar = scene.find("bar");
    QVERIFY(thumb(bar));
    COMPARE_NEAR(rect(thumb(bar)).top(), 40.0);
    COMPARE_NEAR(rect(thumb(bar)).right(), 400.0 - 44.0 - 2.0);
    scene.find("list")->setProperty("contentY", 600);
    scene.step(0);
    scene.step(0);
    COMPARE_NEAR(rect(thumb(bar)).bottom(), 300.0 - 34.0);
}

static int scrollBars(const QQuickItem *item)
{
    int count = item->metaObject()->indexOfProperty("trackVisibility") >= 0
            && item->metaObject()->indexOfProperty("policy") >= 0;
    const QList<QQuickItem *> children = item->childItems();
    for (const QQuickItem *child : children)
        count += scrollBars(child);
    return count;
}

// A list that an app has put in the place of the menu's gets no bar from it
void tst_MenuScrollBar::contentItemOfTheApp()
{
    const auto barsOf = [](const QByteArray &content) {
        FramedScene scene("import QtQuick.Controls\n"
                          "Item { id: root; width: 400; height: 300\n"
                          "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
                          "function open() { anchor.open() }\n"
                          "function isOpen() { return menu.opened && menu.contentItem.contentHeight "
                          "> menu.contentItem.height }\n"
                          "MenuAnchor { id: anchor; x: 16; y: 16; Item { width: 80; height: 40 }\n"
                          "menu: Menu { id: menu\n" + content
                          + "Repeater { model: 12; MenuItem { text: \"Entry\" } } } } }");
        if (!scene.isValid() || !QMetaObject::invokeMethod(scene.root(), "open"))
            return -1;
        for (const int time : { 0, 0, 1500, 0, 400, 0 })
            scene.step(time);
        QVariant open;
        QMetaObject::invokeMethod(scene.root(), "isOpen", Q_RETURN_ARG(QVariant, open));
        return open.toBool() ? scrollBars(scene.root()->window()->contentItem()) : -2;
    };
    QCOMPARE(barsOf({}), 1);
    QCOMPARE(barsOf("contentItem: ListView { implicitWidth: 120; implicitHeight: contentHeight\n"
                    "model: menu.contentModel; clip: true }\n"),
             0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuScrollBar>(argc, argv);
}

#include "tst_menuscrollbar.moc"
