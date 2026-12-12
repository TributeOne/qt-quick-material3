// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "motion/easings.h"

#include <QtQml/QQmlProperty>

#include <cmath>

using Material3::Cubic;

// The style's CheckBox at moments of its animations, on the test's own clock
// (ink/steppedscene.h): the toggle animation (the fill, the box, the side, the check
// mark) and the radial reaction. Values are read from the indicator; the fill is also read
// as pixels, which the platform offscreen draws as well (Rectangles).
//
// The source (CB is checkbox.dart, TG flutter: widgets/toggleable.dart, at 3.47.9): the
// controller runs 200 ms (TG:21, 152-156), linearly over the share that is left (flutter:
// animation/animation_controller.dart:652-669); the position is easeIn of it, or easeOut
// while it runs back, and keeps the curve it started with until it comes to rest (TG:157-
// 161; flutter: animation/animations.dart:424-434). The painter's t is the position
// (CB:874-919): the fill lerps in over t 0 to 0.25 (CB:772-776), the box is inset by
// 1 - |t - 0.5| * 2 on each side (CB:765-770), the side lerps from 2 to 0 up to t 0.5
// (CB:885-887), and the check mark is drawn from t 0.5 with (t - 0.5) * 2 (CB:888-895,
// 818-847). The reaction runs 100 ms along fastOutSlowIn to the radius 20 (TG:106,
// 162-163; generated/checkbox_defaults_m3.g.dart:124). easeIn is Cubic(0.42, 0, 1, 1),
// easeOut Cubic(0, 0, 0.58, 1), fastOutSlowIn Cubic(0.4, 0, 0.2, 1) (flutter:
// animation/curves.dart:1529, 1632, 1867).
class tst_CheckBoxMotion : public QObject
{
    Q_OBJECT

private slots:
    void checking_data();
    void checking();
    void unchecking_data();
    void unchecking();
    void reversedMidway();
    void fillPixels();
    void reaction_data();
    void reaction();
    void hoverFade();
};

static const Cubic easeIn { 0.42, 0.0, 1.0, 1.0 };
static const Cubic easeOut { 0.0, 0.0, 0.58, 1.0 };
static const Cubic fastOutSlowIn { 0.4, 0.0, 0.2, 1.0 };

// Qt's BezierSpline easing solves the curve exactly, the source by bisection to 0.001 in x
// (flutter: animation/curves.dart:396-427): a few thousandths apart at most
static constexpr qreal curveTolerance = 0.003;

// The box of 18 in the middle of the 40 of a check box on macos
static constexpr qreal origin = 11.0;

static QByteArray checkBoxScene()
{
    return QByteArray("import QtQuick.Controls\n"
                      "Item { id: root; width: 100; height: 100\n"
                      "Theme.platform: Theme.MacOS\n"
                      "Theme.brightness: Theme.Light\n"
                      "Rectangle { anchors.fill: parent; color: root.Theme.colorScheme.surface }\n"
                      // away from the corner, where a pointer of the platform may rest
                      "CheckBox { objectName: \"checkBox\"; x: 50; y: 50 }\n"
                      "}");
}

static QQuickItem *indicatorOf(const SteppedScene &scene)
{
    QQuickItem *control = scene.find(QStringLiteral("checkBox"));
    if (!control)
        return nullptr;
    return control->property("indicator").value<QQuickItem *>();
}

static qreal real(const QObject *object, const char *name)
{
    return object->property(name).toReal();
}

static QQuickItem *part(const QObject *indicator, const char *name)
{
    return indicator->property(name).value<QQuickItem *>();
}

static QList<QPointF> points(const QObject *indicator)
{
    const QVariant value = indicator->property("markPoints");
    if (value.canConvert<QList<QPointF>>())
        return value.value<QList<QPointF>>();
    QList<QPointF> result;
    for (const QVariant &point : value.toList())
        result.append(point.toPointF());
    return result;
}

