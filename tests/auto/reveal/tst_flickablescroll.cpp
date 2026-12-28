// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "reveal/flickablescroll_p.h"
#include "spring/springsimulation.h"

#include <cmath>

using Material3::Cubic;
using Material3::FlickableScroll;
using Material3::SpringDescription;
using Material3::SpringSimulation;

// FlickableScroll by a spring, on the test's own clock (ink/steppedscene.h). By a time and a curve
// it is in tst_caretreveal.cpp, and what the parts make of it in their own tests.
class tst_FlickableScroll : public QObject
{
    Q_OBJECT

private slots:
    void fromRest_data();
    void fromRest();
    void withAVelocity_data();
    void withAVelocity();
    void putBack();
    void movedBySomebodyElse_data();
    void movedBySomebodyElse();
};

static const SpringDescription spring = SpringDescription::withDampingRatio(1.0, 100.0, 1.0);
static const Cubic linear { 0.0, 0.0, 1.0, 1.0 };
static constexpr int steps[] = { 16, 34, 50, 100, 200 };

// A Flickable that is scrolled to 40, of 200 by 200 with 1000 each way
struct List
{
    explicit List(Qt::Orientation orientation)
        : scene("Item { width: 200; height: 200\nFlickable { objectName: \"list\"\n"
                "anchors.fill: parent; contentWidth: 1000; contentHeight: 1000 } }"),
          flickable(scene.find(QStringLiteral("list"))),
          name(orientation == Qt::Vertical ? "contentY" : "contentX"),
          scroll(flickable, orientation, 100, linear)
    {
        move(40.0);
    }

    qreal place() const { return flickable->property(name).toReal(); }
    void move(qreal place) const { flickable->setProperty(name, place); }

    SteppedScene scene;
    QQuickItem *flickable;
    const char *name;
    FlickableScroll scroll;
};

void tst_FlickableScroll::fromRest_data()
{
    QTest::addColumn<Qt::Orientation>("orientation");
    QTest::newRow("up and down") << Qt::Vertical;
    QTest::newRow("sideways") << Qt::Horizontal;
}

// Without a velocity it is the spring's way from rest, to the place itself
void tst_FlickableScroll::fromRest()
{
    QFETCH(Qt::Orientation, orientation);
    List list(orientation);
    QVERIFY(list.scene.isValid());
    const SpringSimulation way(spring, 40.0, 300.0, 0.0, true);
    QVERIFY(list.scroll.scrollTo(300.0, spring));
    list.scene.step(0);
    int now = 0;
    for (const int step : steps) {
        list.scene.step(step);
        now += step;
        QCOMPARE(list.place(), way.x(now / 1000.0));
    }
    list.scene.step(3000);
    QCOMPARE(list.place(), 300.0);
}

void tst_FlickableScroll::withAVelocity_data()
{
    QTest::addColumn<Qt::Orientation>("orientation");
    QTest::addColumn<double>("velocity");
    QTest::newRow("up and down, on") << Qt::Vertical << 1500.0;
    QTest::newRow("up and down, back first") << Qt::Vertical << -300.0;
    QTest::newRow("sideways, on") << Qt::Horizontal << 1500.0;
    QTest::newRow("sideways, none") << Qt::Horizontal << 0.0;
}

void tst_FlickableScroll::withAVelocity()
{
    QFETCH(Qt::Orientation, orientation);
    QFETCH(double, velocity);
    List list(orientation);
    QVERIFY(list.scene.isValid());
    const SpringSimulation way(spring, 40.0, 300.0, velocity, true);
    QVERIFY(list.scroll.scrollTo(300.0, spring, velocity));
    list.scene.step(0);
    int now = 0;
    for (const int step : steps) {
        list.scene.step(step);
        now += step;
        QCOMPARE(list.place(), way.x(now / 1000.0));
    }
    list.scene.step(3000);
    QCOMPARE(list.place(), 300.0);
}

// A Flickable puts its content on a whole pixel when its size or its content's changes, and whoever
// hears of that may put it back: the scroll goes on, as without the two
void tst_FlickableScroll::putBack()
{
    List list(Qt::Vertical);
    QVERIFY(list.scene.isValid());
    const SpringSimulation way(spring, 40.0, 300.0, 0.0, true);
    QVERIFY(list.scroll.scrollTo(300.0, spring));
    list.scene.step(0);
    list.scene.step(50);
    const qreal at = list.place();
    QVERIFY(at != std::round(at));
    list.move(std::round(at));
    list.move(at);
    list.scene.step(50);
    QCOMPARE(list.place(), way.x(0.1));
    list.scene.step(3000);
    QCOMPARE(list.place(), 300.0);
}

void tst_FlickableScroll::movedBySomebodyElse_data()
{
    QTest::addColumn<double>("by");
    QTest::newRow("far") << 25.5;
    QTest::newRow("back") << -12.25;
    QTest::newRow("less than a pixel, not to a whole one") << 0.3;
    QTest::newRow("next to nothing") << -0.01;
}

// Who moves the content wins, also by less than a pixel
void tst_FlickableScroll::movedBySomebodyElse()
{
    QFETCH(double, by);
    List list(Qt::Vertical);
    QVERIFY(list.scene.isValid());
    QVERIFY(list.scroll.scrollTo(300.0, spring));
    list.scene.step(0);
    list.scene.step(50);
    const qreal place = list.place() + by;
    QVERIFY(place != std::round(place));
    list.move(place);
    list.scene.step(50);
    QCOMPARE(list.place(), place);
    list.scene.step(3000);
    QCOMPARE(list.place(), place);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_FlickableScroll>(argc, argv);
}

#include "tst_flickablescroll.moc"
