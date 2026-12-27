// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "wavyprogress/wavyprogressgeometry.h"
#include "wavyprogress/wavyprogressmotion.h"

#include <cmath>

using Material3::CircularWavyProgressMotion;
using Material3::LinearWavyProgressMotion;
using Material3::WavyProgressMotionBase;
using namespace Material3::WavyProgress;
namespace Motion = Material3::WavyProgressMotion;

// The wavy progress indicators on a clock of the test (steppedscene.h): what they draw at
// times of the origin's animations (compose material3: ProgressIndicator.kt:930-1076,
// WavyProgressIndicator.kt:501-512, and the nodes of internal/LinearWavyProgressModifiers.kt,
// LW, and internal/CircularWavyProgressModifiers.kt, CW), that they move only while there is
// something that moves and somebody sees it, and where their colors lie in the picture.
class tst_WavyProgressAnimation : public QObject
{
    Q_OBJECT

private slots:
    void linearWaveMoves();
    void linearAmplitudeFollowsTheValue();
    void linearIndeterminateAtItsTimes();
    void circularWaveMoves();
    void circularIndeterminateAtItsTimes();
    void movesOnlyWhileSomethingMoves_data();
    void movesOnlyWhileSomethingMoves();
    void aChangeWhileHiddenIsThereAtOnce_data();
    void aChangeWhileHiddenIsThereAtOnce();
    void linearPixels();
    void linearPixelsMirrored();
    void circularPixels();
};

// the baseline scheme, light
static const QColor primary(0x67, 0x50, 0xa4);
static const QColor secondaryContainer(0xe8, 0xde, 0xf8);

static QByteArray linearScene(const QByteArray &properties)
{
    return "Item { width: 280; height: 48; Theme.brightness: Theme.Light\n"
           "LinearWavyProgressIndicator { objectName: \"indicator\"; x: 20; y: 19\n"
            + properties + " } }";
}

static QByteArray circularScene(const QByteArray &properties)
{
    return "Item { width: 96; height: 96; Theme.brightness: Theme.Light\n"
           "CircularWavyProgressIndicator { objectName: \"indicator\"; x: 24; y: 24\n"
            + properties + " } }";
}

#define COMPARE_WITHIN(actual, expected, tolerance)                                           \
    do {                                                                                      \
        const double actualValue = (actual);                                                  \
        const double expectedValue = (expected);                                              \
        QVERIFY2(std::abs(actualValue - expectedValue) <= (tolerance),                        \
                 qPrintable(QStringLiteral("%1, expected %2")                                 \
                                    .arg(actualValue, 0, 'g', 12)                             \
                                    .arg(expectedValue, 0, 'g', 12)));                        \
    } while (false)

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

// the defaults of the linear indicator (tst_wavyprogressgeometry.cpp)
static LinearInput linearInput(const QList<double> &fractions, double amplitude,
                               double waveOffset, double wavelength)
{
    LinearInput input;
    input.width = 240.0;
    input.height = 10.0;
    input.wavelength = wavelength;
    input.fractions = fractions;
    input.amplitude = amplitude;
    input.waveOffset = waveOffset;
    input.gapSize = 4.0;
    input.strokeWidth = 4.0;
    input.trackStrokeWidth = 4.0;
    return input;
}

static CircularInput circularInput(double endProgress, double amplitude, double waveOffset,
                                   bool motion = true)
{
    CircularInput input;
    input.width = 48.0;
    input.height = 48.0;
    input.wavelength = 15.0;
    input.strokeWidth = 4.0;
    input.trackStrokeWidth = 4.0;
    input.gapSize = 4.0;
    input.amplitude = amplitude;
    input.waveOffset = waveOffset;
    input.endProgress = endProgress;
    input.motion = motion;
    return input;
}

