// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "buttons/buttonshapevariant.h"
#include "buttons/buttonsizevariant.h"

#include <algorithm>
#include <cmath>

using namespace Material3;

// An IconButton of Material 3 Expressive whose shapeVariant changes while it is there, as that
// of a button for play and pause does: the container goes from the one shape to the other over
// 200 ms (buttonshapemotion.h), from what it shows at that moment, and does not jump. The steps
// of one way are measured in stepped time (ink/steppedscene.h).
class tst_IconButtonShapeSwap : public QObject
{
    Q_OBJECT

private slots:
    void atRest_data() { shapes(); }
    void atRest();
    void backHalfWay_data() { shapes(); }
    void backHalfWay();
    void whilePressed_data() { shapes(); }
    void whilePressed();
    void withAShortTap_data() { shapes(); }
    void withAShortTap();
    void selectedByAShortTap_data() { sizes(); }
    void selectedByAShortTap();
    void pressedOnTheWay_data() { shapes(); }
    void pressedOnTheWay();

private:
    static void shapes();
    static void sizes();
};

struct Button
{
    Button(int sizeVariant, int shapeVariant, const QByteArray &more = {})
        : scene("Item { width: 200; height: 120; Theme.styleVariant: Theme.Material3Expressive\n"
                "IconButton { objectName: \"button\"; x: 20; y: 20; variant: IconButton.Filled\n"
                "icon.name: \"play_arrow\"\n"
                "sizeVariant: " + QByteArray::number(sizeVariant)
                + "; shapeVariant: " + QByteArray::number(shapeVariant) + "; " + more + " } }")
        , button(scene.find(QStringLiteral("button")))
        , container(button->property("background").value<QQuickItem *>())
    {
        scene.step(16);
    }
    void setShape(int shapeVariant) { button->setProperty("shapeVariant", shapeVariant); }
    void setDown(bool down) { button->setProperty("down", down); }
    // The corner radius as it is drawn: a stadium's is half of the height
    double radius() const
    {
        return std::min(container->property("radius").toDouble(), container->height() / 2);
    }
    // The radii of the next milliseconds, one for every 4, the one before them first
    QList<double> next(int milliseconds)
    {
        QList<double> radii { radius() };
        scene.step(0);
        for (int time = 0; time < milliseconds; time += 4) {
            scene.step(4);
            radii << radius();
        }
        return radii;
    }

    SteppedScene scene;
    QQuickItem *button;
    QQuickItem *container;
};

// The largest step between two of the radii
static double largestStep(const QList<double> &radii)
{
    double most = 0;
    for (qsizetype i = 1; i < radii.size(); ++i)
        most = std::max(most, std::abs(radii[i] - radii[i - 1]));
    return most;
}

// What the curve goes at most in 4 of its 200 ms: Curves.fastOutSlowIn is steepest where it
// goes 5.7 % of the way in 2 % of the time
static double allowedStep(double way)
{
    return std::abs(way) * 0.06 + 1e-6;
}

void tst_IconButtonShapeSwap::shapes()
{
    QTest::addColumn<int>("size");
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<double>("begin");
    QTest::addColumn<double>("end");
    QTest::addColumn<double>("pressed");
    const int round = ButtonShapeVariant::Round;
    const int square = ButtonShapeVariant::Square;
    // generated/icon_button_defaults_m3e.g.dart:98-108, 183-259
    QTest::newRow("default size, to square")
            << int(ButtonSizeVariant::Small) << round << square << 20.0 << 12.0 << 8.0;
    QTest::newRow("default size, to round")
            << int(ButtonSizeVariant::Small) << square << round << 12.0 << 20.0 << 8.0;
    QTest::newRow("medium, to square")
            << int(ButtonSizeVariant::Medium) << round << square << 28.0 << 16.0 << 12.0;
    QTest::newRow("medium, to round")
            << int(ButtonSizeVariant::Medium) << square << round << 16.0 << 28.0 << 12.0;
}

void tst_IconButtonShapeSwap::sizes()
{
    QTest::addColumn<int>("size");
    QTest::addColumn<double>("end");
    QTest::newRow("default size") << int(ButtonSizeVariant::Small) << 12.0;
    QTest::newRow("medium") << int(ButtonSizeVariant::Medium) << 16.0;
}

// Whether the radii go from the first to the end and no way back, without a step: the largest
// change is that of the curve on this way, so none is as large as the 4 between two corners
static bool goesSmoothly(const QList<double> &radii, double end)
{
    const double way = end - radii.first();
    for (qsizetype i = 1; i < radii.size(); ++i) {
        if ((radii[i] - radii[i - 1]) * (way < 0 ? -1 : 1) < -1e-9) {
            qWarning("%g after %g on the way from %g to %g", radii[i], radii[i - 1],
                     radii.first(), end);
            return false;
        }
    }
    if (largestStep(radii) > allowedStep(way) || radii.last() != end) {
        qWarning("a step of %g on the way from %g to %g, which ends at %g", largestStep(radii),
                 radii.first(), end, radii.last());
        return false;
    }
    return true;
}

