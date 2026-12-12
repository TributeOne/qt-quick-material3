// SPDX-License-Identifier: BSD-3-Clause
#include "ink/inkfeatures.h"
#include "ink/inkripple.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtGui/QVector4D>

using Material3::InkFeatures;
using Material3::InkRipple;

// What a state layer shows at a moment: the states of a control and a clock go in, the
// opacity of the highlights and the circles of the ripples come out. The opacities are
// those of StateLayers (hover 0.08, focus 0.1, pressed 0.1), whose alphas are 20, 26 and
// 26 of 255 (flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:347).
class tst_InkFeatures : public QObject
{
    Q_OBJECT

private slots:
    void idle();
    void hoverFadesInAndOut();
    void highlightsLieOverEachOther();
    void pressAndRelease();
    void pressHeld();
    void cancel();
    void quickPresses();
    void disabled();
    void clockRestarts();
    void colorAlpha();
    void rippleColorAlpha();
    void rippleRect();
};

static void setUp(InkFeatures &ink)
{
    ink.setSize(QSizeF(200.0, 100.0));
    ink.setHoverOpacity(0.08);
    ink.setFocusOpacity(0.1);
    ink.setPressedOpacity(0.1);
}

static bool near(double actual, double expected)
{
    return qAbs(actual - expected) < 1e-6;
}

// the opacity of layers of the given alphas (of 255) drawn over each other
static double over(std::initializer_list<int> alphas)
{
    double rest = 1.0;
    for (int alpha : alphas)
        rest *= 1.0 - alpha / 255.0;
    return 1.0 - rest;
}

void tst_InkFeatures::idle()
{
    InkFeatures ink;
    setUp(ink);
    QVERIFY(!ink.isAnimating());
    QVERIFY(!ink.isDrawn());
    QCOMPARE(ink.highlightOpacity(), 0.0);
    QCOMPARE(ink.ripple0(), QVector4D());
    // a clock that runs changes nothing
    ink.setClock(0.0);
    ink.setClock(500.0);
    QVERIFY(!ink.isAnimating());
    QVERIFY(!ink.isDrawn());
}

void tst_InkFeatures::hoverFadesInAndOut()
{
    InkFeatures ink;
    setUp(ink);
    QSignalSpy animating(&ink, &InkFeatures::animatingChanged);

    ink.setHovered(true);
    QVERIFY(ink.isAnimating());
    QCOMPARE(animating.size(), 1);
    QVERIFY(ink.isDrawn());
    // nothing to see before the clock moves
    QCOMPARE(ink.highlightOpacity(), 0.0);

    // 50 ms, linear, to the alpha 20 (ink_well.dart:1039, ink_highlight.dart:61)
    ink.setClock(0.0);
    ink.setClock(25.0);
    QVERIFY(near(ink.highlightOpacity(), 10 / 255.0));
    ink.setClock(50.0);
    QVERIFY(near(ink.highlightOpacity(), 20 / 255.0));
    QVERIFY(!ink.isAnimating());
    ink.setClock(80.0);
    QVERIFY(near(ink.highlightOpacity(), 20 / 255.0));

    ink.setHovered(false);
    QVERIFY(ink.isAnimating());
    ink.setClock(100.0);
    // 20 ms of 50 back: the progress 0.6, alpha 12
    QVERIFY(near(ink.highlightOpacity(), 12 / 255.0));
    ink.setClock(130.0);
    QCOMPARE(ink.highlightOpacity(), 0.0);
    QVERIFY(!ink.isAnimating());
    QVERIFY(!ink.isDrawn());
}

void tst_InkFeatures::highlightsLieOverEachOther()
{
    // The source keeps one highlight per state and paints them all (ink_well.dart:889,
    // 1436-1438): hovered and focused is the hover overlay under the focus overlay, not
    // one of the two.
    InkFeatures ink;
    setUp(ink);
    ink.setHovered(true);
    ink.setFocused(true);
    ink.setClock(0.0);
    ink.setClock(50.0);
    QVERIFY(near(ink.highlightOpacity(), over({ 20, 26 })));
    QVERIFY(!ink.isAnimating());

    // pressed as well: its highlight takes 200 ms (ink_well.dart:1036)
    ink.setPressX(20.0);
    ink.setPressY(30.0);
    ink.setPressed(true);
    ink.setClock(150.0);
    QVERIFY(near(ink.highlightOpacity(), over({ 20, 26, 13 })));
    ink.setClock(250.0);
    QVERIFY(near(ink.highlightOpacity(), over({ 20, 26, 26 })));
}

