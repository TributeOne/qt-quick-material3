// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "floatingtoolbar/floatingtoolbarlayout.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtQml/QQmlProperty>

#include <algorithm>
#include <cmath>

using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;

// What moves in a HorizontalFloatingToolbar and a VerticalFloatingToolbar with a floating
// action button, as numbers on the stepped clock (ink/steppedscene.h), against the closed
// form of the springs (spring/springsimulation.h), in both motion schemes and both levels of
// the style: the expanded progress, a transition's float by the fast spatial spring (compose
// material3: FloatingToolbar.kt:1580-1581, 1804-1805, 695-699), which keeps its velocity at a
// new end (compose animation core 1.12.0: Transition.kt:1526, 1630), and what follows it: the
// length of the toolbar, the side of the button, their places and the toolbar's elevation
// (:1629-1692, 1853-1916).
class tst_FloatingToolbarFabSpring : public QObject
{
    Q_OBJECT

private slots:
    void geometryByHand_data();
    void geometryByHand();
    void mirroredOnTheWay();
    void progress_data();
    void progress();
    void goesBeyondItsEnds();
    void turnsRound_data();
    void turnsRound();
    void unseenIsThereAtOnce();
    void aButtonLetGoIsNotWritten();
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

static SpringDescription fastSpatial(bool standard)
{
    return standard ? Springs::standardFastSpatial : Springs::expressiveFastSpatial;
}

static void rows()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<bool>("standard");
    QTest::addColumn<bool>("vertical");
    QTest::addColumn<bool>("atStart");
    for (bool vertical : { false, true }) {
        for (bool atStart : { false, true }) {
            const QByteArray name = QByteArray(vertical ? "vertical, " : "horizontal, ")
                    + (atStart ? "start, " : "end, ");
            QTest::newRow(name + "expressive")
                    << QByteArray("Theme.styleVariant: Theme.Material3Expressive; ") << false
                    << vertical << atStart;
            QTest::newRow(name + "expressive, standard scheme")
                    << QByteArray("Theme.styleVariant: Theme.Material3Expressive; "
                                  "Theme.motionScheme: Theme.StandardMotion; ")
                    << true << vertical << atStart;
            QTest::newRow(name + "material 3") << QByteArray() << true << vertical << atStart;
            QTest::newRow(name + "material 3, expressive scheme")
                    << QByteArray("Theme.motionScheme: Theme.ExpressiveMotion; ") << false
                    << vertical << atStart;
        }
    }
}

// The length of the toolbar with its content of 144 and the padding of 8 at both ends
static constexpr double intrinsic = 160.0;
// with the gap of 8 and the smallest button, 56 (FloatingToolbar.kt:1658-1661)
static constexpr double total = 224.0;

// A toolbar with a content of three items of 48 and a button
struct Bar
{
    Bar(const QByteArray &theme, bool vertical, bool atStart, bool expanded,
        const QByteArray &more = QByteArray())
        : vertical(vertical)
        , atStart(atStart)
        , scene("Item { width: 600; height: 600; " + theme + "\n"
                + "Rectangle { objectName: \"other\"; width: 56; height: 56 }\n"
                + (vertical ? "VerticalFloatingToolbar" : "HorizontalFloatingToolbar")
                + " { objectName: \"bar\"; x: 20; y: 80; expanded: "
                + (expanded ? "true" : "false") + "; " + more
                + "\nfloatingActionButtonPosition: "
                + (atStart ? "HorizontalFloatingToolbar.Start" : "HorizontalFloatingToolbar.End")
                + "\nfloatingActionButton: FloatingToolbarFloatingActionButton {"
                  " objectName: \"fab\"; icon.name: \"add\"; text: \"Add\" }\n"
                  "Rectangle { objectName: \"c1\"; width: 48; height: 48 }\n"
                  "Rectangle { width: 48; height: 48 }\n"
                  "Rectangle { width: 48; height: 48 } } }")
        , bar(scene.find(QStringLiteral("bar")))
        , fab(scene.find(QStringLiteral("fab")))
    {
        scene.step(0);
        scene.step(16);
    }
    QQuickItem *container() const { return bar->property("background").value<QQuickItem *>(); }
    QQuickItem *content() const { return bar->property("contentItem").value<QQuickItem *>(); }
    double progress() const { return bar->property("expandedProgress").toDouble(); }
    double elevation() const { return bar->property("containerElevation").toDouble(); }
    double length(const QQuickItem *item) const
    {
        return vertical ? item->height() : item->width();
    }
    double place(const QQuickItem *item) const { return vertical ? item->y() : item->x(); }
    double across(const QQuickItem *item) const { return vertical ? item->x() : item->y(); }
    void expand(bool expanded) const { bar->setProperty("expanded", expanded); }
    bool moving() const { return bar->property("moving").toBool(); }

