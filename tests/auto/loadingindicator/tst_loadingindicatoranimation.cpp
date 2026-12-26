// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "loadingindicator/loadingindicatormotion.h"

#include <QtGui/QAccessible>

#include <cmath>

using namespace Material3::LoadingMotion;

// The loading indicator on a clock of the test (steppedscene.h): how far its shape is turned
// at moments of the indeterminate animation, through the animation of its QML file; that
// the animation runs only while the indicator is indeterminate and visible, also when it is
// disabled; that it goes on from where it was; and what assistive technology gets of it.
// What the turn at a moment is in the original is tested in tst_loadingindicatormotion.cpp,
// whose functions give the numbers here.
class tst_LoadingIndicatorAnimation : public QObject
{
    Q_OBJECT

private slots:
    void turnAtMoments();
    void shapeAtMoments();
    void runsOnlyWhileIndeterminateAndVisible();
    void runsWhileDisabled();
    void goesOnWhereItWas();
    void beginsWithTheFirstShapeWhenIndeterminate();
    void accessibility();
};

// The reference scenes loading_indicator/* (tools/golden/lib/scenes/loading_indicator.dart):
// the indicator in the middle of its box
static QByteArray sceneOf(const QByteArray &properties = "indeterminate: true")
{
    return "Item { width: 96; height: 96; Theme.brightness: Theme.Light\n"
           "LoadingIndicator { objectName: \"indicator\"\n"
           "anchors.centerIn: parent; anchors.alignWhenCentered: false\n"
            + properties + " } }";
}

// The shape as it is drawn: the first child of the box of the active indicator
static QQuickItem *shapeOf(const QQuickItem *indicator)
{
    const QQuickItem *box = indicator->property("indicatorItem").value<QQuickItem *>();
    return box && !box->childItems().isEmpty() ? box->childItems().first() : nullptr;
}

// Its outline, a path of SVG
static QString pathOf(const QQuickItem *indicator)
{
    const QObject *motion = indicator->findChild<Material3::LoadingIndicatorMotion *>();
    return motion ? motion->property("path").toString() : QString();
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

static double degrees(double radians)
{
    return radians * 180 / M_PI;
}

#define COMPARE_TURN(shape, radians)                                                          \
    QVERIFY2(std::abs((shape)->rotation() - degrees(radians)) < 1e-9,                         \
             qPrintable(QStringLiteral("turned by %1, expected %2")                           \
                                .arg((shape)->rotation(), 0, 'g', 15)                         \
                                .arg(degrees(radians), 0, 'g', 15)))

// loading_indicator.dart:330-347, at the moments of the reference scenes and around the end
// of a morph, of the seven morphs (4550 ms) and of a turn (4666 ms)
void tst_LoadingIndicatorAnimation::turnAtMoments()
{
    SteppedScene scene(sceneOf());
    QVERIFY(scene.isValid());
    const QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const QQuickItem *shape = shapeOf(indicator);
    QVERIFY(shape);

    int now = 0;
    for (const int ms : { 0, 16, 100, 200, 325, 649, 650, 651, 1000, 1300, 2600, 4549, 4550,
                          4666, 4667, 9332, 18200, 18201 }) {
        scene.step(ms - now);
        now = ms;
        COMPARE_TURN(shape, indeterminatePose(ms * 1000ll, 7, 0.0).rotation);
    }
}

// The shape at those moments: the outline of the morph the original has there
void tst_LoadingIndicatorAnimation::shapeAtMoments()
{
    SteppedScene scene(sceneOf());
    QVERIFY(scene.isValid());
    const QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);

    Material3::LoadingIndicatorMotion expected;
    expected.setExtent(48);
    expected.setIndeterminate(true);
    QCOMPARE(pathOf(indicator), expected.path());
    QVERIFY(!pathOf(indicator).isEmpty());

    int now = 0;
    for (const int ms : { 100, 325, 650, 1000, 4550, 5000 }) {
        scene.step(ms - now);
        now = ms;
        expected.setClock(ms);
        QCOMPARE(pathOf(indicator), expected.path());
    }
}

