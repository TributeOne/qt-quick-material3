// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "progress/progressmotion.h"

#include <QtGui/QAccessible>

#include <cmath>

// The progress indicators on a clock of the test (steppedscene.h): where the lines of the
// indeterminate linear indicator are and what the circular one draws at the time points
// of the reference scenes, that the animation runs only while an indicator is
// indeterminate and visible, and what assistive technology is told.
class tst_ProgressAnimation : public QObject
{
    Q_OBJECT

private slots:
    void linearAtTheReferenceTimes();
    void linearPixelsAtAMoment();
    void linearRepeats();
    void circularAtTheReferenceTimes_data();
    void circularAtTheReferenceTimes();
    void circularCaps();
    void runsOnlyWhileIndeterminateAndVisible_data();
    void runsOnlyWhileIndeterminateAndVisible();
    void beginsAgainAtItsStart();
    void accessibility_data();
    void accessibility();
};

// the baseline scheme, light
static const QColor primary(0x67, 0x50, 0xa4);
static const QColor secondaryContainer(0xe8, 0xde, 0xf8);

// The reference scenes linear_progress/indeterminate and circular_progress/indeterminate
// (tools/golden/lib/scenes/progress.dart): the indicator in the middle of its box
static QByteArray linearScene(const QByteArray &properties = "indeterminate: true")
{
    return "Item { width: 240; height: 48; Theme.brightness: Theme.Light\n"
           "LinearProgressIndicator { objectName: \"indicator\"; width: 200\n"
           "anchors.centerIn: parent; anchors.alignWhenCentered: false\n"
            + properties + " } }";
}

static QByteArray circularScene(const QByteArray &properties = "indeterminate: true")
{
    return "Item { width: 96; height: 96; Theme.brightness: Theme.Light\n"
           "CircularProgressIndicator { objectName: \"indicator\"\n"
           "anchors.centerIn: parent; anchors.alignWhenCentered: false\n"
            + properties + " } }";
}

static QQuickItem *part(const QQuickItem *indicator, const char *name)
{
    return indicator->property(name).value<QQuickItem *>();
}

// the box of a part in the scene
static QRectF boxOf(const SteppedScene &scene, const QQuickItem *item)
{
    return item->mapRectToItem(scene.root(), QRectF(0.0, 0.0, item->width(), item->height()));
}

static bool near(const QRectF &box, const QRectF &expected)
{
    // the reference has three decimals; a width is the difference of two of them
    const qreal tolerance = 0.0011;
    return qAbs(box.x() - expected.x()) <= tolerance && qAbs(box.y() - expected.y()) <= tolerance
            && qAbs(box.width() - expected.width()) <= tolerance
            && qAbs(box.height() - expected.height()) <= tolerance;
}

static QByteArray text(const QRectF &box)
{
    return QStringLiteral("%1, %2, %3 x %4")
            .arg(box.x(), 0, 'f', 4)
            .arg(box.y(), 0, 'f', 4)
            .arg(box.width(), 0, 'f', 4)
            .arg(box.height(), 0, 'f', 4)
            .toUtf8();
}

static bool isNearly(QColor color, QColor expected)
{
    const int tolerance = 12;
    return qAbs(color.red() - expected.red()) <= tolerance
            && qAbs(color.green() - expected.green()) <= tolerance
            && qAbs(color.blue() - expected.blue()) <= tolerance;
}

// whether any animation declared in the item runs
static bool anyAnimationRuns(const QQuickItem *item)
{
    const QObjectList children = item->children();
    for (const QObject *child : children) {
        if (child->inherits("QQuickAbstractAnimation") && child->property("running").toBool())
            return true;
    }
    return false;
}

