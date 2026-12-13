// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"
#include "scrollbar/scrollbarlook.h"

#include <QtQml/QQmlProperty>
#include <QtGui/QColor>

#include <array>
#include <cmath>

using namespace Material3;

// A bar is laid out with a frame, in the polish before it: every step has one
class Scene : public SteppedScene
{
public:
    // The driver goes on counting from scene to scene, and the first step brings all of that at
    // once to what runs: it is over before the test begins
    explicit Scene(const QByteArray &qml) : SteppedScene(qml)
    {
        if (isValid())
            step(1);
    }

    void step(int milliseconds)
    {
        SteppedScene::step(milliseconds);
        grab();
        // what began to move in the frame is there for the next step
        SteppedScene::step(0);
    }
};

// When the bar comes and goes, and what it is then, in a scene whose time is stepped. The
// opacities are those of the original's Scrollbar at the same times after the same events
// (flutter 3.47.9, a widget test).
class tst_ScrollIndicator : public QObject
{
    Q_OBJECT

private slots:
    void neverSeen();
    void look_data();
    void look();
    void comesAndGoes_data();
    void comesAndGoes();
    void movementAgain();
    void activeFromOutside();
    void flick();
    void growingIsNoMovement();
    void contentThatFits();
    void fitsThenGrows();
    void pastTheEnds();
    void sizeWhilePastTheEnd();
    void horizontal();
    void rightToLeft();
    void mirroredLater();
    void otherPlatformLater();
    void otherColorsLater();
    void insets();
    void pageThatSlides();
    void notInAFlickable();
    void ownContentItem();

private:
    // A list of 100 x 400 with 25 rows of 40 and a bar
    static QByteArray list(const QByteArray &theme, const QByteArray &more = {})
    {
        return "Flickable { width: 100; height: 400; contentWidth: 100; contentHeight: 1000\n"
               "Theme.brightness: Theme.Light; "
                + theme + "\nScrollIndicator.vertical: ScrollIndicator { objectName: \"bar\" }\n"
                + more + "}";
    }
    static QQuickItem *look(const QQuickItem *bar)
    {
        return bar->property("background").value<QQuickItem *>();
    }
    static QQuickItem *thumb(const QQuickItem *bar)
    {
        return bar->property("thumbItem").value<QQuickItem *>();
    }
    static double opacity(const QQuickItem *bar) { return look(bar)->opacity(); }
    // where the thumb is in the window
    static QRectF rect(const QQuickItem *bar)
    {
        const QQuickItem *item = thumb(bar);
        return item ? item->mapRectToScene(item->boundingRect()) : QRectF();
    }
};

#define COMPARE_RECT(actual, expected)                                                        \
    do {                                                                                      \
        const QRectF a = (actual);                                                            \
        const QRectF e = (expected);                                                          \
        const bool same = std::abs(a.x() - e.x()) < 1e-6 && std::abs(a.y() - e.y()) < 1e-6    \
                && std::abs(a.width() - e.width()) < 1e-6                                     \
                && std::abs(a.height() - e.height()) < 1e-6;                                  \
        if (!same)                                                                            \
            qWarning() << a << "instead of" << e;                                             \
        QVERIFY(same);                                                                        \
    } while (false)

#define COMPARE_OPACITY(actual, expected)                                                     \
    QVERIFY2(std::abs((actual) - (expected)) < 5e-4, qPrintable(QString::number(actual)))