void tst_LoadingIndicatorAnimation::runsOnlyWhileIndeterminateAndVisible()
{
    SteppedScene scene(sceneOf(""));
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

// The source has no disabled indicator, and Qt Quick's enabled is inherited: a page that is
// disabled while it loads must not stop the indicator that says so. As the other progress
// indicators, it goes on.
void tst_LoadingIndicatorAnimation::runsWhileDisabled()
{
    SteppedScene scene(sceneOf());
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const QQuickItem *shape = shapeOf(indicator);
    QVERIFY(shape);

    scene.step(100);
    indicator->setEnabled(false);
    scene.step(100);
    QVERIFY(anyAnimationRuns(indicator));
    COMPARE_TURN(shape, indeterminatePose(200000, 7, 0.0).rotation);

    // disabled because what it lies in is
    indicator->setEnabled(true);
    scene.root()->setEnabled(false);
    scene.step(100);
    QVERIFY(anyAnimationRuns(indicator));
    COMPARE_TURN(shape, indeterminatePose(300000, 7, 0.0).rotation);
}

// An indicator that was hidden stands where it stood and goes on from there: the time it was
// hidden does not count, and it does not begin again
void tst_LoadingIndicatorAnimation::goesOnWhereItWas()
{
    SteppedScene scene(sceneOf());
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const QQuickItem *shape = shapeOf(indicator);
    QVERIFY(shape);

    scene.step(300);
    COMPARE_TURN(shape, indeterminatePose(300000, 7, 0.0).rotation);
    const QString path = pathOf(indicator);

    indicator->setVisible(false);
    scene.step(500);
    COMPARE_TURN(shape, indeterminatePose(300000, 7, 0.0).rotation);
    QCOMPARE(pathOf(indicator), path);

    indicator->setVisible(true);
    scene.step(0);
    COMPARE_TURN(shape, indeterminatePose(300000, 7, 0.0).rotation);
    QCOMPARE(pathOf(indicator), path);
    scene.step(100);
    COMPARE_TURN(shape, indeterminatePose(400000, 7, 0.0).rotation);
}

// loading_indicator.dart:410-417: from a value, the first shape at the value's turn, and its
// own time from there
void tst_LoadingIndicatorAnimation::beginsWithTheFirstShapeWhenIndeterminate()
{
    SteppedScene scene(sceneOf("value: 0.7"));
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const QQuickItem *shape = shapeOf(indicator);
    QVERIFY(shape);
    scene.step(200);
    COMPARE_TURN(shape, determinateRotation(0.7));

    indicator->setProperty("indeterminate", true);
    scene.step(0);
    COMPARE_TURN(shape, determinateRotation(0.7));
    scene.step(100);
    COMPARE_TURN(shape, indeterminatePose(100000, 7, determinateRotation(0.7)).rotation);

    // a value again, and indeterminate again: from that value's turn, at its start
    indicator->setProperty("indeterminate", false);
    indicator->setProperty("value", 0.2);
    scene.step(50);
    COMPARE_TURN(shape, determinateRotation(0.2));
    indicator->setProperty("indeterminate", true);
    scene.step(650);
    COMPARE_TURN(shape, indeterminatePose(650000, 7, determinateRotation(0.2)).rotation);
}

// What assistive technology gets: a progress bar with its name, its value and the range of
// that; indeterminate, an indicator with its name and without a value
// (loading_indicator.dart:541-547)
void tst_LoadingIndicatorAnimation::accessibility()
{
    QAccessible::setActive(true);
    SteppedScene scene(sceneOf("from: 0; to: 200; value: 50\n"
                               "Accessible.name: \"Loading the page\""));
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);

    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(indicator);
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ProgressBar);
    // the source's semanticsLabel (loading_indicator.dart:543)
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Loading the page"));
    QVERIFY(!interface->state().focusable);
    QVERIFY(!interface->state().invisible);
    QAccessibleValueInterface *value = interface->valueInterface();
    QVERIFY(value);
    QCOMPARE(value->currentValue().toDouble(), 50.0);
    QCOMPARE(value->minimumValue().toDouble(), 0.0);
    QCOMPARE(value->maximumValue().toDouble(), 200.0);
    indicator->setProperty("value", 150.0);
    QCOMPARE(value->currentValue().toDouble(), 150.0);

    indicator->setProperty("indeterminate", true);
    scene.step(0);
    interface = QAccessible::queryAccessibleInterface(indicator);
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Indicator);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Loading the page"));
    QVERIFY(!interface->state().focusable);
    QVERIFY(!interface->valueInterface());

    // a contained one is the same to it
    indicator->setProperty("contained", true);
    indicator->setProperty("indeterminate", false);
    scene.step(0);
    interface = QAccessible::queryAccessibleInterface(indicator);
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ProgressBar);
    QVERIFY(interface->valueInterface());

    // no stop of the keyboard focus
    QVERIFY(!indicator->activeFocusOnTab());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_LoadingIndicatorAnimation>(argc, argv);
}

#include "tst_loadingindicatoranimation.moc"