// With a value in the wave's range the line is a wave from its creation, and the wave moves
// one wavelength a second (LW:301-321)
void tst_WavyProgressAnimation::linearWaveMoves()
{
    SteppedScene scene(linearScene("value: 0.5"));
    QVERIFY(scene.isValid());
    const QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const auto *motion = indicator->findChild<LinearWavyProgressMotion *>();
    QVERIFY(motion);
    QCOMPARE(motion->shownAmplitude(), 1.0);
    QCOMPARE(motion->waveOffset(), 0.0);
    QCOMPARE(motion->progressPath(),
             svgPath(linearPaths(linearInput({ 0.0, 0.5 }, 1.0, 0.0, 40.0)).progress));

    int now = 0;
    for (const int milliseconds : { 8, 250, 500, 1000, 1300 }) {
        scene.step(milliseconds - now);
        now = milliseconds;
        const double offset = std::fmod(milliseconds / 1000.0, 1.0);
        COMPARE_WITHIN(motion->waveOffset(), offset, 1e-9);
        QCOMPARE(motion->progressPath(),
                 svgPath(linearPaths(linearInput({ 0.0, 0.5 }, 1.0, motion->waveOffset(), 40.0))
                                 .progress));
        // the track and the stop indicator stay
        QCOMPARE(motion->trackPath(), QStringLiteral("M238 5L128 5"));
        QCOMPARE(motion->stopIndicatorSize(), 4.0);
    }
    // 1300 ms: the picture of 300 ms
    QCOMPARE(motion->progressPath(),
             svgPath(linearPaths(linearInput({ 0.0, 0.5 }, 1.0, 0.3, 40.0)).progress));
}

// The amplitude takes 500 ms from flat to the wave, by the standard curve, and back by the
// emphasized accelerate one (WP:501-512); the wave moves while it is drawn
void tst_WavyProgressAnimation::linearAmplitudeFollowsTheValue()
{
    SteppedScene scene(linearScene("value: 0.05"));
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const auto *motion = indicator->findChild<LinearWavyProgressMotion *>();
    QVERIFY(motion);
    QCOMPARE(motion->shownAmplitude(), 0.0);
    scene.step(300);
    QVERIFY(!anyAnimationRuns(indicator));
    QCOMPARE(motion->waveOffset(), 0.0);

    indicator->setProperty("value", 0.5);
    QCOMPARE(motion->shownAmplitude(), 0.0); // nothing steps
    QCOMPARE(motion->trackPath(), QStringLiteral("M238 5L128 5")); // the value is there at once
    struct Moment
    {
        int milliseconds;
        double amplitude;
    };
    int now = 0;
    for (const Moment &moment : { Moment { 8, 0.002340380 }, Moment { 100, 0.5 },
                                  Moment { 248, 0.875342693 }, Moment { 400, 0.984862080 },
                                  Moment { 500, 1.0 }, Moment { 800, 1.0 } }) {
        scene.step(moment.milliseconds - now);
        now = moment.milliseconds;
        COMPARE_WITHIN(motion->shownAmplitude(), moment.amplitude, 1e-8);
        COMPARE_WITHIN(motion->waveOffset(), moment.milliseconds / 1000.0, 1e-9);
        QCOMPARE(motion->progressPath(),
                 svgPath(linearPaths(linearInput({ 0.0, 0.5 }, motion->shownAmplitude(),
                                                 motion->waveOffset(), 40.0))
                                 .progress));
        QVERIFY(anyAnimationRuns(indicator));
    }

    // to the end: flat again, from the whole wave
    indicator->setProperty("value", 1.0);
    QCOMPARE(motion->shownAmplitude(), 1.0);
    scene.step(248);
    COMPARE_WITHIN(motion->shownAmplitude(), 0.848737575, 1e-8);
    scene.step(252);
    QCOMPARE(motion->shownAmplitude(), 0.0);
    QCOMPARE(motion->progressPath(), QStringLiteral("M2 5Q120 5 238 5"));
    scene.step(100);
    QVERIFY(!anyAnimationRuns(indicator));
}

