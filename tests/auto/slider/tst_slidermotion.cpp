// SPDX-License-Identifier: BSD-3-Clause
#include "slider/slidermotion.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <cmath>

using Material3::ColorScheme;
using Material3::SliderMotion;

// What a slider shows at a moment, as numbers: the functions, and a SliderMotion whose clock
// the test writes. The numbers expected are computed here from the source's rules, not taken
// from the code (SL is slider.dart, SP slider_parts.dart).
class tst_SliderMotion : public QObject
{
    Q_OBJECT

private slots:
    void snapped_data();
    void snapped();
    void tickCount_data();
    void tickCount();
    void tickIsActive();
    void stepped_data();
    void stepped();
    void indicatorShift_data();
    void indicatorShift();

    void continuousValueJumps();
    void discreteValueTakes75Milliseconds_data();
    void discreteValueTakes75Milliseconds();
    void newPlaceOnTheWay();
    void nothingMovesAtCreation();
    void placeOfTheThumb();
    void overlay();
    void indicatorStaysHalfASecond();
    void indicatorOfALongPress();
    void hoverOfTheThumbOnly();
    void focusShowsOverlayAndIndicator();
    void colors_data();
    void colors();
    void changesNothingTwice();
};

// The y of a cubic Bezier curve at the x t, solved closely. The source and the port stop at
// 0.001 in x (flutter: animation/curves.dart:396-427).
static double bezier(double a, double b, double c, double d, double t)
{
    if (t <= 0.0 || t >= 1.0)
        return t <= 0.0 ? 0.0 : 1.0;
    const auto at = [](double p, double q, double m) {
        return 3 * p * (1 - m) * (1 - m) * m + 3 * q * (1 - m) * m * m + m * m * m;
    };
    double low = 0.0;
    double high = 1.0;
    for (int i = 0; i < 60; ++i) {
        const double middle = (low + high) / 2;
        (at(a, c, middle) < t ? low : high) = middle;
    }
    return at(b, d, low);
}
static constexpr double curveTolerance = 0.006;

// Curves.easeInOut and fastOutSlowIn (flutter: animation/curves.dart:1735, 1867)
static double easeInOut(double t) { return bezier(0.42, 0.0, 0.58, 1.0, t); }
static double fastOutSlowIn(double t) { return bezier(0.4, 0.0, 0.2, 1.0, t); }

#define NEAR(actual, expected, tolerance)                                                     \
    QVERIFY2(std::abs((actual) - (expected)) <= (tolerance),                                  \
             qPrintable(QStringLiteral("%1, expected %2").arg(actual).arg(expected)))

static QColor withOpacity(QColor color, double opacity)
{
    color.setAlpha(int(std::round(255.0 * opacity)));
    return color;
}

static bool same(const QColor &a, const QColor &b)
{
    return std::abs(a.redF() - b.redF()) < 0.01 && std::abs(a.greenF() - b.greenF()) < 0.01
            && std::abs(a.blueF() - b.blueF()) < 0.01 && std::abs(a.alphaF() - b.alphaF()) < 0.01;
}

#define SAME(actual, expected)                                                                \
    QVERIFY2(same(actual, expected),                                                          \
             qPrintable((actual).name(QColor::HexArgb) + QStringLiteral(", expected ")        \
                        + (expected).name(QColor::HexArgb)))

// A slider 248 wide whose clock the test turns: the thumb goes from 24 to 224
struct Slider
{
    explicit Slider(double division = 0.0, double position = 0.0)
    {
        motion.setColorScheme(ColorScheme::light());
        motion.setDivision(division);
        motion.setSnaps(division > 0.0);
        motion.setTravelStart(24.0);
        motion.setTravelLength(200.0);
        motion.setMiddle(24.0);
        motion.setPosition(position);
        motion.componentComplete();
        QCoreApplication::processEvents();
    }
    void step(double milliseconds) { motion.setClock(now += milliseconds); }

    SliderMotion motion;
    double now = 0.0;
};

