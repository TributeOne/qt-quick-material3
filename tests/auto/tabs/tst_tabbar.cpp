// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "color/colormath.h"
#include "ink/inkfeatures.h"
#include "tabs/tabmotion.h"
#include "tabs/tabstrip.h"
#include "textfield/composedtext.h"

#include <QtGui/QColor>
#include <QtGui/QCursor>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtGui/QVector4D>
#include <QtQml/QQmlProperty>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtCore/QAbstractAnimation>
#include <QtCore/QScopeGuard>

#include <cmath>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

using Material3::ComposedText;
using Material3::InkFeatures;
using Material3::TabMotion;
using Material3::TabPosition;
using Material3::TabSpan;
using Material3::TabStrip;

// Hears of signals that only have a name here
class Listener : public QObject
{
    Q_OBJECT

public:
    explicit Listener(const std::function<void()> &call) : m_call(call) { }

public slots:
    void heard() { m_call(); }

private:
    std::function<void()> m_call;
};

// The TabBar and its TabButtons, on the test's own clock (ink/steppedscene.h): the layout,
// the indicator and the colors on their way, the ways to choose a tab, tabs that join and
// leave, and the bar that scrolls. What the functions of the fractional position say is
// checked against numbers in tst_tabmotion.cpp; here the bar has to draw it.
class tst_TabBar : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();

    void sizes_data();
    void sizes();
    void textBesideTextAndIcon();
    void higherBar();
    void equalWidths();
    void longTextEndsInAnEllipsis();
    void emptyBar();
    void lines_data();
    void lines();
    void shortLabel();

    void indicatorOnTheWay_data();
    void indicatorOnTheWay();
    void colorsOnTheWay_data();
    void colorsOnTheWay();
    void changedOnTheWay_data();
    void changedOnTheWay();
    void nothingMovesAtTheStart_data();
    void nothingMovesAtTheStart();
    void cost();
    void noPolishOnTheWay();
    void madeWhenNeeded();
    void ownBackground();
    void firstInk_data();
    void firstInk();
    void disabledBeforeTheFirstInk();

    void pointer_data();
    void pointer();
    void aPressIsNoChoice();
    void keyboard();
    void arrowKeys_data();
    void arrowKeys();
    void composedWord();
    void overlayColors_data();
    void overlayColors();

    void tabsJoin();
    void tabsLeave_data();
    void tabsLeave();
    void tabsLeaveOnTheWay();
    void repeater();

    void scrollableLayout_data();
    void scrollableLayout();
    void rollsToTheChosenTab_data();
    void rollsToTheChosenTab();
    void startsAtTheChosenTab_data();
    void startsAtTheChosenTab();
    void anotherWriterEndsTheRoll();
    void onlyTheAppsScrollerMovesTheView();
    void focusShowsTheTab();
    void fingerDragsTheRow_data();
    void fingerDragsTheRow();
    void switchedToScrollable();
};

static constexpr qreal tolerance = 0.001;

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const qreal a = (actual);                                                             \
        const qreal e = (expected);                                                           \
        QVERIFY2(std::abs(a - e) < tolerance,                                                 \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a).arg(e)));                \
    } while (false)

static QByteArray tabQml(const QByteArray &text, const QByteArray &more = {})
{
    return "TabButton { text: \"" + text + "\"; " + more + " }\n";
}

static const QByteArray fourTabs =
        tabQml("Artists") + tabQml("All the albums") + tabQml("Tracks") + tabQml("Lists");

static QByteArray manyTabs()
{
    QByteArray tabs;
    for (int i = 0; i < 12; ++i)
        tabs += tabQml(i % 2 ? "Tab number " + QByteArray::number(i) : QByteArray("T"));
    return tabs;
}

static QByteArray barQml(const QByteArray &properties, const QByteArray &tabs = fourTabs)
{
    return "Item { width: 400; height: 200\n"
           "LayoutMirroring.childrenInherit: true\n"
           "TabBar { objectName: \"bar\"; width: 400; "
            + properties + "\n" + tabs + "} }";
}

