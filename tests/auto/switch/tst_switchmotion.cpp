// SPDX-License-Identifier: BSD-3-Clause
#include "switch/switchmotion.h"

#include <QtQuick/QQuickItem>
#include <QtTest/QTest>

#include <cmath>

using Material3::ColorScheme;
using Material3::SwitchController;
using Material3::SwitchMotion;

// What a switch shows at a moment, as numbers: the functions, and a SwitchMotion whose clock
// the test writes. The numbers expected are computed here from the source's curves and
// lists, not taken from the code (SD is generated/switch_defaults_m3.g.dart, TG flutter:
// widgets/toggleable.dart).
class tst_SwitchMotion : public QObject
{
    Q_OBJECT

private slots:
    void position_data();
    void position();
    void overshoot();
    void colorShare();
    void thumbSize_data();
    void thumbSize();
    void mix();

    void toggles();
    void turnsRound();
    void pressGrowsAfterTheTimeout();
    void shortPressShowsNothing();
    void releaseOfAHeldPressStretchesFromTheGrownThumb();
    void lostTapShrinks();
    void drag();
    void dragEndsByPosition_data();
    void dragEndsByPosition();
    void valueChangesDuringADrag();
    void hoverAndFocusFade();
    void colorsOfStates();
    void disabled();
    void settle();
};

// The y of a cubic Bezier curve at the x t, solved closely. The source and the port stop at
// 0.001 in x (flutter: animation/curves.dart:396-427), which is up to 0.006 in y where the
// curves of a switch are steepest.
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

// Curves.easeOutBack, easeOut, easeIn, fastOutSlowIn (flutter: animation/curves.dart:1727,
// 1632, 1529, 1867) and the two of the thumb's size (switch.dart:1557, 1564)
static double easeOutBack(double t) { return bezier(0.175, 0.885, 0.32, 1.275, t); }
static double easeOut(double t) { return bezier(0.0, 0.0, 0.58, 1.0, t); }
static double easeIn(double t) { return bezier(0.42, 0.0, 1.0, 1.0, t); }
static double fastOutSlowIn(double t) { return bezier(0.4, 0.0, 0.2, 1.0, t); }
static double stretch(double t) { return bezier(0.31, 0.0, 0.56, 1.0, t); }
static double shrink(double t) { return bezier(0.2, 0.0, 0.0, 1.0, t); }

static double lerp(double a, double b, double t) { return a + (b - a) * t; }

#define NEAR(actual, expected, tolerance)                                                     \
    QVERIFY2(std::abs((actual) - (expected)) <= (tolerance),                                  \
             qPrintable(QStringLiteral("%1, expected %2").arg(actual).arg(expected)))

