// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"
#include "../spring/dampedspring.h"

#include <QtCore/QSizeF>
#include <QtTest/QSignalSpy>

// DialogSizeMotion at moments of its way, on the test's own clock (ink/steppedscene.h), against
// what the AnimatedContainer of the source's DatePickerDialog and TimePickerDialog does
// (date_picker.dart:809-813, time_picker.dart:2736-2743): measured with flutter 3.47.9 and
// material_ui 1.14.0 from 360 x 568 to 328 x 270.
class tst_DialogSizeMotion : public QObject
{
    Q_OBJECT

private slots:
    void asTheOriginal_data();
    void asTheOriginal();
    void hiddenIsThereAtOnce();
    void landsOnTheWay();
    void firstSizeIsNoWay();
    void changedWithThePage();
    void bySprings_data();
    void bySprings();
    void springsBend();
    void turnedOnTheWayOfASpring();
    void noSprings_data();
    void noSprings();
    void changeOfNoSize();
    void landsOnTheWayOfASpring();
    void tellsWhenItMoves();
};

namespace {

// compose material3 1.5.0: tokens/ExpressiveMotionTokens.kt:22-29, StandardMotionTokens.kt:20-27
constexpr Spring expressiveSpatial { 380.0, 0.8 };
constexpr Spring standardSpatial { 700.0, 0.9 };

struct Point
{
    int time;
    QSizeF size;
};

const QSizeF calendar(360, 568);
const QSizeF field(328, 270);
const QSizeF wide(496, 270);

// The points are measured to three places
constexpr double tolerance = 0.002;

QByteArray motionScene(const char *shown, const char *more = "")
{
    return QByteArray("Item { id: root; width: 100; height: 100\n"
                      "property size goal: Qt.size(360, 568); property bool there: ")
            + shown
            + "\nproperty int steps: 0\n"
              "DialogSizeMotion { objectName: \"motion\"; target: root.goal; shown: root.there\n"
              "onHeightChanged: ++root.steps }\n"
            + more + " }";
}

QSizeF sizeOf(const QObject *motion)
{
    return { motion->property("width").toDouble(), motion->property("height").toDouble() };
}

QString text(QSizeF size)
{
    return QStringLiteral("%1 x %2").arg(size.width()).arg(size.height());
}

} // namespace

Q_DECLARE_METATYPE(QList<Point>)

void tst_DialogSizeMotion::asTheOriginal_data()
{
    QTest::addColumn<QSizeF>("second"); // the target after 100 ms
    QTest::addColumn<QList<Point>>("points"); // after the 100 ms

    QTest::newRow("one way") << QSizeF() << QList<Point> { { 120, { 346.243, 439.892 } },
                                                           { 140, { 342.222, 402.443 } },
                                                           { 180, { 333.141, 317.879 } },
                                                           { 200, { 328, 270 } },
                                                           { 240, { 328, 270 } } };
    QTest::newRow("the same again") << field << QList<Point> { { 120, { 346.243, 439.892 } },
                                                               { 180, { 333.141, 317.879 } },
                                                               { 200, { 328, 270 } } };
    QTest::newRow("back") << calendar << QList<Point> { { 120, { 350.046, 475.308 } },
                                                        { 160, { 351.188, 485.941 } },
                                                        { 200, { 353.079, 503.545 } },
                                                        { 260, { 356.880, 538.941 } },
                                                        { 300, { 360, 568 } } };
    QTest::newRow("another width") << wide << QList<Point> { { 120, { 352.350, 470.261 } },
                                                             { 160, { 368.828, 447.288 } },
                                                             { 200, { 396.110, 409.256 } },
                                                             { 260, { 450.965, 332.782 } },
                                                             { 300, { 496, 270 } } };
}