static QByteArray mirroredQml(bool mirrored)
{
    return mirrored ? "LayoutMirroring.enabled: true; LayoutMirroring.childrenInherit: true; "
                    : "";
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

// Time passes in frames of 10 ms
static void pass(SteppedScene &scene, int milliseconds)
{
    scene.step(0);
    for (int time = 0; time < milliseconds; time += 10) {
        scene.step(qMin(10, milliseconds - time));
        frame(scene);
    }
}

// The bar of a scene and what it draws
struct Bar
{
    explicit Bar(const SteppedScene &scene) : item(scene.find(QStringLiteral("bar"))) { }

    QQuickItem *tab(int index) const
    {
        QQuickItem *tab = nullptr;
        QMetaObject::invokeMethod(item, "itemAt", Q_RETURN_ARG(QQuickItem *, tab),
                                  Q_ARG(int, index));
        return tab;
    }
    int count() const { return item->property("count").toInt(); }
    int index() const { return item->property("currentIndex").toInt(); }
    void choose(int index) const { item->setProperty("currentIndex", index); }
    QQuickItem *part(const char *name) const { return item->property(name).value<QQuickItem *>(); }
    QQuickItem *indicator() const { return part("indicatorItem"); }
    QQuickItem *view() const { return part("contentItem"); }
    qreal contentX() const { return view()->property("contentX").toReal(); }
    bool moving() const
    {
        return part("strip")->property("animating").toBool();
    }
    static QQuickItem *label(const QQuickItem *tab)
    {
        return tab->property("labelItem").value<QQuickItem *>();
    }
    static QColor color(const QQuickItem *tab)
    {
        return label(tab)->property("color").value<QColor>();
    }
    QRectF rect(const QQuickItem *part) const
    {
        return part->mapRectToItem(item, QRectF(0, 0, part->width(), part->height()));
    }
    bool mirrored() const { return item->property("mirrored").toBool(); }

    // Where the indicator rests below each tab, from where the tabs and labels are drawn
    QList<TabSpan> rests(bool secondary) const
    {
        QList<TabSpan> rests;
        for (int i = 0; i < count(); ++i) {
            const QRectF box = rect(secondary ? tab(i) : label(tab(i)));
            rests << (secondary ? TabSpan { box.left(), box.right() }
                                : TabMotion::labelIndicator({ box.left(), box.right() }));
        }
        return rests;
    }

    QQuickItem *item;
};

#define VERIFY_INDICATOR_AT(bar, position, secondary)                                         \
    do {                                                                                      \
        const QList<TabSpan> rests = (bar).rests(secondary);                                  \
        const TabSpan span = (secondary)                                                      \
                ? TabMotion::linearIndicator(rests, position)                                 \
                : TabMotion::elasticIndicator(rests, position, (bar).mirrored());             \
        const QRectF drawn = (bar).rect((bar).indicator());                                   \
        COMPARE_NEAR(drawn.left(), span.left);                                                \
        COMPARE_NEAR(drawn.right(), span.right);                                              \
    } while (false)

// A color in 8 bits, as it is drawn: the way to the same share rounds differently
static QRgb drawn(const QColor &color)
{
    return color.rgba();
}

static QColor schemeColor(const QQuickItem *item, const QString &name)
{
    return QQmlProperty::read(item, QStringLiteral("Theme.colorScheme.") + name, qmlContext(item))
            .value<QColor>();
}

void tst_TabBar::initTestCase()
{
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene scene("Item { width: 100; height: 100 }");
    QVERIFY(scene.isValid());
    QTest::qWait(50);
}

// A window that opens below the pointer is hovered
void tst_TabBar::init()
{
    QCursor::setPos(790, 790);
}

void tst_TabBar::sizes_data()
{
    QTest::addColumn<QByteArray>("properties");
    QTest::addColumn<qreal>("height");
    QTest::addColumn<bool>("text");
    QTest::addColumn<bool>("icon");
    // tabs.dart:32-33, 203-212 and the weight of the indicator (:1583)
    QTest::newRow("text") << QByteArray("text: \"Albums\"") << 48.0 << true << false;
    QTest::newRow("icon") << QByteArray("icon.name: \"album\"") << 48.0 << false << true;
    QTest::newRow("both") << QByteArray("text: \"Albums\"; icon.name: \"album\"") << 74.0 << true
                          << true;
}

void tst_TabBar::sizes()
{
    QFETCH(QByteArray, properties);
    QFETCH(qreal, height);
    QFETCH(bool, text);
    QFETCH(bool, icon);
    SteppedScene scene("Item { width: 400; height: 200\n"
                       "TabBar { objectName: \"bar\"; TabButton { "
                       + properties + " } } }");
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QQuickItem *tab = bar.tab(0);
    COMPARE_NEAR(bar.item->height(), height);
    COMPARE_NEAR(tab->height(), height);
    const QQuickItem *label = Bar::label(tab);
    auto *symbol = tab->property("iconItem").value<QQuickItem *>();
    QCOMPARE(label != nullptr, text);
    QCOMPARE(symbol != nullptr, icon);
    // 16 at each side (constants.dart:54)
    const qreal wide = qMax(text ? label->width() : 0.0, icon ? 24.0 : 0.0);
    COMPARE_NEAR(tab->width(), wide + 32);
    COMPARE_NEAR(bar.item->width(), tab->width());
    // the label in the middle of what is above the weight of 2
    const qreal high = text && icon ? 24 + 2 + 20 : icon ? 24 : 20;
    const qreal top = (height - 2 - high) / 2;
    if (icon) {
        const QRectF box = symbol->mapRectToItem(
                tab, QRectF(0, 0, symbol->width(), symbol->height()));
        QCOMPARE(box.size(), QSizeF(24, 24));
        COMPARE_NEAR(box.top(), top);
        COMPARE_NEAR(box.center().x(), tab->width() / 2);
    }
    if (text) {
        const QRectF box = label->mapRectToItem(tab, QRectF(0, 0, label->width(), label->height()));
        COMPARE_NEAR(box.height(), 20);
        COMPARE_NEAR(box.bottom(), top + high);
        COMPARE_NEAR(box.center().x(), tab->width() / 2);
    }
}

void tst_TabBar::textBesideTextAndIcon()
{
    SteppedScene scene(barQml({}, tabQml("Artists") + tabQml("Albums", "icon.name: \"album\"")));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    COMPARE_NEAR(bar.item->height(), 74);
    // 13 more above and below (:2069-2076)
    COMPARE_NEAR(bar.tab(0)->height(), 74);
    COMPARE_NEAR(bar.rect(Bar::label(bar.tab(0))).center().y(), 36);
}

// The tabs keep their height, in the middle, and both lines are at the bottom (:411)
void tst_TabBar::higherBar()
{
    SteppedScene scene(barQml("height: 60"));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    for (int i = 0; i < 4; ++i)
        QCOMPARE(bar.rect(bar.tab(i)).top(), 6.0);
    COMPARE_NEAR(bar.tab(0)->height(), 48);
    COMPARE_NEAR(bar.rect(bar.indicator()).bottom(), 60);
    COMPARE_NEAR(bar.rect(bar.part("dividerItem")).bottom(), 60);
    // and back at its own height
    bar.item->setHeight(48);
    frame(scene);
    QCOMPARE(bar.rect(bar.tab(0)), QRectF(0, 0, 100, 48));
}

void tst_TabBar::equalWidths()
{
    SteppedScene scene(barQml({}));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    for (int i = 0; i < 4; ++i)
        QCOMPARE(bar.rect(bar.tab(i)), QRectF(i * 100, 0, 100, 48));
    // Qt's: a tab that is given a width keeps it
    bar.tab(1)->setWidth(40);
    frame(scene);
    QCOMPARE(bar.rect(bar.tab(1)).width(), 40.0);
    QCOMPARE(bar.rect(bar.tab(3)), QRectF(280, 0, 120, 48));
    VERIFY_INDICATOR_AT(bar, (TabPosition { 0, 0, 0, false }), false);
    // and its spacing
    bar.item->setProperty("spacing", 10);
    frame(scene);
    QCOMPARE(bar.rect(bar.tab(3)), QRectF(290, 0, 110, 48));
}

void tst_TabBar::longTextEndsInAnEllipsis()
{
    SteppedScene scene(barQml({}, tabQml("A label much longer than half of the bar is")
                                          + tabQml("Two")));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QQuickItem *label = Bar::label(bar.tab(0));
    QCOMPARE(bar.rect(label).left(), 16.0);
    QCOMPARE(label->width(), 168.0);
    QVERIFY(label->property("truncated").toBool());
    QCOMPARE(label->property("lineCount").toInt(), 1);
    VERIFY_INDICATOR_AT(bar, (TabPosition { 0, 0, 0, false }), false);
}

void tst_TabBar::emptyBar()
{
    SteppedScene scene(barQml({}, {}));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    COMPARE_NEAR(bar.item->height(), 48); // :2059-2064
    QVERIFY(!bar.indicator());
}

void tst_TabBar::lines_data()
{
    QTest::addColumn<bool>("secondary");
    QTest::newRow("primary") << false;
    QTest::newRow("secondary") << true;
}

void tst_TabBar::lines()
{
    QFETCH(bool, secondary);
    SteppedScene scene(barQml(secondary ? "currentIndex: 1; variant: TabBar.Secondary"
                                        : "currentIndex: 1"));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QQuickItem *indicator = bar.indicator();
    QVERIFY(indicator);
    const QRectF box = bar.rect(indicator);
    const QRectF below = bar.rect(secondary ? bar.tab(1) : Bar::label(bar.tab(1)));
    COMPARE_NEAR(box.left(), below.left());
    COMPARE_NEAR(box.right(), below.right());
    COMPARE_NEAR(box.height(), secondary ? 2 : 3);
    COMPARE_NEAR(box.bottom(), 48);
    for (const char *corner : { "topLeftRadius", "topRightRadius" })
        COMPARE_NEAR(indicator->property(corner).toReal(), secondary ? 0 : 3);
    COMPARE_NEAR(indicator->property("bottomLeftRadius").toReal(), 0);
    QCOMPARE(indicator->property("color").value<QColor>(),
             schemeColor(bar.item, QStringLiteral("primary")));

    const QQuickItem *divider = bar.part("dividerItem");
    QCOMPARE(bar.rect(divider), QRectF(0, 47, 400, 1));
    QCOMPARE(divider->property("color").value<QColor>(),
             schemeColor(bar.item, QStringLiteral("outlineVariant")));

    const QString chosen = secondary ? QStringLiteral("onSurface") : QStringLiteral("primary");
    QCOMPARE(Bar::color(bar.tab(1)), schemeColor(bar.item, chosen));
    QCOMPARE(Bar::color(bar.tab(0)), schemeColor(bar.item, QStringLiteral("onSurfaceVariant")));

    // and on the picture: the divider beside the indicator, which is over it
    const QImage image = scene.grab();
    QCOMPARE(SteppedScene::colorAt(image, 50, 47.5),
             schemeColor(bar.item, QStringLiteral("outlineVariant")));
    // its antialiased edge lets a little of what is below through where shaders are drawn
    const QColor drawn = SteppedScene::colorAt(image, 150, 47.5);
    const QColor primary = schemeColor(bar.item, QStringLiteral("primary"));
    QVERIFY2(qAbs(drawn.red() - primary.red()) <= 4 && qAbs(drawn.green() - primary.green()) <= 4
                     && qAbs(drawn.blue() - primary.blue()) <= 4,
             qPrintable(drawn.name()));
}

void tst_TabBar::shortLabel()
{
    SteppedScene scene(barQml({}, tabQml("T") + tabQml("Two")));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QVERIFY(Bar::label(bar.tab(0))->width() < 24);
    COMPARE_NEAR(bar.rect(bar.indicator()).width(), 24);
    COMPARE_NEAR(bar.rect(bar.indicator()).center().x(), 100);
}

static void wayRows()
{
    QTest::addColumn<bool>("secondary");
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<int>("milliseconds");
    for (const bool secondary : { false, true }) {
        for (const bool mirrored : { false, true }) {
            for (const auto &[from, to] : { std::pair(0, 1), std::pair(3, 0) }) {
                for (const int time : { 0, 40, 100, 220, 290 }) {
                    QTest::addRow("%s%s, %d to %d, %d ms", secondary ? "secondary" : "primary",
                                  mirrored ? " mirrored" : "", from, to, time)
                            << secondary << mirrored << from << to << time;
                }
            }
        }
    }
}

static QByteArray wayQml(bool secondary, bool mirrored, int from)
{
    return barQml(mirroredQml(mirrored) + "currentIndex: " + QByteArray::number(from)
                  + (secondary ? "; variant: TabBar.Secondary" : ""));
}

void tst_TabBar::indicatorOnTheWay_data()
{
    wayRows();
}

void tst_TabBar::indicatorOnTheWay()
{
    QFETCH(bool, secondary);
    QFETCH(bool, mirrored);
    QFETCH(int, from);
    QFETCH(int, to);
    QFETCH(int, milliseconds);
    SteppedScene scene(wayQml(secondary, mirrored, from));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QCOMPARE(bar.rect(bar.tab(0)).left(), mirrored ? 300.0 : 0.0);
    QVERIFY(!bar.moving());
    bar.choose(to);
    frame(scene);
    QVERIFY(bar.moving());
    scene.step(0);
    scene.step(milliseconds);
    const TabPosition at { TabMotion::valueAt(from, to, milliseconds), to, from, true };
    VERIFY_INDICATOR_AT(bar, at, secondary);
    // and then it rests
    scene.step(20);
    scene.step(300);
    QVERIFY(!bar.moving());
    VERIFY_INDICATOR_AT(bar, (TabPosition { double(to), to, to, false }), secondary);
}

void tst_TabBar::colorsOnTheWay_data()
{
    wayRows();
}

void tst_TabBar::colorsOnTheWay()
{
    QFETCH(bool, secondary);
    QFETCH(bool, mirrored);
    QFETCH(int, from);
    QFETCH(int, to);
    QFETCH(int, milliseconds);
    SteppedScene scene(wayQml(secondary, mirrored, from));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QColor rest = schemeColor(bar.item, QStringLiteral("onSurfaceVariant"));
    const QColor chosen =
            schemeColor(bar.item, QLatin1String(secondary ? "onSurface" : "primary"));
    bar.choose(to);
    frame(scene);
    scene.step(0);
    scene.step(milliseconds);
    const double share = std::abs(TabMotion::valueAt(from, to, milliseconds) - from)
            / std::abs(to - from);
    for (int i = 0; i < 4; ++i) {
        const double part = i == to ? share : i == from ? 1 - share : 0.0;
        QCOMPARE(drawn(Bar::color(bar.tab(i))),
                 drawn(Material3::mixColors(rest, chosen, part)));
    }
    scene.step(20);
    scene.step(300);
    for (int i = 0; i < 4; ++i)
        QCOMPARE(Bar::color(bar.tab(i)), i == to ? chosen : rest);
}

void tst_TabBar::changedOnTheWay_data()
{
    QTest::addColumn<bool>("secondary");
    QTest::addColumn<int>("next");
    for (const bool secondary : { false, true }) {
        const char *variant = secondary ? "secondary" : "primary";
        QTest::addRow("%s, back to where it came from", variant) << secondary << 0;
        QTest::addRow("%s, on to another one", variant) << secondary << 1;
        QTest::addRow("%s, further", variant) << secondary << 3;
    }
}

// The app writes currentIndex while the 300 ms still run: the value goes on from where it is,
// in 300 ms more, and the tab before is the one that was chosen last, not the one the
// indicator came from (tab_controller.dart:208-236)
void tst_TabBar::changedOnTheWay()
{
    QFETCH(bool, secondary);
    QFETCH(int, next);
    SteppedScene scene(wayQml(secondary, false, 0));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const QColor rest = schemeColor(bar.item, QStringLiteral("onSurfaceVariant"));
    const QColor chosen =
            schemeColor(bar.item, QLatin1String(secondary ? "onSurface" : "primary"));
    bar.choose(2);
    frame(scene);
    scene.step(0);
    scene.step(60);
    const double reached = TabMotion::valueAt(0, 2, 60);
    QVERIFY(reached > 0.3 && reached < 1.7);
    VERIFY_INDICATOR_AT(bar, (TabPosition { reached, 2, 0, true }), secondary);

    bar.choose(next);
    frame(scene);
    for (const int time : { 0, 100, 250 }) {
        const int before = time == 250 ? 100 : 0;
        scene.step(time - before);
        const TabPosition at { TabMotion::valueAt(reached, next, time), next, 2, true };
        VERIFY_INDICATOR_AT(bar, at, secondary);
        for (int i = 0; i < 4; ++i) {
            QCOMPARE(drawn(Bar::color(bar.tab(i))),
                     drawn(Material3::mixColors(rest, chosen, TabMotion::selectedShare(i, at))));
        }
    }
    QVERIFY(bar.moving());
    scene.step(60);
    QVERIFY(!bar.moving());
    VERIFY_INDICATOR_AT(bar, (TabPosition { double(next), next, next, false }), secondary);
}

void tst_TabBar::nothingMovesAtTheStart_data()
{
    QTest::addColumn<QByteArray>("properties");
    QTest::newRow("declared") << QByteArray("currentIndex: 2");
    QTest::newRow("in onCompleted") << QByteArray("Component.onCompleted: currentIndex = 2");
}

void tst_TabBar::nothingMovesAtTheStart()
{
    QFETCH(QByteArray, properties);
    SteppedScene scene(barQml(properties));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    QVERIFY(!bar.moving());
    frame(scene);
    QVERIFY(!bar.moving());
    VERIFY_INDICATOR_AT(bar, (TabPosition { 2, 2, 2, false }), false);
}

// At rest no animation runs. On the way the indicator and two labels change, no tab moves and no
// text is laid out anew.
void tst_TabBar::cost()
{
    SteppedScene scene(barQml({}));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QVERIFY(bar.item->findChildren<QAbstractAnimation *>().isEmpty());

    bar.choose(2);
    frame(scene);
    scene.step(0);
    scene.step(10);
    int layouts = 0;
    int moves = 0;
    Listener laidOut([&layouts] { ++layouts; });
    Listener moved([&moves] { ++moves; });
    std::vector<std::unique_ptr<QSignalSpy>> colors;
    for (int i = 0; i < 4; ++i) {
        QQuickItem *tab = bar.tab(i);
        QQuickItem *label = Bar::label(tab);
        QVERIFY(connect(label, SIGNAL(lineLaidOut(QQuickTextLine*)), &laidOut, SLOT(heard())));
        for (const QQuickItem *item : { tab, label }) {
            for (const char *signal : { SIGNAL(xChanged()), SIGNAL(yChanged()),
                                        SIGNAL(widthChanged()), SIGNAL(heightChanged()),
                                        SIGNAL(implicitWidthChanged()) })
                connect(item, signal, &moved, SLOT(heard()));
        }
        colors.push_back(std::make_unique<QSignalSpy>(label, SIGNAL(colorChanged())));
    }
    QSignalSpy indicator(bar.indicator(), &QQuickItem::xChanged);
    pass(scene, 100);
    QVERIFY(bar.moving());
    QCOMPARE(layouts, 0);
    QCOMPARE(moves, 0);
    QVERIFY(indicator.count() >= 9);
    QVERIFY(colors.at(0)->count() >= 5);
    QVERIFY(colors.at(2)->count() >= 5);
    QCOMPARE(colors.at(1)->count(), 0);
    QCOMPARE(colors.at(3)->count(), 0);
    // the listener does hear of a layout
    Bar::label(bar.tab(1))->setProperty("text", QStringLiteral("Other"));
    frame(scene);
    QVERIFY(layouts > 0);

    pass(scene, 300);
    QVERIFY(!bar.moving());
    indicator.clear();
    pass(scene, 50);
    QCOMPARE(indicator.count(), 0);
}

class CountingStrip : public TabStrip
{
public:
    int polishes = 0;

protected:
    void updatePolish() override
    {
        ++polishes;
        TabStrip::updatePolish();
    }
};

// A second strip on the bar, which counts
void tst_TabBar::noPolishOnTheWay()
{
    SteppedScene scene(barQml({}));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    CountingStrip strip;
    strip.setParentItem(bar.view()->property("contentItem").value<QQuickItem *>());
    strip.setBar(bar.item);
    strip.setView(bar.view());
    strip.setCurrentIndex(0);
    frame(scene);
    strip.setCurrentIndex(3);
    frame(scene);
    QVERIFY(strip.isAnimating());
    QVERIFY(strip.polishes >= 2);
    strip.polishes = 0;
    QSignalSpy moved(&strip, &TabStrip::indicatorChanged);
    pass(scene, 100);
    QVERIFY(strip.isAnimating());
    QVERIFY(moved.count() >= 9);
    QCOMPARE(strip.polishes, 0);
}

// What most tabs never show is made with the first need: the ink with a hover, a focus or a
// press, the icon with its name
void tst_TabBar::madeWhenNeeded()
{
    SteppedScene scene(barQml({}));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const auto ink = [&](int index) {
        return bar.tab(index)->property("background").value<QQuickItem *>();
    };
    for (int i = 0; i < 4; ++i) {
        QVERIFY(!ink(i));
        // the label and its line
        QCOMPARE(bar.tab(i)->childItems().size(), 1);
        QCOMPARE(bar.tab(i)->childItems().first()->childItems().size(), 1);
    }
    QTest::mouseMove(scene.root()->window(), QPoint(150, 20));
    QTRY_VERIFY(ink(1));
    QVERIFY(!ink(0));
    bar.tab(2)->forceActiveFocus(Qt::TabFocusReason);
    QVERIFY(ink(2));
    const QQuickItem *first = ink(1);
    QTest::mouseMove(scene.root()->window(), QPoint(150, 150));
    QTest::mouseMove(scene.root()->window(), QPoint(150, 22));
    QCOMPARE(ink(1), first);

    QVERIFY(!bar.tab(0)->property("iconItem").value<QQuickItem *>());
    QQmlProperty::write(bar.tab(0), QStringLiteral("icon.name"), QStringLiteral("album"));
    frame(scene);
    QVERIFY(bar.tab(0)->property("iconItem").value<QQuickItem *>());
    COMPARE_NEAR(bar.item->height(), 74);
    QQmlProperty::write(bar.tab(0), QStringLiteral("icon.name"), QString());
    frame(scene);
    QVERIFY(!bar.tab(0)->property("iconItem").value<QQuickItem *>());
    COMPARE_NEAR(bar.item->height(), 48);
}

void tst_TabBar::ownBackground()
{
    SteppedScene scene(barQml({}, tabQml("One", "background: Rectangle { objectName: \"own\" }")));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    bar.tab(0)->forceActiveFocus(Qt::TabFocusReason);
    QCOMPARE(bar.tab(0)->property("background").value<QQuickItem *>(),
             scene.find(QStringLiteral("own")));
}

// What the ink of a tab shows at a moment: its two layers
struct InkFrame
{
    QList<QVariant> values;
    bool operator==(const InkFrame &other) const { return values == other.values; }
};

static InkFrame inkOf(const QQuickItem *tab)
{
    InkFrame frame;
    const auto *ink = tab->property("background").value<QQuickItem *>();
    if (!ink)
        return frame;
    for (const char *name : { "stateLayer", "pressLayer" }) {
        const auto *layer = ink->property(name).value<QQuickItem *>();
        const auto *features = layer->findChild<InkFeatures *>();
        frame.values << layer->property("color") << features->isDrawn()
                     << features->highlightOpacity() << features->ripple0()
                     << features->ripple1() << features->ripple2() << layer->size();
    }
    return frame;
}

enum class First { MouseHover, MousePress, FingerPress, ShortTap, Focus, Space, Return };
Q_DECLARE_METATYPE(First)

void tst_TabBar::firstInk_data()
{
    QTest::addColumn<First>("first");
    QTest::addColumn<bool>("dark");
    const std::pair<const char *, First> rows[] = {
        { "hover", First::MouseHover }, { "press of a mouse", First::MousePress },
        { "press of a finger", First::FingerPress }, { "short tap", First::ShortTap },
        { "focus", First::Focus }, { "space", First::Space }, { "return", First::Return },
    };
    for (const auto &[name, first] : rows) {
        QTest::addRow("%s", name) << first << false;
        // the theme changes before the ink is made
        QTest::addRow("%s, theme changed", name) << first << true;
    }
}

// The ink of a tab is made with the first need and shows with it what that of a tab that has
// its ink already shows: from the same moment, at the same place, in the same colors
void tst_TabBar::firstInk()
{
    QFETCH(First, first);
    QFETCH(bool, dark);
    static QPointingDevice *touch = QTest::createTouchDevice();
    QList<InkFrame> shown[2];
    for (const bool made : { false, true }) {
        QCursor::setPos(790, 790);
        SteppedScene scene(barQml({}));
        QVERIFY(scene.isValid());
        frame(scene);
        const Bar bar(scene);
        QQuickItem *tab = bar.tab(2);
        QQuickWindow *window = scene.root()->window();
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        if (made) {
            tab->forceActiveFocus(Qt::TabFocusReason);
            QVERIFY(!inkOf(tab).values.isEmpty());
            tab->setFocus(false);
            pass(scene, 600);
        }
        if (dark) {
            QQmlProperty::write(scene.root(), QStringLiteral("Theme.brightness"), 2,
                                qmlContext(scene.root()));
            frame(scene);
            QCOMPARE(schemeColor(bar.item, QStringLiteral("primary")), QColor("#ffd0bcff"));
        }
        QCOMPARE(inkOf(tab).values.isEmpty(), !made);
        if (made)
            QVERIFY(!inkOf(tab).values.at(1).toBool() && !inkOf(tab).values.at(8).toBool());

        const QPoint at(231, 13);
        const auto record = [&](int milliseconds) {
            shown[made] << inkOf(tab);
            for (int time = 0; time < milliseconds; time += 10) {
                scene.step(10);
                frame(scene);
                shown[made] << inkOf(tab);
            }
        };
        scene.step(0);
        switch (first) {
        case First::MouseHover:
            QTest::mouseMove(window, at);
            frame(scene);
            record(80);
            QTest::mouseMove(window, QPoint(231, 120));
            frame(scene);
            break;
        case First::MousePress:
            // it comes in and presses between two frames
            // (from elsewhere: Qt drops a move to where the pointer was in the last window)
            QTest::mouseMove(window, QPoint(231, 120));
            QTest::mouseMove(window, at);
            QTest::mousePress(window, Qt::LeftButton, {}, at);
            record(150);
            QTest::mouseRelease(window, Qt::LeftButton, {}, at);
            break;
        case First::FingerPress:
            QTest::touchEvent(window, touch).press(0, at, window);
            record(150);
            QTest::touchEvent(window, touch).release(0, at, window);
            break;
        case First::ShortTap:
            QTest::touchEvent(window, touch).press(0, at, window);
            QTest::touchEvent(window, touch).release(0, at, window);
            break;
        case First::Focus:
            tab->forceActiveFocus(Qt::TabFocusReason);
            record(80);
            tab->setFocus(false);
            break;
        case First::Space:
            tab->forceActiveFocus(Qt::TabFocusReason);
            QTest::keyPress(window, Qt::Key_Space);
            record(150);
            QTest::keyRelease(window, Qt::Key_Space);
            break;
        case First::Return:
            tab->forceActiveFocus(Qt::TabFocusReason);
            QTest::keyClick(window, Qt::Key_Return);
            break;
        }
        record(420);
        SKIP_IF_ACTIVATION_LOST(scene);
    }
    QCOMPARE(shown[0].size(), shown[1].size());
    // there is something to see, from the first step on
    const auto visible = [](const InkFrame &ink) {
        return ink.values.at(2).toReal() > 0 || ink.values.at(9).toReal() > 0
                || ink.values.at(10).value<QVector4D>().w() > 0;
    };
    QVERIFY(visible(shown[0].at(2)));
    for (qsizetype i = 0; i < shown[0].size(); ++i) {
        for (qsizetype value = 0; value < shown[1].at(i).values.size(); ++value) {
            QVERIFY2(shown[0].at(i).values.value(value) == shown[1].at(i).values.at(value),
                     qPrintable(QStringLiteral("frame %1, value %2: %3, %4").arg(i).arg(value)
                                        .arg(shown[0].at(i).values.value(value).toString(),
                                             shown[1].at(i).values.at(value).toString())));
        }
    }
}

// A tab that is disabled shows nothing, and has its ink when it is enabled below the mouse
void tst_TabBar::disabledBeforeTheFirstInk()
{
    SteppedScene scene(barQml({}));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QQuickItem *tab = bar.tab(2);
    QQuickWindow *window = scene.root()->window();
    tab->setEnabled(false);
    QTest::mouseMove(window, QPoint(250, 20));
    frame(scene);
    QTest::mouseClick(window, Qt::LeftButton, {}, QPoint(250, 20));
    QVERIFY(inkOf(tab).values.isEmpty());
    QCOMPARE(bar.index(), 0);
    tab->setEnabled(true);
    QVERIFY(!inkOf(tab).values.isEmpty());
    pass(scene, 80);
    QVERIFY(inkOf(tab).values.at(2).toReal() > 0);
    tab->setEnabled(false);
    pass(scene, 80);
    QCOMPARE(inkOf(tab).values.at(2).toReal(), 0.0);
}

void tst_TabBar::pointer_data()
{
    QTest::addColumn<bool>("finger");
    QTest::newRow("mouse") << false;
    QTest::newRow("finger") << true;
}

void tst_TabBar::pointer()
{
    QFETCH(bool, finger);
    SteppedScene scene(barQml({}));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QQuickWindow *window = scene.root()->window();
    QSignalSpy clicked(bar.tab(2), SIGNAL(clicked()));
    static QPointingDevice *touch = QTest::createTouchDevice();
    const QPoint at(250, 20);
    if (finger) {
        QTest::touchEvent(window, touch).press(0, at, window);
        QCOMPARE(bar.index(), 0);
        QTest::touchEvent(window, touch).release(0, at, window);
    } else {
        QTest::mousePress(window, Qt::LeftButton, {}, at);
        QCOMPARE(bar.index(), 0);
        QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(clicked.count(), 1);
    QCOMPARE(bar.index(), 2);
    for (int i = 0; i < 4; ++i)
        QCOMPARE(bar.tab(i)->property("checked").toBool(), i == 2);
    QVERIFY(!bar.tab(2)->hasActiveFocus());
    frame(scene);
    QVERIFY(bar.moving());
    // the chosen tab again: clicked, and nothing else (_handleTap)
    pass(scene, 320);
    QTest::mouseClick(window, Qt::LeftButton, {}, at);
    QCOMPARE(clicked.count(), 2);
    QCOMPARE(bar.index(), 2);
    frame(scene);
    QVERIFY(!bar.moving());
}

void tst_TabBar::aPressIsNoChoice()
{
    SteppedScene scene(barQml({}));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QQuickWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, {}, QPoint(250, 20));
    QTest::mouseMove(window, QPoint(250, 150));
    QTest::mouseRelease(window, Qt::LeftButton, {}, QPoint(250, 150));
    QCOMPARE(bar.index(), 0);
}

static auto fullKeyboardAccess()
{
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);
    return qScopeGuard([hints, before] { hints->setTabFocusBehavior(before); });
}