void tst_ProgressAnimation::linearAtTheReferenceTimes()
{
    SteppedScene scene(linearScene());
    QVERIFY(scene.isValid());
    const QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const QRectF track(20.0, 22.0, 200.0, 4.0);

    // at its start: the track alone
    QVERIFY(near(boxOf(scene, part(indicator, "background")), track));
    QVERIFY(!part(indicator, "indicatorItem"));
    QVERIFY(!part(indicator, "indicator2Item"));

    // The parts of
    // tools/golden/reference/linear_progress/indeterminate.indeterminate-<ms>.macos.light.json:
    // track always, indicator at 300 and 700 ms, indicator_2 at 1200 and 1500 ms
    struct Moment
    {
        int milliseconds;
        const char *painted;
        const char *absent;
        QRectF box;
    };
    const Moment moments[] = {
        { 300, "indicatorItem", "indicator2Item", QRectF(20.0, 22.0, 75.042, 4.0) },
        { 700, "indicatorItem", "indicator2Item", QRectF(82.733, 22.0, 132.324, 4.0) },
        { 1200, "indicator2Item", "indicatorItem", QRectF(20.0, 22.0, 95.899, 4.0) },
        { 1500, "indicator2Item", "indicatorItem", QRectF(148.924, 22.0, 65.09, 4.0) },
    };
    int now = 0;
    for (const Moment &moment : moments) {
        scene.step(moment.milliseconds - now);
        now = moment.milliseconds;
        QVERIFY(near(boxOf(scene, part(indicator, "background")), track));
        const QQuickItem *line = part(indicator, moment.painted);
        QVERIFY2(line, moment.painted);
        QVERIFY2(near(boxOf(scene, line), moment.box), text(boxOf(scene, line)).constData());
        QVERIFY2(!part(indicator, moment.absent), moment.absent);
    }
}

void tst_ProgressAnimation::linearPixelsAtAMoment()
{
    SteppedScene scene(linearScene());
    QVERIFY(scene.isValid());
    scene.step(700);
    // line 1 from 82.733 to 215.057, the track on both sides of it
    const QImage image = scene.grab();
    QCOMPARE(SteppedScene::colorAt(image, 21.0, 24.0), secondaryContainer);
    QCOMPARE(SteppedScene::colorAt(image, 81.0, 24.0), secondaryContainer);
    QCOMPARE(SteppedScene::colorAt(image, 84.0, 24.0), primary);
    QCOMPARE(SteppedScene::colorAt(image, 214.0, 24.0), primary);
    QCOMPARE(SteppedScene::colorAt(image, 217.0, 24.0), secondaryContainer);
    QCOMPARE(SteppedScene::colorAt(image, 219.0, 24.0), secondaryContainer);
    QCOMPARE(SteppedScene::colorAt(image, 19.0, 24.0), QColor(Qt::white));
    QCOMPARE(SteppedScene::colorAt(image, 221.0, 24.0), QColor(Qt::white));
}

void tst_ProgressAnimation::linearRepeats()
{
    SteppedScene scene(linearScene());
    QVERIFY(scene.isValid());
    const QQuickItem *indicator = scene.find("indicator");
    // one cycle of 1800 ms (progress_indicator.dart:25) and 300 ms of the next
    scene.step(1800 + 300);
    const QQuickItem *line = part(indicator, "indicatorItem");
    QVERIFY(line);
    QVERIFY2(near(boxOf(scene, line), QRectF(20.0, 22.0, 75.042, 4.0)),
             text(boxOf(scene, line)).constData());
    QVERIFY(!part(indicator, "indicator2Item"));
}

void tst_ProgressAnimation::circularAtTheReferenceTimes_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<double>("start"); // degrees, clockwise from three o'clock
    QTest::addColumn<double>("sweep");

    // The time points of the reference scenes circular_progress/indeterminate. The arcs
    // are the source's formulas at those times (tst_progressmotion.cpp, circularAtAMoment).
    QTest::newRow("200 ms") << 200 << -44.0934 << 99.0049;
    QTest::newRow("500 ms") << 500 << 24.7665 << 259.0813;
    QTest::newRow("800 ms") << 800 << 130.0399 << 233.5866;
    QTest::newRow("1100 ms") << 1100 << 408.5257 << 23.9607;
}