void tst_SliderMotion::snapped_data()
{
    QTest::addColumn<double>("position");
    QTest::addColumn<double>("division");
    QTest::addColumn<double>("expected");
    QTest::newRow("continuous") << 0.37 << 0.0 << 0.37;
    QTest::newRow("down") << 0.12 << 0.25 << 0.0;
    QTest::newRow("up") << 0.13 << 0.25 << 0.25;
    QTest::newRow("last") << 1.0 << 0.25 << 1.0;
    QTest::newRow("below") << -0.5 << 0.0 << 0.0;
    QTest::newRow("beyond") << 1.5 << 0.25 << 1.0;
    QTest::newRow("no multiple") << 1.0 << 0.3 << 0.9;
}

void tst_SliderMotion::snapped()
{
    QFETCH(double, position);
    QFETCH(double, division);
    QFETCH(double, expected);
    QCOMPARE(SliderMotion::snapped(position, division), expected);
}

void tst_SliderMotion::tickCount_data()
{
    QTest::addColumn<double>("division");
    QTest::addColumn<double>("travel");
    QTest::addColumn<int>("expected");
    QTest::newRow("continuous") << 0.0 << 200.0 << 0;
    QTest::newRow("four") << 0.25 << 200.0 << 5;
    QTest::newRow("ten, inexact") << 0.1 << 200.0 << 11;
    // three times 2 between two of them (SL:1824, SP:598-604)
    QTest::newRow("6 apart") << 0.03 << 200.0 << 34;
    QTest::newRow("closer") << 0.0299 << 200.0 << 0;
    QTest::newRow("no room") << 0.25 << 0.0 << 0;
}

void tst_SliderMotion::tickCount()
{
    QFETCH(double, division);
    QFETCH(double, travel);
    QFETCH(int, expected);
    QCOMPARE(SliderMotion::tickCount(division, travel), expected);
}

void tst_SliderMotion::tickIsActive()
{
    QVERIFY(SliderMotion::tickIsActive(0.25, 0.5));
    QVERIFY(SliderMotion::tickIsActive(3 * 0.1, 0.3));
    QVERIFY(!SliderMotion::tickIsActive(0.5, 0.49));
}

void tst_SliderMotion::stepped_data()
{
    QTest::addColumn<double>("position");
    QTest::addColumn<double>("division");
    QTest::addColumn<int>("steps");
    QTest::addColumn<double>("expected");
    QTest::newRow("continuous") << 0.42 << 0.0 << 1 << 0.52;
    QTest::newRow("continuous, down") << 0.42 << 0.0 << -1 << 0.32;
    QTest::newRow("discrete") << 0.5 << 0.25 << 1 << 0.75;
    QTest::newRow("between two steps") << 0.6 << 0.25 << 1 << 0.75;
    QTest::newRow("at the end") << 0.97 << 0.0 << 1 << 1.0;
    QTest::newRow("at the start") << 0.0 << 0.25 << -1 << 0.0;
}

void tst_SliderMotion::stepped()
{
    QFETCH(double, position);
    QFETCH(double, division);
    QFETCH(int, steps);
    QFETCH(double, expected);
    QCOMPARE(SliderMotion::stepped(position, division, 0.1, steps), expected);
}

void tst_SliderMotion::indicatorShift_data()
{
    QTest::addColumn<double>("box");
    QTest::addColumn<double>("center");
    QTest::addColumn<double>("textScale");
    QTest::addColumn<double>("expected");
    // SP:863-897 in a window 400 wide
    QTest::newRow("middle") << 40.0 << 200.0 << 1.0 << 0.0;
    QTest::newRow("fits left") << 40.0 << 28.0 << 1.0 << 0.0;
    QTest::newRow("left") << 40.0 << 24.0 << 1.0 << 4.0;
    QTest::newRow("right") << 40.0 << 376.0 << 1.0 << -4.0;
    QTest::newRow("wider than the window") << 420.0 << 100.0 << 1.0 << 110.0;
    QTest::newRow("wider, right") << 420.0 << 300.0 << 1.0 << -110.0;
    // the edge padding times the text scale where the box is wider than the window (SP:893, 895);
    // where it fits the text scale changes nothing
    QTest::newRow("left, scaled") << 40.0 << 24.0 << 1.3 << 4.0;
    QTest::newRow("wider, scaled") << 420.0 << 100.0 << 1.3 << 118.0 - 8.0 * 1.3;
    QTest::newRow("wider, right, scaled") << 420.0 << 300.0 << 1.3 << -118.0 + 8.0 * 1.3;
}

