// SPDX-License-Identifier: BSD-3-Clause
#include "ink/inkripple.h"

#include <QtTest/QTest>

using Material3::InkHighlight;
using Material3::InkRipple;

// The ripple and the highlights as functions of time, against values worked out from the
// source's formulas. The item of every case is 200 by 100, pressed at (20, 30), and the
// ripple's color has the alpha 26, which is the pressed overlay of 0.1
// (filled_button_defaults_m3.g.dart:47): (255.0 * 0.1).round().
//
// e(v) below is Curves.ease, Cubic(0.25, 0.1, 0.25, 1.0), at v as the source's bisection
// with its error bound of 0.001 gives it (flutter: animation/curves.dart:403-427). The
// values were computed with that algorithm outside of this project's code:
//   e(0.075) = 0.059299087524    e(0.1125) = 0.113829421997    e(0.225) = 0.352266224474
//   e(1/3)   = 0.576317936182    e(0.5)    = 0.801992255449    e(29/90) = 0.554175883532
class tst_InkRipple : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void targetRadius();
    void radiusWhileHeld_data();
    void radiusWhileHeld();
    void radiusAfterConfirm_data();
    void radiusAfterConfirm();
    void centerMovesToTheMiddle();
    void fadeIn_data();
    void fadeIn();
    void fadeOutAfterConfirm_data();
    void fadeOutAfterConfirm();
    void cancel_data();
    void cancel();
    void settled();
    void highlightProgress();
    void highlightAlpha();
    void overlayAlpha();
    void overlayOpacity();
    void scaledCornerRadii();
};

static constexpr QSizeF itemSize(200.0, 100.0);
static constexpr QPointF pressPoint(20.0, 30.0);
static constexpr int colorAlpha = 26;
// sqrt(200^2 + 100^2) / 2 (ink_ripple.dart:50-52)
static constexpr double target = 111.80339887498948;

static InkRipple::Frame frameAt(double sincePress, double sinceEnd, InkRipple::End end,
                                QPointF position = pressPoint)
{
    return InkRipple::frame(sincePress, sinceEnd, end, colorAlpha, target, position, itemSize);
}

void tst_InkRipple::constants()
{
    QCOMPARE(InkRipple::unconfirmedDuration, 1000.0); // ink_ripple.dart:19
    QCOMPARE(InkRipple::fadeInDuration, 75.0); // ink_ripple.dart:20
    QCOMPARE(InkRipple::radiusDuration, 225.0); // ink_ripple.dart:21
    QCOMPARE(InkRipple::fadeOutDuration, 375.0); // ink_ripple.dart:22
    QCOMPARE(InkRipple::cancelDuration, 75.0); // ink_ripple.dart:23
    QCOMPARE(InkRipple::fadeOutIntervalStart, 0.6); // ink_ripple.dart:26
    QCOMPARE(InkRipple::startRadiusFactor, 0.30); // ink_ripple.dart:158
    QCOMPARE(InkRipple::endRadiusOutset, 5.0); // ink_ripple.dart:158
    QCOMPARE(InkHighlight::pressedFadeDuration, 200.0); // ink_well.dart:1036
    QCOMPARE(InkHighlight::hoverFadeDuration, 50.0); // ink_well.dart:1039
    QCOMPARE(InkHighlight::focusFadeDuration, 50.0); // ink_well.dart:1039
}

void tst_InkRipple::targetRadius()
{
    // half of the diagonal (ink_ripple.dart:50-52)
    QCOMPARE(InkRipple::targetRadius(itemSize), target);
    QCOMPARE(InkRipple::targetRadius(QSizeF(30.0, 40.0)), 25.0);
    QCOMPARE(InkRipple::targetRadius(QSizeF(48.0, 48.0)), 33.94112549695428);

    // The point of the press does not enter (ink_ripple.dart:43-53): the grown ripple of a
    // press in a corner is the one of a press in the middle.
    for (const QPointF position : { QPointF(0.0, 0.0), QPointF(100.0, 50.0),
                                    QPointF(200.0, 100.0), QPointF(180.0, 5.0) }) {
        const InkRipple::Frame frame = frameAt(2000.0, 0.0, InkRipple::Held, position);
        QCOMPARE(frame.radius, target + 5.0);
        QCOMPARE(frame.center, QPointF(100.0, 50.0));
    }
}