// Indeterminate, the two lines are where the origin's keyframes are (PI:980-1025), as waves
// of the wavelength 20 that move a wavelength a second
void tst_WavyProgressAnimation::linearIndeterminateAtItsTimes()
{
    SteppedScene scene(linearScene("indeterminate: true"));
    QVERIFY(scene.isValid());
    const QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const auto *motion = indicator->findChild<LinearWavyProgressMotion *>();
    QVERIFY(motion);
    QVERIFY(anyAnimationRuns(indicator));
    QCOMPARE(motion->progressPath(), QString());
    QCOMPARE(motion->trackPath(), QStringLiteral("M238 5L2 5"));
    QVERIFY(!indicator->property("stopIndicatorItem").value<QQuickItem *>());

    int now = 0;
    for (const int milliseconds : { 248, 500, 900, 1200, 1600, 1750 + 500, 3 * 1750 + 1200 }) {
        scene.step(milliseconds - now);
        now = milliseconds;
        const Motion::LinearLines lines = Motion::linearIndeterminate(milliseconds);
        COMPARE_WITHIN(motion->waveOffset(), std::fmod(milliseconds / 1000.0, 1.0), 1e-9);
        const LinearPaths paths =
                linearPaths(linearInput({ lines.firstTail, lines.firstHead, lines.secondTail,
                                          lines.secondHead },
                                        1.0, motion->waveOffset(), 20.0));
        QCOMPARE(motion->progressPath(), svgPath(paths.progress));
        QCOMPARE(motion->trackPath(), svgPath(paths.track));
        QCOMPARE(motion->stopIndicatorSize(), 0.0);
    }
    // at 1200 ms of a cycle both lines are drawn: the first from 0.82 to the end, the
    // second from 0.072 to 0.28 of the width
    QVERIFY(!motion->paths().progress.at(0).isEmpty());
    QVERIFY(!motion->paths().progress.at(1).isEmpty());
    COMPARE_WITHIN(motion->paths().progress.at(1).last().end.x(), 0.279813096 * 240, 0.6);
}

// Round the circle the wave takes nine seconds, one for each of its nine waves (CW:350-355)
void tst_WavyProgressAnimation::circularWaveMoves()
{
    SteppedScene scene(circularScene("value: 0.5"));
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const auto *motion = indicator->findChild<CircularWavyProgressMotion *>();
    QVERIFY(motion);
    QCOMPARE(motion->vertexCount(), 9);
    QCOMPARE(motion->shownAmplitude(), 1.0);
    QCOMPARE(motion->rotation(), 0.0);

    CircularWave wave;
    int now = 0;
    for (const int milliseconds : { 0, 500, 1000, 4500, 9000, 9900 }) {
        scene.step(milliseconds - now);
        now = milliseconds;
        COMPARE_WITHIN(motion->waveOffset(), std::fmod(milliseconds / 9000.0, 1.0), 1e-9);
        wave.update(circularInput(0.5, 1.0, motion->waveOffset()), false);
        QVERIFY(!motion->progressPath().isEmpty());
        QCOMPARE(motion->progressPath(), svgPath(wave.progress()));
        QCOMPARE(motion->trackPath(), svgPath(wave.track()));
        QCOMPARE(indicator->property("indicatorItem").value<QQuickItem *>()->rotation(), 0.0);
    }

    // To the end: the wave becomes the circle in 500 ms, drawn from the morph between the
    // two (CW:612), and then stands (CW:599-603)
    indicator->setProperty("value", 1.0);
    scene.step(248);
    COMPARE_WITHIN(motion->shownAmplitude(), 0.848737575, 1e-8);
    QVERIFY(motion->wave().hasMorph());
    wave.update(circularInput(1.0, motion->shownAmplitude(), motion->waveOffset()), true);
    QCOMPARE(motion->progressPath(), svgPath(wave.progress()));
    QCOMPARE(motion->trackPath(), QString());
    scene.step(252);
    QCOMPARE(motion->shownAmplitude(), 0.0);
    scene.step(100);
    QVERIFY(!anyAnimationRuns(indicator));
}