void tst_SliderMotion::indicatorShift()
{
    QFETCH(double, box);
    QFETCH(double, center);
    QFETCH(double, textScale);
    QFETCH(double, expected);
    QCOMPARE(SliderMotion::indicatorShift(box, center, 400.0, textScale), expected);
}

// SL:1267-1269
void tst_SliderMotion::continuousValueJumps()
{
    Slider slider;
    slider.motion.setPosition(0.7);
    QCOMPARE(slider.motion.shownPosition(), 0.7);
    QVERIFY(!slider.motion.isAnimating());
}

void tst_SliderMotion::discreteValueTakes75Milliseconds_data()
{
    QTest::addColumn<double>("to");
    QTest::newRow("one step") << 0.25;
    QTest::newRow("all") << 1.0;
}

// However far (SL:1255-1265)
void tst_SliderMotion::discreteValueTakes75Milliseconds()
{
    QFETCH(double, to);
    Slider slider(0.25);
    slider.motion.setPosition(to);
    QCOMPARE(slider.motion.shownPosition(), 0.0);
    QVERIFY(slider.motion.isAnimating());
    slider.step(25);
    NEAR(slider.motion.shownPosition(), to * easeInOut(1.0 / 3.0), curveTolerance);
    slider.step(49);
    QVERIFY(slider.motion.shownPosition() < to);
    slider.step(1);
    QCOMPARE(slider.motion.shownPosition(), to);
    QVERIFY(!slider.motion.isAnimating());
}

// It starts anew from where the thumb is and takes 75 ms again; back to where it is drawn
// within one moment there is no way
void tst_SliderMotion::newPlaceOnTheWay()
{
    Slider slider(0.25);
    slider.motion.setPosition(1.0);
    slider.step(30);
    const double from = slider.motion.shownPosition();
    slider.motion.setPosition(0.25);
    QCOMPARE(slider.motion.shownPosition(), from);
    slider.step(30);
    NEAR(slider.motion.shownPosition(), from + (0.25 - from) * easeInOut(0.4), curveTolerance);
    slider.step(45);
    QCOMPARE(slider.motion.shownPosition(), 0.25);
    slider.motion.setPosition(0.75);
    slider.motion.setPosition(0.25);
    QVERIFY(!slider.motion.isAnimating());
    QCOMPARE(slider.motion.shownPosition(), 0.25);
}

void tst_SliderMotion::nothingMovesAtCreation()
{
    SliderMotion motion;
    motion.setDivision(0.25);
    motion.setEnabled(false);
    motion.componentComplete();
    motion.setPosition(0.5);
    motion.setEnabled(true);
    QCOMPARE(motion.shownPosition(), 0.5);
    QVERIFY(!motion.isAnimating());
}

void tst_SliderMotion::placeOfTheThumb()
{
    Slider slider;
    QCOMPARE(slider.motion.thumbCenter(), 24.0);
    slider.motion.setPosition(0.25);
    QCOMPARE(slider.motion.thumbCenter(), 74.0);
    slider.motion.setMirrored(true);
    QCOMPARE(slider.motion.thumbCenter(), 174.0);
    slider.motion.setTravelLength(100.0);
    QCOMPARE(slider.motion.thumbCenter(), 99.0);
    slider.motion.setTravelLength(-20.0);
    QCOMPARE(slider.motion.thumbCenter(), 24.0);
}