#define FETCH_SHAPES()                                                                        \
    QFETCH(int, size);                                                                        \
    QFETCH(int, from);                                                                        \
    QFETCH(int, to);                                                                          \
    QFETCH(double, begin);                                                                    \
    QFETCH(double, end);                                                                      \
    QFETCH(double, pressed);                                                                  \
    Button button(size, from);                                                                \
    QCOMPARE(button.radius(), begin)

void tst_IconButtonShapeSwap::atRest()
{
    FETCH_SHAPES();
    Q_UNUSED(pressed);
    button.setShape(to);
    QCOMPARE(button.radius(), begin);
    const QList<double> radii = button.next(200);
    QVERIFY2(largestStep(radii) <= allowedStep(end - begin),
             qPrintable(QString::number(largestStep(radii))));
    // on its way after 100 ms, 77.6 % of it, and there after 200 and not before
    QVERIFY(std::abs((radii[25] - begin) / (end - begin) - 0.776) < 0.01);
    QVERIFY(radii[48] != end);
    QCOMPARE(radii[50], end);
}

void tst_IconButtonShapeSwap::backHalfWay()
{
    FETCH_SHAPES();
    Q_UNUSED(pressed);
    button.setShape(to);
    const double turned = button.next(60).last();
    QVERIFY(std::abs(turned - begin) > 1 && std::abs(turned - end) > 1);
    button.setShape(from);
    QCOMPARE(button.radius(), turned);
    const QList<double> radii = button.next(200);
    QVERIFY2(largestStep(radii) <= allowedStep(turned - begin),
             qPrintable(QString::number(largestStep(radii))));
    QCOMPARE(radii.last(), begin);
}

// Pressed, both shapes are the same, so nothing changes until the button is let go
void tst_IconButtonShapeSwap::whilePressed()
{
    FETCH_SHAPES();
    button.setDown(true);
    const double before = button.next(60).last();
    button.setShape(to);
    QCOMPARE(button.radius(), before);
    QList<double> radii = button.next(140);
    QVERIFY(largestStep(radii) <= allowedStep(pressed - begin));
    QCOMPARE(radii.last(), pressed);
    button.setDown(false);
    radii = button.next(200);
    QVERIFY(largestStep(radii) <= allowedStep(end - pressed));
    QCOMPARE(radii.last(), end);
}

// A tap that ends before the way to the pressed shape does, with the new shape at its end, as
// clicked() gives it: from what is drawn at the release straight to the new shape. To square
// the original keeps the pressed radius until 199 ms and then steps by 4; the port does not, on
// purpose (docs/decisions/0034).
void tst_IconButtonShapeSwap::withAShortTap()
{
    FETCH_SHAPES();
    Q_UNUSED(pressed);
    for (const int held : { 16, 48, 80, 100, 120, 160, 184 }) {
        Button tapped(size, from);
        tapped.setDown(true);
        const double turned = tapped.next(held).last();
        tapped.setDown(false);
        tapped.setShape(to);
        QCOMPARE(tapped.radius(), turned);
        QVERIFY2(goesSmoothly(tapped.next(200), end), qPrintable(QString::number(held)));
    }
}

// A round toggle button that a tap selects goes to the square shape in the same way
void tst_IconButtonShapeSwap::selectedByAShortTap()
{
    QFETCH(int, size);
    QFETCH(double, end);
    for (const int held : { 16, 80, 120, 184 }) {
        Button button(size, ButtonShapeVariant::Round, "checkable: true");
        button.setDown(true);
        button.next(held);
        button.setDown(false);
        button.button->setProperty("checked", true);
        QVERIFY2(goesSmoothly(button.next(200), end), qPrintable(QString::number(held)));
    }
}

// Pressed while it is on the way to another shape: to the pressed corner from where it is
void tst_IconButtonShapeSwap::pressedOnTheWay()
{
    FETCH_SHAPES();
    Q_UNUSED(end);
    for (const int time : { 40, 80, 120, 180 }) {
        Button swapped(size, from);
        swapped.setShape(to);
        swapped.next(time);
        swapped.setDown(true);
        QVERIFY2(goesSmoothly(swapped.next(200), pressed), qPrintable(QString::number(time)));
        // let go again before it is there, twice on one way
        swapped.setDown(false);
        swapped.next(60);
        swapped.setDown(true);
        QVERIFY2(goesSmoothly(swapped.next(200), pressed), qPrintable(QString::number(time)));
    }
}

int main(int argc, char *argv[])
{
    // the radii are numbers: no window on the desktop
    qputenv("QT_QPA_PLATFORM", "offscreen");
    return steppedSceneMain<tst_IconButtonShapeSwap>(argc, argv);
}

#include "tst_iconbuttonshapeswap.moc"