void tst_ProgressAnimation::circularAtTheReferenceTimes()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the edges of the arc are not drawn as by the graphics card");
    QFETCH(int, milliseconds);
    QFETCH(double, start);
    QFETCH(double, sweep);

    SteppedScene scene(circularScene());
    QVERIFY(scene.isValid());
    const QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    scene.step(milliseconds);

    // the part indicator of
    // tools/golden/reference/circular_progress/indeterminate.indeterminate-<ms>.macos.light.json
    const QQuickItem *shape = part(indicator, "indicatorItem");
    QVERIFY(shape);
    QCOMPARE(boxOf(scene, shape), QRectF(28.0, 28.0, 40.0, 40.0));

    // The stroke is 4 wide on a circle of the radius 18 around (48, 48). The ends are
    // square: half the stroke, 6.4 degrees on that circle, beyond the arc on either side.
    const QImage image = scene.grab();
    const auto colorAt = [&](double degrees, double radius) {
        const double radians = degrees * M_PI / 180.0;
        return SteppedScene::colorAt(image, 48.0 + radius * std::cos(radians),
                                     48.0 + radius * std::sin(radians));
    };
    for (const double share : { 0.0, 0.25, 0.5, 0.75, 1.0 }) {
        const double degrees = start + share * sweep;
        QVERIFY2(colorAt(degrees, 18.0) == primary, qPrintable(QString::number(degrees)));
        // One pixel inside of either edge: on a screen with the pixel ratio 1 the soft edge
        // of Qt Quick Shapes' curve renderer still takes a few of 255 there.
        QVERIFY2(isNearly(colorAt(degrees, 17.0), primary), colorAt(degrees, 17.0).name().toUtf8());
        QVERIFY2(isNearly(colorAt(degrees, 19.0), primary), colorAt(degrees, 19.0).name().toUtf8());
        QVERIFY(colorAt(degrees, 13.5) == QColor(Qt::white));
        QVERIFY(colorAt(degrees, 22.5) == QColor(Qt::white));
    }
    // in the square ends
    QVERIFY2(isNearly(colorAt(start - 4.0, 18.0), primary),
             colorAt(start - 4.0, 18.0).name().toUtf8());
    QVERIFY2(isNearly(colorAt(start + sweep + 4.0, 18.0), primary),
             colorAt(start + sweep + 4.0, 18.0).name().toUtf8());
    // and past them, and across the rest of the circle
    const double rest = 360.0 - sweep;
    for (const double share : { 0.0, 0.25, 0.5, 0.75, 1.0 }) {
        const double degrees = start + sweep + 10.0 + share * (rest - 20.0);
        QVERIFY2(colorAt(degrees, 18.0) == QColor(Qt::white),
                 qPrintable(QString::number(degrees)));
    }
}

void tst_ProgressAnimation::circularCaps()
{
    const auto colorBeforeTheStart = [](const QByteArray &properties, bool *valid) {
        SteppedScene scene(circularScene(properties));
        *valid = scene.isValid();
        if (!*valid)
            return QColor();
        scene.step(200);
        // 4 degrees before the start of the arc at 200 ms, on the middle of the stroke
        const double radians = (-44.0934 - 4.0) * M_PI / 180.0;
        return SteppedScene::colorAt(scene.grab(), 48.0 + 18.0 * std::cos(radians),
                                     48.0 + 18.0 * std::sin(radians));
    };
    bool valid = false;
    // square by itself (progress_indicator.dart:769-771)
    QCOMPARE(colorBeforeTheStart("indeterminate: true", &valid), primary);
    QVERIFY(valid);
    // strokeCap ?? ... (progress_indicator.dart:774): the cap that is set
    QCOMPARE(colorBeforeTheStart("indeterminate: true\n"
                                 "strokeCap: CircularProgressIndicator.Butt",
                                 &valid),
             QColor(Qt::white));
    QVERIFY(valid);
    QCOMPARE(colorBeforeTheStart("indeterminate: true\n"
                                 "strokeCap: CircularProgressIndicator.Round",
                                 &valid),
             primary);
    QVERIFY(valid);
}