void tst_ScrollIndicator::neverSeen()
{
    Scene scene(list("Theme.platform: Theme.MacOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    scene.step(1000);
    QCOMPARE(thumb(bar), nullptr);
    QCOMPARE(look(bar)->childItems().size(), 0);
    QCOMPARE(look(bar)->children().size(), 0);
    QCOMPARE(opacity(bar), 0.0);
    // and it takes no room in the list
    QCOMPARE(scene.root()->property("contentWidth").toDouble(), 100.0);
}

void tst_ScrollIndicator::look_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<QRectF>("bar");
    QTest::addColumn<QRectF>("thumb");
    QTest::addColumn<double>("radius");
    QTest::addColumn<QColor>("color");

    const QColor onSurface(0x1d, 0x1b, 0x20);
    const QColor onSurfaceDark(0xe6, 0xe0, 0xe9);
    const auto withAlpha = [](QColor color, double alpha) {
        color.setAlphaF(alpha);
        return color;
    };
    const QByteArray dark = "; Theme.brightness: Theme.Dark";
    for (const QByteArray platform : { "MacOS", "Windows", "Linux", "Fuchsia" }) {
        QTest::addRow("%s", platform.constData())
                << "Theme.platform: Theme." + platform << QRectF(88, 0, 12, 400)
                << QRectF(90, 100, 8, 160) << 8.0 << withAlpha(onSurface, 0.1);
    }
    QTest::newRow("MacOS, dark") << "Theme.platform: Theme.MacOS" + dark << QRectF(88, 0, 12, 400)
                                 << QRectF(90, 100, 8, 160) << 8.0
                                 << withAlpha(onSurfaceDark, 0.3);
    QTest::newRow("Android") << QByteArray("Theme.platform: Theme.Android")
                             << QRectF(96, 0, 4, 400) << QRectF(96, 100, 4, 160) << 0.0
                             << QColor(0xbc, 0xbc, 0xbc);
    QTest::newRow("Android, dark") << "Theme.platform: Theme.Android" + dark
                                   << QRectF(96, 0, 4, 400) << QRectF(96, 100, 4, 160) << 0.0
                                   << QColor(0xcc, 0xcc, 0xcc);
    QTest::newRow("iOS") << QByteArray("Theme.platform: Theme.IOS") << QRectF(91, 0, 9, 400)
                         << QRectF(94, 3 + 98.5, 3, 157.6) << 1.5 << QColor(0, 0, 0, 0x59);
    QTest::newRow("iOS, dark") << "Theme.platform: Theme.IOS" + dark << QRectF(91, 0, 9, 400)
                               << QRectF(94, 3 + 98.5, 3, 157.6) << 1.5
                               << QColor(255, 255, 255, 0x80);
}

void tst_ScrollIndicator::look()
{
    QFETCH(const QByteArray, theme);
    QFETCH(const QRectF, bar);
    QFETCH(const QRectF, thumb);
    QFETCH(const double, radius);
    QFETCH(const QColor, color);

    // the brightness of the row replaces the one of the list
    QByteArray code = list(theme);
    if (theme.contains("Theme.Dark"))
        code.replace("Theme.brightness: Theme.Light; ", "");
    Scene scene(code);
    QVERIFY(scene.isValid());
    const auto *item = scene.find("bar");
    COMPARE_RECT(item->mapRectToScene(item->boundingRect()), bar);
    scene.root()->setProperty("contentY", 250);
    scene.step(0);
    scene.step(400);
    COMPARE_OPACITY(opacity(item), 1.0);
    COMPARE_RECT(rect(item), thumb);
    QCOMPARE(tst_ScrollIndicator::thumb(item)->property("radius").toDouble(), radius);
    const QColor drawn = tst_ScrollIndicator::thumb(item)->property("color").value<QColor>();
    QCOMPARE(drawn.rgb(), color.rgb());
    QVERIFY2(std::abs(drawn.alphaF() - color.alphaF()) < 0.002,
             qPrintable(drawn.name(QColor::HexArgb)));
}

void tst_ScrollIndicator::comesAndGoes_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<int>("fade");
    QTest::addColumn<int>("wait");
    QTest::newRow("MacOS") << QByteArray("MacOS") << 300 << 600;
    QTest::newRow("Android") << QByteArray("Android") << 300 << 600;
    QTest::newRow("iOS") << QByteArray("IOS") << 250 << 1200;
}

