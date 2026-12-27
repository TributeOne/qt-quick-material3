// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "fabmenu/fabmenustagger.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtQml/QQmlProperty>
#include <QtGui/QColor>

#include <cmath>
#include <memory>
#include <optional>
#include <vector>

using Material3::FabMenuStagger;
using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;

// What moves in a ToggleFloatingActionButton and a FloatingActionButtonMenu, as numbers on
// the stepped clock (ink/steppedscene.h), against the closed form of the springs
// (spring/springsimulation.h), in both motion schemes and both levels of the style:
// - the checked progress of the button by the fast spatial spring (compose material3:
//   FloatingActionButtonMenu.kt:456-461), with the size, the corners, the color and the icon
//   that follow it (:517-563, 580-655); a new end keeps the velocity (animateFloatAsState);
// - the count of the stagger by the slow effects spring with the threshold 1 (:205-218,
//   253-261; fabmenustagger.h), and with it each item's width by the fast spatial spring and
//   its opacity by the fast effects spring (:339-376, 384-393), each from the moment the
//   count reaches the item; a new end keeps the velocity of each.
class tst_FabMenuSpring : public QObject
{
    Q_OBJECT

private slots:
    void toggleProgress_data();
    void toggleProgress();
    void toggleGoesBeyondItsEnds();
    void toggleTurnsRound_data();
    void toggleTurnsRound();
    void toggleUnseenIsThereAtOnce();
    void itemsComeOneAfterTheOther_data();
    void itemsComeOneAfterTheOther();
    void placesOnTheWay_data();
    void placesOnTheWay();
    void itemsGo();
    void itemFadesAsOnePicture();
    void itemThatLeavesOnTheWay();
    void itemDestroyedWhileItFades();
    void collapsedOnTheWay_data();
    void collapsedOnTheWay();
    void sizeOfTheMenuOnTheWay();
    void anItemMoreWhileExpanded();
    void unseenIsThereAtOnce();
    void destroyedOnTheWay();
};

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const double a = (actual);                                                            \
        const double e = (expected);                                                          \
        QVERIFY2(std::abs(a - e) < 1e-9,                                                      \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a, 0, 'g', 12)              \
                                    .arg(e, 0, 'g', 12)));                                    \
    } while (false)

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50, 8, 8, 8, 40 };

static double lerp(double a, double b, double t)
{
    return a + (b - a) * t;
}

// The rows of both levels and both schemes: a theme, and whether its scheme is the standard
// one. The component is the same in both levels and asks Springs::motionScheme().
static void schemeRows()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<bool>("standard");
    QTest::newRow("expressive") << QByteArray("Theme.styleVariant: Theme.Material3Expressive; ")
                                << false;
    QTest::newRow("expressive, standard scheme")
            << QByteArray("Theme.styleVariant: Theme.Material3Expressive; "
                          "Theme.motionScheme: Theme.StandardMotion; ")
            << true;
    QTest::newRow("material 3") << QByteArray() << true;
    QTest::newRow("material 3, expressive scheme")
            << QByteArray("Theme.motionScheme: Theme.ExpressiveMotion; ") << false;
}

static SpringDescription fastSpatial(bool standard)
{
    return standard ? Springs::standardFastSpatial : Springs::expressiveFastSpatial;
}

static SpringDescription fastEffects(bool standard)
{
    return standard ? Springs::standardFastEffects : Springs::expressiveFastEffects;
}

static SpringDescription slowEffects(bool standard)
{
    return standard ? Springs::standardSlowEffects : Springs::expressiveSlowEffects;
}

// A medium toggle button alone: 80 wide and high, corners of 20, an icon of 28
struct Toggle
{
    explicit Toggle(const QByteArray &theme, const QByteArray &more = QByteArray())
        : scene("Item { width: 200; height: 200; " + theme
                + "\nToggleFloatingActionButton { objectName: \"fab\"; x: 20; y: 20\n"
                  "sizeVariant: ToggleFloatingActionButton.Medium; icon.name: \"add\"\n"
                  "checkedIconName: \"close\"; text: \"Toggle\"; "
                + more + " } }")
        , fab(scene.find(QStringLiteral("fab")))
    {
        scene.step(0);
        scene.step(16);
    }
    QQuickItem *container() const { return fab->property("background").value<QQuickItem *>(); }
    QQuickItem *icon() const { return fab->property("iconItem").value<QQuickItem *>(); }
    double progress() const { return fab->property("checkedProgress").toDouble(); }
    void check(bool checked) const { fab->setProperty("checked", checked); }
    bool moving() const { return fab->property("moving").toBool(); }