void tst_InkFeatures::pressAndRelease()
{
    InkFeatures ink;
    setUp(ink);
    ink.setPressX(20.0);
    ink.setPressY(30.0);
    ink.setClock(0.0);
    ink.setPressed(true);
    QVERIFY(ink.isAnimating());
    QVERIFY(ink.isDrawn());

    const double target = InkRipple::targetRadius(QSizeF(200.0, 100.0));
    const auto expected = [target](double sincePress, double sinceEnd, InkRipple::End end) {
        const InkRipple::Frame frame = InkRipple::frame(sincePress, sinceEnd, end, 26, target,
                                                        QPointF(20.0, 30.0), QSizeF(200.0, 100.0));
        return QVector4D(float(frame.center.x()), float(frame.center.y()), float(frame.radius),
                         float(frame.alpha / 255.0));
    };

    ink.setClock(60.0);
    QCOMPARE(ink.ripple0(), expected(60.0, 0.0, InkRipple::Held));
    QCOMPARE(ink.ripple1(), QVector4D());
    // the pressed highlight after 60 of 200 ms: (26 * 0.3).round() = 8
    QVERIFY(near(ink.highlightOpacity(), 8 / 255.0));

    ink.setClock(100.0);
    ink.setPressed(false);
    ink.setClock(150.0);
    QCOMPARE(ink.ripple0(), expected(150.0, 50.0, InkRipple::Confirmed));
    // the highlight was at 0.5 and has gone back 50 of 200 ms: (26 * 0.25).round() = 7
    QVERIFY(near(ink.highlightOpacity(), 7 / 255.0));

    ink.setClock(400.0);
    QCOMPARE(ink.ripple0(), expected(400.0, 300.0, InkRipple::Confirmed));
    QCOMPARE(ink.highlightOpacity(), 0.0);
    QVERIFY(ink.isAnimating());

    // 375 ms after the release the source disposes of the ripple
    ink.setClock(475.0);
    QCOMPARE(ink.ripple0(), QVector4D());
    QVERIFY(!ink.isAnimating());
    QVERIFY(!ink.isDrawn());
}

void tst_InkFeatures::pressHeld()
{
    // A held press comes to rest: after its second the ripple stands, and no clock is
    // needed.
    InkFeatures ink;
    setUp(ink);
    ink.setPressX(100.0);
    ink.setPressY(50.0);
    ink.setClock(0.0);
    ink.setPressed(true);
    ink.setClock(999.0);
    QVERIFY(ink.isAnimating());
    ink.setClock(1000.0);
    QVERIFY(!ink.isAnimating());
    QVERIFY(ink.isDrawn());
    const double target = InkRipple::targetRadius(QSizeF(200.0, 100.0));
    QCOMPARE(ink.ripple0(), QVector4D(100.0f, 50.0f, float(target + 5.0), float(26 / 255.0)));
    QVERIFY(near(ink.highlightOpacity(), 26 / 255.0));
}

void tst_InkFeatures::cancel()
{
    InkFeatures ink;
    setUp(ink);
    ink.setClock(0.0);
    ink.setPressed(true);
    ink.setClock(200.0);
    ink.cancel();
    // the release that follows does not confirm the canceled ripple
    ink.setPressed(false);
    ink.setClock(260.0);
    // canceled 60 ms ago: alpha 13 (ink_ripple.dart:208-218)
    QVERIFY(near(ink.ripple0().w(), 13 / 255.0));
    ink.setClock(275.0);
    QCOMPARE(ink.ripple0(), QVector4D());

    // without a held ripple cancel() does nothing
    ink.cancel();
    QCOMPARE(ink.ripple0(), QVector4D());
}

void tst_InkFeatures::quickPresses()
{
    // Ripples of presses that follow each other live side by side (ink_well.dart:886,
    // 1264-1268), the newest first here. Four are kept.
    InkFeatures ink;
    setUp(ink);
    ink.setClock(0.0);
    for (int press = 0; press < 5; ++press) {
        ink.setPressX(10.0 * press);
        ink.setPressY(0.0);
        ink.setPressed(true);
        ink.setPressed(false);
        ink.setClock(10.0 * (press + 1));
    }
    // at 50 ms: the presses were at 0, 10, 20, 30, 40 ms; the one at 0 ms is dropped
    const double target = InkRipple::targetRadius(QSizeF(200.0, 100.0));
    const auto alphaOf = [target](double age) {
        return float(InkRipple::frame(age, age, InkRipple::Confirmed, 26, target, QPointF(),
                                      QSizeF(200.0, 100.0)).alpha / 255.0);
    };
    QCOMPARE(ink.ripple0().w(), alphaOf(10.0));
    QCOMPARE(ink.ripple1().w(), alphaOf(20.0));
    QCOMPARE(ink.ripple2().w(), alphaOf(30.0));
    QCOMPARE(ink.ripple3().w(), alphaOf(40.0));
    QVERIFY(ink.ripple0().w() > 0.0f);

    // A second press while the ripple of the first one still fades: both are drawn
    InkFeatures second;
    setUp(second);
    second.setClock(0.0);
    second.setPressed(true);
    second.setClock(200.0);
    second.setPressed(false);
    second.setClock(210.0);
    second.setPressed(true);
    second.setClock(300.0);
    QVERIFY(second.ripple0().w() > 0.0f);
    QVERIFY(second.ripple1().w() > 0.0f);
    QCOMPARE(second.ripple2(), QVector4D());
}