    // Everything that follows a progress (FloatingToolbar.kt:1629-1692, 1853-1916)
    bool follows(double p, QString *why) const
    {
        const auto near = [why](double actual, double expected, const char *what) {
            if (std::abs(actual - expected) < 1e-9)
                return true;
            *why = QStringLiteral("%1: %2, expected %3")
                           .arg(QLatin1StringView(what))
                           .arg(actual, 0, 'g', 12)
                           .arg(expected, 0, 'g', 12);
            return false;
        };
        // FabSizeRange.lerp(1 - progress), in no range (:1629-1630)
        const double side = 56.0 + 24.0 * (1.0 - p);
        // the intrinsic length times the progress, kept between none and the content's own
        // (:1647, 1653, 1871, 1877)
        const double toolbar = std::clamp(intrinsic * p, 0.0, intrinsic);
        // :1667-1678, 1891-1902
        const double fabAt = atStart ? 0.0 : total - side;
        const double toolbarAt = atStart ? total - intrinsic : intrinsic - toolbar;
        return near(progress(), p, "progress") && near(fab->width(), side, "button width")
                && near(fab->height(), side, "button height") && near(place(fab), fabAt, "button")
                && near(across(fab), (80.0 - side) / 2.0, "button across")
                && near(length(container()), toolbar, "toolbar")
                && near(place(container()), toolbarAt, "toolbar place")
                && near(across(container()), 8.0, "toolbar across")
                // the room for the content inside the padding, which cuts it (:1589-1591)
                && near(length(content()), std::max(0.0, toolbar - 16.0), "content")
                && near(place(content()), toolbarAt + 8.0, "content place")
                // lerp(collapsed, expanded, progress.coerceAtMost(1f)) (:1681-1686), and
                // never below none
                && near(elevation(), std::clamp(p, 0.0, 1.0), "elevation");
    }

    bool vertical;
    bool atStart;
    SteppedScene scene;
    QQuickItem *bar;
    QQuickItem *fab;
};

void tst_FloatingToolbarFabSpring::geometryByHand_data()
{
    QTest::addColumn<double>("progress");
    QTest::addColumn<double>("side");
    QTest::addColumn<double>("toolbar");
    QTest::addColumn<double>("fabAtEnd");
    QTest::addColumn<double>("toolbarAtEnd");
    QTest::addColumn<double>("elevation");
    // For a content of 144, worked out by hand from FloatingToolbar.kt:1629-1630 (the side,
    // 56 to 80 by 1 - progress), :1643-1656 (the toolbar, 160 times the progress, between
    // none and 160), :1658-1661 (the whole, 160 + 8 + 56 = 224), :1667-1678 (the places) and
    // :1681-1686 (the elevation)
    QTest::newRow("collapsed") << 0.0 << 80.0 << 0.0 << 144.0 << 160.0 << 0.0;
    QTest::newRow("a quarter") << 0.25 << 74.0 << 40.0 << 150.0 << 120.0 << 0.25;
    QTest::newRow("half") << 0.5 << 68.0 << 80.0 << 156.0 << 80.0 << 0.5;
    QTest::newRow("three quarters") << 0.75 << 62.0 << 120.0 << 162.0 << 40.0 << 0.75;
    QTest::newRow("expanded") << 1.0 << 56.0 << 160.0 << 168.0 << 0.0 << 1.0;
    QTest::newRow("beyond expanded") << 1.1 << 53.6 << 160.0 << 170.4 << 0.0 << 1.0;
    QTest::newRow("beyond collapsed") << -0.1 << 82.4 << 0.0 << 141.6 << 160.0 << 0.0;
}