void tst_InkRipple::radiusWhileHeld_data()
{
    QTest::addColumn<double>("sincePress");
    QTest::addColumn<double>("radius");

    // While the press lasts the controller runs for 1000 ms (ink_ripple.dart:19, 151-154):
    // v = sincePress / 1000, radius = 0.3 R + (R + 5 - 0.3 R) e(v), with
    // 0.3 R = 33.541019662497, R + 5 - 0.3 R = 83.262379212493
    QTest::newRow("0 ms") << 0.0 << 33.541019662497; // e(0) = 0
    QTest::newRow("75 ms") << 75.0 << 38.478402774909; // e(0.075)
    QTest::newRow("112.5 ms") << 112.5 << 43.018728162356; // e(0.1125)
    QTest::newRow("225 ms") << 225.0 << 62.871543628380; // e(0.225)
    QTest::newRow("1000 ms") << 1000.0 << 116.803398874989; // e(1) = 1: R + 5
    QTest::newRow("5000 ms") << 5000.0 << 116.803398874989; // the controller has ended
}

void tst_InkRipple::radiusWhileHeld()
{
    QFETCH(double, sincePress);
    QFETCH(double, radius);
    QVERIFY(qAbs(frameAt(sincePress, 0.0, InkRipple::Held).radius - radius) < 1e-9);
}

void tst_InkRipple::radiusAfterConfirm_data()
{
    QTest::addColumn<double>("confirmedAt");
    QTest::addColumn<double>("sinceEnd");
    QTest::addColumn<double>("radius");

    // confirm() runs the controller forward over 225 ms for the whole way
    // (ink_ripple.dart:199-201): v = confirmedAt / 1000 + sinceEnd / 225, at most 1.
    // Released at once, the radius takes the 225 ms:
    QTest::newRow("0 ms") << 0.0 << 0.0 << 33.541019662497; // v = 0
    QTest::newRow("75 ms") << 0.0 << 75.0 << 81.526622211846; // v = 1/3
    QTest::newRow("112.5 ms") << 0.0 << 112.5 << 100.316802961198; // v = 0.5
    QTest::newRow("225 ms") << 0.0 << 225.0 << 116.803398874989; // v = 1
    QTest::newRow("300 ms") << 0.0 << 300.0 << 116.803398874989;
    // Released after 100 ms, 50 ms later: v = 0.1 + 50 / 225 = 29/90
    QTest::newRow("held 100 ms, 50 ms") << 100.0 << 50.0 << 79.683022227521;
    // and after 0.9 * 225 = 202.5 ms it is there
    QTest::newRow("held 100 ms, 202.5 ms") << 100.0 << 202.5 << 116.803398874989;
}

void tst_InkRipple::radiusAfterConfirm()
{
    QFETCH(double, confirmedAt);
    QFETCH(double, sinceEnd);
    QFETCH(double, radius);
    const InkRipple::Frame frame =
            frameAt(confirmedAt + sinceEnd, sinceEnd, InkRipple::Confirmed);
    QVERIFY2(qAbs(frame.radius - radius) < 1e-9, qPrintable(QString::number(frame.radius, 'f', 12)));
}

void tst_InkRipple::centerMovesToTheMiddle()
{
    // Offset.lerp(position, middle, Curves.ease.transform(v)) (ink_ripple.dart:240-244),
    // the middle is (100, 50)
    const auto near = [](QPointF actual, QPointF expected) {
        return qAbs(actual.x() - expected.x()) < 1e-9 && qAbs(actual.y() - expected.y()) < 1e-9;
    };
    QCOMPARE(frameAt(0.0, 0.0, InkRipple::Held).center, pressPoint);
    // held 225 ms: 20 + 80 e(0.225), 30 + 20 e(0.225)
    QVERIFY(near(frameAt(225.0, 0.0, InkRipple::Held).center,
                 QPointF(48.181297957897, 37.045324489474)));
    // released at once, 112.5 ms: 20 + 80 e(0.5), 30 + 20 e(0.5)
    QVERIFY(near(frameAt(112.5, 112.5, InkRipple::Confirmed).center,
                 QPointF(84.159380435944, 46.039845108986)));
    // held 100 ms, then 50 ms: e(29/90)
    QVERIFY(near(frameAt(150.0, 50.0, InkRipple::Confirmed).center,
                 QPointF(64.334070682526, 41.083517670631)));
    QCOMPARE(frameAt(225.0, 225.0, InkRipple::Confirmed).center, QPointF(100.0, 50.0));
}