    SteppedScene scene;
    QQuickItem *fab;
};

void tst_FabMenuSpring::toggleProgress_data()
{
    schemeRows();
}

void tst_FabMenuSpring::toggleProgress()
{
    QFETCH(QByteArray, theme);
    QFETCH(bool, standard);
    Toggle t(theme);
    QVERIFY(t.fab && t.container() && t.icon());
    QCOMPARE(t.progress(), 0.0);
    QCOMPARE(t.container()->width(), 80.0);
    t.check(true);
    QVERIFY(t.moving());
    // nothing at the event itself
    QCOMPARE(t.progress(), 0.0);
    // MotionSchemeKeyTokens.FastSpatial (FloatingActionButtonMenu.kt:460)
    const SpringSimulation spring(fastSpatial(standard), 0.0, 1.0, 0.0, true);
    const QColor from = t.container()->property("color").value<QColor>();
    t.scene.step(0);
    int at = 0;
    for (int step : steps) {
        t.scene.step(step);
        at += step;
        const double p = spring.x(at / 1000.0);
        COMPARE_NEAR(t.progress(), p);
        // containerSize: 80 to 56 (:586-593, 719-720, 730-731), in the box of 80 at its top
        // and its end (:517-518)
        const double side = lerp(80.0, 56.0, p);
        COMPARE_NEAR(t.container()->width(), side);
        COMPARE_NEAR(t.container()->height(), side);
        COMPARE_NEAR(t.container()->x(), 80.0 - side);
        COMPARE_NEAR(t.container()->y(), 0.0);
        // containerCornerRadius: 20 to 28 (:597-606, 721-722, 732), and never more than half
        // the side, as a rounded rectangle is drawn
        COMPARE_NEAR(t.container()->property("radius").toDouble(),
                     std::min(lerp(20.0, 28.0, p), side / 2.0));
        // iconSize: 28 to 20 (:617-624, 723-724, 733-734), in the middle of the container
        // (:557-562)
        const double iconSide = lerp(28.0, 20.0, p);
        COMPARE_NEAR(t.icon()->width(), iconSide);
        const QPointF iconAt = t.icon()->mapToItem(t.fab, QPointF(0, 0));
        QVERIFY(std::abs(iconAt.x() - (80.0 - side + (side - iconSide) / 2.0)) < 1e-5);
        QVERIFY(std::abs(iconAt.y() - (side - iconSide) / 2.0) < 1e-5);
        // the icon is the checked one beyond the half (:439-440)
        QCOMPARE(t.icon()->property("name").toString(),
                 p > 0.5 ? QStringLiteral("close") : QStringLiteral("add"));
    }
    QVERIFY(t.moving());
    t.scene.step(1500);
    QVERIFY(!t.moving());
    QCOMPARE(t.progress(), 1.0);
    QCOMPARE(t.container()->width(), 56.0);
    QCOMPARE(t.container()->property("radius").toDouble(), 28.0);
    QCOMPARE(t.icon()->width(), 20.0);
    QVERIFY(t.container()->property("color").value<QColor>() != from);
}

// Each channel of a color between two, kept in its range
static QColor mixed(const QColor &from, const QColor &to, double progress)
{
    const auto channel = [progress](float a, float b) {
        return float(std::clamp(lerp(a, b, progress), 0.0, 1.0));
    };
    return QColor::fromRgbF(channel(from.redF(), to.redF()), channel(from.greenF(), to.greenF()),
                            channel(from.blueF(), to.blueF()),
                            channel(from.alphaF(), to.alphaF()));
}

static bool nearlySame(const QColor &a, const QColor &b)
{
    return std::abs(a.redF() - b.redF()) < 1e-3f && std::abs(a.greenF() - b.greenF()) < 1e-3f
            && std::abs(a.blueF() - b.blueF()) < 1e-3f
            && std::abs(a.alphaF() - b.alphaF()) < 1e-3f;
}