// Indeterminate, the picture is turned by the two turns and a quarter and the arc is as long
// as the origin's keyframes say (PI:930-977; CW:831-858)
void tst_WavyProgressAnimation::circularIndeterminateAtItsTimes()
{
    SteppedScene scene(circularScene("indeterminate: true"));
    QVERIFY(scene.isValid());
    const QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const auto *motion = indicator->findChild<CircularWavyProgressMotion *>();
    QVERIFY(motion);
    const QQuickItem *shape = indicator->property("indicatorItem").value<QQuickItem *>();
    QVERIFY(shape);
    QVERIFY(anyAnimationRuns(indicator));
    QCOMPARE(shape->rotation(), 90.0);

    struct Moment
    {
        int milliseconds;
        double rotation; // global + additional + 90
        double sweep;
    };
    // the values of tst_wavyprogressmotion.cpp, circularTurns
    const Moment moments[] = {
        { 100, 18.0 + 30.0 + 90.0, 0.125666667 },     { 1000, 180.0 + 90.0 + 90.0, 0.356666667 },
        { 1650, 297.0 + 135.0 + 90.0, 0.5235 },       { 3000, 540.0 + 180.0 + 90.0, 0.87 },
        { 4000, 720.0 + 270.0 + 90.0, 0.306451900 },  { 6100, 18.0 + 30.0 + 90.0, 0.125666667 },
    };
    CircularWave wave;
    int now = 0;
    for (const Moment &moment : moments) {
        scene.step(moment.milliseconds - now);
        now = moment.milliseconds;
        COMPARE_WITHIN(shape->rotation(), moment.rotation, 1e-9);
        COMPARE_WITHIN(motion->waveOffset(), std::fmod(moment.milliseconds / 9000.0, 1.0), 1e-9);
        // the paths are those of the sweep at that time, which the nine digits here do not
        // always give to the last
        wave.update(circularInput(Motion::circularSweep(moment.milliseconds), 1.0,
                                  motion->waveOffset()),
                    false);
        COMPARE_WITHIN(Motion::circularSweep(moment.milliseconds), moment.sweep, 1e-8);
        QCOMPARE(motion->progressPath(), svgPath(wave.progress()));
        QCOMPARE(motion->trackPath(), svgPath(wave.track()));
    }
}

void tst_WavyProgressAnimation::movesOnlyWhileSomethingMoves_data()
{
    QTest::addColumn<QByteArray>("qml");

    QTest::newRow("linear") << linearScene("");
    QTest::newRow("circular") << circularScene("");
}

void tst_WavyProgressAnimation::movesOnlyWhileSomethingMoves()
{
    QFETCH(QByteArray, qml);
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);

    // a flat line: nothing moves
    scene.step(100);
    QVERIFY(!anyAnimationRuns(indicator));
    indicator->setProperty("value", 0.05);
    scene.step(100);
    QVERIFY(!anyAnimationRuns(indicator));

    // a wave: the amplitude on its way, and then the wave
    indicator->setProperty("value", 0.5);
    scene.step(100);
    QVERIFY(anyAnimationRuns(indicator));
    scene.step(900);
    QVERIFY(anyAnimationRuns(indicator));

    // a wave that stands: nothing moves
    indicator->setProperty("waveSpeed", 0.0);
    scene.step(100);
    QVERIFY(!anyAnimationRuns(indicator));
    indicator->setProperty("waveSpeed", 40.0);
    scene.step(100);
    QVERIFY(anyAnimationRuns(indicator));

    // nobody sees it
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

    // flat again, after the way there
    indicator->setProperty("value", 0.99);
    scene.step(400);
    QVERIFY(anyAnimationRuns(indicator));
    scene.step(200);
    QVERIFY(!anyAnimationRuns(indicator));

    // indeterminate: always, also flat
    indicator->setProperty("indeterminate", true);
    scene.step(100);
    QVERIFY(anyAnimationRuns(indicator));
    indicator->setProperty("amplitude", 0.0);
    scene.step(600);
    QVERIFY(anyAnimationRuns(indicator));
    indicator->setVisible(false);
    scene.step(100);
    QVERIFY(!anyAnimationRuns(indicator));
}