void tst_TabBar::keyboard()
{
    const auto restore = fullKeyboardAccess();
    SteppedScene scene(barQml({}));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    bar.tab(0)->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(bar.tab(1)->hasActiveFocus());
    QVERIFY(bar.tab(1)->property("visualFocus").toBool());
    QCOMPARE(bar.index(), 0);
    QTest::keyClick(window, Qt::Key_Space);
    QCOMPARE(bar.index(), 1);
    QTest::keyClick(window, Qt::Key_Tab);
    QTest::keyClick(window, Qt::Key_Return);
    QCOMPARE(bar.index(), 2);
    QTest::keyClick(window, Qt::Key_Tab);
    QTest::keyClick(window, Qt::Key_Enter);
    QCOMPARE(bar.index(), 3);
    QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
    QVERIFY(bar.tab(2)->hasActiveFocus());
}

void tst_TabBar::arrowKeys_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::newRow("left to right") << false;
    QTest::newRow("right to left") << true;
}

// They move the focus to the tab beside and choose nothing (flutter 3.47.9:
// widgets/app.dart:1277-1282)
void tst_TabBar::arrowKeys()
{
    QFETCH(bool, mirrored);
    SteppedScene scene(barQml(mirroredQml(mirrored),
                              tabQml("One") + tabQml("Two", "enabled: false") + tabQml("Three")));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    const Qt::Key forward = mirrored ? Qt::Key_Left : Qt::Key_Right;
    const Qt::Key back = mirrored ? Qt::Key_Right : Qt::Key_Left;
    bar.tab(0)->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(window, forward);
    QVERIFY(bar.tab(2)->hasActiveFocus());
    QVERIFY(bar.tab(2)->property("visualFocus").toBool());
    QTest::keyClick(window, forward);
    QVERIFY(bar.tab(2)->hasActiveFocus());
    QTest::keyClick(window, back);
    QVERIFY(bar.tab(0)->hasActiveFocus());
    QCOMPARE(bar.index(), 0);
}