void tst_FloatingToolbarFabSpring::geometryByHand()
{
    QFETCH(double, progress);
    QFETCH(double, side);
    QFETCH(double, toolbar);
    QFETCH(double, fabAtEnd);
    QFETCH(double, toolbarAtEnd);
    QFETCH(double, elevation);
    using Material3::FloatingToolbarLayout;
    const FloatingToolbarLayout::FabGeometry end =
            FloatingToolbarLayout::fabGeometry(progress, 144.0, true);
    QVERIFY(std::abs(end.whole - 224.0) < 1e-9);
    QVERIFY2(std::abs(end.fabSide - side) < 1e-9, qPrintable(QString::number(end.fabSide)));
    QVERIFY2(std::abs(end.toolbar - toolbar) < 1e-9, qPrintable(QString::number(end.toolbar)));
    QVERIFY2(std::abs(end.fabAt - fabAtEnd) < 1e-9, qPrintable(QString::number(end.fabAt)));
    QVERIFY2(std::abs(end.toolbarAt - toolbarAtEnd) < 1e-9,
             qPrintable(QString::number(end.toolbarAt)));
    QVERIFY(std::abs(end.elevation - elevation) < 1e-9);
    // the button before the toolbar: at 0, and the toolbar after the 56 and the gap
    const FloatingToolbarLayout::FabGeometry start =
            FloatingToolbarLayout::fabGeometry(progress, 144.0, false);
    QCOMPARE(start.fabAt, 0.0);
    QCOMPARE(start.toolbarAt, 64.0);
    QVERIFY(std::abs(start.fabSide - side) < 1e-9);
    QVERIFY(std::abs(start.toolbar - toolbar) < 1e-9);
}

// A mirrored layout on the way: every place turned round in the whole (placeRelative,
// FloatingToolbar.kt:1687, 1692), and the content at the right of the room that is left
void tst_FloatingToolbarFabSpring::mirroredOnTheWay()
{
    Bar b(QByteArray(), false, false, true, "LayoutMirroring.enabled: true; ");
    b.expand(false);
    b.scene.step(0);
    b.scene.step(8);
    b.scene.step(16);
    const SpringSimulation out(Springs::standardFastSpatial, 1.0, 0.0, 0.0, true);
    const double p = out.x(0.024);
    const double side = 56.0 + 24.0 * (1.0 - p);
    const double toolbar = 160.0 * p;
    QVERIFY(toolbar > 16.0 && toolbar < 160.0);
    COMPARE_NEAR(b.fab->width(), side);
    // the button at the end, so at the left; it keeps its outer edge
    COMPARE_NEAR(b.fab->x(), 0.0);
    // the toolbar keeps the edge at the button's side: 224 - 160
    COMPARE_NEAR(b.container()->x(), 64.0);
    COMPARE_NEAR(b.container()->width(), toolbar);
    // the room inside the padding, and the content from its right
    COMPARE_NEAR(b.content()->x(), 64.0 + 8.0);
    COMPARE_NEAR(b.content()->width(), toolbar - 16.0);
    QQuickItem *row = b.scene.find(QStringLiteral("c1"))->parentItem();
    COMPARE_NEAR(row->x(), toolbar - 16.0 - 144.0);
    // the first item at the right of its row
    QCOMPARE(b.scene.find(QStringLiteral("c1"))->x(), 96.0);
}

void tst_FloatingToolbarFabSpring::progress_data()
{
    rows();
}