void tst_WavyProgressAnimation::aChangeWhileHiddenIsThereAtOnce_data()
{
    movesOnlyWhileSomethingMoves_data();
}

void tst_WavyProgressAnimation::aChangeWhileHiddenIsThereAtOnce()
{
    QFETCH(QByteArray, qml);
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    QQuickItem *indicator = scene.find("indicator");
    QVERIFY(indicator);
    const auto *motion = indicator->findChild<WavyProgressMotionBase *>();
    QVERIFY(motion);

    indicator->setVisible(false);
    scene.step(0);
    indicator->setProperty("value", 0.5);
    QCOMPARE(motion->shownAmplitude(), 1.0);
    indicator->setVisible(true);
    scene.step(100);
    QCOMPARE(motion->shownAmplitude(), 1.0);
    // a way that is on when it is hidden is at its end
    indicator->setProperty("value", 1.0);
    scene.step(100);
    QVERIFY(motion->shownAmplitude() > 0.0 && motion->shownAmplitude() < 1.0);
    indicator->setVisible(false);
    scene.step(0);
    QCOMPARE(motion->shownAmplitude(), 0.0);
}

static bool isNearly(QColor color, QColor expected)
{
    const int tolerance = 12;
    return qAbs(color.red() - expected.red()) <= tolerance
            && qAbs(color.green() - expected.green()) <= tolerance
            && qAbs(color.blue() - expected.blue()) <= tolerance;
}

#define COMPARE_COLOR(image, x, y, expected)                                                  \
    do {                                                                                      \
        const QColor colorThere = SteppedScene::colorAt(image, x, y);                         \
        QVERIFY2(isNearly(colorThere, expected),                                              \
                 qPrintable(QStringLiteral("%1 at %2, %3").arg(colorThere.name()).arg(x).arg(y))); \
    } while (false)

// A wave that stands, at the value 0.5: the line from the left end to 120, as a wave of the
// length 40 that first goes down, 3 above and below the middle; the track after a gap of 4,
// to the end; and the stop indicator in the end of the track. The indicator lies at 20, 19 of
// the scene and is 240 by 10.
void tst_WavyProgressAnimation::linearPixels()
{
    SteppedScene scene(linearScene("value: 0.5; waveSpeed: 0"));
    QVERIFY(scene.isValid());
    scene.step(100);
    const QImage image = scene.grab();
    const QColor white(Qt::white);
    const double left = 20.0;
    const double middle = 19.0 + 5.0;
    // the tops of the wave: a quarter of a wavelength in it is 3 below the middle, three
    // quarters in 3 above
    COMPARE_COLOR(image, left + 10.5, middle + 3.0, primary);
    COMPARE_COLOR(image, left + 10.5, middle - 3.5, white);
    COMPARE_COLOR(image, left + 30.5, middle - 3.0, primary);
    COMPARE_COLOR(image, left + 30.5, middle + 3.5, white);
    COMPARE_COLOR(image, left + 50.5, middle + 3.0, primary);
    COMPARE_COLOR(image, left + 90.5, middle + 3.0, primary);
    COMPARE_COLOR(image, left + 110.5, middle - 3.0, primary);
    // where it crosses the middle
    COMPARE_COLOR(image, left + 20.5, middle, primary);
    COMPARE_COLOR(image, left + 60.5, middle, primary);
    // its head, with the round cap up to 122
    COMPARE_COLOR(image, left + 119.5, middle, primary);
    COMPARE_COLOR(image, left + 120.2, middle, primary);
    // the gap of 4
    COMPARE_COLOR(image, left + 123.0, middle, white);
    COMPARE_COLOR(image, left + 125.0, middle, white);
    // the track from 126 to the end, straight
    COMPARE_COLOR(image, left + 127.5, middle, secondaryContainer);
    COMPARE_COLOR(image, left + 180.5, middle, secondaryContainer);
    COMPARE_COLOR(image, left + 180.5, middle - 1.5, secondaryContainer);
    COMPARE_COLOR(image, left + 180.5, middle - 3.0, white);
    COMPARE_COLOR(image, left + 234.5, middle, secondaryContainer);
    // the stop indicator, 4 wide at the end
    COMPARE_COLOR(image, left + 238.0, middle, primary);
    // nothing outside
    COMPARE_COLOR(image, left - 1.5, middle, white);
    COMPARE_COLOR(image, left + 241.5, middle, white);
    COMPARE_COLOR(image, left + 60.5, 19.0 - 1.5, white);
    COMPARE_COLOR(image, left + 60.5, 19.0 + 11.5, white);
}

