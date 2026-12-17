// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "ink/inkripple.h"
#include "shadow/physicalshadow.h"

#include <array>
#include <cmath>

using Material3::PhysicalShadow;

// ElevationShadow as it is drawn: the pixels of a shadow alone, without its surface, on a
// white window, against the model of physicalshadow.h worked out here for every pixel.
// The surface would be 100 by 60 at (40, 30), with the corner radii 4, 12, 20 and 28.
class tst_ElevationShadow : public QObject
{
    Q_OBJECT

private slots:
    void nothingWithoutElevation();
    void nothingWithoutColor();
    void matchesTheModel_data();
    void matchesTheModel();
    void lightFromAbove_data();
    void lightFromAbove();
    void staysWithinItsMargins_data();
    void staysWithinItsMargins();
    void cornersFollowTheRadius();
    void tonalColor();
};

static constexpr QPointF surfaceOrigin(40.0, 30.0);
static constexpr QSizeF surfaceSize(100.0, 60.0);
static constexpr std::array<double, 4> surfaceRadii { 4.0, 12.0, 20.0, 28.0 };

static QByteArray sceneWith(const QByteArray &properties)
{
    return "Item { width: 180; height: 140\n"
           "ElevationShadow { objectName: \"shadow\"; x: 40; y: 30; width: 100; height: 60\n"
           "topLeftRadius: 4; topRightRadius: 12; bottomLeftRadius: 20; bottomRightRadius: 28\n"
            + properties + " } }";
}

// The signed distance of a point, given from the top left corner of a rounded rectangle,
// to its outline
static double distanceToOutline(QPointF point, QSizeF size, const std::array<double, 4> &radii)
{
    const double halfWidth = size.width() / 2.0;
    const double halfHeight = size.height() / 2.0;
    const double x = point.x() - halfWidth;
    const double y = point.y() - halfHeight;
    const double radius = x < 0.0 ? (y < 0.0 ? radii[0] : radii[2])
                                  : (y < 0.0 ? radii[1] : radii[3]);
    const double qx = std::abs(x) - halfWidth + radius;
    const double qy = std::abs(y) - halfHeight + radius;
    return std::min(std::max(qx, qy), 0.0) + std::hypot(std::max(qx, 0.0), std::max(qy, 0.0))
            - radius;
}

struct Rgb
{
    double red;
    double green;
    double blue;
};

// What the model says is seen at a point of the scene: the ambient shadow, the spot shadow
// over it, both over white.
static Rgb modelAt(QPointF scenePoint, double elevation, QColor color, double pixelRatio)
{
    const PhysicalShadow::Geometry geometry = PhysicalShadow::geometry(elevation, pixelRatio);
    const QColor ambientColor = PhysicalShadow::ambientColor(color);
    const QColor spotColor = PhysicalShadow::spotColor(color);
    const QPointF point = scenePoint - surfaceOrigin;
    const double ambient = ambientColor.alphaF()
            * PhysicalShadow::coverage(distanceToOutline(point, surfaceSize, surfaceRadii),
                                       geometry.ambientInset, geometry.ambientOutset);
    const double spot = spotColor.alphaF()
            * PhysicalShadow::coverage(distanceToOutline(point - geometry.spotOffset,
                                                         surfaceSize, surfaceRadii),
                                       geometry.spotRadius, geometry.spotRadius);
    const auto channel = [&](double ambientChannel, double spotChannel) {
        const double underSpot = 255.0 * (1.0 - ambient) + ambientChannel * 255.0 * ambient;
        return underSpot * (1.0 - spot) + spotChannel * 255.0 * spot;
    };
    return { channel(ambientColor.redF(), spotColor.redF()),
             channel(ambientColor.greenF(), spotColor.greenF()),
             channel(ambientColor.blueF(), spotColor.blueF()) };
}

// The largest difference, in steps of 255, between the picture and the model over all
// pixels
static double largestDifference(const QImage &image, double elevation, QColor color)
{
    const double ratio = image.devicePixelRatio();
    double largest = 0.0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor pixel = image.pixelColor(x, y);
            const Rgb model = modelAt(QPointF((x + 0.5) / ratio, (y + 0.5) / ratio), elevation,
                                      color, ratio);
            largest = std::max({ largest, std::abs(pixel.red() - model.red),
                                 std::abs(pixel.green() - model.green),
                                 std::abs(pixel.blue() - model.blue) });
        }
    }
    return largest;
}

static bool isAllWhite(const QImage &image)
{
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y) != QColor(Qt::white))
                return false;
        }
    }
    return true;
}

static void addLevels()
{
    QTest::addColumn<double>("elevation");
    // Elevations.level1 to level5
    for (double elevation : { 1.0, 3.0, 6.0, 8.0, 12.0 })
        QTest::addRow("%g", elevation) << elevation;
}

void tst_ElevationShadow::nothingWithoutElevation()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the shadow is not drawn");
    SteppedScene scene(sceneWith("color: \"black\"; elevation: 0"));
    QVERIFY(scene.isValid());
    QVERIFY(isAllWhite(scene.grab()));
    // and nothing is in the scene to be drawn
    QQuickItem *effect = scene.find("shadow")->childItems().value(0);
    QVERIFY(effect);
    QVERIFY(!effect->isVisible());

    scene.find("shadow")->setProperty("elevation", 6.0);
    QVERIFY(effect->isVisible());
    QVERIFY(!isAllWhite(scene.grab()));
    scene.find("shadow")->setProperty("elevation", -2.0);
    QVERIFY(isAllWhite(scene.grab()));
}