// A word that is being composed is in the field's text when the index changes
void tst_TabBar::composedWord()
{
    auto *const before = ComposedText::commitOnPlatform;
    const auto restore = qScopeGuard([before] { ComposedText::commitOnPlatform = before; });
    ComposedText::commitOnPlatform = [] {
        QInputMethodEvent event;
        event.setCommitString(QStringLiteral("two"));
        QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
    };
    SteppedScene scene("Item { width: 400; height: 200\n"
                       "TabBar { objectName: \"bar\"; width: 400\n"
                       + fourTabs
                       + "}\nTextField { objectName: \"field\"; y: 80; width: 300; text: \"one \";"
                         " releaseFocusOnPressOutside: false } }");
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QQuickItem *field = scene.find(QStringLiteral("field"));
    for (const bool key : { false, true }) {
        bar.choose(0);
        field->setProperty("text", QStringLiteral("one "));
        field->forceActiveFocus();
        field->setProperty("cursorPosition", 4);
        QInputMethodEvent compose(QStringLiteral("two"), {});
        QCoreApplication::sendEvent(field, &compose);
        QStringList read;
        Listener listener([&read, field] { read << field->property("text").toString(); });
        QVERIFY(connect(bar.item, SIGNAL(currentIndexChanged()), &listener, SLOT(heard())));
        QVERIFY(connect(bar.tab(2), SIGNAL(toggled()), &listener, SLOT(heard())));
        QVERIFY(connect(bar.tab(2), SIGNAL(clicked()), &listener, SLOT(heard())));
        if (key)
            QVERIFY(QMetaObject::invokeMethod(bar.tab(2), "click"));
        else
            QTest::mouseClick(window, Qt::LeftButton, {}, QPoint(250, 20));
        QCOMPARE(read, QStringList(3, QStringLiteral("one two")));
        QVERIFY(field->hasActiveFocus());
    }
}

