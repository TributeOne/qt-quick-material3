// SPDX-License-Identifier: BSD-3-Clause
#include "steppedscene.h"

#include "ink/inkfeatures.h"
#include "ink/inkripple.h"

#include <cmath>

using Material3::InkFeatures;
using Material3::InkRipple;

// StateLayer as it is drawn: pixels of the window at moments of the test's own clock
// (steppedscene.h). The layer is 120 by 80 at (20, 20) of a white window.
class tst_StateLayer : public QObject
{
    Q_OBJECT

private slots:
    void nothingWhenIdle();
    void clipFollowsEachCorner();
    void fullRadiusIsAStadium();
    void overlayColorAndOpacity_data();
    void overlayColorAndOpacity();
    void highlightFadesWithTheClock();
    void rippleAtAMoment();
    void rippleAfterTheRelease();
    void rippleInItsOwnColor_data();
    void rippleInItsOwnColor();
    void rippleColorOfTheLayerByDefault();
    void sameMomentSamePixels();
    void nothingWhenDisabled();
    void restsWhenNothingMoves();
};

static constexpr qreal layerX = 20.0;
static constexpr qreal layerY = 20.0;
static constexpr QSizeF layerSize(120.0, 80.0);

static QByteArray sceneWith(const QByteArray &properties)
{
    return "Item { width: 160; height: 120\n"
           "StateLayer { objectName: \"layer\"; x: 20; y: 20; width: 120; height: 80\n"
            + properties + " } }";
}

// The color at a point of the layer, in the layer's own units
static QColor layerColorAt(const QImage &image, qreal x, qreal y)
{
    return SteppedScene::colorAt(image, layerX + x, layerY + y);
}

// A channel of what is seen where a layer of the given color and opacity lies on white
static double onWhite(int channel, double opacity)
{
    return 255.0 - (255.0 - channel) * opacity;
}

// the opacity of layers of the given alphas (of 255) drawn over each other
static double over(std::initializer_list<int> alphas)
{
    double rest = 1.0;
    for (int alpha : alphas)
        rest *= 1.0 - alpha / 255.0;
    return 1.0 - rest;
}

static bool isWhite(QColor color)
{
    return color == QColor(Qt::white);
}

void tst_StateLayer::nothingWhenIdle()
{
    SteppedScene scene(sceneWith("color: \"black\""));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x)
            QVERIFY(isWhite(image.pixelColor(x, y)));
    }
}

void tst_StateLayer::clipFollowsEachCorner()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
    // An opaque layer, so that inside is black and outside is white
    SteppedScene scene(sceneWith("color: \"black\"; hoverOpacity: 1; hovered: true\n"
                                 "topLeftRadius: 4; topRightRadius: 12\n"
                                 "bottomLeftRadius: 20; bottomRightRadius: 36"));
    QVERIFY(scene.isValid());
    scene.step(50);
    const QImage image = scene.grab();

    struct Corner
    {
        const char *name;
        qreal x; // the corner of the item
        qreal y;
        qreal radius;
    };
    const Corner corners[] = { { "top left", 0.0, 0.0, 4.0 },
                               { "top right", 120.0, 0.0, 12.0 },
                               { "bottom left", 0.0, 80.0, 20.0 },
                               { "bottom right", 120.0, 80.0, 36.0 } };
    for (const Corner &corner : corners) {
        // toward the inside of the item, along the diagonal of the corner
        const qreal directionX = corner.x == 0.0 ? 1.0 : -1.0;
        const qreal directionY = corner.y == 0.0 ? 1.0 : -1.0;
        const QPointF center(corner.x + directionX * corner.radius,
                             corner.y + directionY * corner.radius);
        // the points on the diagonal at a distance from the center of the corner's circle
        const auto diagonal = [&](qreal distance) {
            const qreal step = distance / std::sqrt(2.0);
            return QPointF(center.x() - directionX * step, center.y() - directionY * step);
        };
        const QPointF inside = diagonal(corner.radius - 1.5);
        const QPointF outside = diagonal(corner.radius + 1.5);
        QVERIFY2(layerColorAt(image, inside.x(), inside.y()) == QColor(Qt::black), corner.name);
        QVERIFY2(isWhite(layerColorAt(image, outside.x(), outside.y())), corner.name);
        // and the edge between them is neither: it is antialiased
        // (somewhere around the point of the outline on the diagonal; on the diagonal
        // itself the centers of the pixels may all lie clear of a slanted edge)
        const QPointF edge = diagonal(corner.radius);
        bool antialiased = false;
        for (qreal dy = -1.0; dy <= 1.0; dy += 0.25) {
            for (qreal dx = -1.0; dx <= 1.0; dx += 0.25) {
                const int red = layerColorAt(image, edge.x() + dx, edge.y() + dy).red();
                antialiased = antialiased || (red > 20 && red < 235);
            }
        }
        QVERIFY2(antialiased, corner.name);
    }
    // the straight edges, half a unit inside and outside
    QCOMPARE(layerColorAt(image, 60.0, 0.5), QColor(Qt::black));
    QVERIFY(isWhite(layerColorAt(image, 60.0, -1.0)));
    QCOMPARE(layerColorAt(image, 119.5, 30.0), QColor(Qt::black));
    QVERIFY(isWhite(layerColorAt(image, 120.5, 30.0)));
}