void tst_ElevationShadow::nothingWithoutColor()
{
    // the default color is transparent
    SteppedScene scene(sceneWith("elevation: 6"));
    QVERIFY(scene.isValid());
    QVERIFY(isAllWhite(scene.grab()));
    QVERIFY(!scene.find("shadow")->childItems().value(0)->isVisible());
}

void tst_ElevationShadow::matchesTheModel_data()
{
    addLevels();
}

void tst_ElevationShadow::matchesTheModel()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the shadow is not drawn");
    QFETCH(double, elevation);
    SteppedScene scene(sceneWith("color: \"black\"; elevation: " + QByteArray::number(elevation)));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    // The shader computes with numbers of 32 bits and the picture has 8 bits for a
    // channel: every pixel is within 1.5 steps of the model.
    const double difference = largestDifference(image, elevation, Qt::black);
    qInfo("elevation %g: the largest difference to the model is %.2f of 255, at %g pixels "
          "for a unit",
          elevation, difference, image.devicePixelRatio());
    QVERIFY(difference <= 1.5);
    QVERIFY(!isAllWhite(image));
}

void tst_ElevationShadow::lightFromAbove_data()
{
    addLevels();
}

void tst_ElevationShadow::lightFromAbove()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the shadow is not drawn");
    QFETCH(double, elevation);
    SteppedScene scene(sceneWith("color: \"black\"; elevation: " + QByteArray::number(elevation)));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    const auto redAt = [&image](qreal x, qreal y) {
        return SteppedScene::colorAt(image, surfaceOrigin.x() + x, surfaceOrigin.y() + y).red();
    };

    // darker below the surface than above it, at the same distance from its edge
    const qreal distance = std::max(1.0, elevation / 3.0);
    QVERIFY(redAt(50.0, 60.0 + distance) < redAt(50.0, -distance));

    // Below the surface the shadow gets lighter step by step until it is gone, and above
    // it as well
    int last = redAt(50.0, 60.0);
    for (qreal y = 60.25; y < 60.0 + 3.0 * elevation; y += 0.25) {
        const int red = redAt(50.0, y);
        QVERIFY2(red >= last, qPrintable(QString::number(y)));
        last = red;
    }
    QCOMPARE(last, 255);
    last = redAt(50.0, 0.0);
    for (qreal y = -0.25; y > -elevation; y -= 0.25) {
        const int red = redAt(50.0, y);
        QVERIFY(red >= last);
        last = red;
    }
    QCOMPARE(last, 255);
}

void tst_ElevationShadow::staysWithinItsMargins_data()
{
    addLevels();
}

void tst_ElevationShadow::staysWithinItsMargins()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the shadow is not drawn");
    QFETCH(double, elevation);
    SteppedScene scene(sceneWith("color: \"black\"; elevation: " + QByteArray::number(elevation)));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    const qreal ratio = image.devicePixelRatio();

    // The documented reach: 4/3 of the elevation to the sides, half of it above, 7/3 of it
    // below
    const QRectF reach = QRectF(surfaceOrigin, surfaceSize)
                                 .adjusted(-elevation * 4.0 / 3.0, -elevation / 2.0,
                                           elevation * 4.0 / 3.0, elevation * 7.0 / 3.0);
    bool drawnInside = false;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QPointF point((x + 0.5) / ratio, (y + 0.5) / ratio);
            if (image.pixelColor(x, y) == QColor(Qt::white))
                continue;
            QVERIFY2(reach.contains(point),
                     qPrintable(QStringLiteral("%1, %2").arg(point.x()).arg(point.y())));
            drawnInside = true;
        }
    }
    QVERIFY(drawnInside);
    // and it does reach below the surface by more than the elevation
    QVERIFY(SteppedScene::colorAt(image, 90.0, 90.0 + elevation + 0.25).red() < 255);
}

void tst_ElevationShadow::cornersFollowTheRadius()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the shadow is not drawn");
    SteppedScene scene(sceneWith("color: \"black\"; elevation: 6"));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    const auto redAt = [&image](qreal x, qreal y) {
        return SteppedScene::colorAt(image, surfaceOrigin.x() + x, surfaceOrigin.y() + y).red();
    };
    // Two units below the bottom edge: near the bottom left corner (radius 20) the shadow
    // is lighter than under the middle of the edge, and at the same place of the bottom
    // right corner (radius 28) it is lighter still.
    const int middle = redAt(50.0, 62.0);
    const int left = redAt(3.0, 62.0);
    const int right = redAt(97.0, 62.0);
    QVERIFY(middle < left);
    QVERIFY(left < right);
    // The top corners: beside the square-ish one (radius 4) there is shadow where the
    // rounder one (radius 12) has none
    QVERIFY(redAt(-1.0, 4.0) < redAt(101.0, 4.0));
}

void tst_ElevationShadow::tonalColor()
{
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("needs a window that draws with the graphics card: offscreen, the shadow is not drawn");
    // A shadow color that is not black: the spot shadow has a tone of it, the ambient
    // shadow stays black (SkShadowUtils.cpp:487-540)
    SteppedScene scene(sceneWith("color: \"#6750a4\"; elevation: 8"));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    QVERIFY(largestDifference(image, 8.0, QColor(0x67, 0x50, 0xa4)) <= 1.5);
    const QColor below = SteppedScene::colorAt(image, 90.0, 100.0);
    QVERIFY(below.blue() > below.red());
    QVERIFY(below.red() > below.green());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ElevationShadow>(argc, argv);
}

#include "tst_elevationshadow.moc"