void tst_DialogSizeMotion::asTheOriginal()
{
    QFETCH(QSizeF, second);
    QFETCH(QList<Point>, points);

    SteppedScene scene(motionScene("true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    const auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    int now = 0;
    const auto at = [&](const Point &point) {
        scene.step(point.time - now);
        now = point.time;
        const QSizeF size = sizeOf(motion);
        QVERIFY2(qAbs(size.width() - point.size.width()) <= tolerance
                         && qAbs(size.height() - point.size.height()) <= tolerance,
                 qPrintable(QStringLiteral("%1 ms: %2, expected %3")
                                    .arg(now).arg(text(size), text(point.size))));
    };

    scene.root()->setProperty("goal", field);
    scene.step(0);
    QCOMPARE(sizeOf(motion), calendar);
    const Point first[] = { { 20, { 359.458, 562.953 } },
                            { 60, { 355.849, 529.347 } },
                            { 100, { 349.875, 473.711 } } };
    for (const Point &point : first) {
        at(point);
        if (QTest::currentTestFailed())
            return;
    }
    if (second.isValid()) {
        const QSizeF before = sizeOf(motion);
        scene.root()->setProperty("goal", second);
        scene.step(0);
        QCOMPARE(sizeOf(motion), before);
    }
    for (const Point &point : points) {
        at(point);
        if (QTest::currentTestFailed())
            return;
    }
    QCOMPARE(sizeOf(motion), points.last().size);
}

void tst_DialogSizeMotion::hiddenIsThereAtOnce()
{
    SteppedScene scene(motionScene("false"));
    QVERIFY2(scene.isValid(), "the page does not load");
    const auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    scene.root()->setProperty("goal", field);
    QCOMPARE(sizeOf(motion), field);
    // and it is no way that waits for the dialog
    scene.root()->setProperty("there", true);
    scene.step(100);
    QCOMPARE(sizeOf(motion), field);
}

void tst_DialogSizeMotion::landsOnTheWay()
{
    SteppedScene scene(motionScene("true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    scene.root()->setProperty("goal", field);
    scene.step(0);
    scene.step(100);
    QVERIFY(sizeOf(motion) != field);
    QVERIFY(QMetaObject::invokeMethod(motion, "land"));
    QCOMPARE(sizeOf(motion), field);
    scene.step(40);
    QCOMPARE(sizeOf(motion), field);
    // the next one is a way again, and a whole one
    scene.root()->setProperty("goal", calendar);
    scene.step(0);
    QCOMPARE(sizeOf(motion), field);
    scene.step(100);
    QVERIFY(sizeOf(motion).height() > 270 && sizeOf(motion).height() < 419);
    scene.step(100);
    QCOMPARE(sizeOf(motion), calendar);
}

// A dialog that is made while it is shown does not grow from nothing
void tst_DialogSizeMotion::firstSizeIsNoWay()
{
    SteppedScene scene(motionScene("true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    const auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    QCOMPARE(sizeOf(motion), calendar);
    scene.step(100);
    QCOMPARE(sizeOf(motion), calendar);
    QVERIFY(scene.root()->property("steps").toInt() <= 1);
}

// A page that opens its dialog when it is made, and has it change at once: that is a way
void tst_DialogSizeMotion::changedWithThePage()
{
    SteppedScene scene(motionScene("true", "Component.onCompleted: goal = Qt.size(328, 270)"));
    QVERIFY2(scene.isValid(), "the page does not load");
    const auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    QCOMPARE(sizeOf(motion), calendar);
    scene.step(0);
    scene.step(100);
    QVERIFY2(sizeOf(motion).height() > 270 && sizeOf(motion).height() < 568,
             qPrintable(text(sizeOf(motion))));
    scene.step(100);
    QCOMPARE(sizeOf(motion), field);
}

// Another target between beginChange() and endChange(), as the dialog does it
static void springTo(SteppedScene &scene, QObject *motion, QSizeF goal)
{
    QVERIFY(QMetaObject::invokeMethod(motion, "beginChange"));
    scene.root()->setProperty("goal", goal);
    QVERIFY(QMetaObject::invokeMethod(motion, "endChange"));
    scene.step(0);
}

static QByteArray expressive(const char *shown, const char *more = "")
{
    return motionScene(shown, more)
            .replace("Item { id: root;",
                     "Item { id: root; Theme.styleVariant: Theme.Material3Expressive;");
}

#define COMPARE_SIZE(motion, wantedWidth, wantedHeight)                                          \
    QVERIFY2(qAbs(sizeOf(motion).width() - (wantedWidth)) <= 0.02                                 \
                     && qAbs(sizeOf(motion).height() - (wantedHeight)) <= 0.02,                   \
             qPrintable(text(sizeOf(motion)) + QStringLiteral(", not ")                          \
                        + text(QSizeF(wantedWidth, wantedHeight))))

void tst_DialogSizeMotion::bySprings_data()
{
    QTest::addColumn<bool>("standard");
    QTest::newRow("expressive") << false;
    QTest::newRow("standard") << true;
}

// Compose's SizeTransform with the default spatial spring (compose material3 1.5.0:
// DatePicker.kt:1495-1496, 1530-1535)
void tst_DialogSizeMotion::bySprings()
{
    QFETCH(bool, standard);

    SteppedScene scene(
            expressive("true", standard ? "Theme.motionScheme: Theme.StandardMotion" : ""));
    QVERIFY2(scene.isValid(), "the page does not load");
    auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    springTo(scene, motion, field);
    QCOMPARE(sizeOf(motion), calendar);
    QVERIFY(motion->property("moving").toBool());
    const Spring spring = standard ? standardSpatial : expressiveSpatial;
    int now = 0;
    for (const int time : { 8, 40, 96, 160, 240 }) {
        scene.step(time - now);
        now = time;
        COMPARE_SIZE(motion, spring.at(time / 1000.0, 360, 328).first,
                     spring.at(time / 1000.0, 568, 270).first);
    }
    if (!standard)
        QVERIFY(sizeOf(motion).height() < 270.0);
    scene.step(1500);
    QCOMPARE(sizeOf(motion), field);
    QVERIFY(!motion->property("moving").toBool());
}

void tst_DialogSizeMotion::springsBend()
{
    SteppedScene scene(expressive("true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    springTo(scene, motion, field);
    scene.step(80);
    const auto width = expressiveSpatial.at(0.08, 360, 328);
    const auto height = expressiveSpatial.at(0.08, 568, 270);
    springTo(scene, motion, calendar);
    COMPARE_SIZE(motion, width.first, height.first);
    scene.step(40);
    COMPARE_SIZE(motion, expressiveSpatial.at(0.04, width.first, 360, width.second).first,
                 expressiveSpatial.at(0.04, height.first, 568, height.second).first);
    scene.step(1500);
    QCOMPARE(sizeOf(motion), calendar);
}

// The spring is that of one change: the window's own goes the 200 ms, from where the size is
void tst_DialogSizeMotion::turnedOnTheWayOfASpring()
{
    SteppedScene scene(expressive("true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    springTo(scene, motion, field);
    scene.step(80);
    const QSizeF from = sizeOf(motion);
    scene.root()->setProperty("goal", wide);
    scene.step(0);
    QCOMPARE(sizeOf(motion), from);
    scene.step(196);
    QVERIFY(sizeOf(motion).width() < 496.0);
    scene.step(4);
    QCOMPARE(sizeOf(motion), wide);
}

void tst_DialogSizeMotion::noSprings_data()
{
    QTest::addColumn<bool>("level");
    QTest::newRow("Material 3") << false;
    QTest::newRow("nobody asked for one") << true;
}

void tst_DialogSizeMotion::noSprings()
{
    QFETCH(bool, level);

    SteppedScene scene(level ? expressive("true") : motionScene("true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    if (!level)
        QVERIFY(QMetaObject::invokeMethod(motion, "beginChange"));
    scene.root()->setProperty("goal", field);
    QVERIFY(QMetaObject::invokeMethod(motion, "endChange"));
    scene.step(0);
    scene.step(60);
    COMPARE_SIZE(motion, 355.849, 529.347);
    scene.step(140);
    QCOMPARE(sizeOf(motion), field);
}

// An app that changes it back at once: what comes later is another change
void tst_DialogSizeMotion::changeOfNoSize()
{
    SteppedScene scene(expressive("true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    springTo(scene, motion, calendar);
    QVERIFY(!motion->property("moving").toBool());
    scene.root()->setProperty("goal", field);
    scene.step(0);
    scene.step(60);
    COMPARE_SIZE(motion, 355.849, 529.347);
    scene.step(140);
    QCOMPARE(sizeOf(motion), field);
}

void tst_DialogSizeMotion::tellsWhenItMoves()
{
    SteppedScene scene(expressive("true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    QSignalSpy told(motion, SIGNAL(movingChanged()));
    scene.root()->setProperty("goal", field);
    QVERIFY(motion->property("moving").toBool());
    // by a spring from the middle of the 200 ms: it moves still
    scene.step(0);
    scene.step(60);
    springTo(scene, motion, calendar);
    QCOMPARE(told.size(), 1);
    scene.step(1500);
    QVERIFY(!motion->property("moving").toBool());
    QCOMPARE(told.size(), 2);
    scene.root()->setProperty("there", false);
    scene.root()->setProperty("goal", field);
    QCOMPARE(told.size(), 2);
}

void tst_DialogSizeMotion::landsOnTheWayOfASpring()
{
    SteppedScene scene(expressive("true"));
    QVERIFY2(scene.isValid(), "the page does not load");
    auto *motion = scene.find<QObject>(QStringLiteral("motion"));
    QVERIFY(motion);
    springTo(scene, motion, field);
    scene.step(80);
    QVERIFY(QMetaObject::invokeMethod(motion, "land"));
    QCOMPARE(sizeOf(motion), field);
    QVERIFY(!motion->property("moving").toBool());
    scene.step(80);
    QCOMPARE(sizeOf(motion), field);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DialogSizeMotion>(argc, argv);
}

#include "tst_dialogsizemotion.moc"