void tst_StateLayer::fullRadiusIsAStadium()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
    // Shapes.full is longer than the item: the corners become half of the shorter side, 40
    SteppedScene scene(sceneWith("color: \"black\"; hoverOpacity: 1; hovered: true\n"
                                 "radius: Shapes.full"));
    QVERIFY(scene.isValid());
    scene.step(50);
    const QImage image = scene.grab();
    const qreal step = 40.0 / std::sqrt(2.0);
    // on the diagonal of the top left corner, around the circle of radius 40 at (40, 40)
    QCOMPARE(layerColorAt(image, 40.0 - step + 1.5, 40.0 - step + 1.5), QColor(Qt::black));
    QVERIFY(isWhite(layerColorAt(image, 40.0 - step - 1.5, 40.0 - step - 1.5)));
    // the ends are round: the middle of the left side is drawn, above it is not
    QCOMPARE(layerColorAt(image, 1.0, 40.0), QColor(Qt::black));
    QVERIFY(isWhite(layerColorAt(image, 1.0, 20.0)));
}

void tst_StateLayer::overlayColorAndOpacity_data()
{
    QTest::addColumn<bool>("hovered");
    QTest::addColumn<bool>("focused");
    QTest::addColumn<bool>("pressed");
    QTest::addColumn<double>("opacity");

    // The alphas of the overlays of StateLayers: 0.08 is 20, 0.1 is 26 (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:347). States that hold together lie over
    // each other (ink_well.dart:889, 1436-1438), and a press adds its highlight and, in
    // the middle of the item, its ripple (ink_well.dart:1264-1270).
    QTest::newRow("hovered") << true << false << false << over({ 20 });
    QTest::newRow("focused") << false << true << false << over({ 26 });
    QTest::newRow("hovered and focused") << true << true << false << over({ 20, 26 });
    QTest::newRow("pressed") << false << false << true << over({ 26, 26 });
    QTest::newRow("pressed and hovered") << true << false << true << over({ 20, 26, 26 });
    QTest::newRow("all three") << true << true << true << over({ 20, 26, 26, 26 });
}

void tst_StateLayer::overlayColorAndOpacity()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
    QFETCH(bool, hovered);
    QFETCH(bool, focused);
    QFETCH(bool, pressed);
    QFETCH(double, opacity);

    SteppedScene scene(sceneWith("color: \"#204080\""));
    QVERIFY(scene.isValid());
    QQuickItem *layer = scene.find("layer");
    layer->setProperty("hovered", hovered);
    layer->setProperty("focused", focused);
    layer->setProperty("pressed", pressed);
    // long enough for every fade and for the ripple of a held press
    scene.step(1200);
    QVERIFY(!layer->findChild<InkFeatures *>()->isAnimating());

    const QImage image = scene.grab();
    for (const QPointF point : { QPointF(60.0, 40.0), QPointF(8.0, 8.0), QPointF(112.0, 70.0) }) {
        const QColor color = layerColorAt(image, point.x(), point.y());
        // the color #204080 at the opacity over white, within 1 of 255
        QVERIFY2(qAbs(color.red() - onWhite(0x20, opacity)) <= 1.0, qPrintable(color.name()));
        QVERIFY2(qAbs(color.green() - onWhite(0x40, opacity)) <= 1.0, qPrintable(color.name()));
        QVERIFY2(qAbs(color.blue() - onWhite(0x80, opacity)) <= 1.0, qPrintable(color.name()));
    }
    QVERIFY(isWhite(layerColorAt(image, -2.0, 40.0)));
}