// What the painter draws at t, from or to false (CB:880-896): the check box's numbers for
// a check box that is enabled, light, on macos
static void verifyPaintedAt(QObject *indicator, qreal t)
{
    QVERIFY2(qAbs(real(indicator, "position") - t) < curveTolerance,
             qPrintable(QStringLiteral("position %1, expected %2")
                                .arg(real(indicator, "position"))
                                .arg(t)));
    // the values below follow the position the indicator has
    const qreal position = real(indicator, "position");
    const qreal inset = 1.0 - qAbs(position - 0.5) * 2.0;
    QQuickItem *box = part(indicator, "boxItem");
    QVERIFY(box);
    QCOMPARE(box->x(), origin + inset);
    QCOMPARE(box->y(), origin + inset);
    QCOMPARE(box->width(), 18.0 - 2.0 * inset);
    const QColor fill = box->property("color").value<QColor>();
    // primary #6750a4, from transparent black
    const qreal share = position >= 0.25 ? 1.0 : position * 4.0;
    QVERIFY2(qAbs(fill.alphaF() - share) < 0.01, qPrintable(fill.name(QColor::HexArgb)));
    QVERIFY2(qAbs(fill.redF() - share * 0x67 / 255.0) < 0.01, qPrintable(fill.name()));
    const qreal sideWidth = position <= 0.5 ? 2.0 - 2.0 * position : 0.0;
    QVERIFY(qAbs(real(indicator, "sideWidth") - sideWidth) < 1e-9);
    QCOMPARE(part(indicator, "sideItem")->isVisible(), position <= 0.5);

    const QList<QPointF> mark = points(indicator);
    if (position <= 0.5) {
        QVERIFY(mark.isEmpty());
        return;
    }
    const qreal shrink = (position - 0.5) * 2.0;
    const QPointF start(origin + 18 * 0.15, origin + 18 * 0.45);
    const QPointF mid(origin + 18 * 0.4, origin + 18 * 0.7);
    const QPointF end(origin + 18 * 0.85, origin + 18 * 0.25);
    if (shrink < 0.5) {
        QCOMPARE(mark.size(), 2);
        QCOMPARE(mark.at(0), start);
        const QPointF expected = start + (mid - start) * (shrink * 2.0);
        QVERIFY(qAbs(mark.at(1).x() - expected.x()) < 1e-9);
        QVERIFY(qAbs(mark.at(1).y() - expected.y()) < 1e-9);
    } else {
        QCOMPARE(mark.size(), 3);
        QCOMPARE(mark.at(1), mid);
        const QPointF expected = mid + (end - mid) * ((shrink - 0.5) * 2.0);
        QVERIFY(qAbs(mark.at(2).x() - expected.x()) < 1e-9);
        QVERIFY(qAbs(mark.at(2).y() - expected.y()) < 1e-9);
    }
}

void tst_CheckBoxMotion::checking_data()
{
    QTest::addColumn<int>("milliseconds");

    for (int milliseconds : { 0, 20, 50, 100, 140, 160, 180, 200 })
        QTest::newRow(qPrintable(QString::number(milliseconds))) << milliseconds;
}

void tst_CheckBoxMotion::checking()
{
    QFETCH(int, milliseconds);

    SteppedScene scene(checkBoxScene());
    QVERIFY(scene.isValid());
    QQuickItem *indicator = indicatorOf(scene);
    QVERIFY(indicator);
    QVERIFY(QQmlProperty::write(scene.find(QStringLiteral("checkBox")),
                                QStringLiteral("checked"), true));
    scene.step(0);
    scene.step(milliseconds);
    verifyPaintedAt(indicator, easeIn.transform(milliseconds / 200.0));
}

void tst_CheckBoxMotion::unchecking_data()
{
    checking_data();
}