void tst_ProgressAnimation::runsOnlyWhileIndeterminateAndVisible_data()
{
    QTest::addColumn<QByteArray>("qml");

    QTest::newRow("linear") << linearScene("");
    QTest::newRow("circular") << circularScene("");
}

void tst_ProgressAnimation::runsOnlyWhileIndeterminateAndVisible()
{
    QFETCH(QByteArray, qml);
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);

    // with a value nothing moves
    indicator->setProperty("value", 0.5);
    scene.step(100);
    QVERIFY(!anyAnimationRuns(indicator));

    indicator->setProperty("indeterminate", true);
    scene.step(100);
    QVERIFY(anyAnimationRuns(indicator));

    indicator->setVisible(false);
    scene.step(100);
    QVERIFY(!anyAnimationRuns(indicator));
    indicator->setVisible(true);
    scene.step(100);
    QVERIFY(anyAnimationRuns(indicator));

    // invisible because what it lies in is
    scene.root()->setVisible(false);
    scene.step(100);
    QVERIFY(!anyAnimationRuns(indicator));
    scene.root()->setVisible(true);
    scene.step(100);
    QVERIFY(anyAnimationRuns(indicator));

    indicator->setProperty("indeterminate", false);
    scene.step(100);
    QVERIFY(!anyAnimationRuns(indicator));
}

// An indicator that was hidden, or had a value, begins its animation at the start
void tst_ProgressAnimation::beginsAgainAtItsStart()
{
    SteppedScene scene(linearScene());
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    scene.step(1200);
    QVERIFY(part(indicator, "indicator2Item"));

    indicator->setVisible(false);
    scene.step(5000);
    indicator->setVisible(true);
    scene.step(300);
    const QQuickItem *line = part(indicator, "indicatorItem");
    QVERIFY(line);
    QVERIFY2(near(boxOf(scene, line), QRectF(20.0, 22.0, 75.042, 4.0)),
             text(boxOf(scene, line)).constData());
    QVERIFY(!part(indicator, "indicator2Item"));

    indicator->setProperty("value", 0.25);
    indicator->setProperty("indeterminate", false);
    scene.step(400);
    QCOMPARE(boxOf(scene, part(indicator, "indicatorItem")), QRectF(20.0, 22.0, 50.0, 4.0));
    indicator->setProperty("indeterminate", true);
    scene.step(700);
    line = part(indicator, "indicatorItem");
    QVERIFY(line);
    QVERIFY2(near(boxOf(scene, line), QRectF(82.733, 22.0, 132.324, 4.0)),
             text(boxOf(scene, line)).constData());
}

void tst_ProgressAnimation::accessibility_data()
{
    QTest::addColumn<QByteArray>("qml");

    QTest::newRow("linear") << linearScene("from: 0; to: 200; value: 50");
    QTest::newRow("circular") << circularScene("from: 0; to: 200; value: 50");
}

// A progress bar with its value; indeterminate, an indicator without one
// (progress_indicator.dart:148-162)
void tst_ProgressAnimation::accessibility()
{
    QFETCH(QByteArray, qml);
    QAccessible::setActive(true);
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);

    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(indicator);
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ProgressBar);
    QVERIFY(!interface->state().focusable);
    QAccessibleValueInterface *value = interface->valueInterface();
    QVERIFY(value);
    QCOMPARE(value->currentValue().toDouble(), 50.0);
    QCOMPARE(value->minimumValue().toDouble(), 0.0);
    QCOMPARE(value->maximumValue().toDouble(), 200.0);

    indicator->setProperty("indeterminate", true);
    scene.step(0);
    interface = QAccessible::queryAccessibleInterface(indicator);
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Indicator);
    QVERIFY(!interface->state().focusable);
    QVERIFY(!interface->valueInterface());

    // no stop of the keyboard focus
    QVERIFY(!indicator->activeFocusOnTab());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ProgressAnimation>(argc, argv);
}

#include "tst_progressanimation.moc"