void tst_FloatingToolbarFabSpring::progress()
{
    QFETCH(QByteArray, theme);
    QFETCH(bool, standard);
    QFETCH(bool, vertical);
    QFETCH(bool, atStart);
    Bar b(theme, vertical, atStart, true);
    QVERIFY(b.bar && b.fab && b.container() && b.content());
    QString why;
    QVERIFY2(b.follows(1.0, &why), qPrintable(why));
    QVERIFY(!b.moving());

    b.expand(false);
    QVERIFY(b.moving());
    // nothing at the event itself
    QVERIFY2(b.follows(1.0, &why), qPrintable(why));
    // MotionSchemeKeyTokens.FastSpatial (FloatingToolbar.kt:288, 695-699, 1581)
    const SpringSimulation out(fastSpatial(standard), 1.0, 0.0, 0.0, true);
    b.scene.step(0);
    int at = 0;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        QVERIFY2(b.follows(out.x(at / 1000.0), &why), qPrintable(why));
        QVERIFY(b.content()->clip());
        // the first item stays at the start of the room that is left
        QCOMPARE(b.place(b.scene.find(QStringLiteral("c1"))->parentItem()), 0.0);
    }
    b.scene.step(2000);
    QVERIFY(!b.moving());
    QVERIFY2(b.follows(0.0, &why), qPrintable(why));
    QVERIFY(!b.content()->isVisible());

    b.expand(true);
    QVERIFY(b.content()->isVisible());
    const SpringSimulation in(fastSpatial(standard), 0.0, 1.0, 0.0, true);
    b.scene.step(0);
    at = 0;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        QVERIFY2(b.follows(in.x(at / 1000.0), &why), qPrintable(why));
    }
    b.scene.step(2000);
    QVERIFY(!b.moving());
    QVERIFY2(b.follows(1.0, &why), qPrintable(why));
}

// The origin keeps the progress in no range: with the expressive scheme the button is
// smaller than 56 for a while on the way to expanded and larger than 80 on the way back
// (:1629-1630), while the toolbar is never longer than its content nor shorter than nothing
// and its elevation never more than that of the expanded toolbar (:1653, 1685)
void tst_FloatingToolbarFabSpring::goesBeyondItsEnds()
{
    Bar b("Theme.motionScheme: Theme.ExpressiveMotion; ", false, false, false);
    b.expand(true);
    b.scene.step(0);
    double least = 80.0;
    for (int i = 0; i < 100; ++i) {
        b.scene.step(8);
        least = std::min(least, b.fab->width());
        QVERIFY(b.container()->width() <= intrinsic);
        QVERIFY(b.elevation() <= 1.0);
        QCOMPARE(b.bar->implicitWidth(), total);
        QCOMPARE(b.bar->implicitHeight(), 80.0);
    }
    QVERIFY2(least < 55.0, qPrintable(QString::number(least)));
    b.scene.step(2000);
    b.expand(false);
    b.scene.step(0);
    double most = 0.0;
    for (int i = 0; i < 100; ++i) {
        b.scene.step(8);
        most = std::max(most, b.fab->width());
        QVERIFY(b.container()->width() >= 0.0);
        QVERIFY(b.elevation() >= 0.0);
        QCOMPARE(b.bar->implicitWidth(), total);
    }
    QVERIFY2(most > 81.0, qPrintable(QString::number(most)));
}

void tst_FloatingToolbarFabSpring::turnsRound_data()
{
    rows();
}