void tst_TabBar::overlayColors_data()
{
    QTest::addColumn<bool>("secondary");
    QTest::addColumn<bool>("chosen");
    QTest::addColumn<QString>("overlay");
    QTest::addColumn<QString>("pressed");
    const QString primary = QStringLiteral("primary");
    const QString onSurface = QStringLiteral("onSurface");
    // generated/tabs_defaults_m3.g.dart:43-68, 122-147
    QTest::newRow("primary, chosen") << false << true << primary << primary;
    QTest::newRow("primary, other") << false << false << onSurface << primary;
    QTest::newRow("secondary, chosen") << true << true << onSurface << onSurface;
    QTest::newRow("secondary, other") << true << false << onSurface << onSurface;
}

void tst_TabBar::overlayColors()
{
    QFETCH(bool, secondary);
    QFETCH(bool, chosen);
    QFETCH(QString, overlay);
    QFETCH(QString, pressed);
    SteppedScene scene(barQml(secondary ? "variant: TabBar.Secondary" : ""));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const int index = chosen ? 0 : 2;
    QQuickItem *tab = bar.tab(index);
    QQuickWindow *window = scene.root()->window();
    const QPoint at = bar.rect(tab).center().toPoint() + QPoint(20, 3);
    QTest::mouseMove(window, at);
    QTRY_VERIFY(tab->property("background").value<QQuickItem *>());
    auto *ink = tab->property("background").value<QQuickItem *>();
    auto *layer = ink->property("stateLayer").value<QQuickItem *>();
    auto *pressLayer = ink->property("pressLayer").value<QQuickItem *>();
    QVERIFY(layer->property("hovered").toBool());
    QCOMPARE(layer->property("color").value<QColor>(), schemeColor(bar.item, overlay));
    QCOMPARE(pressLayer->property("color").value<QColor>(), schemeColor(bar.item, pressed));
    COMPARE_NEAR(layer->property("hoverOpacity").toReal(), 0.08);
    COMPARE_NEAR(layer->property("focusOpacity").toReal(), 0.1);
    COMPARE_NEAR(pressLayer->property("pressedOpacity").toReal(), 0.1);
    // the whole tab
    QCOMPARE(bar.rect(layer), bar.rect(tab));
    QCOMPARE(bar.rect(pressLayer), bar.rect(tab));
    // the ripple begins where the press is
    QTest::mousePress(window, Qt::LeftButton, {}, at);
    QVERIFY(pressLayer->property("pressed").toBool());
    COMPARE_NEAR(pressLayer->property("pressX").toReal(), tab->width() / 2 + 20);
    QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    QVERIFY(!pressLayer->property("pressed").toBool());
    // and leaves with the mouse
    QTest::mouseMove(window, QPoint(200, 150));
    QTRY_VERIFY(!layer->property("hovered").toBool());
}