void tst_InkRipple::fadeIn_data()
{
    QTest::addColumn<double>("sincePress");
    QTest::addColumn<double>("sinceEnd");
    QTest::addColumn<int>("end");
    QTest::addColumn<int>("alpha");

    // IntTween(0, 26) over 75 ms (ink_ripple.dart:20, 145-148): (26 * t / 75).round()
    QTest::newRow("0 ms") << 0.0 << 0.0 << int(InkRipple::Held) << 0;
    QTest::newRow("30 ms") << 30.0 << 0.0 << int(InkRipple::Held) << 10; // 10.4
    QTest::newRow("37.5 ms") << 37.5 << 0.0 << int(InkRipple::Held) << 13; // 13.0
    QTest::newRow("60 ms") << 60.0 << 0.0 << int(InkRipple::Held) << 21; // 20.8
    QTest::newRow("75 ms") << 75.0 << 0.0 << int(InkRipple::Held) << 26;
    QTest::newRow("500 ms") << 500.0 << 0.0 << int(InkRipple::Held) << 26;
    // confirm() lets the fade in run on (ink_ripple.dart:203): released after 10 ms,
    // 40 ms after the press 26 * 40 / 75 = 13.87
    QTest::newRow("confirmed, 40 ms") << 40.0 << 30.0 << int(InkRipple::Confirmed) << 14;
    // and at its end the fade out, 65 ms old, is before its interval: the whole alpha
    QTest::newRow("confirmed, 75 ms") << 75.0 << 65.0 << int(InkRipple::Confirmed) << 26;
}

void tst_InkRipple::fadeIn()
{
    QFETCH(double, sincePress);
    QFETCH(double, sinceEnd);
    QFETCH(int, end);
    QFETCH(int, alpha);
    const InkRipple::Frame frame = frameAt(sincePress, sinceEnd, InkRipple::End(end));
    QCOMPARE(frame.alpha, alpha);
    QVERIFY(!frame.finished);
}

void tst_InkRipple::fadeOutAfterConfirm_data()
{
    QTest::addColumn<double>("sinceEnd");
    QTest::addColumn<int>("alpha");
    QTest::addColumn<bool>("finished");

    // Released after 100 ms. IntTween(26, 0) at Interval(0.6, 1.0) of sinceEnd / 375
    // (ink_ripple.dart:22, 26, 163-168, 193-195): c = sinceEnd / 375,
    // i = clamp((c - 0.6) / 0.4), alpha = (26 - 26 i).round()
    QTest::newRow("0 ms") << 0.0 << 26 << false;
    QTest::newRow("150 ms") << 150.0 << 26 << false; // c = 0.4: before the interval
    QTest::newRow("225 ms") << 225.0 << 26 << false; // c = 0.6: i = 0
    QTest::newRow("255 ms") << 255.0 << 21 << false; // c = 0.68, i = 0.2: 20.8
    QTest::newRow("300 ms") << 300.0 << 13 << false; // c = 0.8, i = 0.5: 13.0
    QTest::newRow("345 ms") << 345.0 << 5 << false; // c = 0.92, i = 0.8: 5.2
    QTest::newRow("374 ms") << 374.0 << 0 << false; // i = 0.9933: 0.17
    QTest::newRow("375 ms") << 375.0 << 0 << true; // completed: disposed
    QTest::newRow("1000 ms") << 1000.0 << 0 << true;
}

void tst_InkRipple::fadeOutAfterConfirm()
{
    QFETCH(double, sinceEnd);
    QFETCH(int, alpha);
    QFETCH(bool, finished);
    const InkRipple::Frame frame = frameAt(100.0 + sinceEnd, sinceEnd, InkRipple::Confirmed);
    QCOMPARE(frame.alpha, alpha);
    QCOMPARE(frame.finished, finished);
}