void tst_ScrollIndicator::comesAndGoes()
{
    QFETCH(const QByteArray, platform);
    QFETCH(const int, fade);
    QFETCH(const int, wait);

    Scene scene(list("Theme.platform: Theme." + platform));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    QCOMPARE(thumb(bar), nullptr);
    scene.root()->setProperty("contentY", 100);
    scene.step(0);
    QVERIFY(thumb(bar));
    QCOMPARE(opacity(bar), 0.0);
    // Curves.fastOutSlowIn at a fifth, two fifths and four fifths of the way
    constexpr std::array curve { 0.1349, 0.6134, 0.9753 };
    scene.step(fade / 5);
    COMPARE_OPACITY(opacity(bar), curve[0]);
    scene.step(fade / 5);
    COMPARE_OPACITY(opacity(bar), curve[1]);
    scene.step(2 * fade / 5);
    COMPARE_OPACITY(opacity(bar), curve[2]);
    scene.step(fade / 5 + 1);
    QCOMPARE(opacity(bar), 1.0);
    // the wait counts from the movement
    scene.step(wait - fade - 10);
    QCOMPARE(opacity(bar), 1.0);
    scene.step(9);
    QCOMPARE(opacity(bar), 1.0);
    scene.step(0);
    scene.step(fade / 5);
    COMPARE_OPACITY(opacity(bar), curve[2]);
    scene.step(2 * fade / 5);
    COMPARE_OPACITY(opacity(bar), curve[1]);
    scene.step(2 * fade / 5 + 1);
    QCOMPARE(opacity(bar), 0.0);
    scene.step(3000);
    QCOMPARE(opacity(bar), 0.0);
}