static QColor rgb(const QColor &a, const QColor &b, double t)
{
    return QColor::fromRgbF(float(lerp(a.redF(), b.redF(), t)),
                            float(lerp(a.greenF(), b.greenF(), t)),
                            float(lerp(a.blueF(), b.blueF(), t)),
                            float(lerp(a.alphaF(), b.alphaF(), t)));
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

// A switch at rest whose clock the test turns
struct Switch
{
    explicit Switch(bool checked = false)
    {
        motion.setColorScheme(ColorScheme::light());
        motion.setChecked(checked);
        motion.componentComplete();
        QCoreApplication::processEvents();
    }
    void step(double milliseconds) { motion.setClock(now += milliseconds); }

    SwitchMotion motion;
    double now = 0.0;
};

void tst_SwitchMotion::position_data()
{
    QTest::addColumn<double>("value");
    for (double value : { 0.0, 0.05, 0.15, 0.4, 0.63, 0.9, 1.0 })
        QTest::addRow("%g", value) << value;
}

// switch.dart:774-784: easeOutBack, and the same curve flipped on the way back
void tst_SwitchMotion::position()
{
    QFETCH(double, value);
    NEAR(SwitchMotion::positionAt(value, false, false), easeOutBack(value), curveTolerance);
    NEAR(SwitchMotion::positionAt(value, true, false), 1.0 - easeOutBack(1.0 - value),
         curveTolerance);
    // a drag has no curve (switch.dart:849-850)
    QCOMPARE(SwitchMotion::positionAt(value, false, true), value);
    QCOMPARE(SwitchMotion::positionAt(value, true, true), value);
}

void tst_SwitchMotion::overshoot()
{
    // beyond the end in the last part of the way, by less than a tenth of it
    QVERIFY(SwitchMotion::positionAt(0.3, false, false) < 1.0);
    double most = 0.0;
    for (int i = 0; i <= 300; ++i)
        most = std::max(most, SwitchMotion::positionAt(i / 300.0, false, false));
    NEAR(most, 1.087, 0.003);
}

// switch.dart:1131-1135
void tst_SwitchMotion::colorShare()
{
    for (double value : { 0.0, 0.1, 0.5, 0.8, 1.0 }) {
        NEAR(SwitchMotion::colorShareAt(value, false), easeOut(value), curveTolerance);
        NEAR(SwitchMotion::colorShareAt(value, true), easeIn(value), curveTolerance);
    }
}

// switch.dart:1550-1591: 16 to 34 by 22 in 11 of 100, to 24 in 72, then 17 at rest. The way
// back is the list from the other end, with the curves flipped, over a value that falls.
static QSizeF expectedSize(double value, bool back, double off, double on)
{
    double share = 0.0;
    double from = off;
    if (!back) {
        if (value >= 0.83)
            return { on, on };
        if (value < 0.11) {
            share = stretch(value / 0.11);
        } else {
            from = on;
            share = 1.0 - shrink((value - 0.11) / 0.72);
        }
    } else {
        if (value < 0.17)
            return { off, off };
        if (value < 0.89) {
            share = 1.0 - shrink(1.0 - (value - 0.17) / 0.72);
        } else {
            from = on;
            share = stretch(1.0 - (value - 0.89) / 0.11);
        }
    }
    return { lerp(from, 34.0, share), lerp(from, 22.0, share) };
}

void tst_SwitchMotion::thumbSize_data()
{
    QTest::addColumn<double>("value");
    for (double value : { 0.0, 0.05, 0.1, 0.12, 0.2, 0.3, 0.5, 0.8, 0.9, 0.95, 1.0 })
        QTest::addRow("%g", value) << value;
}

void tst_SwitchMotion::thumbSize()
{
    QFETCH(double, value);
    for (bool back : { false, true }) {
        for (const auto &[off, on] : { std::pair(16.0, 24.0), std::pair(28.0, 24.0),
                                       std::pair(16.0, 28.0) }) {
            const QSizeF size =
                    SwitchMotion::thumbSizeAt(value, back, { off, off }, { on, on });
            const QSizeF expected = expectedSize(value, back, off, on);
            NEAR(size.width(), expected.width(), 18.0 * curveTolerance);
            NEAR(size.height(), expected.height(), 18.0 * curveTolerance);
        }
    }
    QCOMPARE(SwitchMotion::thumbSizeAt(0.0, false, { 16, 16 }, { 24, 24 }), QSizeF(16, 16));
    QCOMPARE(SwitchMotion::thumbSizeAt(1.0, true, { 16, 16 }, { 24, 24 }), QSizeF(24, 24));
}

// Color.lerp: the components on their own, kept in range beyond the ends
void tst_SwitchMotion::mix()
{
    const QColor a(10, 200, 30, 255);
    const QColor b(110, 100, 30, 0);
    QCOMPARE(SwitchMotion::mix(a, b, 0.0), a);
    QCOMPARE(SwitchMotion::mix(a, b, 1.0), b);
    SAME(SwitchMotion::mix(a, b, 0.25), QColor(35, 175, 30, 191));
    QCOMPARE(SwitchMotion::mix(a, b, 1.1).alphaF(), 0.0f);
}

// 300 ms to the other side, and back
void tst_SwitchMotion::toggles()
{
    Switch s;
    const ColorScheme colors = ColorScheme::light();
    const QColor clear(0, 0, 0, 0);
    QVERIFY(!s.motion.isAnimating());
    QCOMPARE(s.motion.position(), 0.0);
    QCOMPARE(s.motion.thumbWidth(), 16.0);

    s.motion.setChecked(true);
    QVERIFY(s.motion.isAnimating());
    QCOMPARE(s.motion.position(), 0.0);
    double at = 0.0;
    for (double step : { 15.0, 18.0, 27.0, 60.0, 70.0, 80.0, 29.0 }) {
        s.step(step);
        at += step;
        const double t = at / 300.0;
        NEAR(s.motion.position(), easeOutBack(t), curveTolerance);
        const QSizeF size = expectedSize(t, false, 16.0, 24.0);
        NEAR(s.motion.thumbWidth(), size.width(), 18.0 * curveTolerance);
        NEAR(s.motion.thumbHeight(), size.height(), 18.0 * curveTolerance);
        SAME(s.motion.trackColor(),
             rgb(colors.surfaceContainerHighest(), colors.primary(), easeOut(t)));
        SAME(s.motion.outlineColor(), rgb(colors.outline(), clear, easeOut(t)));
        // from the pressed color of a thumb that is off (switch.dart:1637-1638)
        SAME(s.motion.thumbColor(),
             rgb(colors.onSurfaceVariant(), colors.onPrimary(), easeOut(t)));
    }
    QVERIFY(s.motion.isAnimating());
    s.step(1);
    QVERIFY(!s.motion.isAnimating());
    QCOMPARE(s.motion.position(), 1.0);
    QCOMPARE(s.motion.thumbWidth(), 24.0);
    QCOMPARE(s.motion.thumbHeight(), 24.0);
    QCOMPARE(s.motion.trackColor(), colors.primary());
    QCOMPARE(s.motion.outlineColor().alpha(), 0);
    QCOMPARE(s.motion.thumbColor(), colors.onPrimary());

    s.motion.setChecked(false);
    at = 0.0;
    for (double step : { 15.0, 18.0, 27.0, 60.0, 70.0, 80.0, 29.0 }) {
        s.step(step);
        at += step;
        const double t = 1.0 - at / 300.0;
        NEAR(s.motion.position(), 1.0 - easeOutBack(1.0 - t), curveTolerance);
        const QSizeF size = expectedSize(t, true, 16.0, 24.0);
        NEAR(s.motion.thumbWidth(), size.width(), 18.0 * curveTolerance);
        NEAR(s.motion.thumbHeight(), size.height(), 18.0 * curveTolerance);
        SAME(s.motion.trackColor(),
             rgb(colors.surfaceContainerHighest(), colors.primary(), easeIn(t)));
        SAME(s.motion.thumbColor(),
             rgb(colors.outline(), colors.primaryContainer(), easeIn(t)));
    }
    s.step(1);
    QVERIFY(!s.motion.isAnimating());
    QCOMPARE(s.motion.position(), 0.0);
    QCOMPARE(s.motion.thumbWidth(), 16.0);
    QCOMPARE(s.motion.thumbColor(), colors.outline());
}

// Turned round halfway the controller takes the time it has used, and the curve stays the one
// it started with, so that the thumb does not jump (flutter: animation/animations.dart:
// 424-435)
void tst_SwitchMotion::turnsRound()
{
    Switch s;
    s.motion.setChecked(true);
    s.step(60);
    const double before = s.motion.position();
    NEAR(before, easeOutBack(0.2), curveTolerance);
    s.motion.setChecked(false);
    QCOMPARE(s.motion.position(), before);
    s.step(30);
    NEAR(s.motion.position(), easeOutBack(0.1), curveTolerance);
    s.step(30);
    QVERIFY(!s.motion.isAnimating());
    QCOMPARE(s.motion.position(), 0.0);
    // the next way back has the curve of the way back
    s.motion.setChecked(true);
    s.step(300);
    s.motion.setChecked(false);
    s.step(60);
    NEAR(s.motion.position(), 1.0 - easeOutBack(0.2), curveTolerance);
}

// 100 ms nothing (flutter: gestures/tap.dart:212, 343-354), then 100 ms along fastOutSlowIn
void tst_SwitchMotion::pressGrowsAfterTheTimeout()
{
    Switch s;
    const ColorScheme colors = ColorScheme::light();
    s.motion.beginPress(true);
    QVERIFY(s.motion.isPressOnSwitch());
    QVERIFY(s.motion.isAnimating());
    s.step(99);
    QCOMPARE(s.motion.thumbWidth(), 16.0);
    QVERIFY(!s.motion.isReactionShown());
    QVERIFY(!s.motion.isTapDown());
    QCOMPARE(s.motion.thumbColor(), colors.outline());
    s.step(1);
    QVERIFY(s.motion.isTapDown());
    s.step(50);
    const double half = fastOutSlowIn(0.5);
    NEAR(s.motion.thumbWidth(), lerp(16.0, 28.0, half), 12.0 * curveTolerance);
    NEAR(s.motion.thumbHeight(), lerp(16.0, 28.0, half), 12.0 * curveTolerance);
    QVERIFY(s.motion.isReactionShown());
    NEAR(s.motion.reactionRadius(), 20.0 * half, 20.0 * curveTolerance);
    QColor overlay = colors.onSurface();
    overlay.setAlpha(26);
    SAME(s.motion.reactionColor(), overlay);
    QCOMPARE(s.motion.thumbColor(), colors.onSurfaceVariant());
    s.step(50);
    QCOMPARE(s.motion.thumbWidth(), 28.0);
    QCOMPARE(s.motion.reactionRadius(), 20.0);
    QVERIFY(!s.motion.isAnimating());

    Switch on(true);
    on.motion.beginPress(true);
    on.step(150);
    NEAR(on.motion.thumbWidth(), lerp(24.0, 28.0, half), 4.0 * curveTolerance);
    overlay = colors.primary();
    overlay.setAlpha(26);
    SAME(on.motion.reactionColor(), overlay);
    QCOMPARE(on.motion.thumbColor(), colors.primaryContainer());

    // beside the switch nothing shows
    Switch beside;
    beside.motion.beginPress(false);
    QVERIFY(!beside.motion.isAnimating());
    beside.step(200);
    QVERIFY(!beside.motion.isPressOnSwitch());
    QVERIFY(!beside.motion.isReactionShown());
    QCOMPARE(beside.motion.thumbWidth(), 16.0);
}

void tst_SwitchMotion::shortPressShowsNothing()
{
    Switch s;
    s.motion.beginPress(true);
    s.step(60);
    s.motion.endPress();
    s.motion.setChecked(true);
    for (int i = 0; i < 30; ++i) {
        s.step(10);
        QVERIFY(!s.motion.isReactionShown());
        QVERIFY(s.motion.thumbHeight() < 24.1);
    }
    QVERIFY(!s.motion.isAnimating());
}

// The thumb starts from the size it had (_pressedInactiveThumbRadius, switch.dart:1501-1534)
void tst_SwitchMotion::releaseOfAHeldPressStretchesFromTheGrownThumb()
{
    Switch s;
    s.motion.beginPress(true);
    s.step(250);
    QCOMPARE(s.motion.thumbWidth(), 28.0);
    s.motion.endPress();
    s.motion.setChecked(true);
    QCOMPARE(s.motion.thumbWidth(), 28.0);
    s.step(15);
    QSizeF size = expectedSize(0.05, false, 28.0, 24.0);
    NEAR(s.motion.thumbWidth(), size.width(), 18.0 * curveTolerance);
    NEAR(s.motion.thumbHeight(), size.height(), 18.0 * curveTolerance);
    NEAR(s.motion.reactionRadius(), 20.0 * fastOutSlowIn(0.85), 20.0 * curveTolerance);
    s.step(45);
    size = expectedSize(0.2, false, 28.0, 24.0);
    NEAR(s.motion.thumbWidth(), size.width(), 18.0 * curveTolerance);
    s.step(40);
    QVERIFY(!s.motion.isReactionShown());
    s.step(200);
    QCOMPARE(s.motion.thumbWidth(), 24.0);
    QVERIFY(!s.motion.isAnimating());
}

void tst_SwitchMotion::lostTapShrinks()
{
    Switch s;
    s.motion.beginPress(true);
    s.step(200);
    s.motion.loseTap();
    QVERIFY(s.motion.isTapLost());
    QVERIFY(!s.motion.isTapDown());
    s.step(50);
    NEAR(s.motion.thumbWidth(), lerp(16.0, 28.0, fastOutSlowIn(0.5)), 12.0 * curveTolerance);
    s.step(50);
    QCOMPARE(s.motion.thumbWidth(), 16.0);
    QVERIFY(!s.motion.isReactionShown());
    QVERIFY(!s.motion.isAnimating());
}

// switch.dart:841-858: 20 pixels are the whole way, without a curve, kept between the ends,
// and the thumb grows at once
void tst_SwitchMotion::drag()
{
    Switch s;
    const ColorScheme colors = ColorScheme::light();
    s.motion.beginPress(true);
    s.motion.beginDrag();
    QVERIFY(s.motion.isTapLost());
    s.step(100);
    QCOMPARE(s.motion.thumbWidth(), 28.0);
    s.motion.moveDrag(5);
    QCOMPARE(s.motion.position(), 0.25);
    QCOMPARE(s.motion.thumbWidth(), 28.0);
    QCOMPARE(s.motion.thumbHeight(), 28.0);
    SAME(s.motion.trackColor(),
         rgb(colors.surfaceContainerHighest(), colors.primary(), easeOut(0.25)));
    SAME(s.motion.thumbColor(),
         rgb(colors.onSurfaceVariant(), colors.primaryContainer(), easeOut(0.25)));
    QVERIFY(!s.motion.isAnimating());
    s.motion.moveDrag(40);
    QCOMPARE(s.motion.position(), 1.0);
    // what went beyond the end is not counted
    s.motion.moveDrag(-4);
    QCOMPARE(s.motion.position(), 0.8);
    s.motion.moveDrag(-100);
    QCOMPARE(s.motion.position(), 0.0);
}

void tst_SwitchMotion::dragEndsByPosition_data()
{
    QTest::addColumn<bool>("checked");
    QTest::addColumn<double>("way");
    QTest::addColumn<bool>("changes");
    QTest::newRow("off, below the middle") << false << 9.9 << false;
    QTest::newRow("off, to the middle") << false << 10.0 << true;
    QTest::newRow("on, to the middle") << true << -10.0 << false;
    QTest::newRow("on, below the middle") << true << -10.1 << true;
}

// switch.dart:860-874: the position at the release decides, from 0.5 on it is on; the thumb
// settles without a curve in its share of 300 ms
void tst_SwitchMotion::dragEndsByPosition()
{
    QFETCH(bool, checked);
    QFETCH(double, way);
    QFETCH(bool, changes);
    for (bool taken : { true, false }) {
        Switch s(checked);
        s.motion.beginPress(true);
        s.motion.beginDrag();
        s.step(100);
        s.motion.moveDrag(way);
        const double start = s.motion.position();
        QCOMPARE(s.motion.endDrag(), changes);
        const bool value = checked != (changes && taken);
        if (value != checked)
            s.motion.setChecked(value);
        QCOMPARE(s.motion.position(), start);
        QVERIFY(s.motion.isAnimating());
        const double end = value ? 1.0 : 0.0;
        const double time = 300.0 * std::abs(end - start);
        s.step(60);
        NEAR(s.motion.position(), start + (end - start) * 60.0 / time, 1e-9);
        s.step(std::ceil(time) - 60);
        QCOMPARE(s.motion.position(), end);
        QCOMPARE(s.motion.thumbWidth(), value ? 24.0 : 16.0);
        QVERIFY(!s.motion.isReactionShown());
        QVERIFY(!s.motion.isAnimating());
        // and the next toggle has its curve again (switch.dart:733-750)
        s.motion.setChecked(!value);
        s.step(60);
        NEAR(s.motion.position(), value ? 1.0 - easeOutBack(0.2) : easeOutBack(0.2),
             curveTolerance);
    }
}

// The app changes the value while the thumb is dragged: it runs there, and the next move goes
// on from where it is
void tst_SwitchMotion::valueChangesDuringADrag()
{
    Switch s;
    s.motion.beginPress(true);
    s.motion.beginDrag();
    s.step(100);
    s.motion.moveDrag(6);
    s.motion.setChecked(true);
    s.step(30);
    NEAR(s.motion.position(), 0.4, 1e-9);
    s.motion.moveDrag(-2);
    NEAR(s.motion.position(), 0.3, 1e-9);
    s.step(100);
    NEAR(s.motion.position(), 0.3, 1e-9);
    QVERIFY(s.motion.endDrag());
    s.motion.setChecked(false);
    s.step(90);
    QCOMPARE(s.motion.position(), 0.0);
}

// 50 ms, the full radius at once (TG:24, 164-181, 640-642)
void tst_SwitchMotion::hoverAndFocusFade()
{
    const ColorScheme colors = ColorScheme::light();
    for (bool checked : { false, true }) {
        const QColor base = checked ? colors.primary() : colors.onSurface();
        const auto withAlpha = [&base](int alpha) {
            QColor color = base;
            color.setAlpha(alpha);
            return color;
        };
        Switch s(checked);
        s.motion.setHovered(true);
        s.step(25);
        QVERIFY(s.motion.isReactionShown());
        QCOMPARE(s.motion.reactionRadius(), 20.0);
        // from the press's color, 10 %, to the hover's, 8 % (TG:626-635)
        SAME(s.motion.reactionColor(), rgb(withAlpha(26), withAlpha(20), fastOutSlowIn(0.5)));
        s.step(25);
        QCOMPARE(s.motion.reactionColor(), withAlpha(20));
        QCOMPARE(s.motion.thumbWidth(), checked ? 24.0 : 16.0);
        QVERIFY(!s.motion.isAnimating());
        s.motion.setHovered(false);
        QVERIFY(!s.motion.isReactionShown());
        s.step(50);
        QVERIFY(!s.motion.isAnimating());

        s.motion.setFocused(true);
        s.step(50);
        QCOMPARE(s.motion.reactionColor(), withAlpha(26));
        QCOMPARE(s.motion.reactionRadius(), 20.0);
    }
}

// The thumb's color of a hover or a focus comes at once (switch.dart:942-949, SD:26-46)
void tst_SwitchMotion::colorsOfStates()
{
    const ColorScheme colors = ColorScheme::light();
    Switch off;
    Switch on(true);
    for (bool hover : { true, false }) {
        for (Switch *s : { &off, &on }) {
            hover ? s->motion.setHovered(true) : s->motion.setFocused(true);
            QCOMPARE(s->motion.thumbColor(),
                     s == &on ? colors.primaryContainer() : colors.onSurfaceVariant());
            hover ? s->motion.setHovered(false) : s->motion.setFocused(false);
            QCOMPARE(s->motion.thumbColor(), s == &on ? colors.onPrimary() : colors.outline());
        }
    }
}

// The colors jump (switch.dart:935-989), nothing is shown around a disabled switch
void tst_SwitchMotion::disabled()
{
    const ColorScheme colors = ColorScheme::light();
    Switch s(true);
    s.motion.setFocused(true);
    s.step(50);
    s.motion.setEnabled(false);
    QCOMPARE(s.motion.thumbColor(), colors.surface());
    QCOMPARE(s.motion.trackColor().alpha(), 31);
    QVERIFY(!s.motion.isReactionShown());
    s.motion.setFocused(false);
    s.step(50);
    s.motion.setEnabled(true);
    QCOMPARE(s.motion.thumbColor(), colors.onPrimary());
    QCOMPARE(s.motion.trackColor(), colors.primary());
    QVERIFY(!s.motion.isAnimating());
}

// Nothing runs while a switch is made, also when the value comes after its completion, and
// settle() ends what runs
void tst_SwitchMotion::settle()
{
    SwitchMotion made;
    made.setColorScheme(ColorScheme::light());
    made.componentComplete();
    made.setChecked(true);
    QVERIFY(!made.isAnimating());
    QCOMPARE(made.position(), 1.0);
    QCOMPARE(made.thumbWidth(), 24.0);

    Switch s;
    s.motion.beginPress(true);
    s.step(150);
    s.motion.setChecked(true);
    s.step(50);
    s.motion.settle();
    QVERIFY(!s.motion.isAnimating());
    QCOMPARE(s.motion.position(), 1.0);
    QCOMPARE(s.motion.thumbWidth(), 24.0);
    QVERIFY(!s.motion.isReactionShown());
}

QTEST_GUILESS_MAIN(tst_SwitchMotion)

#include "tst_switchmotion.moc"