void tst_StateLayer::highlightFadesWithTheClock()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
    SteppedScene scene(sceneWith("color: \"black\""));
    QVERIFY(scene.isValid());
    QQuickItem *layer = scene.find("layer");
    layer->setProperty("hovered", true);
    // 50 ms to the alpha 20 (ink_well.dart:1039): 25 ms is the alpha 10
    scene.step(25);
    QVERIFY(qAbs(layerColorAt(scene.grab(), 60.0, 40.0).red() - (255 - 10)) <= 1);
    scene.step(25);
    QVERIFY(qAbs(layerColorAt(scene.grab(), 60.0, 40.0).red() - (255 - 20)) <= 1);
    layer->setProperty("hovered", false);
    scene.step(40);
    // 40 of 50 ms back: (20 * 0.2).round() = 4
    QVERIFY(qAbs(layerColorAt(scene.grab(), 60.0, 40.0).red() - (255 - 4)) <= 1);
    scene.step(10);
    QVERIFY(isWhite(layerColorAt(scene.grab(), 60.0, 40.0)));
}

// Where the ink along a row of the layer gets darker than the given level: the first and
// the last place, in the layer's units, to the precision of a pixel of the screen.
static QPair<qreal, qreal> darkSpan(const QImage &image, qreal y, int level)
{
    const qreal ratio = image.devicePixelRatio();
    const int row = int((layerY + y) * ratio);
    int first = -1;
    int last = -1;
    for (int x = 0; x < image.width(); ++x) {
        if (image.pixelColor(x, row).red() < level) {
            if (first < 0)
                first = x;
            last = x;
        }
    }
    return { first / ratio - layerX, (last + 1) / ratio - layerX };
}

void tst_StateLayer::rippleAtAMoment()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
    // An opaque ripple on a highlight that is half way: inside the circle black, outside
    // grey. pressedOpacity 1 is the alpha 255.
    SteppedScene scene(sceneWith("color: \"black\"; pressedOpacity: 1; pressX: 30; pressY: 40"));
    QVERIFY(scene.isValid());
    QQuickItem *layer = scene.find("layer");
    layer->setProperty("pressed", true);
    scene.step(100);

    // 100 ms after the press, held: the circle of the source's formulas
    // (ink_ripple.dart:158, 240-244; tst_inkripple.cpp has the numbers)
    const InkRipple::Frame frame =
            InkRipple::frame(100.0, 0.0, InkRipple::Held, 255, InkRipple::targetRadius(layerSize),
                             QPointF(30.0, 40.0), layerSize);
    QCOMPARE(frame.alpha, 255);
    QVERIFY(frame.center.x() > 32.0 && frame.center.x() < 34.0); // it has begun to move
    QCOMPARE(frame.center.y(), 40.0);
    QVERIFY(frame.radius > 26.0 && frame.radius < 28.0);

    const QImage image = scene.grab();
    // the highlight after 100 of 200 ms: the alpha 128, the grey 127
    QVERIFY(qAbs(layerColorAt(image, 100.0, 40.0).red() - 127) <= 1);
    QCOMPARE(layerColorAt(image, frame.center.x(), frame.center.y()), QColor(Qt::black));

    // the edge of the circle, within a unit: on the row through its center ...
    QPair<qreal, qreal> span = darkSpan(image, 40.25, 64);
    QVERIFY2(qAbs(span.first - (frame.center.x() - frame.radius)) <= 1.0,
             qPrintable(QString::number(span.first)));
    QVERIFY2(qAbs(span.second - (frame.center.x() + frame.radius)) <= 1.0,
             qPrintable(QString::number(span.second)));
    // ... and on a row 20 above it, where the chord is shorter
    const qreal halfChord = std::sqrt(frame.radius * frame.radius - 20.0 * 20.0);
    span = darkSpan(image, 20.25, 64);
    QVERIFY(qAbs(span.first - (frame.center.x() - halfChord)) <= 1.0);
    QVERIFY(qAbs(span.second - (frame.center.x() + halfChord)) <= 1.0);
}

