// SPDX-License-Identifier: BSD-3-Clause
#include "slider/rangeslidermotion.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtGui/QVector4D>

#include <cmath>

using Material3::ColorScheme;
using Material3::RangeSliderMotion;
using Thumb = RangeSliderMotion::Thumb;

// What a range slider shows at a moment, as numbers: the functions, and a RangeSliderMotion
// whose clock the test writes. The numbers expected are computed here from the source's rules
// (RS is range_slider.dart). What it has in common with a Slider is in tst_slidermotion.cpp.
class tst_RangeSliderMotion : public QObject
{
    Q_OBJECT

private slots:
    void select_data();
    void select();
    void stepped_data();
    void stepped();
    void placesOfTheThumbs_data();
    void placesOfTheThumbs();
    void bothThumbsTake75Milliseconds();
    void hoverOfEachThumb();
    void colors_data();
    void colors();
    void hoverAsksOnlyWhenItChanges();
    void changesNothingTwice();
};

#define NEAR(actual, expected, tolerance)                                                     \
    QVERIFY2(std::abs((actual) - (expected)) <= (tolerance),                                  \
             qPrintable(QStringLiteral("%1, expected %2").arg(actual).arg(expected)))

// _defaultRangeThumbSelector (RS:717-754) on a slider 240 wide, where 24 pixels are 0.1
void tst_RangeSliderMotion::select_data()
{
    QTest::addColumn<double>("first");
    QTest::addColumn<double>("second");
    QTest::addColumn<double>("tap");
    QTest::addColumn<double>("movement");
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<int>("expected");
    QTest::addColumn<double>("width");

    const int none = RangeSliderMotion::NoThumb;
    const int first = RangeSliderMotion::FirstThumb;
    const int second = RangeSliderMotion::SecondThumb;
    QTest::newRow("on the first") << 0.2 << 0.8 << 0.2 << 0.0 << false << first << 240.0;
    QTest::newRow("on the second") << 0.2 << 0.8 << 0.8 << 0.0 << false << second << 240.0;
    QTest::newRow("before both") << 0.4 << 0.8 << 0.0 << 0.0 << false << first << 240.0;
    QTest::newRow("beyond both") << 0.4 << 0.8 << 1.0 << 0.0 << false << second << 240.0;
    QTest::newRow("nearer to the first") << 0.2 << 0.8 << 0.49 << 0.0 << false << first << 240.0;
    QTest::newRow("nearer to the second") << 0.2 << 0.8 << 0.51 << 0.0 << false << second << 240.0;
    QTest::newRow("in the middle") << 0.25 << 0.75 << 0.5 << 0.0 << false << second << 240.0;
    // the direction says nothing where one is meant
    QTest::newRow("one, against it") << 0.2 << 0.8 << 0.21 << 5.0 << false << first << 240.0;
    QTest::newRow("both, at rest") << 0.5 << 0.5 << 0.5 << 0.0 << false << none << 240.0;
    QTest::newRow("both, to the left") << 0.5 << 0.5 << 0.5 << -1.0 << false << first << 240.0;
    QTest::newRow("both, to the right") << 0.5 << 0.5 << 0.5 << 1.0 << false << second << 240.0;
    QTest::newRow("both, mirrored left") << 0.5 << 0.5 << 0.5 << -1.0 << true << second << 240.0;
    QTest::newRow("both, mirrored right") << 0.5 << 0.5 << 0.5 << 1.0 << true << first << 240.0;
    QTest::newRow("apart, both near") << 0.45 << 0.55 << 0.47 << 0.0 << false << none << 240.0;
    // 24 pixels are too far already (RS:727-728), here in numbers a double holds as they are
    QTest::newRow("the second just out of reach") << 0.5 << 0.6875 << 0.5625 << 0.0 << false
                                                  << first << 192.0;
    QTest::newRow("both just out of reach") << 0.5 << 0.75 << 0.625 << 0.0 << false << second
                                            << 192.0;
    // 0.1 of 240 pixels are 23.999999999999993 for the source too
    QTest::newRow("24 pixels with a rest") << 0.5 << 0.625 << 0.525 << 0.0 << false << none
                                           << 240.0;
}