// 0 to 24 in 100 ms, with the elevation from 1 to 6 (SP:693-694, 758-763)
void tst_SliderMotion::overlay()
{
    Slider slider;
    QCOMPARE(slider.motion.elevation(), 1.0);
    QVERIFY(!slider.motion.isOverlayShown());
    slider.motion.setFocused(true);
    QVERIFY(!slider.motion.isOverlayShown());
    slider.step(50);
    NEAR(slider.motion.overlayRadius(), 24.0 * fastOutSlowIn(0.5), 24 * curveTolerance);
    NEAR(slider.motion.elevation(), 1.0 + 5.0 * fastOutSlowIn(0.5), 5 * curveTolerance);
    QVERIFY(slider.motion.isOverlayShown());
    slider.step(50);
    QCOMPARE(slider.motion.overlayRadius(), 24.0);
    QCOMPARE(slider.motion.elevation(), 6.0);
    QVERIFY(!slider.motion.isAnimating());
    slider.motion.setFocused(false);
    // without a state it has no color (SL:2232-2244)
    QVERIFY(!slider.motion.isOverlayShown());
    slider.step(50);
    NEAR(slider.motion.elevation(), 1.0 + 5.0 * fastOutSlowIn(0.5), 5 * curveTolerance);
    slider.step(50);
    QCOMPARE(slider.motion.elevation(), 1.0);
    QVERIFY(!slider.motion.isAnimating());
}

// What endPress() needs of a control
class Control : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(double from MEMBER from)
    Q_PROPERTY(double to MEMBER to)
    Q_PROPERTY(double value MEMBER value)
    Q_PROPERTY(double position MEMBER value)
    Q_PROPERTY(bool live MEMBER live)
    Q_PROPERTY(bool pressed MEMBER pressed NOTIFY pressedChanged)

public:
    void release()
    {
        pressed = false;
        emit pressedChanged();
    }
    double from = 0.0;
    double to = 1.0;
    double value = 0.0;
    bool live = true;
    bool pressed = true;

signals:
    void pressedChanged();
};

// SL:1610-1618, 1632-1634
void tst_SliderMotion::indicatorStaysHalfASecond()
{
    Control control;
    Slider slider(0.25);
    slider.motion.setControl(&control);
    QSignalSpy ended(&slider.motion, &SliderMotion::ended);
    slider.motion.beginInteraction(24.0);
    slider.step(50);
    NEAR(slider.motion.indicatorScale(), fastOutSlowIn(0.5), curveTolerance);
    control.release();
    QCOMPARE(ended.count(), 1);
    slider.step(50);
    QCOMPARE(slider.motion.indicatorScale(), 1.0);
    slider.step(400);
    QCOMPARE(slider.motion.indicatorScale(), 1.0);
    slider.step(50);
    NEAR(slider.motion.indicatorScale(), fastOutSlowIn(0.5), curveTolerance);
    slider.step(50);
    QVERIFY(!slider.motion.isIndicatorShown());
    QVERIFY(!slider.motion.isAnimating());
    QCOMPARE(ended.count(), 1);
}

void tst_SliderMotion::indicatorOfALongPress()
{
    Control control;
    Slider slider(0.25);
    slider.motion.setControl(&control);
    slider.motion.beginInteraction(24.0);
    slider.step(600);
    QCOMPARE(slider.motion.indicatorScale(), 1.0);
    // held still, nothing runs
    QVERIFY(!slider.motion.isAnimating());
    control.release();
    slider.step(100);
    QVERIFY(!slider.motion.isIndicatorShown());

    // a continuous slider has none (onlyForDiscrete, SL:1465-1470)
    Slider continuous;
    continuous.motion.setControl(&control);
    continuous.motion.beginInteraction(24.0);
    continuous.step(100);
    QVERIFY(!continuous.motion.isIndicatorShown());
}

// SL:1415-1425, 1451-1461
void tst_SliderMotion::hoverOfTheThumbOnly()
{
    Slider slider(0.0, 0.5);
    slider.motion.setPointer({ 60, 24 });
    slider.motion.setHovered(true);
    slider.step(100);
    QCOMPARE(slider.motion.overlayRadius(), 0.0);
    slider.motion.setPointer({ 101, 24 });
    slider.step(100);
    QCOMPARE(slider.motion.overlayRadius(), 24.0);
    SAME(slider.motion.overlayColor(), withOpacity(ColorScheme::light().primary(), 0.08));
    // off the thumb and still over the slider the circle shrinks in its color
    slider.motion.setPointer({ 99, 24 });
    slider.step(50);
    QVERIFY(slider.motion.isOverlayShown());
    slider.step(50);
    QVERIFY(!slider.motion.isOverlayShown());
    slider.motion.setPointer({ 124, 49 });
    QVERIFY(!slider.motion.isAnimating());
    slider.motion.setPointer({ 124, 47 });
    slider.motion.setEnabled(false);
    slider.step(100);
    QCOMPARE(slider.motion.overlayRadius(), 0.0);
}