void tst_StateLayer::rippleAfterTheRelease()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
    SteppedScene scene(sceneWith("color: \"black\"; pressedOpacity: 1; pressX: 30; pressY: 40"));
    QVERIFY(scene.isValid());
    QQuickItem *layer = scene.find("layer");
    auto *ink = layer->findChild<InkFeatures *>();
    layer->setProperty("pressed", true);
    scene.step(100);
    layer->setProperty("pressed", false);
    scene.step(300);

    // 300 ms after the release the ripple covers the item and is half faded: the interval
    // of the fade out at (300 / 375 - 0.6) / 0.4 = 0.5, the alpha (255 - 127.5).round()
    // (ink_ripple.dart:163-168, 193-195). The highlight is gone after 200 ms.
    const InkRipple::Frame frame =
            InkRipple::frame(400.0, 300.0, InkRipple::Confirmed, 255,
                             InkRipple::targetRadius(layerSize), QPointF(30.0, 40.0), layerSize);
    QCOMPARE(frame.alpha, 127);
    QCOMPARE(ink->ripple0().w(), float(127 / 255.0));
    QCOMPARE(ink->highlightOpacity(), 0.0);
    const QImage image = scene.grab();
    QVERIFY(qAbs(layerColorAt(image, 60.0, 40.0).red() - 128) <= 1);
    QVERIFY(qAbs(layerColorAt(image, 2.0, 2.0).red() - 128) <= 1);

    // 375 ms after the release it is over
    scene.step(75);
    QVERIFY(isWhite(layerColorAt(scene.grab(), 60.0, 40.0)));
    QVERIFY(!ink->isDrawn());
    QVERIFY(!ink->isAnimating());
}

void tst_StateLayer::rippleInItsOwnColor_data()
{
    QTest::addColumn<QByteArray>("rippleColor");
    QTest::addColumn<int>("rippleAlpha");

    // pressedOpacity 0.4: the alpha (255 * 0.4).round() = 102 for the highlight, and for
    // the ripple the same share of its color's alpha
    QTest::newRow("opaque") << QByteArray("#c08040") << 102;
    // (255 * 0.4 * 0.5).round() = 51
    QTest::newRow("half transparent") << QByteArray("#80c08040") << 51;
}

void tst_StateLayer::rippleInItsOwnColor()
{
    // A ripple with a color of its own, as the source's splash color beside its highlight
    // color (ink_well.dart:1073-1078, 1132-1135): the ripple in rippleColor, and over it
    // the pressed highlight in color, which the source adds after the splash
    // (ink_well.dart:1266-1271).
    QFETCH(QByteArray, rippleColor);
    QFETCH(int, rippleAlpha);

    SteppedScene scene(sceneWith("color: \"#204080\"; rippleColor: \"" + rippleColor
                                 + "\"\npressedOpacity: 0.4; pressX: 30; pressY: 40"));
    QVERIFY(scene.isValid());
    if (!scene.drawsShaders())
        QSKIP("A ShaderEffect is not drawn by the software renderer.");
    QQuickItem *layer = scene.find("layer");
    layer->setProperty("pressed", true);
    // a held press after its second: the highlight stands, and the ripple covers the item
    // (target radius plus 5 around its middle, ink_ripple.dart:240-244)
    scene.step(1200);
    auto *ink = layer->findChild<InkFeatures *>();
    QVERIFY(!ink->isAnimating());
    QCOMPARE(ink->ripple0().w(), float(rippleAlpha / 255.0));

    const QImage image = scene.grab();
    const double highlight = 102 / 255.0;
    const double ripple = rippleAlpha / 255.0;
    // the ripple on white, and the highlight on that
    const auto expected = [&](int ink, int splash) {
        const double underHighlight = onWhite(splash, ripple);
        return underHighlight - (underHighlight - ink) * highlight;
    };
    for (const QPointF point : { QPointF(60.0, 40.0), QPointF(4.0, 4.0), QPointF(116.0, 76.0) }) {
        const QColor color = layerColorAt(image, point.x(), point.y());
        QVERIFY2(qAbs(color.red() - expected(0x20, 0xc0)) <= 1.0, qPrintable(color.name()));
        QVERIFY2(qAbs(color.green() - expected(0x40, 0x80)) <= 1.0, qPrintable(color.name()));
        QVERIFY2(qAbs(color.blue() - expected(0x80, 0x40)) <= 1.0, qPrintable(color.name()));
    }
    QVERIFY(isWhite(layerColorAt(image, -2.0, 40.0)));
}