// Back along easeOut of the controller's way back (TG:200-203): t is easeOut(1 - time / 200)
void tst_CheckBoxMotion::unchecking()
{
    QFETCH(int, milliseconds);

    SteppedScene scene(checkBoxScene());
    QVERIFY(scene.isValid());
    QQuickItem *control = scene.find(QStringLiteral("checkBox"));
    QQuickItem *indicator = indicatorOf(scene);
    QVERIFY(indicator);
    QVERIFY(QQmlProperty::write(control, QStringLiteral("checked"), true));
    scene.step(0);
    scene.step(200);
    QCOMPARE(real(indicator, "position"), 1.0);
    QVERIFY(QQmlProperty::write(control, QStringLiteral("checked"), false));
    scene.step(0);
    scene.step(milliseconds);
    const qreal t = easeOut.transform(1.0 - milliseconds / 200.0);
    // the mark is drawn in the check color of an unchecked box, which is transparent
    // (generated/checkbox_defaults_m3.g.dart:80): gone at once
    QCOMPARE(indicator->property("checkColor").value<QColor>().alpha(), 0);
    QCOMPARE(part(indicator, "checkItem")->isVisible(), false);
    verifyPaintedAt(indicator, t);
}

// Unchecked halfway through: the controller runs back from 0.5 in 100 ms, and the position
// keeps the curve it started with, easeIn (flutter: animation/animations.dart:424-434)
void tst_CheckBoxMotion::reversedMidway()
{
    SteppedScene scene(checkBoxScene());
    QVERIFY(scene.isValid());
    QQuickItem *control = scene.find(QStringLiteral("checkBox"));
    QQuickItem *indicator = indicatorOf(scene);
    QVERIFY(indicator);
    QVERIFY(QQmlProperty::write(control, QStringLiteral("checked"), true));
    scene.step(0);
    scene.step(100);
    verifyPaintedAt(indicator, easeIn.transform(0.5));
    QVERIFY(QQmlProperty::write(control, QStringLiteral("checked"), false));
    scene.step(0);
    scene.step(40);
    verifyPaintedAt(indicator, easeIn.transform(0.3));
    scene.step(60);
    verifyPaintedAt(indicator, 0.0);
    // at rest the next change starts with its own curve again
    QVERIFY(QQmlProperty::write(control, QStringLiteral("checked"), true));
    scene.step(0);
    scene.step(200);
    QVERIFY(QQmlProperty::write(control, QStringLiteral("checked"), false));
    scene.step(0);
    scene.step(40);
    verifyPaintedAt(indicator, easeOut.transform(0.8));
}

// The fill as drawn: at 30 ms the primary at its share of 4t over the surface, from 50 ms on
// the primary itself
void tst_CheckBoxMotion::fillPixels()
{
    SteppedScene scene(checkBoxScene());
    QVERIFY(scene.isValid());
    QQuickItem *control = scene.find(QStringLiteral("checkBox"));
    QVERIFY(QQmlProperty::write(control, QStringLiteral("checked"), true));
    scene.step(0);
    scene.step(30);
    const qreal share = easeIn.transform(30 / 200.0) * 4.0;
    QVERIFY(share < 1.0);
    // the middle of the box (70, 70 in the scene): primary #6750a4 lerped from
    // transparent black, (share * 0x67, share), drawn over the surface #fef7ff
    const QColor early = SteppedScene::colorAt(scene.grab(), 70, 70);
    const qreal red = share * share * 0x67 + (1.0 - share) * 0xfe;
    QVERIFY2(qAbs(early.red() - red) <= 2.0,
             qPrintable(QStringLiteral("%1, expected %2").arg(early.red()).arg(red)));
    scene.step(70);
    QCOMPARE(SteppedScene::colorAt(scene.grab(), 70, 70), QColor(0x67, 0x50, 0xa4));
}