void tst_InkRipple::cancel_data()
{
    QTest::addColumn<double>("canceledAt");
    QTest::addColumn<double>("sinceEnd");
    QTest::addColumn<int>("alpha");
    QTest::addColumn<bool>("finished");

    // cancel() (ink_ripple.dart:208-218): the fade out starts at 1 - (the fade in's value)
    // and runs to 1 in 75 ms; the alpha is the fade out's, with its interval from 0.6.
    // Canceled after 200 ms, faded in: c = sinceEnd / 75
    QTest::newRow("faded in, 0 ms") << 200.0 << 0.0 << 26 << false;
    QTest::newRow("faded in, 30 ms") << 200.0 << 30.0 << 26 << false; // c = 0.4
    QTest::newRow("faded in, 45 ms") << 200.0 << 45.0 << 26 << false; // c = 0.6: i = 0
    QTest::newRow("faded in, 60 ms") << 200.0 << 60.0 << 13 << false; // c = 0.8, i = 0.5
    QTest::newRow("faded in, 75 ms") << 200.0 << 75.0 << 0 << true;
    // Canceled after 37.5 ms, the fade in at 0.5 (alpha 13): c = 0.5 + 0.5 sinceEnd / 75.
    // The fade out's alpha is the whole one before its interval, so the ripple gets
    // brighter at the cancel before it fades. That is the source's behavior.
    QTest::newRow("half faded in, 0 ms") << 37.5 << 0.0 << 26 << false; // c = 0.5
    // c = 0.75, i = 0.375: 26 - 9.75 = 16.25
    QTest::newRow("half faded in, 37.5 ms") << 37.5 << 37.5 << 16 << false;
    QTest::newRow("half faded in, 75 ms") << 37.5 << 75.0 << 0 << true;
    // Canceled at the press: the fade out starts at 1 and is over
    // (ink_ripple.dart:213-215)
    QTest::newRow("at once") << 0.0 << 0.0 << 0 << true;
}

void tst_InkRipple::cancel()
{
    QFETCH(double, canceledAt);
    QFETCH(double, sinceEnd);
    QFETCH(int, alpha);
    QFETCH(bool, finished);
    const InkRipple::Frame frame = frameAt(canceledAt + sinceEnd, sinceEnd, InkRipple::Canceled);
    QCOMPARE(frame.alpha, alpha);
    QCOMPARE(frame.finished, finished);
    // cancel() does not touch the controller of the radius: it goes on at the pace of a
    // held press
    QCOMPARE(frame.radius, frameAt(canceledAt + sinceEnd, 0.0, InkRipple::Held).radius);
}

void tst_InkRipple::settled()
{
    // A held ripple stands still when its second is over; everything else moves until the
    // source disposes of it.
    QVERIFY(!frameAt(999.0, 0.0, InkRipple::Held).settled);
    QVERIFY(frameAt(1000.0, 0.0, InkRipple::Held).settled);
    QVERIFY(!frameAt(1000.0, 0.0, InkRipple::Held).finished);
    QVERIFY(!frameAt(474.0, 374.0, InkRipple::Confirmed).settled);
    QVERIFY(frameAt(475.0, 375.0, InkRipple::Confirmed).settled);
    QVERIFY(frameAt(275.0, 75.0, InkRipple::Canceled).settled);
}

void tst_InkRipple::highlightProgress()
{
    // linear, one duration for the whole way (ink_highlight.dart:57-61, 80-89)
    QCOMPARE(InkHighlight::progress(0.0, 25.0, 50.0, true), 0.5);
    QCOMPARE(InkHighlight::progress(0.0, 50.0, 50.0, true), 1.0);
    QCOMPARE(InkHighlight::progress(0.0, 80.0, 50.0, true), 1.0);
    QCOMPARE(InkHighlight::progress(1.0, 50.0, 200.0, false), 0.75);
    // turned around on its way: back from where it is, at the same pace
    QVERIFY(qAbs(InkHighlight::progress(0.5, 10.0, 50.0, false) - 0.3) < 1e-12);
    QCOMPARE(InkHighlight::progress(0.5, 100.0, 50.0, false), 0.0);
    QCOMPARE(InkHighlight::progress(0.25, 0.0, 50.0, true), 0.25);
}