// The origin keeps the progress in no range (:584-624): with the expressive scheme the
// container is smaller than 56 for a while on its way there, and larger than 80 on its way
// back; the colors go beyond their ends with it, each channel as far as it can
void tst_FabMenuSpring::toggleGoesBeyondItsEnds()
{
    Toggle t("Theme.motionScheme: Theme.ExpressiveMotion; ");
    const QColor unchecked = t.container()->property("color").value<QColor>();
    t.check(true);
    t.scene.step(0);
    double least = 80.0;
    double most = 0.0;
    QColor atMost;
    for (int at = 0; at < 400; at += 8) {
        t.scene.step(8);
        if (t.progress() > most) {
            most = t.progress();
            atMost = t.container()->property("color").value<QColor>();
        }
        least = std::min(least, t.container()->width());
    }
    QVERIFY(most > 1.05);
    COMPARE_NEAR(least, lerp(80.0, 56.0, most));
    t.scene.step(1500);
    const QColor checked = t.container()->property("color").value<QColor>();
    QVERIFY(nearlySame(atMost, mixed(unchecked, checked, most)));
    QVERIFY(!nearlySame(atMost, checked));
    t.check(false);
    t.scene.step(0);
    double widest = 0.0;
    QColor atLeast;
    double lowest = 1.0;
    for (int at = 0; at < 400; at += 8) {
        t.scene.step(8);
        widest = std::max(widest, t.container()->width());
        // Larger than the control, it lies in the control's middle: the origin measures it
        // with the size of the unchecked button as its most, and what is larger than that is
        // placed by half of what it is too large (compose ui 1.12.0: layout/Placeable.kt:76-89)
        const double side = t.container()->width();
        COMPARE_NEAR(t.container()->x(), side > 80.0 ? (80.0 - side) / 2.0 : 80.0 - side);
        COMPARE_NEAR(t.container()->y(), side > 80.0 ? (80.0 - side) / 2.0 : 0.0);
        if (t.progress() < lowest) {
            lowest = t.progress();
            atLeast = t.container()->property("color").value<QColor>();
        }
    }
    QVERIFY(lowest < -0.05);
    QVERIFY(widest > 81.0);
    COMPARE_NEAR(widest, lerp(80.0, 56.0, lowest));
    QVERIFY(nearlySame(atLeast, mixed(unchecked, checked, lowest)));
}

void tst_FabMenuSpring::toggleTurnsRound_data()
{
    schemeRows();
}

// Unchecked on the way: the spring goes on to the other end with the velocity it has, as
// animateFloatAsState does (compose animation core 1.12.0: AnimateAsState.kt:429-443)
void tst_FabMenuSpring::toggleTurnsRound()
{
    QFETCH(QByteArray, theme);
    QFETCH(bool, standard);
    Toggle t(theme);
    t.check(true);
    const SpringSimulation up(fastSpatial(standard), 0.0, 1.0, 0.0, true);
    t.scene.step(0);
    t.scene.step(24);
    t.scene.step(16);
    COMPARE_NEAR(t.progress(), up.x(0.040));
    QVERIFY(up.dx(0.040) > 5.0);
    t.check(false);
    // where it is, at the event
    COMPARE_NEAR(t.progress(), up.x(0.040));
    const SpringSimulation down(fastSpatial(standard), up.x(0.040), 0.0, up.dx(0.040), true);
    int since = 0;
    for (int step : steps) {
        t.scene.step(step);
        since += step;
        COMPARE_NEAR(t.progress(), down.x(since / 1000.0));
        COMPARE_NEAR(t.container()->width(), lerp(80.0, 56.0, down.x(since / 1000.0)));
    }
    // it went on upwards first
    QVERIFY(down.x(0.008) > up.x(0.040));
    t.scene.step(1500);
    QCOMPARE(t.progress(), 0.0);
    QCOMPARE(t.container()->width(), 80.0);
}

void tst_FabMenuSpring::toggleUnseenIsThereAtOnce()
{
    Toggle t("", "visible: false");
    t.check(true);
    QVERIFY(!t.moving());
    QCOMPARE(t.progress(), 1.0);
    QCOMPARE(t.container()->width(), 56.0);
    // and one that is made checked
    Toggle made("", "checked: true");
    QVERIFY(!made.moving());
    QCOMPARE(made.progress(), 1.0);
}