void tst_InkFeatures::disabled()
{
    InkFeatures ink;
    setUp(ink);
    ink.setHovered(true);
    ink.setFocused(true);
    ink.setClock(0.0);
    ink.setPressed(true);
    ink.setClock(100.0);
    QVERIFY(ink.isDrawn());

    ink.setEnabled(false);
    QVERIFY(!ink.isDrawn());
    QVERIFY(!ink.isAnimating());
    QCOMPARE(ink.highlightOpacity(), 0.0);
    QCOMPARE(ink.ripple0(), QVector4D());
    ink.setPressed(false);
    ink.setPressed(true);
    ink.setClock(300.0);
    QVERIFY(!ink.isDrawn());

    // enabled again: the states that still hold show again, a press does not come back
    ink.setEnabled(true);
    QVERIFY(ink.isAnimating());
    ink.setClock(0.0);
    ink.setClock(200.0);
    QVERIFY(near(ink.highlightOpacity(), over({ 20, 26 })));
    QCOMPARE(ink.ripple0(), QVector4D());
}

void tst_InkFeatures::clockRestarts()
{
    // The clock is an animation that runs while something moves and begins at 0 each time
    // it is started: a value below the last one is a new start, not time running back.
    InkFeatures ink;
    setUp(ink);
    ink.setHovered(true);
    ink.setClock(0.0);
    ink.setClock(50.0);
    QVERIFY(!ink.isAnimating());
    ink.setHovered(false);
    ink.setClock(0.0);
    QVERIFY(near(ink.highlightOpacity(), 20 / 255.0));
    ink.setClock(25.0);
    QVERIFY(near(ink.highlightOpacity(), 10 / 255.0));
}

void tst_InkFeatures::colorAlpha()
{
    // A color that is not opaque: the opacity is a share of its alpha
    InkFeatures ink;
    setUp(ink);
    ink.setColorAlpha(0.5);
    ink.setHovered(true);
    ink.setClock(0.0);
    ink.setClock(50.0);
    // (255 * 0.08 * 0.5).round() = 10
    QVERIFY(near(ink.highlightOpacity(), 10 / 255.0));
}

void tst_InkFeatures::rippleColorAlpha()
{
    // The ripple may have a color of its own (the source's splash color, ink_well.dart:
    // 1132-1135, beside the highlight color, 1073-1078): its alpha weighs the ripple's
    // opacity, and the highlights keep the alpha of the layer's color.
    InkFeatures ink;
    setUp(ink);
    // by default the ripple has the alpha of the layer's color
    QCOMPARE(ink.rippleColorAlpha(), 1.0);
    ink.setColorAlpha(0.5);
    ink.setRippleColorAlpha(0.4);
    ink.setPressedOpacity(1.0);
    ink.setClock(0.0);
    ink.setPressed(true);
    ink.setClock(1000.0);
    // a held press after its second: the ripple at (255 * 1 * 0.4).round() = 102, the
    // pressed highlight at (255 * 1 * 0.5).round() = 128
    QCOMPARE(ink.ripple0().w(), float(102 / 255.0));
    QVERIFY(near(ink.highlightOpacity(), 128 / 255.0));

    // a change while the press is held reaches the held ripple (ink_well.dart:1440-1443)
    ink.setRippleColorAlpha(0.2);
    QCOMPARE(ink.ripple0().w(), float(51 / 255.0));
    QVERIFY(near(ink.highlightOpacity(), 128 / 255.0));
}

void tst_InkFeatures::rippleRect()
{
    // The ripple may take its target radius and the middle it moves to from a box other
    // than the item: the source's ripple takes them from the InkWell's box (ink_ripple.dart:
    // 43-53, 238-244), which a SegmentedButton clips to less than that box
    // (segmented_button.dart:1085-1103). An empty box is the item.
    InkFeatures ink;
    setUp(ink);
    QCOMPARE(ink.rippleRect(), QRectF());
    const QRectF box(-1.0, -5.0, 202.0, 110.0);
    ink.setRippleRect(box);
    ink.setPressX(20.0);
    ink.setPressY(30.0);
    ink.setClock(0.0);
    ink.setPressed(true);
    ink.setClock(150.0);

    const double target = InkRipple::targetRadius(box.size());
    QVERIFY(target != InkRipple::targetRadius(QSizeF(200.0, 100.0)));
    // the frame in the box's own coordinates, moved to the item's
    const InkRipple::Frame frame = InkRipple::frame(150.0, 0.0, InkRipple::Held, 26, target,
                                                    QPointF(21.0, 35.0), box.size());
    QCOMPARE(ink.ripple0(),
             QVector4D(float(frame.center.x() - 1.0), float(frame.center.y() - 5.0),
                       float(frame.radius), float(frame.alpha / 255.0)));

    // the middle follows the box at each frame; the target radius stays that of the press
    ink.setClock(1000.0);
    QCOMPARE(ink.ripple0(), QVector4D(100.0f, 50.0f, float(target + 5.0), float(26 / 255.0)));
    ink.setRippleRect(QRectF(0.0, 0.0, 100.0, 50.0));
    QCOMPARE(ink.ripple0(), QVector4D(50.0f, 25.0f, float(target + 5.0), float(26 / 255.0)));
}

QTEST_APPLESS_MAIN(tst_InkFeatures)
#include "tst_inkfeatures.moc"