void tst_TabBar::tabsJoin()
{
    SteppedScene scene(barQml("currentIndex: 1"));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const auto add = [&](int index) {
        QQmlComponent component(qmlEngine(bar.item));
        component.setData("import QtQuick\nimport Material3\nTabButton { text: \"New\" }", QUrl());
        auto *tab = qobject_cast<QQuickItem *>(component.create());
        tab->setParent(bar.item);
        QMetaObject::invokeMethod(bar.item, "insertItem", Q_ARG(int, index),
                                  Q_ARG(QQuickItem *, tab));
    };
    add(4);
    frame(scene);
    QCOMPARE(bar.count(), 5);
    QCOMPARE(bar.rect(bar.tab(4)), QRectF(320, 0, 80, 48));
    QVERIFY(!bar.moving());
    VERIFY_INDICATOR_AT(bar, (TabPosition { 1, 1, 1, false }), false);
    QCOMPARE(Bar::color(bar.tab(4)), schemeColor(bar.item, QStringLiteral("onSurfaceVariant")));

    // before the chosen one: it stays the chosen one, as with Qt's styles
    const QQuickItem *chosen = bar.tab(1);
    add(0);
    frame(scene);
    QVERIFY(!bar.moving());
    const int index = bar.index();
    QCOMPARE(index, 2);
    QCOMPARE(bar.tab(index), chosen);
    for (int i = 0; i < bar.count(); ++i)
        QCOMPARE(bar.tab(i)->property("checked").toBool(), i == index);
    VERIFY_INDICATOR_AT(bar, (TabPosition { double(index), index, index, false }), false);
}