// A menu of three items at the bottom and the end of a scene
struct Menu
{
    explicit Menu(const QByteArray &theme, int items = 3, const QByteArray &more = QByteArray())
        : scene(source(theme, items, more))
        , menu(scene.find(QStringLiteral("menu")))
        , fab(scene.find(QStringLiteral("fab")))
    {
        scene.step(0);
        scene.step(16);
    }
    static QByteArray source(const QByteArray &theme, int items, const QByteArray &more)
    {
        QByteArray qml = "Item { id: scene; width: 400; height: 600; " + theme
                + "\nFloatingActionButtonMenu { objectName: \"menu\"\n"
                  "anchors.right: parent.right; anchors.bottom: parent.bottom\n"
                  "expanded: fab.checked; "
                + more
                + "\nbutton: ToggleFloatingActionButton { id: fab; objectName: \"fab\"\n"
                  "icon.name: \"add\"; checkedIconName: \"close\"; text: \"Toggle\" }\n";
        for (int i = 0; i < items; ++i) {
            qml += "FloatingActionButtonMenuItem { text: \"Item " + QByteArray::number(i)
                    + (i == 1 ? " with a longer label" : "") + "\"; icon.name: \"edit\" }\n";
        }
        return qml + "} }";
    }
    int count() const { return menu->property("count").toInt(); }
    QQuickItem *item(int index) const
    {
        QQuickItem *item = nullptr;
        QMetaObject::invokeMethod(menu, "itemAt", Q_RETURN_ARG(QQuickItem *, item),
                                  Q_ARG(int, index));
        return item;
    }
    void expand(bool expanded) const { fab->setProperty("checked", expanded); }
    bool moving() const { return menu->property("moving").toBool(); }
    int shownCount() const { return menu->property("shownCount").toInt(); }

    SteppedScene scene;
    QQuickItem *menu;
    QQuickItem *fab;
};

// What the test expects of an item: the two springs of its last change, or the value it
// rests on
struct ExpectedItem
{
    bool shown = false;
    double width = 0.0; // the share of its own width
    double alpha = 0.0;
    std::optional<SpringSimulation> widthSpring;
    std::optional<SpringSimulation> alphaSpring;
    int since = 0;

    double widthAt() const { return widthSpring ? widthSpring->x(since / 1000.0) : width; }
    double alphaAt() const { return alphaSpring ? alphaSpring->x(since / 1000.0) : alpha; }
    void advance(int milliseconds) { since += milliseconds; }
    // Another end: from where each is, with the velocity it has
    void show(bool now, bool standard)
    {
        if (now == shown)
            return;
        const double w = widthAt();
        const double a = alphaAt();
        const double wv = widthSpring ? widthSpring->dx(since / 1000.0) : 0.0;
        const double av = alphaSpring ? alphaSpring->dx(since / 1000.0) : 0.0;
        shown = now;
        since = 0;
        // MotionSchemeKeyTokens.FastSpatial and FastEffects (:342-343)
        widthSpring.emplace(fastSpatial(standard), w, now ? 1.0 : 0.0, wv, true);
        alphaSpring.emplace(fastEffects(standard), a, now ? 1.0 : 0.0, av, true);
    }
};

// The stagger and the items as the test expects them, stepped with the scene
struct ExpectedMenu
{
    ExpectedMenu(int count, bool standard)
        : items(size_t(count))
        , standard(standard)
    {
    }
    void expand(bool expanded)
    {
        stagger.animateTo(expanded ? int(items.size()) : 0, slowEffects(standard));
        follow();
    }
    void advance(int milliseconds)
    {
        stagger.advance(milliseconds);
        for (ExpectedItem &item : items)
            item.advance(milliseconds);
        follow();
    }
    // index >= count - value (:283)
    void follow()
    {
        for (size_t i = 0; i < items.size(); ++i)
            items[i].show(int(i) >= int(items.size()) - stagger.value(), standard);
    }

    FabMenuStagger stagger;
    std::vector<ExpectedItem> items;
    bool standard;
};

#define COMPARE_MENU(menu, expected, widths)                                                  \
    do {                                                                                      \
        QCOMPARE((menu).shownCount(), (expected).stagger.value());                            \
        for (int i = 0; i < (menu).count(); ++i) {                                            \
            const ExpectedItem &wanted = (expected).items[size_t(i)];                              \
            const QQuickItem *item = (menu).item(i);                                          \
            /* the width never below none (:387) */                                           \
            COMPARE_NEAR(item->width(), (widths)[size_t(i)] * std::max(0.0, wanted.widthAt()));    \
            /* not placed while its opacity is none (:372-375) */                             \
            QCOMPARE(item->isVisible(), wanted.alphaAt() != 0.0);                                  \
            if (item->isVisible())                                                            \
                COMPARE_NEAR(item->opacity(), std::clamp(wanted.alphaAt(), 0.0, 1.0));             \
        }                                                                                     \
    } while (false)