void tst_RangeSliderMotion::select()
{
    QFETCH(double, first);
    QFETCH(double, second);
    QFETCH(double, tap);
    QFETCH(double, movement);
    QFETCH(bool, mirrored);
    QFETCH(double, width);
    QTEST(int(RangeSliderMotion::select(first, second, tap, width, movement, mirrored)),
          "expected");
}

// RS:2157-2207
void tst_RangeSliderMotion::stepped_data()
{
    QTest::addColumn<double>("first");
    QTest::addColumn<double>("second");
    QTest::addColumn<bool>("isFirst");
    QTest::addColumn<bool>("up");
    QTest::addColumn<double>("division");
    QTest::addColumn<double>("separation");
    QTest::addColumn<double>("expected");

    QTest::newRow("first up") << 0.2 << 0.8 << true << true << 0.0 << 0.04 << 0.25;
    QTest::newRow("first down") << 0.2 << 0.8 << true << false << 0.0 << 0.04 << 0.15;
    QTest::newRow("second up") << 0.2 << 0.8 << false << true << 0.0 << 0.04 << 0.85;
    QTest::newRow("second down") << 0.2 << 0.8 << false << false << 0.0 << 0.04 << 0.75;
    QTest::newRow("first at the start") << 0.02 << 0.8 << true << false << 0.0 << 0.04 << 0.0;
    QTest::newRow("second at the end") << 0.2 << 0.98 << false << true << 0.0 << 0.04 << 1.0;
    // toStringAsFixed(2), RS:2186-2188
    QTest::newRow("two decimals") << 0.201 << 0.8 << true << true << 0.0 << 0.04 << 0.25;
    QTest::newRow("first too close") << 0.72 << 0.8 << true << true << 0.0 << 0.04 << 0.72;
    QTest::newRow("first just apart") << 0.71 << 0.8 << true << true << 0.0 << 0.04 << 0.76;
    QTest::newRow("second too close") << 0.2 << 0.28 << false << false << 0.0 << 0.04 << 0.28;
    QTest::newRow("steps, first up") << 0.2 << 0.8 << true << true << 0.2 << 0.0 << 0.4;
    QTest::newRow("steps, they meet") << 0.6 << 0.8 << true << true << 0.2 << 0.0 << 0.8;
    QTest::newRow("steps, second meets") << 0.6 << 0.8 << false << false << 0.2 << 0.0 << 0.6;
    QTest::newRow("steps, not beyond") << 0.8 << 0.8 << true << true << 0.2 << 0.0 << 0.8;
    QTest::newRow("steps, second not beyond")
            << 0.8 << 0.8 << false << false << 0.2 << 0.0 << 0.8;
    // finer than two decimals: the source stays where it is, this goes on
    QTest::newRow("fine steps") << 0.004 << 0.8 << true << true << 0.004 << 0.0 << 0.008;
}

void tst_RangeSliderMotion::stepped()
{
    QFETCH(double, first);
    QFETCH(double, second);
    QFETCH(bool, isFirst);
    QFETCH(bool, up);
    QFETCH(double, division);
    QFETCH(double, separation);
    QFETCH(double, expected);
    const Thumb thumb = isFirst ? RangeSliderMotion::FirstThumb : RangeSliderMotion::SecondThumb;
    NEAR(RangeSliderMotion::stepped(first, second, thumb, up, division, 0.05, separation),
         expected, 1e-9);
}

static void complete(RangeSliderMotion &motion, double first, double second, double division = 0.0)
{
    motion.classBegin();
    motion.setDivision(division);
    motion.setSnaps(division > 0.0);
    motion.setTravelStart(division > 0.0 ? 26.0 : 24.0);
    motion.setTravelLength(division > 0.0 ? 196.0 : 200.0);
    motion.setMiddle(24.0);
    motion.setFirstPosition(first);
    motion.setSecondPosition(second);
    motion.componentComplete();
    QCoreApplication::processEvents();
}