void tst_TabBar::tabsLeave_data()
{
    QTest::addColumn<int>("chosen");
    QTest::addColumn<int>("leaves");
    QTest::addColumn<int>("then");
    QTest::newRow("another, behind") << 1 << 3 << 1;
    // the same tab is chosen, at another index: nothing moves
    QTest::newRow("another, before") << 2 << 0 << 1;
    QTest::newRow("the chosen one") << 2 << 2 << 1;
    QTest::newRow("the chosen last one") << 3 << 3 << 2;
    // the tab behind it takes its index
    QTest::newRow("the chosen first one") << 0 << 0 << 0;
}

void tst_TabBar::tabsLeave()
{
    QFETCH(int, chosen);
    QFETCH(int, leaves);
    QFETCH(int, then);
    SteppedScene scene(barQml("currentIndex: " + QByteArray::number(chosen)));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QMetaObject::invokeMethod(bar.item, "removeItem", Q_ARG(QQuickItem *, bar.tab(leaves)));
    frame(scene);
    QCOMPARE(bar.count(), 3);
    QCOMPARE(bar.index(), then);
    QVERIFY(!bar.moving());
    VERIFY_INDICATOR_AT(bar, (TabPosition { double(then), then, then, false }), false);
    for (int i = 0; i < 3; ++i) {
        QCOMPARE(bar.tab(i)->property("checked").toBool(), i == then);
        QCOMPARE(Bar::color(bar.tab(i)),
                 schemeColor(bar.item, i == then ? QStringLiteral("primary")
                                                 : QStringLiteral("onSurfaceVariant")));
    }
    // all of them, down to none
    while (bar.count() > 0)
        QMetaObject::invokeMethod(bar.item, "removeItem", Q_ARG(QQuickItem *, bar.tab(0)));
    frame(scene);
    QVERIFY(!bar.indicator());
}

void tst_TabBar::tabsLeaveOnTheWay()
{
    SteppedScene scene(barQml({}));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    bar.choose(3);
    frame(scene);
    scene.step(0);
    scene.step(60);
    QVERIFY(bar.moving());
    QMetaObject::invokeMethod(bar.item, "removeItem", Q_ARG(QQuickItem *, bar.tab(3)));
    frame(scene);
    QVERIFY(!bar.moving());
    VERIFY_INDICATOR_AT(bar, (TabPosition { 2, 2, 2, false }), false);
}

void tst_TabBar::repeater()
{
    SteppedScene scene(barQml("currentIndex: 1; property int wanted: 2\n"
                              "onWantedChanged: { while (tabs.count < wanted)\n"
                              "tabs.append({ tab: tabs.count });\n"
                              "while (tabs.count > wanted) tabs.remove(tabs.count - 1) }",
                              "Repeater { model: ListModel { id: tabs\n"
                              "ListElement { tab: 0 } ListElement { tab: 1 } }\n"
                              "TabButton { required property int index\n"
                              "text: \"Tab \" + index } }"));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QCOMPARE(bar.count(), 2);
    QCOMPARE(bar.rect(bar.tab(1)), QRectF(200, 0, 200, 48));
    bar.item->setProperty("wanted", 4);
    frame(scene);
    QCOMPARE(bar.count(), 4);
    QCOMPARE(bar.rect(bar.tab(3)), QRectF(300, 0, 100, 48));
    VERIFY_INDICATOR_AT(bar, (TabPosition { 1, 1, 1, false }), false);
    bar.item->setProperty("wanted", 1);
    frame(scene);
    QCOMPARE(bar.index(), 0);
    QVERIFY(!bar.moving());
    VERIFY_INDICATOR_AT(bar, (TabPosition { 0, 0, 0, false }), false);
}

void tst_TabBar::scrollableLayout_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<bool>("few");
    QTest::newRow("left to right") << false << false;
    QTest::newRow("right to left") << true << false;
    QTest::newRow("left to right, fits") << false << true;
    QTest::newRow("right to left, fits") << true << true;
}

void tst_TabBar::scrollableLayout()
{
    QFETCH(bool, mirrored);
    QFETCH(bool, few);
    const QByteArray tabs = few ? tabQml("One") + tabQml("T") : manyTabs();
    SteppedScene scene(barQml("scrollable: true; " + mirroredQml(mirrored), tabs));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    // the first begins 52 after the start, each as wide as its label and 32
    qreal edge = mirrored ? 400 - 52 : 52;
    qreal width = 0;
    for (int i = 0; i < bar.count(); ++i) {
        const QRectF box = bar.rect(bar.tab(i));
        COMPARE_NEAR(box.width(), Bar::label(bar.tab(i))->width() + 32);
        COMPARE_NEAR(mirrored ? box.right() : box.left(), edge);
        edge += mirrored ? -box.width() : box.width();
        width += box.width();
    }
    COMPARE_NEAR(bar.view()->property("contentWidth").toReal(), width);
    COMPARE_NEAR(bar.item->implicitWidth(), width + 52);
    VERIFY_INDICATOR_AT(bar, (TabPosition { 0, 0, 0, false }), false);
    // the divider below the whole bar, which does not scroll
    QCOMPARE(bar.rect(bar.part("dividerItem")), QRectF(0, 47, 400, 1));
    bar.view()->setProperty("contentX", bar.contentX() + 30);
    QCOMPARE(bar.rect(bar.part("dividerItem")), QRectF(0, 47, 400, 1));
}

// The place of a tab as the source computes it: 52 beyond the middle of the bar, unless an
// end stops it (tabs.dart:1892-1908)
static qreal restOf(const Bar &bar, int index)
{
    const QQuickItem *view = bar.view();
    const qreal origin = view->property("originX").toReal();
    const qreal first = origin - view->property("leftMargin").toReal();
    const qreal last = origin + view->property("contentWidth").toReal()
            + view->property("rightMargin").toReal() - view->width();
    const QQuickItem *tab = bar.tab(index);
    const qreal place = tab->x() + tab->width() / 2 - view->width() / 2
            + (bar.mirrored() ? 52 : -52);
    return qMax(first, qMin(place, last));
}

void tst_TabBar::rollsToTheChosenTab_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<int>("index");
    QTest::addColumn<bool>("between");
    for (const bool mirrored : { false, true }) {
        const char *direction = mirrored ? "right to left" : "left to right";
        QTest::addRow("%s, middle", direction) << mirrored << 6 << true;
        QTest::addRow("%s, near the start", direction) << mirrored << 1 << false;
        QTest::addRow("%s, the last", direction) << mirrored << 11 << false;
    }
}

void tst_TabBar::rollsToTheChosenTab()
{
    QFETCH(bool, mirrored);
    QFETCH(int, index);
    QFETCH(bool, between);
    SteppedScene scene(barQml("scrollable: true; " + mirroredQml(mirrored), manyTabs()));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    const qreal start = bar.contentX();
    const qreal rest = restOf(bar, index);
    bar.choose(index);
    frame(scene);
    scene.step(0);
    scene.step(100);
    const qreal share = TabMotion::curve.transform(100.0 / 300.0);
    COMPARE_NEAR(bar.contentX(), start + (rest - start) * share);
    pass(scene, 250);
    COMPARE_NEAR(bar.contentX(), rest);
    // where the tab is on the screen
    if (between) {
        COMPARE_NEAR(bar.rect(bar.tab(index)).center().x(), mirrored ? 200 - 52 : 200 + 52);
    }
    const QRectF box = bar.rect(bar.tab(index));
    QVERIFY(box.left() >= 0 && box.right() <= 400);
}