static std::vector<double> widthsOf(const Menu &m)
{
    std::vector<double> widths;
    for (int i = 0; i < m.count(); ++i)
        widths.push_back(m.item(i)->implicitWidth());
    return widths;
}

void tst_FabMenuSpring::itemsComeOneAfterTheOther_data()
{
    schemeRows();
}

void tst_FabMenuSpring::itemsComeOneAfterTheOther()
{
    QFETCH(QByteArray, theme);
    QFETCH(bool, standard);
    Menu m(theme);
    QVERIFY(m.menu && m.fab);
    QCOMPARE(m.count(), 3);
    const std::vector<double> widths = widthsOf(m);
    QVERIFY(widths[1] > widths[0] && widths[0] > 100.0);
    ExpectedMenu expected(3, standard);
    COMPARE_MENU(m, expected, widths);
    m.expand(true);
    expected.expand(true);
    QVERIFY(m.moving());
    COMPARE_MENU(m, expected, widths);
    m.scene.step(0);
    int at = 0;
    bool lastCameFirst = false;
    for (int step : { 8, 8, 8, 8, 8, 4, 4, 8, 8, 8, 8, 2, 1, 1, 4, 8, 8, 16, 33, 50 }) {
        m.scene.step(step);
        expected.advance(step);
        at += step;
        COMPARE_MENU(m, expected, widths);
        // the item nearest to the button first (:283)
        if (m.item(2)->isVisible() && !m.item(0)->isVisible())
            lastCameFirst = true;
        QVERIFY(m.item(2)->isVisible() || !m.item(0)->isVisible());
    }
    QVERIFY(lastCameFirst);
    QVERIFY(at > 200);
    m.scene.step(1500);
    QVERIFY(!m.moving());
    for (int i = 0; i < 3; ++i) {
        QCOMPARE(m.item(i)->width(), widths[size_t(i)]);
        QCOMPARE(m.item(i)->opacity(), 1.0);
        QVERIFY(m.item(i)->isVisible());
    }
}

void tst_FabMenuSpring::placesOnTheWay_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::newRow("left to right") << false;
    QTest::newRow("mirrored") << true;
}

// On the way each item stands at the side of the alignment, the end, which is the left in a
// mirrored layout, and its content stays at that side of it (:299, 389-391)
void tst_FabMenuSpring::placesOnTheWay()
{
    QFETCH(bool, mirrored);
    Menu m("Theme.motionScheme: Theme.ExpressiveMotion; ", 3,
           mirrored ? "LayoutMirroring.enabled: true; LayoutMirroring.childrenInherit: true"
                    : "");
    const std::vector<double> widths = widthsOf(m);
    m.expand(true);
    m.scene.step(0);
    bool narrower = false;
    bool wider = false;
    for (int at = 0; at < 320; at += 8) {
        m.scene.step(8);
        for (int i = 0; i < 3; ++i) {
            QQuickItem *item = m.item(i);
            if (!item->isVisible())
                continue;
            narrower = narrower || item->width() < widths[size_t(i)] - 1.0;
            wider = wider || item->width() > widths[size_t(i)] + 0.5;
            const QQuickItem *label = item->property("labelItem").value<QQuickItem *>();
            QVERIFY(label);
            const double labelX = label->mapToItem(item, QPointF(0, 0)).x();
            if (mirrored) {
                COMPARE_NEAR(item->x(), 16.0);
                // the label at the start, the right, 24 from the item's own width
                QVERIFY(std::abs(labelX - 24.0) < 1e-4);
            } else {
                COMPARE_NEAR(item->x() + item->width(), m.menu->width() - 16.0);
                QVERIFY(std::abs(labelX + label->width() - (item->width() - 24.0)) < 1e-4);
            }
            COMPARE_NEAR(item->y(), i * 60.0);
        }
        COMPARE_NEAR(m.fab->x(), mirrored ? 16.0 : m.menu->width() - 16.0 - 56.0);
    }
    QVERIFY(narrower && wider);
}