// SL:1437-1449
void tst_SliderMotion::focusShowsOverlayAndIndicator()
{
    Slider slider(0.25);
    slider.motion.setFocused(true);
    slider.step(600);
    QCOMPARE(slider.motion.overlayRadius(), 24.0);
    QCOMPARE(slider.motion.indicatorScale(), 1.0);
    SAME(slider.motion.overlayColor(), withOpacity(ColorScheme::light().primary(), 0.1));
    slider.motion.setFocused(false);
    slider.step(100);
    QVERIFY(!slider.motion.isIndicatorShown());
}

void tst_SliderMotion::colors_data()
{
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

// SL:2195-2229, on the way of 75 ms along easeInOut (SL:591, 1176)
void tst_SliderMotion::colors()
{
    QFETCH(bool, dark);
    const ColorScheme scheme = dark ? ColorScheme::dark() : ColorScheme::light();
    Slider slider;
    slider.motion.setColorScheme(scheme);
    SAME(slider.motion.activeTrackColor(), scheme.primary());
    SAME(slider.motion.inactiveTrackColor(), scheme.surfaceContainerHighest());
    SAME(slider.motion.secondaryTrackColor(), withOpacity(scheme.primary(), 0.54));
    SAME(slider.motion.activeTickColor(), withOpacity(scheme.onPrimary(), 0.38));
    SAME(slider.motion.inactiveTickColor(), withOpacity(scheme.onSurfaceVariant(), 0.38));
    SAME(slider.motion.thumbColor(), scheme.primary());

    slider.motion.setEnabled(false);
    SAME(slider.motion.activeTrackColor(), scheme.primary());
    slider.step(25);
    const double share = easeInOut(2.0 / 3.0);
    NEAR(double(slider.motion.activeTrackColor().alphaF()), 0.38 + 0.62 * share, 0.01);
    slider.step(50);
    const QColor onSurface = scheme.onSurface();
    SAME(slider.motion.activeTrackColor(), withOpacity(onSurface, 0.38));
    SAME(slider.motion.inactiveTrackColor(), withOpacity(onSurface, 0.12));
    SAME(slider.motion.secondaryTrackColor(), withOpacity(onSurface, 0.12));
    SAME(slider.motion.activeTickColor(), withOpacity(onSurface, 0.38));
    SAME(slider.motion.inactiveTickColor(), withOpacity(onSurface, 0.38));
    const QColor surface = scheme.surface();
    const auto over = [](float a, float b) { return 0.38f * a + 0.62f * b; };
    SAME(slider.motion.thumbColor(),
         QColor::fromRgbF(over(onSurface.redF(), surface.redF()),
                          over(onSurface.greenF(), surface.greenF()),
                          over(onSurface.blueF(), surface.blueF())));
    QVERIFY(!slider.motion.isAnimating());
}

// A new value of a continuous slider moves the thumb and tells of nothing else
void tst_SliderMotion::changesNothingTwice()
{
    Slider slider;
    QSignalSpy place(&slider.motion, &SliderMotion::placeChanged);
    QSignalSpy overlay(&slider.motion, &SliderMotion::overlayChanged);
    QSignalSpy indicator(&slider.motion, &SliderMotion::indicatorChanged);
    QSignalSpy colors(&slider.motion, &SliderMotion::colorsChanged);
    QSignalSpy animating(&slider.motion, &SliderMotion::animatingChanged);
    for (int i = 1; i <= 10; ++i)
        slider.motion.setPosition(i / 10.0);
    QCOMPARE(place.count(), 10);
    QCOMPARE(overlay.count() + indicator.count() + colors.count() + animating.count(), 0);
}

QTEST_MAIN(tst_SliderMotion)
#include "tst_slidermotion.moc"