void tst_StateLayer::rippleColorOfTheLayerByDefault()
{
    // Without an assignment the ripple has the layer's color: the same picture as with
    // rippleColor set to that color, pixel for pixel, and it follows a change of color.
    const auto capture = [](const QByteArray &properties, const QByteArray &laterColor) {
        SteppedScene scene(sceneWith("pressX: 100; pressY: 10; radius: 16; hovered: true\n"
                                     + properties));
        QQuickItem *layer = scene.find("layer");
        layer->setProperty("pressed", true);
        scene.step(140);
        if (!laterColor.isEmpty()) {
            layer->setProperty("color", QColor(QString::fromLatin1(laterColor)));
            if (properties.contains("rippleColor"))
                layer->setProperty("rippleColor", QColor(QString::fromLatin1(laterColor)));
        }
        layer->setProperty("pressed", false);
        scene.step(120);
        return std::make_pair(scene.grab(), scene.drawsShaders());
    };
    const auto [plain, drawn] = capture("color: \"#204080\"", {});
    if (!drawn)
        QSKIP("A ShaderEffect is not drawn by the software renderer.");
    QCOMPARE(capture("color: \"#204080\"; rippleColor: \"#204080\"", {}).first, plain);
    QVERIFY(!isWhite(layerColorAt(plain, 60.0, 40.0)));

    const QImage changed = capture("color: \"#204080\"", "#c08040").first;
    QCOMPARE(capture("color: \"#204080\"; rippleColor: \"#204080\"", "#c08040").first,
             changed);
    QVERIFY(changed != plain);
}

void tst_StateLayer::sameMomentSamePixels()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
    // The same moment reached in one step, in many steps and with real time passing in
    // between is the same picture, pixel for pixel.
    const auto capture = [](const QList<int> &steps, int wait) {
        SteppedScene scene(sceneWith("color: \"#204080\"; pressX: 100; pressY: 10; radius: 16"));
        QQuickItem *layer = scene.find("layer");
        layer->setProperty("hovered", true);
        layer->setProperty("pressed", true);
        for (int step : steps) {
            scene.step(step);
            if (wait > 0)
                QTest::qWait(wait);
        }
        layer->setProperty("pressed", false);
        scene.step(120);
        return scene.grab();
    };
    const QImage once = capture({ 140 }, 0);
    QCOMPARE(capture({ 140 }, 0), once);
    QCOMPARE(capture({ 16, 16, 16, 16, 16, 16, 16, 16, 12 }, 0), once);
    QCOMPARE(capture({ 70, 70 }, 30), once);
    // and it is not an empty picture
    QVERIFY(!isWhite(layerColorAt(once, 60.0, 40.0)));
}

void tst_StateLayer::nothingWhenDisabled()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
    SteppedScene scene(sceneWith("color: \"black\"; enabled: false\n"
                                 "hovered: true; focused: true"));
    QVERIFY(scene.isValid());
    QQuickItem *layer = scene.find("layer");
    layer->setProperty("pressed", true);
    scene.step(100);
    auto *ink = layer->findChild<InkFeatures *>();
    QVERIFY(!ink->isDrawn());
    QVERIFY(!ink->isAnimating());
    QImage image = scene.grab();
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x)
            QVERIFY(isWhite(image.pixelColor(x, y)));
    }

    // a layer that is disabled while it shows something is empty at once
    layer->setProperty("pressed", false);
    layer->setEnabled(true);
    scene.step(100);
    QVERIFY(!isWhite(layerColorAt(scene.grab(), 60.0, 40.0)));
    layer->setEnabled(false);
    scene.step(0);
    QVERIFY(isWhite(layerColorAt(scene.grab(), 60.0, 40.0)));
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

void tst_StateLayer::restsWhenNothingMoves()
{
    SteppedScene scene(sceneWith("color: \"black\""));
    QVERIFY(scene.isValid());
    QQuickItem *layer = scene.find("layer");
    // the item that draws: invisible, so not part of the scene's rendering, while idle
    QQuickItem *effect = layer->childItems().value(0);
    QVERIFY(effect);
    QVERIFY(!anyAnimationRuns(layer));
    QVERIFY(!effect->isVisible());

    layer->setProperty("hovered", true);
    scene.step(0);
    QVERIFY(anyAnimationRuns(layer));
    QVERIFY(effect->isVisible());
    scene.step(50);
    // the highlight stands: drawn, and no animation
    QVERIFY(!anyAnimationRuns(layer));
    QVERIFY(effect->isVisible());

    // a held press comes to rest after its second
    layer->setProperty("pressed", true);
    scene.step(999);
    QVERIFY(anyAnimationRuns(layer));
    scene.step(1);
    QVERIFY(!anyAnimationRuns(layer));

    layer->setProperty("pressed", false);
    layer->setProperty("hovered", false);
    scene.step(374);
    QVERIFY(anyAnimationRuns(layer));
    scene.step(1);
    QVERIFY(!anyAnimationRuns(layer));
    QVERIFY(!effect->isVisible());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_StateLayer>(argc, argv);
}

#include "tst_statelayer.moc"