void tst_FabMenuSpring::itemsGo()
{
    Menu m("");
    const std::vector<double> widths = widthsOf(m);
    ExpectedMenu expected(3, true);
    m.expand(true);
    expected.expand(true);
    m.scene.step(0);
    m.scene.step(1500);
    expected.advance(1500);
    COMPARE_MENU(m, expected, widths);
    m.expand(false);
    expected.expand(false);
    // the item furthest from the button first, with the first step
    for (int step : { 1, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 16, 33, 50 }) {
        m.scene.step(step);
        expected.advance(step);
        COMPARE_MENU(m, expected, widths);
        QVERIFY(m.item(0)->width() / widths[0] <= m.item(2)->width() / widths[2] + 1e-9);
    }
    m.scene.step(1500);
    QVERIFY(!m.moving());
    for (int i = 0; i < 3; ++i) {
        QVERIFY(!m.item(i)->isVisible());
        QCOMPARE(m.item(i)->width(), 0.0);
    }
}

// Whether an item of a menu is drawn as one picture at the moment: the layer of what holds
// its container and its content. The item itself, whose width moves, never has a layer: Qt
// draws a layer as wide as whole pixels.
static bool layered(const QQuickItem *item)
{
    const QQuickItem *picture = item->property("pictureItem").value<QQuickItem *>();
    return picture && QQmlProperty::read(picture, QStringLiteral("layer.enabled")).toBool()
            && !QQmlProperty::read(item, QStringLiteral("layer.enabled")).toBool();
}

// What is drawn into the layer: it does not change its size with the item's width while that
// is no more than the item's own, its size is whole pixels, and it holds the whole item
static bool pictureHolds(const QQuickItem *item)
{
    const QQuickItem *picture = item->property("pictureItem").value<QQuickItem *>();
    const QQuickItem *container = item->property("background").value<QQuickItem *>();
    if (!picture || !container || !picture->isAncestorOf(container))
        return false;
    const double most = std::max(item->width(), item->implicitWidth());
    const QRectF box = picture->mapRectToItem(item, picture->boundingRect());
    const QRectF fill = container->mapRectToItem(item, container->boundingRect());
    return picture->width() == std::ceil(most) && picture->height() == item->height()
            && box.left() <= 1e-9 && box.right() >= item->width() - 1e-9
            && std::abs(fill.left()) < 1e-9 && std::abs(fill.width() - item->width()) < 1e-9;
}

// An item fades as one picture, as the origin places it with a layer of that opacity (:374):
// drawn into a layer exactly while its opacity is between none and all, and never at rest.
// The software renderer of the tests draws no layer, so this is told by the state.
void tst_FabMenuSpring::itemFadesAsOnePicture()
{
    Menu m("");
    for (int i = 0; i < 3; ++i)
        QVERIFY(!layered(m.item(i)));
    const auto check = [&](int &fading) {
        for (int i = 0; i < 3; ++i) {
            const double opacity = m.item(i)->opacity();
            const bool between = opacity > 0.0 && opacity < 1.0;
            if (layered(m.item(i)) != between || !pictureHolds(m.item(i)))
                return false;
            fading += between ? 1 : 0;
        }
        return true;
    };
    int fading = 0;
    m.expand(true);
    QVERIFY(check(fading));
    m.scene.step(0);
    // until the second item has begun, which is after 80 ms, and not to the end
    for (int at = 0; at < 96; at += 4) {
        m.scene.step(4);
        QVERIFY(check(fading));
    }
    QVERIFY(fading > 5);
    QVERIFY(m.moving());
    // another end on the way, and back again
    m.expand(false);
    for (int at = 0; at < 24; at += 8) {
        m.scene.step(8);
        QVERIFY(check(fading));
    }
    m.expand(true);
    int after = 0;
    for (int at = 0; at < 400; at += 8) {
        m.scene.step(8);
        QVERIFY(check(after));
    }
    QVERIFY(after > 3);
    m.scene.step(1500);
    QVERIFY(!m.moving());
    for (int i = 0; i < 3; ++i) {
        QCOMPARE(m.item(i)->opacity(), 1.0);
        QVERIFY(!layered(m.item(i)));
    }
    // and none while it is not shown
    m.expand(false);
    m.scene.step(0);
    m.scene.step(1500);
    m.scene.step(1500);
    for (int i = 0; i < 3; ++i) {
        QVERIFY(!m.item(i)->isVisible());
        QVERIFY(!layered(m.item(i)));
    }
}