// RS:1741-1754
void tst_RangeSliderMotion::placesOfTheThumbs_data()
{
    QTest::addColumn<double>("division");
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<double>("first");
    QTest::addColumn<double>("second");
    QTest::newRow("continuous") << 0.0 << false << 24.0 + 0.3 * 200 << 24.0 + 0.8 * 200;
    QTest::newRow("mirrored") << 0.0 << true << 24.0 + 0.7 * 200 << 24.0 + 0.2 * 200;
    // the values are between the steps: shown at the nearest ones
    QTest::newRow("discrete") << 0.25 << false << 26.0 + 0.25 * 196 << 26.0 + 0.75 * 196;
}

void tst_RangeSliderMotion::placesOfTheThumbs()
{
    QFETCH(double, division);
    QFETCH(bool, mirrored);
    RangeSliderMotion motion;
    motion.setMirrored(mirrored);
    complete(motion, 0.3, 0.8, division);
    QTEST(motion.firstCenter(), "first");
    QTEST(motion.secondCenter(), "second");
    QVERIFY(!motion.isAnimating());
    // the second one is above the first until one is chosen (RS:1899-1903)
    QVERIFY(!motion.isFirstOnTop());
}

// RS:1155-1184
void tst_RangeSliderMotion::bothThumbsTake75Milliseconds()
{
    RangeSliderMotion motion;
    complete(motion, 0.0, 0.5, 0.25);
    motion.setFirstPosition(0.25);
    motion.setSecondPosition(1.0);
    QVERIFY(motion.isAnimating());
    motion.setClock(38);
    NEAR(motion.firstShown(), 0.125, 0.01); // the middle of easeInOut
    NEAR(motion.secondShown(), 0.5 + 2 * motion.firstShown(), 1e-9);
    motion.setClock(76);
    QCOMPARE(motion.firstShown(), 0.25);
    QCOMPARE(motion.secondShown(), 1.0);
    QVERIFY(!motion.isAnimating());
}

// RS:1356-1367, 1665-1680, 1794-1865: the circle of the thumb under the pointer, that of both
// where both are, and it shrinks where the pointer was when it leaves
void tst_RangeSliderMotion::hoverOfEachThumb()
{
    RangeSliderMotion motion;
    complete(motion, 0.2, 0.3);
    motion.setHovered(true);
    motion.setPointer({ 130.0, 24.0 });
    QVERIFY(!motion.isAnimating());
    motion.setPointer({ 44.0, 24.0 }); // the first one is at 64, the second at 84
    motion.setClock(100);
    QVERIFY(motion.isFirstOverlayShown());
    QVERIFY(!motion.isSecondOverlayShown());
    QCOMPARE(motion.overlayRadius(), 24.0);
    // the thumb is not lifted: it is not the one that was changed (RS:1955, 2044)
    QCOMPARE(motion.firstElevation(), 1.0);
    motion.setPointer({ 74.0, 24.0 });
    QVERIFY(motion.isFirstOverlayShown());
    QVERIFY(motion.isSecondOverlayShown());
    motion.setPointer({ 100.0, 24.0 });
    QVERIFY(!motion.isFirstOverlayShown());
    QVERIFY(motion.isSecondOverlayShown());
    motion.setHovered(false);
    motion.setPointer({ 0.0, 0.0 });
    motion.setClock(150);
    QVERIFY(motion.isSecondOverlayShown());
    QVERIFY(motion.overlayRadius() > 0.0 && motion.overlayRadius() < 24.0);
    motion.setClock(200);
    QVERIFY(!motion.isSecondOverlayShown());
    QVERIFY(!motion.isAnimating());
}

// The components are kept with eight bits by withOpacity, and the mix is not rounded
static QVector4D parts(const QColor &color)
{
    return { color.redF(), color.greenF(), color.blueF(), color.alphaF() };
}

#define SAME_COLOR(actual, expected)                                                          \
    QVERIFY2((parts(actual) - parts(expected)).length() < 0.004,                              \
             qPrintable((actual).name(QColor::HexArgb) + QStringLiteral(", expected ")        \
                        + (expected).name(QColor::HexArgb)))

static QColor withOpacity(QColor color, double opacity)
{
    color.setAlpha(int(std::round(255.0 * opacity)));
    return color;
}