// In a right-to-left layout the picture is turned by half a turn (LW:522): the line begins at
// the right end and the stop indicator lies at the left one
void tst_WavyProgressAnimation::linearPixelsMirrored()
{
    SteppedScene scene(linearScene("value: 0.05; LayoutMirroring.enabled: true"));
    QVERIFY(scene.isValid());
    scene.step(100);
    const QImage image = scene.grab();
    const QColor white(Qt::white);
    const double left = 20.0;
    const double middle = 19.0 + 5.0;
    // flat: the line from 240 to 240 - 14, a gap of 4, the track to the left end
    COMPARE_COLOR(image, left + 238.0, middle, primary);
    COMPARE_COLOR(image, left + 228.0, middle, primary);
    COMPARE_COLOR(image, left + 224.0, middle, white);
    COMPARE_COLOR(image, left + 220.0, middle, secondaryContainer);
    COMPARE_COLOR(image, left + 100.5, middle, secondaryContainer);
    COMPARE_COLOR(image, left + 6.5, middle, secondaryContainer);
    COMPARE_COLOR(image, left + 2.0, middle, primary);
}

// A wave that stands, at the value 0.25: the arc from twelve to three o'clock, the track
// after a gap to a gap before twelve o'clock. The indicator lies at 24, 24 of the scene and
// is 48 by 48; its circle has a radius of nearly 22 around the middle.
void tst_WavyProgressAnimation::circularPixels()
{
    SteppedScene scene(circularScene("value: 0.25; waveSpeed: 0; amplitude: 0"));
    QVERIFY(scene.isValid());
    scene.step(100);
    const QImage image = scene.grab();
    const QColor white(Qt::white);
    const QPointF middle(48.0, 48.0);
    const double radius = 21.45;
    const auto at = [&](double degrees) { // from twelve o'clock, clockwise
        const double radians = (degrees - 90.0) * M_PI / 180.0;
        return QPointF(middle.x() + radius * std::cos(radians),
                       middle.y() + radius * std::sin(radians));
    };
    // the arc: a quarter of the circle
    for (const double degrees : { 2.0, 45.0, 88.0 })
        COMPARE_COLOR(image, at(degrees).x(), at(degrees).y(), primary);
    // The gaps: the track begins 8 along the circle after the arc and ends as far before
    // twelve o'clock, 21.4 degrees, of which the round caps take 2 at each end, 5.3 degrees
    COMPARE_COLOR(image, at(90.0 + 10.7).x(), at(90.0 + 10.7).y(), white);
    COMPARE_COLOR(image, at(360.0 - 10.7).x(), at(360.0 - 10.7).y(), white);
    // the track
    for (const double degrees : { 120.0, 180.0, 270.0, 335.0 })
        COMPARE_COLOR(image, at(degrees).x(), at(degrees).y(), secondaryContainer);
    // nothing in the middle and outside
    COMPARE_COLOR(image, middle.x(), middle.y(), white);
    COMPARE_COLOR(image, middle.x() + 12.0, middle.y(), white);
    COMPARE_COLOR(image, 24.0 - 1.5, 48.0, white);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_WavyProgressAnimation>(argc, argv);
}

#include "tst_wavyprogressanimation.moc"