// An item that is given another parent while it fades is what it was before it was in the
// menu: opaque, at its own width, and no layer
void tst_FabMenuSpring::itemThatLeavesOnTheWay()
{
    Menu m("");
    m.expand(true);
    m.scene.step(0);
    QQuickItem *last = m.item(2);
    for (int at = 0; at < 400 && !(last->opacity() > 0.0 && last->opacity() < 1.0); at += 4)
        m.scene.step(4);
    QVERIFY(last->opacity() > 0.0 && last->opacity() < 1.0);
    QVERIFY(layered(last));
    QVERIFY(last->width() < last->implicitWidth());
    last->setParentItem(m.scene.root());
    QTRY_COMPARE(last->opacity(), 1.0);
    QVERIFY(!layered(last));
    QCOMPARE(last->width(), last->implicitWidth());
    QTRY_COMPARE(m.count(), 2);
    m.scene.step(1500);
    m.scene.step(1500);
    QCOMPARE(last->opacity(), 1.0);
    QCOMPARE(m.item(1)->opacity(), 1.0);
}

void tst_FabMenuSpring::itemDestroyedWhileItFades()
{
    Menu m("");
    m.expand(true);
    m.scene.step(0);
    QQuickItem *last = m.item(2);
    for (int at = 0; at < 400 && !(last->opacity() > 0.0 && last->opacity() < 1.0); at += 4)
        m.scene.step(4);
    QVERIFY(layered(last));
    delete last;
    m.scene.step(8);
    QTest::qWait(1);
    QTRY_COMPARE(m.count(), 2);
    m.scene.step(1500);
    m.scene.step(1500);
    for (int i = 0; i < 2; ++i) {
        QCOMPARE(m.item(i)->opacity(), 1.0);
        QVERIFY(!layered(m.item(i)));
    }
}

void tst_FabMenuSpring::collapsedOnTheWay_data()
{
    schemeRows();
}

// Collapsed while it expands, and expanded again while it collapses: the count goes on from
// the whole number it shows (fabmenustagger.h), and the width and the opacity of each item
// go to their other end with the velocity they have. The origin starts each from a coroutine
// that nothing cancels (:361, 368), so the velocity is read before the animation before it
// is stopped: that rests on reasoning about the order of the cancellation.
void tst_FabMenuSpring::collapsedOnTheWay()
{
    QFETCH(QByteArray, theme);
    QFETCH(bool, standard);
    Menu m(theme, 4);
    const std::vector<double> widths = widthsOf(m);
    ExpectedMenu expected(4, standard);
    m.expand(true);
    expected.expand(true);
    m.scene.step(0);
    for (int step : { 8, 8, 8, 8, 8, 8, 8, 8 }) {
        m.scene.step(step);
        expected.advance(step);
    }
    COMPARE_MENU(m, expected, widths);
    // some are on their way and one has not begun
    QVERIFY(expected.items[3].shown && expected.items[3].widthAt() < 1.0);
    QVERIFY(std::abs(expected.items[3].widthSpring->dx(expected.items[3].since / 1000.0)) > 1.0);
    QVERIFY(!expected.items[0].shown);
    const double widthBefore = m.item(3)->width();
    m.expand(false);
    expected.expand(false);
    // nothing steps at the event
    COMPARE_NEAR(m.item(3)->width(), widthBefore);
    COMPARE_MENU(m, expected, widths);
    for (int step : { 8, 8, 8, 8 }) {
        m.scene.step(step);
        expected.advance(step);
        COMPARE_MENU(m, expected, widths);
    }
    m.expand(true);
    expected.expand(true);
    COMPARE_MENU(m, expected, widths);
    for (int step : steps) {
        m.scene.step(step);
        expected.advance(step);
        COMPARE_MENU(m, expected, widths);
    }
    m.scene.step(1500);
    for (int i = 0; i < 4; ++i) {
        QCOMPARE(m.item(i)->width(), widths[size_t(i)]);
        QCOMPARE(m.item(i)->opacity(), 1.0);
    }
}