void tst_InkRipple::highlightAlpha()
{
    // IntTween(0, alpha) (ink_highlight.dart:61): (alpha * progress).round()
    QCOMPARE(InkHighlight::alpha(20, 0.0), 0);
    QCOMPARE(InkHighlight::alpha(20, 0.5), 10);
    QCOMPARE(InkHighlight::alpha(26, 0.25), 7); // 6.5 rounds away from zero
    QCOMPARE(InkHighlight::alpha(26, 0.5), 13);
    QCOMPARE(InkHighlight::alpha(26, 1.0), 26);
}

void tst_InkRipple::overlayAlpha()
{
    // (255.0 * opacity).round() (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:347)
    QCOMPARE(Material3::overlayAlpha(0.08), 20); // 20.4
    QCOMPARE(Material3::overlayAlpha(0.1), 26); // 25.5
    QCOMPARE(Material3::overlayAlpha(0.12), 31); // 30.6
    QCOMPARE(Material3::overlayAlpha(0.0), 0);
    QCOMPARE(Material3::overlayAlpha(1.0), 255);
    QCOMPARE(Material3::overlayAlpha(0.1, 0.5), 13); // 12.75
}

void tst_InkRipple::overlayOpacity()
{
    // pressed, then hovered, then focused (filled_button_defaults_m3.g.dart:46-54)
    const auto opacity = [](bool pressed, bool hovered, bool focused) {
        return Material3::overlayOpacity(pressed, hovered, focused, 0.3, 0.2, 0.1);
    };
    QCOMPARE(opacity(false, false, false), 0.0);
    QCOMPARE(opacity(false, false, true), 0.1);
    QCOMPARE(opacity(false, true, false), 0.2);
    QCOMPARE(opacity(false, true, true), 0.2);
    QCOMPARE(opacity(true, false, false), 0.3);
    QCOMPARE(opacity(true, true, false), 0.3);
    QCOMPARE(opacity(true, false, true), 0.3);
    QCOMPARE(opacity(true, true, true), 0.3);
}

void tst_InkRipple::scaledCornerRadii()
{
    using Radii = std::array<double, 4>;
    // radii that fit stay
    QCOMPARE(Material3::scaledCornerRadii(QSizeF(100.0, 40.0), 4.0, 8.0, 12.0, 16.0),
             (Radii { 4.0, 8.0, 12.0, 16.0 }));
    // A radius larger than the item: every side has the sum 2000000, the shorter side
    // gives the scale 100 / 2000000, the radius becomes 50: a stadium
    QCOMPARE(Material3::scaledCornerRadii(QSizeF(200.0, 100.0), 1e6, 1e6, 1e6, 1e6),
             (Radii { 50.0, 50.0, 50.0, 50.0 }));
    // The left side has 30 + 30 for a height of 40: all four radii times 40 / 60
    // (flutter 3.47.9: engine/src/flutter/lib/ui/geometry.dart:1378-1397)
    const Radii scaled = Material3::scaledCornerRadii(QSizeF(100.0, 40.0), 30.0, 6.0, 30.0, 3.0);
    QVERIFY(qAbs(scaled[0] - 20.0) < 1e-12);
    QVERIFY(qAbs(scaled[1] - 4.0) < 1e-12);
    QVERIFY(qAbs(scaled[2] - 20.0) < 1e-12);
    QVERIFY(qAbs(scaled[3] - 2.0) < 1e-12);
    // negative radii count as none
    QCOMPARE(Material3::scaledCornerRadii(QSizeF(100.0, 40.0), -1.0, 8.0, -5.0, 0.0),
             (Radii { 0.0, 8.0, 0.0, 0.0 }));
    QCOMPARE(Material3::scaledCornerRadii(QSizeF(0.0, 0.0), 8.0, 8.0, 8.0, 8.0),
             (Radii { 0.0, 0.0, 0.0, 0.0 }));
}

QTEST_APPLESS_MAIN(tst_InkRipple)
#include "tst_inkripple.moc"