// A new end on the way: the same spring, from where the progress is, with the velocity it
// has (compose animation core 1.12.0: Transition.kt:1526, 1630)
void tst_FloatingToolbarFabSpring::turnsRound()
{
    QFETCH(QByteArray, theme);
    QFETCH(bool, standard);
    QFETCH(bool, vertical);
    QFETCH(bool, atStart);
    Bar b(theme, vertical, atStart, true);
    b.expand(false);
    b.scene.step(0);
    b.scene.step(8);
    b.scene.step(16);
    b.scene.step(9);
    const SpringSimulation out(fastSpatial(standard), 1.0, 0.0, 0.0, true);
    const double t0 = 0.033;
    QString why;
    QVERIFY2(b.follows(out.x(t0), &why), qPrintable(why));
    b.expand(true);
    const SpringSimulation back(fastSpatial(standard), out.x(t0), 1.0, out.dx(t0), true);
    int at = 0;
    for (int step : { 8, 8, 16, 33 }) {
        b.scene.step(step);
        at += step;
        QVERIFY2(b.follows(back.x(at / 1000.0), &why), qPrintable(why));
    }
    const double t1 = at / 1000.0;
    b.expand(false);
    const SpringSimulation again(fastSpatial(standard), back.x(t1), 0.0, back.dx(t1), true);
    at = 0;
    for (int step : { 8, 25 }) {
        b.scene.step(step);
        at += step;
        QVERIFY2(b.follows(again.x(at / 1000.0), &why), qPrintable(why));
    }
    b.scene.step(2000);
    QVERIFY2(b.follows(0.0, &why), qPrintable(why));
}

void tst_FloatingToolbarFabSpring::unseenIsThereAtOnce()
{
    Bar b(QByteArray(), false, false, true, "visible: false; ");
    QString why;
    b.expand(false);
    QVERIFY(!b.moving());
    QVERIFY2(b.follows(0.0, &why), qPrintable(why));
    b.expand(true);
    QVERIFY(!b.moving());
    QVERIFY2(b.follows(1.0, &why), qPrintable(why));
    // and what a toolbar is made with
    Bar collapsed(QByteArray(), true, true, false);
    QVERIFY(!collapsed.moving());
    QVERIFY2(collapsed.follows(0.0, &why), qPrintable(why));
}

// A button that the toolbar has let go, or that an app has given another parent, is no
// longer sized or placed by the toolbar, also while the toolbar goes on its way
void tst_FloatingToolbarFabSpring::aButtonLetGoIsNotWritten()
{
    {
        Bar b(QByteArray(), false, false, true);
        b.expand(false);
        b.scene.step(0);
        b.scene.step(16);
        QVERIFY(b.fab->width() > 56.0);
        auto *other = b.scene.find(QStringLiteral("other"));
        QVERIFY(other);
        // replaced on the way: the new one is the button from here on
        const QSizeF size = b.fab->size();
        const QPointF position = b.fab->position();
        QVERIFY(b.bar->setProperty("floatingActionButton", QVariant::fromValue(other)));
        QCOMPARE(other->parentItem(), b.bar);
        QVERIFY(!b.fab->parentItem());
        b.scene.step(16);
        b.scene.step(16);
        QVERIFY(b.moving());
        QCOMPARE(b.fab->size(), size);
        QCOMPARE(b.fab->position(), position);
        QVERIFY(other->width() > 60.0);
    }
    {
        Bar b(QByteArray(), false, false, true);
        b.expand(false);
        b.scene.step(0);
        b.scene.step(16);
        // an app takes the button elsewhere while the toolbar still names it
        b.fab->setParentItem(b.scene.find(QStringLiteral("other")));
        const QSizeF size = b.fab->size();
        const QPointF position = b.fab->position();
        b.scene.step(16);
        b.scene.step(16);
        QVERIFY(b.moving());
        QCOMPARE(b.fab->size(), size);
        QCOMPARE(b.fab->position(), position);
    }
}

void tst_FloatingToolbarFabSpring::destroyedOnTheWay()
{
    Bar b(QByteArray(), false, false, true);
    b.expand(false);
    b.scene.step(0);
    b.scene.step(16);
    QVERIFY(b.moving());
    delete b.bar;
    b.scene.step(16);
    b.scene.step(500);
    // and one that is only queued for deletion
    Bar queued(QByteArray(), true, false, true);
    queued.expand(false);
    queued.scene.step(0);
    queued.scene.step(16);
    queued.bar->deleteLater();
    queued.scene.step(16);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    queued.scene.step(16);
    queued.scene.step(500);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_FloatingToolbarFabSpring>(argc, argv);
}

#include "tst_floatingtoolbarfabspring.moc"