// Every movement begins the wait anew, and one that comes while the bar is fading away brings
// it back from where it is
void tst_ScrollIndicator::movementAgain()
{
    Scene scene(list("Theme.platform: Theme.MacOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    for (int i = 1; i <= 5; ++i) {
        scene.root()->setProperty("contentY", 10 * i);
        scene.step(0);
        scene.step(500);
        QCOMPARE(opacity(bar), 1.0);
    }
    scene.step(100);
    scene.step(0);
    scene.step(120);
    COMPARE_OPACITY(opacity(bar), 0.8754);
    scene.root()->setProperty("contentY", 60);
    scene.step(0);
    COMPARE_OPACITY(opacity(bar), 0.8754);
    scene.step(60);
    COMPARE_OPACITY(opacity(bar), 0.9753);
}

// An app's own scroller moves a list that is not interactive, and tells the bar
void tst_ScrollIndicator::activeFromOutside()
{
    Scene scene(list("Theme.platform: Theme.IOS", "interactive: false\n"));
    QVERIFY(scene.isValid());
    auto *bar = scene.find("bar");
    bar->setProperty("active", true);
    scene.step(0);
    scene.step(250);
    QCOMPARE(opacity(bar), 1.0);
    scene.step(5000);
    QCOMPARE(opacity(bar), 1.0);
    bar->setProperty("active", false);
    scene.step(0);
    scene.step(1199);
    QCOMPARE(opacity(bar), 1.0);
    scene.step(1);
    scene.step(0);
    scene.step(250);
    QCOMPARE(opacity(bar), 0.0);
}

// What Qt does itself with a Flickable that moves
void tst_ScrollIndicator::flick()
{
    Scene scene(list("Theme.platform: Theme.MacOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "flick", Q_ARG(qreal, 0.0),
                                      Q_ARG(qreal, -800.0)));
    scene.step(16);
    int steps = 0;
    while (scene.root()->property("moving").toBool() && steps < 500) {
        scene.step(16);
        ++steps;
        if (steps * 16 > 320)
            QCOMPARE(opacity(bar), 1.0);
    }
    QVERIFY(steps > 20 && steps < 500);
    scene.step(0);
    scene.step(590);
    QCOMPARE(opacity(bar), 1.0);
    scene.step(10);
    scene.step(0);
    scene.step(301);
    QCOMPARE(opacity(bar), 0.0);
}

// Rows that are added and a view that becomes higher change the bar's place, but the list
// stands still (SB:1913-1938)
void tst_ScrollIndicator::growingIsNoMovement()
{
    Scene scene(list("Theme.platform: Theme.MacOS", "contentY: 250\n"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    scene.root()->setProperty("contentHeight", 2400);
    scene.step(0);
    scene.step(200);
    QCOMPARE(thumb(bar), nullptr);
    scene.root()->setHeight(300);
    scene.step(0);
    scene.step(200);
    QCOMPARE(thumb(bar), nullptr);
    // while it is seen, its thumb follows
    scene.root()->setHeight(400);
    scene.root()->setProperty("contentY", 500);
    scene.step(0);
    scene.step(300);
    COMPARE_RECT(rect(bar), QRectF(90, 500.0 / 2400 * 400, 8, 400.0 / 2400 * 400));
    scene.root()->setProperty("contentHeight", 4000);
    scene.step(0);
    COMPARE_RECT(rect(bar), QRectF(90, 500.0 / 3600 * 352, 8, 48));
}

void tst_ScrollIndicator::contentThatFits()
{
    Scene scene(list("Theme.platform: Theme.IOS"));
    QVERIFY(scene.isValid());
    auto *bar = scene.find("bar");
    scene.root()->setProperty("contentHeight", 400);
    scene.step(0);
    bar->setProperty("active", true);
    scene.root()->setProperty("contentY", -20);
    scene.step(0);
    scene.step(300);
    QCOMPARE(thumb(bar), nullptr);

    // one that fits from now on takes the bar away at once
    scene.root()->setProperty("contentY", 0);
    scene.root()->setProperty("contentHeight", 1000);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(bar), 1.0);
    scene.root()->setProperty("contentHeight", 300);
    scene.step(0);
    QCOMPARE(opacity(bar), 0.0);
}

void tst_ScrollIndicator::fitsThenGrows()
{
    Scene scene(list("Theme.platform: Theme.IOS"));
    QVERIFY(scene.isValid());
    auto *bar = scene.find("bar");
    scene.root()->setProperty("contentHeight", 400);
    bar->setProperty("active", true);
    scene.step(0);
    scene.step(300);
    QCOMPARE(thumb(bar), nullptr);
    scene.root()->setProperty("contentHeight", 1000);
    scene.step(0);
    scene.step(250);
    QCOMPARE(opacity(bar), 1.0);
    COMPARE_RECT(rect(bar), QRectF(94, 3, 3, 157.6));
}

// The thumb becomes shorter, in steps the original computes (tst_scrollbargeometry)
void tst_ScrollIndicator::pastTheEnds()
{
    Scene scene(list("Theme.platform: Theme.IOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    scene.root()->setProperty("contentY", -30);
    scene.step(0);
    scene.step(300);
    COMPARE_RECT(rect(bar), QRectF(94, 3, 3, 394 * 370.0 / 1000));
    scene.root()->setProperty("contentHeight", 40000);
    scene.root()->setProperty("contentY", -40);
    scene.step(0);
    COMPARE_RECT(rect(bar), QRectF(94, 3, 3, 18));
    scene.root()->setProperty("contentY", 39600 + 100);
    scene.step(0);
    COMPARE_RECT(rect(bar), QRectF(94, 397 - 8, 3, 8));
}

// A Flickable goes back to its end when its content changes while it is past it, and Qt puts
// position back to 1 - size at the same time: the bar follows
void tst_ScrollIndicator::sizeWhilePastTheEnd()
{
    Scene scene(list("Theme.platform: Theme.IOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    scene.root()->setProperty("contentY", 640);
    scene.step(0);
    scene.step(300);
    COMPARE_RECT(rect(bar), QRectF(94, 397 - 394 * 0.36, 3, 394 * 0.36));
    scene.root()->setProperty("contentHeight", 1010);
    scene.step(0);
    QCOMPARE(scene.root()->property("contentY").toDouble(), 610.0);
    COMPARE_RECT(rect(bar), QRectF(94, 397 - 394 * 400.0 / 1010, 3, 394 * 400.0 / 1010));
}

void tst_ScrollIndicator::horizontal()
{
    Scene scene("Flickable { width: 400; height: 100; contentWidth: 1000; contentHeight: 300\n"
                       "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
                       "ScrollIndicator.horizontal: ScrollIndicator { objectName: \"bar\" }\n"
                       "ScrollIndicator.vertical: ScrollIndicator { objectName: \"other\" }\n}");
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    const auto *other = scene.find("other");
    COMPARE_RECT(bar->mapRectToScene(bar->boundingRect()), QRectF(0, 88, 400, 12));
    scene.root()->setProperty("contentX", 250);
    scene.step(0);
    scene.step(300);
    COMPARE_RECT(rect(bar), QRectF(100, 90, 160, 8));
    QCOMPARE(thumb(other), nullptr);
}

void tst_ScrollIndicator::rightToLeft()
{
    Scene scene(list("Theme.platform: Theme.IOS",
                            "LayoutMirroring.enabled: true\n"
                     "LayoutMirroring.childrenInherit: true\n"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    scene.root()->setProperty("contentY", 250);
    scene.step(0);
    scene.step(250);
    COMPARE_RECT(rect(bar), QRectF(3, 101.5, 3, 157.6));
}

void tst_ScrollIndicator::mirroredLater()
{
    Scene scene("Item { id: root; width: 100; height: 400; property bool rtl: false\n"
                "Theme.brightness: Theme.Light\n"
                       "LayoutMirroring.enabled: rtl; LayoutMirroring.childrenInherit: true\n"
                       + list("Theme.platform: Theme.IOS", "objectName: \"list\"\n") + "}");
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    scene.find("list")->setProperty("contentY", 250);
    scene.step(0);
    scene.step(250);
    COMPARE_RECT(rect(bar), QRectF(94, 101.5, 3, 157.6));
    scene.root()->setProperty("rtl", true);
    scene.step(0);
    COMPARE_RECT(rect(bar), QRectF(3, 101.5, 3, 157.6));
    scene.root()->setProperty("rtl", false);
    scene.step(0);
    COMPARE_RECT(rect(bar), QRectF(94, 101.5, 3, 157.6));
}

void tst_ScrollIndicator::otherPlatformLater()
{
    Scene scene(list("Theme.platform: Theme.IOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    scene.root()->setProperty("contentY", 250);
    scene.step(0);
    scene.step(250);
    QQmlProperty::write(scene.root(), "Theme.platform", int(Theme::MacOS),
                        qmlContext(scene.root()));
    scene.step(0);
    COMPARE_RECT(rect(bar), QRectF(90, 100, 8, 160));
    QCOMPARE(thumb(bar)->property("radius").toDouble(), 8.0);
}

void tst_ScrollIndicator::otherColorsLater()
{
    Scene scene(list("Theme.platform: Theme.IOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    scene.root()->setProperty("contentY", 250);
    scene.step(0);
    QCOMPARE(thumb(bar)->property("color").value<QColor>().name(), QStringLiteral("#000000"));
    QQmlProperty::write(scene.root(), "Theme.brightness", int(Theme::Dark),
                        qmlContext(scene.root()));
    QCOMPARE(thumb(bar)->property("color").value<QColor>().name(), QStringLiteral("#ffffff"));
}

// The insets of an iPhone that lies on its side, and of one that stands: the bar keeps away
// from the part of them it lies under
void tst_ScrollIndicator::insets()
{
    Scene scene("Item { width: 100; height: 500; Theme.brightness: Theme.Light\n"
                       "function inset() { Window.contentItem.SafeArea.additionalMargins = "
                "({ left: 0, top: 59, right: 20, bottom: 34 }) }\n"
                       + list("Theme.platform: Theme.IOS", "objectName: \"list\"; y: 100\n") + "}");
    QVERIFY(scene.isValid());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "inset"));
    auto *flickable = scene.find("list");
    const auto *bar = scene.find("bar");
    flickable->setProperty("contentY", 250);
    scene.step(0);
    scene.step(250);
    // 400 of 500 high, so nothing at its top: the lower edge and the side
    const double length = (366.0 - 6) * (400 - 34) / (1000 - 34);
    COMPARE_RECT(rect(bar), QRectF(74, 103 + (360 - length) * 250 / 600, 3, length));
    flickable->setY(0);
    scene.step(0);
    const double below = (341.0 - 6) * (400 - 59) / (1000 - 59);
    COMPARE_RECT(rect(bar), QRectF(74, 62 + (335 - below) * 250 / 600, 3, below));
}

// A page that comes in from the side, where the distance to the window's edge is larger than
// the inset, has its bar where it is at the end
void tst_ScrollIndicator::pageThatSlides()
{
    Scene scene("Item { width: 100; height: 400; Theme.brightness: Theme.Light\n"
                       "function inset() { Window.contentItem.SafeArea.additionalMargins = "
                "({ left: 0, top: 0, right: 20, bottom: 34 }) }\n"
                       + list("Theme.platform: Theme.IOS", "objectName: \"list\"; x: 70\n") + "}");
    QVERIFY(scene.isValid());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "inset"));
    auto *flickable = scene.find("list");
    const auto *bar = scene.find("bar");
    flickable->setProperty("contentY", 250);
    scene.step(0);
    scene.step(250);
    const double top = rect(bar).top();
    QCOMPARE(rect(bar).left(), 70.0 + 74.0);
    flickable->setPosition({ 0, 30 });
    scene.step(0);
    QCOMPARE(rect(bar).left(), 74.0);
    QCOMPARE(rect(bar).top(), top + 30);
    flickable->setY(0);
    scene.step(0);
    QCOMPARE(rect(bar).left(), 74.0);
    QCOMPARE(rect(bar).top(), top);
}

// Beside a list and told what to show by bindings, as Qt's documentation has it
void tst_ScrollIndicator::notInAFlickable()
{
    Scene scene("Item { width: 100; height: 400; Theme.brightness: Theme.Light\n"
                       "Theme.platform: Theme.MacOS\n"
                       "ScrollIndicator { objectName: \"bar\"; x: 10; height: 400; size: 0.4\n"
                       "orientation: Qt.Vertical } }");
    QVERIFY(scene.isValid());
    auto *bar = scene.find("bar");
    QCOMPARE(bar->width(), 12.0);
    bar->setProperty("position", 0.25);
    scene.step(0);
    scene.step(300);
    COMPARE_RECT(rect(bar), QRectF(12, 100, 8, 160));
}

void tst_ScrollIndicator::ownContentItem()
{
    Scene scene("Flickable { width: 100; height: 400; contentHeight: 1000\n"
                       "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
                       "ScrollIndicator.vertical: ScrollIndicator { objectName: \"bar\"\n"
                       "contentItem: Rectangle { color: \"red\" } } }");
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    scene.root()->setProperty("contentY", 250);
    scene.step(0);
    scene.step(300);
    QCOMPARE(thumb(bar), nullptr);
    const auto *own = bar->property("contentItem").value<QQuickItem *>();
    COMPARE_RECT(own->mapRectToScene(own->boundingRect()), QRectF(88, 100, 12, 160));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ScrollIndicator>(argc, argv);
}

#include "tst_scrollindicator.moc"