void tst_RangeSliderMotion::colors_data()
{
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

// _RangeSliderDefaultsM2 (RS:2274-2346) and the color of the value indicator (RS:789-795)
void tst_RangeSliderMotion::colors()
{
    QFETCH(bool, dark);
    const ColorScheme scheme = dark ? ColorScheme::dark() : ColorScheme::light();
    RangeSliderMotion motion;
    complete(motion, 0.2, 0.8);
    motion.setColorScheme(scheme);
    const QColor primary = scheme.primary();
    const QColor onPrimary = scheme.onPrimary();
    const QColor onSurface = scheme.onSurface();
    const QColor surface = scheme.surface();
    SAME_COLOR(motion.activeTrackColor(), primary);
    SAME_COLOR(motion.inactiveTrackColor(), withOpacity(primary, 0.24));
    SAME_COLOR(motion.activeTickColor(), withOpacity(onPrimary, 0.54));
    SAME_COLOR(motion.inactiveTickColor(), withOpacity(primary, 0.54));
    SAME_COLOR(motion.thumbColor(), primary);
    SAME_COLOR(motion.overlayColor(), withOpacity(primary, 0.12));
    // onSurface 0.6 over surface 0.9: 0.96 opaque
    const double front = 0.6 / 0.96;
    SAME_COLOR(motion.indicatorColor(),
               QColor::fromRgbF(
                       float(onSurface.redF() * front + surface.redF() * (1 - front)),
                       float(onSurface.greenF() * front + surface.greenF() * (1 - front)),
                       float(onSurface.blueF() * front + surface.blueF() * (1 - front)), 0.96f));

    motion.setEnabled(false);
    motion.setClock(75);
    SAME_COLOR(motion.activeTrackColor(), withOpacity(onSurface, 0.32));
    SAME_COLOR(motion.inactiveTrackColor(), withOpacity(onSurface, 0.12));
    SAME_COLOR(motion.activeTickColor(), withOpacity(onPrimary, 0.12));
    SAME_COLOR(motion.inactiveTickColor(), withOpacity(onSurface, 0.12));
    SAME_COLOR(motion.thumbColor(),
               QColor::fromRgbF(float(onSurface.redF() * 0.38 + surface.redF() * 0.62),
                                float(onSurface.greenF() * 0.38 + surface.greenF() * 0.62),
                                float(onSurface.blueF() * 0.38 + surface.blueF() * 0.62)));
}

// updateForHover runs when the pointer comes to a thumb or leaves one, not with every pixel on
// it (RS:1303-1367)
void tst_RangeSliderMotion::hoverAsksOnlyWhenItChanges()
{
    RangeSliderMotion motion;
    complete(motion, 0.2, 0.8);
    motion.setHovered(true);
    motion.setPointer({ 64.0, 24.0 });
    motion.setClock(100);
    QCOMPARE(motion.overlayRadius(), 24.0);
    // a press that chose no thumb takes the circle away at its end (RS:1624-1639)
    motion.endUnused();
    motion.setClock(200);
    QCOMPARE(motion.overlayRadius(), 0.0);
    motion.setPointer({ 65.0, 24.0 });
    motion.trackPointer({ 66.0, 24.0 });
    QVERIFY(!motion.isAnimating());
    motion.setClock(300);
    QCOMPARE(motion.overlayRadius(), 0.0);
    motion.setPointer({ 130.0, 24.0 });
    motion.setPointer({ 65.0, 24.0 });
    motion.setClock(400);
    QCOMPARE(motion.overlayRadius(), 24.0);
}

void tst_RangeSliderMotion::changesNothingTwice()
{
    RangeSliderMotion motion;
    complete(motion, 0.2, 0.8);
    QSignalSpy places(&motion, &RangeSliderMotion::placeChanged);
    QSignalSpy overlays(&motion, &RangeSliderMotion::overlayChanged);
    QSignalSpy colors(&motion, &RangeSliderMotion::colorsChanged);
    motion.setFirstPosition(0.3);
    motion.setSecondPosition(0.9);
    motion.settle();
    QCOMPARE(places.count(), 2);
    QCOMPARE(overlays.count(), 0);
    QCOMPARE(colors.count(), 0);
}

QTEST_MAIN(tst_RangeSliderMotion)
#include "tst_rangeslidermotion.moc"