// The menu is as high as its button with the room below it while no item is placed, and as
// high as all of them from the first one on (:292); as wide as its widest item at the
// moment, or its button, with 16 at each side (:127, 168, 264)
void tst_FabMenuSpring::sizeOfTheMenuOnTheWay()
{
    Menu m("");
    const std::vector<double> widths = widthsOf(m);
    QCOMPARE(m.menu->height(), 56.0 + 16.0);
    QCOMPARE(m.menu->width(), 56.0 + 32.0);
    const double full = 3 * 56.0 + 2 * 4.0 + 56.0 + 16.0 + 8.0;
    m.expand(true);
    QCOMPARE(m.menu->height(), 72.0);
    m.scene.step(0);
    bool grew = false;
    for (int at = 0; at < 300; at += 4) {
        m.scene.step(4);
        bool any = false;
        double widest = 56.0;
        for (int i = 0; i < 3; ++i) {
            any = any || m.item(i)->isVisible();
            widest = std::max(widest, m.item(i)->width());
        }
        COMPARE_NEAR(m.menu->height(), any ? full : 72.0);
        COMPARE_NEAR(m.menu->width(), widest + 32.0);
        grew = grew || any;
        // the button stays where it is in the scene: the menu is anchored at its bottom
        COMPARE_NEAR(m.fab->mapToItem(m.scene.root(), QPointF(0, 0)).y(), 600.0 - 16.0 - 56.0);
        COMPARE_NEAR(m.fab->mapToItem(m.scene.root(), QPointF(0, 0)).x(), 400.0 - 16.0 - 56.0);
    }
    QVERIFY(grew);
    m.scene.step(1500);
    QCOMPARE(m.menu->height(), full);
    QCOMPARE(m.menu->width(), widths[1] + 32.0);
}

// An item that comes while the menu is expanded: the count goes to the new number, a way of
// 1, which is over at once (fabmenustagger.h), and the new item is there as it is made
// (:359-363, 366-370)
void tst_FabMenuSpring::anItemMoreWhileExpanded()
{
    Menu m("");
    m.expand(true);
    m.scene.step(0);
    // the count, then the items it has reached
    m.scene.step(1500);
    m.scene.step(1500);
    QVERIFY(!m.moving());
    QQmlComponent component(qmlEngine(m.menu));
    component.setData("import Material3\nFloatingActionButtonMenuItem { text: \"New\" }", QUrl());
    QQuickItem *item = qobject_cast<QQuickItem *>(component.create(qmlContext(m.menu)));
    QVERIFY2(item, qPrintable(component.errorString()));
    item->setParent(m.menu);
    item->setParentItem(m.menu);
    // placed with the next frame
    QTRY_COMPARE(m.count(), 4);
    QCOMPARE(m.shownCount(), 4);
    QCOMPARE(m.item(3), item);
    QVERIFY(item->isVisible());
    QCOMPARE(item->opacity(), 1.0);
    QCOMPARE(item->width(), item->implicitWidth());
    QVERIFY(!m.moving());
    for (int i = 0; i < 3; ++i) {
        QVERIFY(m.item(i)->isVisible());
        QCOMPARE(m.item(i)->opacity(), 1.0);
    }
    // the button is still the last of the children, so the Tab key comes to it last
    QCOMPARE(m.menu->childItems().constLast(), m.fab);
}

void tst_FabMenuSpring::unseenIsThereAtOnce()
{
    Menu m("", 3, "visible: false");
    m.expand(true);
    QVERIFY(!m.moving());
    QCOMPARE(m.shownCount(), 3);
    for (int i = 0; i < 3; ++i) {
        QCOMPARE(m.item(i)->width(), m.item(i)->implicitWidth());
        QCOMPARE(m.item(i)->opacity(), 1.0);
    }
    m.expand(false);
    QVERIFY(!m.moving());
    QCOMPARE(m.shownCount(), 0);
    QCOMPARE(m.item(0)->width(), 0.0);
}

void tst_FabMenuSpring::destroyedOnTheWay()
{
    auto m = std::make_unique<Menu>("");
    m->expand(true);
    m->scene.step(0);
    m->scene.step(48);
    QVERIFY(m->moving());
    // an item on its way
    delete m->item(2);
    m->scene.step(8);
    QCOMPARE(m->count(), 2);
    m->scene.step(8);
    // then the button, which the menu's expanded no longer follows, then the whole
    QVERIFY(QQmlProperty::write(m->menu, QStringLiteral("expanded"), true));
    delete m->fab;
    m->fab = nullptr;
    m->scene.step(8);
    QCOMPARE(m->menu->height(), 2 * 56.0 + 4.0);
    delete m->menu;
    m->menu = nullptr;
    m->scene.step(16);
    m->scene.step(1500);
    // and the clock goes on for another one
    Menu next("");
    next.expand(true);
    next.scene.step(0);
    next.scene.step(1500);
    next.scene.step(1500);
    QCOMPARE(next.shownCount(), 3);
    QCOMPARE(next.item(0)->opacity(), 1.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_FabMenuSpring>(argc, argv);
}

#include "tst_fabmenuspring.moc"