void tst_CheckBoxMotion::reaction_data()
{
    QTest::addColumn<int>("milliseconds");

    for (int milliseconds : { 0, 25, 50, 75, 100 })
        QTest::newRow(qPrintable(QString::number(milliseconds))) << milliseconds;
}

// A press grows the reaction along fastOutSlowIn in 100 ms; the release takes it back the
// same way (TG:228-235, 252-259)
void tst_CheckBoxMotion::reaction()
{
    QFETCH(int, milliseconds);

    SteppedScene scene(checkBoxScene());
    QVERIFY(scene.isValid());
    QQuickItem *indicator = indicatorOf(scene);
    QVERIFY(indicator);
    QQuickItem *reaction = part(indicator, "reactionItem");
    QVERIFY(reaction);
    QVERIFY(indicator->setProperty("pressed", true));
    scene.step(0);
    scene.step(milliseconds);
    const qreal radius = 20.0 * fastOutSlowIn.transform(milliseconds / 100.0);
    QVERIFY2(qAbs(real(indicator, "reactionRadius") - radius) < 20.0 * curveTolerance,
             qPrintable(QString::number(real(indicator, "reactionRadius"))));
    QCOMPARE(reaction->width(), 2.0 * real(indicator, "reactionRadius"));
    QCOMPARE(reaction->x(), 20.0 - real(indicator, "reactionRadius"));

    scene.step(100 - milliseconds);
    QVERIFY(indicator->setProperty("pressed", false));
    scene.step(0);
    scene.step(milliseconds);
    const qreal back = 20.0 * fastOutSlowIn.transform(1.0 - milliseconds / 100.0);
    QVERIFY2(qAbs(real(indicator, "reactionRadius") - back) < 20.0 * curveTolerance,
             qPrintable(QString::number(real(indicator, "reactionRadius"))));
    scene.step(100);
    QCOMPARE(reaction->isVisible(), false);
}

// A hover gives the full radius at once and fades its color in within 50 ms along
// fastOutSlowIn (TG:164-172, 640-642): onSurface at 0.08 for an unchecked check box
// (generated/checkbox_defaults_m3.g.dart:114), lerped from the unchecked press's color,
// primary at 0.1 (:111, TG:626-631)
void tst_CheckBoxMotion::hoverFade()
{
    SteppedScene scene(checkBoxScene());
    QVERIFY(scene.isValid());
    QQuickItem *indicator = indicatorOf(scene);
    QVERIFY(indicator);
    QQuickItem *reaction = part(indicator, "reactionItem");
    QVERIFY(indicator->setProperty("hovered", true));
    scene.step(0);
    scene.step(25);
    QCOMPARE(real(indicator, "reactionRadius"), 20.0);
    QVERIFY(reaction->isVisible());
    const qreal fade = fastOutSlowIn.transform(0.5);
    const QColor primary(0x67, 0x50, 0xa4);
    const QColor onSurface(0x1d, 0x1b, 0x20);
    const QColor color = reaction->property("color").value<QColor>();
    const qreal alpha =
            std::round(255 * 0.1) / 255 * (1 - fade) + std::round(255 * 0.08) / 255 * fade;
    const qreal red = primary.redF() * (1 - fade) + onSurface.redF() * fade;
    QVERIFY2(qAbs(color.alphaF() - alpha) < 0.01 && qAbs(color.redF() - red) < 0.01,
             qPrintable(color.name(QColor::HexArgb)));
    scene.step(25);
    const QColor settled = reaction->property("color").value<QColor>();
    QCOMPARE(settled.rgb(), onSurface.rgb());
    QCOMPARE(settled.alpha(), qRound(255 * 0.08));

    // the hover ends: the radius is the press's share, 0, so nothing is painted
    QVERIFY(indicator->setProperty("hovered", false));
    scene.step(0);
    scene.step(10);
    QCOMPARE(reaction->isVisible(), false);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_CheckBoxMotion>(argc, argv);
}

#include "tst_checkboxmotion.moc"