void tst_TabBar::startsAtTheChosenTab_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::newRow("left to right") << false;
    QTest::newRow("right to left") << true;
}

void tst_TabBar::startsAtTheChosenTab()
{
    QFETCH(bool, mirrored);
    SteppedScene scene(barQml("scrollable: true; currentIndex: 7; " + mirroredQml(mirrored),
                              manyTabs()));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    COMPARE_NEAR(bar.contentX(), restOf(bar, 7));
    VERIFY_INDICATOR_AT(bar, (TabPosition { 7, 7, 7, false }), false);
}

void tst_TabBar::anotherWriterEndsTheRoll()
{
    SteppedScene scene(barQml("scrollable: true", manyTabs()));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    bar.choose(8);
    frame(scene);
    pass(scene, 100);
    const qreal reached = bar.contentX();
    QVERIFY(reached > -52);
    bar.view()->setProperty("contentX", reached - 20.5);
    pass(scene, 250);
    COMPARE_NEAR(bar.contentX(), reached - 20.5);
    // and the indicator has arrived all the same
    QVERIFY(!bar.moving());
    VERIFY_INDICATOR_AT(bar, (TabPosition { 8, 8, 8, false }), false);
}

// A scroller of the app's: it sets interactive to false and writes contentX. Nobody else
// writes it but a new index, whose roll that scroller may end.
void tst_TabBar::onlyTheAppsScrollerMovesTheView()
{
    SteppedScene scene(barQml("scrollable: true; currentIndex: 5", manyTabs()));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    bar.view()->setProperty("interactive", false);
    const auto scroll = [&](qreal place) {
        bar.view()->setProperty("contentX", place);
        frame(scene);
        pass(scene, 50);
    };
    scroll(33.25);
    COMPARE_NEAR(bar.contentX(), 33.25);
    // Away from the chosen tab, and it stays there. A whole number: Qt puts the content of a
    // Flickable on one when its width changes (Qt 6.11.3: qquickflickable.cpp, fixup())
    scroll(33);
    QCOMPARE(bar.view()->property("currentIndex").toInt(), -1);

    QSignalSpy moved(bar.view(), SIGNAL(contentXChanged()));
    // a text, a color, the theme: no reason to scroll
    bar.item->setProperty("variant", 1);
    frame(scene);
    // a tab behind what shows joins and leaves
    QQmlComponent component(qmlEngine(bar.item));
    component.setData("import QtQuick\nimport Material3\nTabButton { text: \"New\" }", QUrl());
    auto *tab = qobject_cast<QQuickItem *>(component.create());
    QMetaObject::invokeMethod(bar.item, "addItem", Q_ARG(QQuickItem *, tab));
    frame(scene);
    pass(scene, 50);
    QMetaObject::invokeMethod(bar.item, "removeItem", Q_ARG(QQuickItem *, bar.tab(12)));
    frame(scene);
    pass(scene, 50);
    QCOMPARE(moved.count(), 0);
    COMPARE_NEAR(bar.contentX(), 33);

    // the first tab leaves, the chosen one stays chosen: what shows stays where it is, Qt moves
    // the begin of the content
    const qreal place = bar.rect(bar.tab(3)).left();
    QMetaObject::invokeMethod(bar.item, "removeItem", Q_ARG(QQuickItem *, bar.tab(0)));
    frame(scene);
    pass(scene, 50);
    QCOMPARE(bar.index(), 4);
    QCOMPARE(moved.count(), 0);
    COMPARE_NEAR(bar.rect(bar.tab(2)).left(), place);
    // the scroller goes on
    scroll(41.5);
    COMPARE_NEAR(bar.contentX(), 41.5);
    const qreal last = bar.view()->property("originX").toReal()
            + bar.view()->property("contentWidth").toReal() - 400;
    scroll(last);
    COMPARE_NEAR(bar.contentX(), last);
}

void tst_TabBar::focusShowsTheTab()
{
    const auto restore = fullKeyboardAccess();
    SteppedScene scene(barQml("scrollable: true", manyTabs()));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    bar.tab(0)->forceActiveFocus(Qt::TabFocusReason);
    for (int i = 1; i < 12; ++i) {
        QTest::keyClick(window, Qt::Key_Tab);
        QVERIFY(bar.tab(i)->hasActiveFocus());
        const QRectF box = bar.rect(bar.tab(i));
        QVERIFY2(box.left() >= -tolerance && box.right() <= 400 + tolerance,
                 qPrintable(QString::number(i)));
    }
    QCOMPARE(bar.index(), 0);
}

void tst_TabBar::fingerDragsTheRow_data()
{
    QTest::addColumn<bool>("finger");
    QTest::addColumn<bool>("inAPage");
    QTest::newRow("finger") << true << false;
    QTest::newRow("finger, in a page that scrolls") << true << true;
    QTest::newRow("mouse") << false << false;
}

// A finger drags the row and chooses no tab by that; a mouse does not drag it
void tst_TabBar::fingerDragsTheRow()
{
    QFETCH(bool, finger);
    QFETCH(bool, inAPage);
    QByteArray qml = barQml("scrollable: true", manyTabs());
    if (inAPage) {
        qml = "Item { width: 400; height: 200\nFlickable { anchors.fill: parent; contentHeight: 900\n"
                + qml + "} }";
    }
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    frame(scene);
    frame(scene);
    const Bar bar(scene);
    const auto *view = bar.part("contentItem");
    const qreal before = view->property("contentX").toReal();
    QQuickWindow *window = scene.root()->window();
    static QPointingDevice *touch = QTest::createTouchDevice();
    QPoint at(300, 20);
    if (finger)
        QTest::touchEvent(window, touch).press(0, at, window);
    else
        QTest::mousePress(window, Qt::LeftButton, {}, at);
    for (int i = 0; i < 20; ++i) {
        at.rx() -= 8;
        if (finger)
            QTest::touchEvent(window, touch).move(0, at, window);
        else
            QTest::mouseMove(window, at);
        frame(scene);
        scene.step(16);
    }
    const qreal dragged = view->property("contentX").toReal() - before;
    if (finger)
        QTest::touchEvent(window, touch).release(0, at, window);
    else
        QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    SKIP_IF_ACTIVATION_LOST(scene);
    if (finger)
        QVERIFY2(dragged > 100, qPrintable(QString::number(dragged)));
    else
        QCOMPARE(dragged, 0.0);
    QCOMPARE(bar.index(), 0);
}

void tst_TabBar::switchedToScrollable()
{
    SteppedScene scene(barQml("currentIndex: 2"));
    QVERIFY(scene.isValid());
    frame(scene);
    const Bar bar(scene);
    bar.item->setProperty("scrollable", true);
    frame(scene);
    COMPARE_NEAR(bar.tab(0)->width(), Bar::label(bar.tab(0))->width() + 32);
    VERIFY_INDICATOR_AT(bar, (TabPosition { 2, 2, 2, false }), false);
    bar.item->setProperty("scrollable", false);
    frame(scene);
    for (int i = 0; i < 4; ++i)
        QCOMPARE(bar.rect(bar.tab(i)), QRectF(i * 100, 0, 100, 48));
    VERIFY_INDICATOR_AT(bar, (TabPosition { 2, 2, 2, false }), false);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TabBar>(argc, argv);
}

#include "tst_tabbar.moc"
