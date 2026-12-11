// SPDX-License-Identifier: BSD-3-Clause
#include "outline/outlinecoverage.h"

#include <QtTest/QTest>
#include <QtGui/QColor>
#include <QtGui/QImage>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QRectF>

#include <algorithm>
#include <cmath>

using Material3::OutlineGeometry;
using Material3::outlineCornerPieces;
using Material3::outlineCoverage;
using Material3::outlineGeometry;

// The coverage model of Outline (outlinecoverage.h) as numbers, without a window: the
// geometry from the properties, exact straight edges and gap ends, and the corners against
// the reference pictures of the original (tools/golden/reference), which Skia drew.
class tst_OutlineCoverage : public QObject
{
    Q_OBJECT

private slots:
    void geometryFromProperties();
    void tooLongRadiiAreScaled();
    void strokeIsLimitedToHalfTheShorterSide();
    void widthZeroDrawsNothing();
    void straightEdges_data();
    void straightEdges();
    void fractionalWidthGrowsSteadily();
    void cornerPieces();
    void cornersPerRadius();
    void leftAndRightCornersMirror();
    void gapEnds();
    void gapIsClampedToTheStraightTopEdge();
    void cornersAgainstTheReference_data();
    void cornersAgainstTheReference();
};

static OutlineGeometry geometry(QSizeF size, double ratio, double width, double radius,
                                double gapStart = 0.0, double gapExtent = 0.0)
{
    return outlineGeometry(size, ratio, width, radius, radius, radius, radius, gapStart,
                           gapExtent);
}

// the length of [a0, a1] inside [b0, b1]
static double overlap(double a0, double a1, double b0, double b1)
{
    return std::clamp(std::min(a1, b1) - std::max(a0, b0), 0.0, 1.0);
}

void tst_OutlineCoverage::geometryFromProperties()
{
    // the text field's focused border at a ratio of 3: radius 4, width 2, the label's gap
    const OutlineGeometry g = geometry(QSizeF(280.0, 56.0), 3.0, 2.0, 4.0, 12.0, 38.861);
    QCOMPARE(g.width, 840.0);
    QCOMPARE(g.height, 168.0);
    for (double radius : g.radii)
        QCOMPARE(radius, 12.0);
    QCOMPARE(g.stroke, 6.0);
    QCOMPARE(g.gapStart, 36.0);
    QVERIFY(qAbs(g.gapEnd - 152.583) < 1e-9);

    // corner radii of their own
    const OutlineGeometry own =
            outlineGeometry(QSizeF(100.0, 40.0), 2.0, 1.0, 0.0, 4.0, 8.0, 16.0, 0.0, 0.0);
    QCOMPARE(own.radii, (std::array<double, 4> { 0.0, 8.0, 16.0, 32.0 }));
    // no gap without an extent
    QVERIFY(own.gapEnd <= own.gapStart);
    // a ratio that is not known yet counts as 1
    QCOMPARE(geometry(QSizeF(10.0, 10.0), 0.0, 1.0, 0.0).width, 10.0);
}

void tst_OutlineCoverage::tooLongRadiiAreScaled()
{
    // Shapes.full on a button: a stadium, half of the height
    const OutlineGeometry g = geometry(QSizeF(82.618, 40.0), 3.0, 1.0, 1e6);
    for (double radius : g.radii)
        QVERIFY(qAbs(radius - 60.0) < 1e-9);
}

void tst_OutlineCoverage::strokeIsLimitedToHalfTheShorterSide()
{
    const OutlineGeometry g = geometry(QSizeF(100.0, 40.0), 1.0, 30.0, 0.0);
    QCOMPARE(g.stroke, 20.0);
    // all of the box is stroke: the middle row too
    QCOMPARE(outlineCoverage(g, 50.0, 19.0), 1.0);
    QCOMPARE(outlineCoverage(g, 50.0, 20.0), 1.0);
}

void tst_OutlineCoverage::widthZeroDrawsNothing()
{
    const OutlineGeometry g = geometry(QSizeF(100.0, 40.0), 3.0, 0.0, 4.0, 12.0, 20.0);
    QCOMPARE(g.stroke, 0.0);
    for (int y = -1; y <= 120; y += 7) {
        for (int x = -1; x <= 300; x += 3)
            QCOMPARE(outlineCoverage(g, x, y), 0.0);
    }
    // a negative width is none either
    QCOMPARE(geometry(QSizeF(100.0, 40.0), 3.0, -1.0, 4.0).stroke, 0.0);
}

void tst_OutlineCoverage::straightEdges_data()
{
    QTest::addColumn<double>("width");
    QTest::addColumn<double>("ratio");
    // where the device pixels' left and top edges lie in the item's frame: an item at a
    // fractional place
    QTest::addColumn<double>("offset");

    QTest::newRow("width 1, ratio 3") << 1.0 << 3.0 << 0.0;
    QTest::newRow("width 2, ratio 3") << 2.0 << 3.0 << 0.0;
    QTest::newRow("width 1.5, ratio 3") << 1.5 << 3.0 << 0.0;
    QTest::newRow("width 1.37, ratio 3, fractional place") << 1.37 << 3.0 << -0.927;
    QTest::newRow("width 1, ratio 3, the outlined button's place") << 1.0 << 3.0 << -0.073;
    QTest::newRow("width 1, ratio 2, fractional place") << 1.0 << 2.0 << -0.5;
    QTest::newRow("width 2, ratio 1") << 2.0 << 1.0 << -0.25;
}

void tst_OutlineCoverage::straightEdges()
{
    // On a straight edge a pixel is covered by the share of it inside the stroke, exactly,
    // on all four sides.
    QFETCH(double, width);
    QFETCH(double, ratio);
    QFETCH(double, offset);
    const OutlineGeometry g = geometry(QSizeF(100.0, 40.0), ratio, width, 4.0);
    const double stroke = width * ratio;
    const double midX = std::floor(g.width / 2.0) + offset;
    const double midY = std::floor(g.height / 2.0) + offset;
    for (int k = -2; k < int(stroke) + 3; ++k) {
        const double at = k + offset;
        const double expected = overlap(at, at + 1.0, 0.0, stroke);
        const QByteArray where = QByteArray::number(at);
        // left and top
        QVERIFY2(qAbs(outlineCoverage(g, at, midY) - expected) < 1e-9, where);
        QVERIFY2(qAbs(outlineCoverage(g, midX, at) - expected) < 1e-9, where);
        // right and bottom, seen from the far edge
        const double fromRight = g.width - 1.0 - at;
        const double fromBottom = g.height - 1.0 - at;
        QVERIFY2(qAbs(outlineCoverage(g, fromRight, midY) - expected) < 1e-9, where);
        QVERIFY2(qAbs(outlineCoverage(g, midX, fromBottom) - expected) < 1e-9, where);
    }
    // nothing inside the stroke and nothing outside of the box
    QCOMPARE(outlineCoverage(g, midX, midY), 0.0);
    QCOMPARE(outlineCoverage(g, -1.0 + offset - 1.0, midY), 0.0);
}

void tst_OutlineCoverage::fractionalWidthGrowsSteadily()
{
    // The text field animates the width from 1 to 2: on a straight edge every pixel's
    // coverage grows with the width and never jumps by more than the step of the width.
    double previousSum = 0.0;
    for (int i = 0; i <= 100; ++i) {
        const double width = 1.0 + i / 100.0;
        const OutlineGeometry g = geometry(QSizeF(280.0, 56.0), 3.0, width, 4.0);
        double sum = 0.0;
        for (int x = 0; x < 8; ++x)
            sum += outlineCoverage(g, x, 84.0);
        QVERIFY(qAbs(sum - width * 3.0) < 1e-9);
        if (i > 0)
            QVERIFY(sum > previousSum && sum - previousSum <= 0.03 + 1e-9);
        previousSum = sum;
    }
}

void tst_OutlineCoverage::cornerPieces()
{
    // Skia's stroker splits a quarter circle into 1, 2 or 4 quadratic pieces by its radius
    // in device pixels (SkStroke.cpp:1056-1118, tolerance a quarter pixel)
    QCOMPARE(outlineCornerPieces(0.5), 1);
    QCOMPARE(outlineCornerPieces(4.12), 1);
    QCOMPARE(outlineCornerPieces(4.13), 2);
    // the text field's corners at a ratio of 3 (inner and outer edge of width 1 and 2)
    QCOMPARE(outlineCornerPieces(6.0), 2);
    QCOMPARE(outlineCornerPieces(12.0), 2);
    // the buttons' at a ratio of 3
    QCOMPARE(outlineCornerPieces(60.0), 2);
    QCOMPARE(outlineCornerPieces(76.6), 2);
    QCOMPARE(outlineCornerPieces(76.8), 4);
    QCOMPARE(outlineCornerPieces(1122.0), 4);
    QCOMPARE(outlineCornerPieces(1123.0), 0);
}

void tst_OutlineCoverage::cornersPerRadius()
{
    // each corner has its own radius; a corner without one is sharp
    const OutlineGeometry g =
            outlineGeometry(QSizeF(100.0, 40.0), 1.0, 1.0, 0.0, 4.0, 8.0, 16.0, 0.0, 0.0);
    QCOMPARE(outlineCoverage(g, 0.0, 0.0), 1.0);
    // a round corner leaves its corner pixel empty, the more the larger the radius
    QCOMPARE(outlineCoverage(g, 99.0, 0.0), 0.0);
    QCOMPARE(outlineCoverage(g, 0.0, 39.0), 0.0);
    QCOMPARE(outlineCoverage(g, 1.0, 38.0), 0.0);
    QCOMPARE(outlineCoverage(g, 99.0, 39.0), 0.0);
    QCOMPARE(outlineCoverage(g, 97.0, 37.0), 0.0);
    // the stroke follows each arc: the pixel on its middle at 45 degrees is mostly covered,
    // the pixel half a stroke further out is not
    for (const auto &[x, y, radius] : { std::tuple { 100.0, 0.0, 4.0 },
                                        std::tuple { 0.0, 40.0, 8.0 },
                                        std::tuple { 100.0, 40.0, 16.0 } }) {
        const double sx = x == 0.0 ? 1.0 : -1.0;
        const double sy = y == 0.0 ? 1.0 : -1.0;
        // the corner's center, and the stroke's middle line at 45 degrees from it
        const double cx = x + sx * radius;
        const double cy = y + sy * radius;
        const double along = (radius - 0.5) * std::sqrt(0.5);
        const double mx = cx - sx * along;
        const double my = cy - sy * along;
        const QByteArray what = QByteArray::number(radius);
        QVERIFY2(outlineCoverage(g, std::floor(mx), std::floor(my)) > 0.3, what);
        const double ox = cx - sx * (radius + 1.0) * std::sqrt(0.5);
        const double oy = cy - sy * (radius + 1.0) * std::sqrt(0.5);
        QVERIFY2(outlineCoverage(g, std::floor(ox), std::floor(oy)) < 0.2, what);
    }
}

void tst_OutlineCoverage::leftAndRightCornersMirror()
{
    // Skia snaps in y only, so a corner on the left is nearly the mirror of the one on the
    // right; it takes coordinates in 1/256 pixel, cut down, which the mirror does not keep.
    // Top and bottom corners differ by the snapping.
    for (const double width : { 1.0, 2.0, 1.37 }) {
        const OutlineGeometry g = geometry(QSizeF(82.0, 40.0), 3.0, width, 1e6);
        double worst = 0.0;
        for (int y = 0; y < int(g.height); ++y) {
            for (int x = 0; x < 64; ++x) {
                worst = std::max(worst, qAbs(outlineCoverage(g, x, y)
                                             - outlineCoverage(g, g.width - 1.0 - x, y)));
            }
        }
        QVERIFY2(worst < 0.02, qPrintable(QString::number(worst)));
    }
}

void tst_OutlineCoverage::gapEnds()
{
    // the text field's label gap, 12 to 50.861, at a ratio of 3: 36 to 152.583
    const OutlineGeometry g = geometry(QSizeF(280.0, 56.0), 3.0, 1.0, 4.0, 12.0, 38.861);
    for (int y = 0; y < 3; ++y) {
        QCOMPARE(outlineCoverage(g, 35.0, y), 1.0);
        QCOMPARE(outlineCoverage(g, 36.0, y), 0.0);
        QCOMPARE(outlineCoverage(g, 100.0, y), 0.0);
        QCOMPARE(outlineCoverage(g, 151.0, y), 0.0);
        // butt end at a fractional place: the share of the pixel right of it
        QVERIFY(qAbs(outlineCoverage(g, 152.0, y) - 0.417) < 1e-9);
        QCOMPARE(outlineCoverage(g, 153.0, y), 1.0);
    }
    // the bottom edge has no gap
    QCOMPARE(outlineCoverage(g, 100.0, g.height - 1.0), 1.0);
    // with a fractional width the gap cuts every row of the top edge alike
    const OutlineGeometry thick = geometry(QSizeF(280.0, 56.0), 3.0, 1.5, 4.0, 12.0, 38.861);
    QVERIFY(qAbs(outlineCoverage(thick, 152.0, 4.0) - 0.5 * 0.417) < 1e-9);
}

void tst_OutlineCoverage::gapIsClampedToTheStraightTopEdge()
{
    // a gap that would reach into a corner stops where the corner begins
    const OutlineGeometry left = geometry(QSizeF(100.0, 40.0), 3.0, 1.0, 4.0, 1.0, 20.0);
    QCOMPARE(left.gapStart, 12.0);
    QCOMPARE(left.gapEnd, 63.0);
    // the corner pixels keep their stroke
    const OutlineGeometry plain = geometry(QSizeF(100.0, 40.0), 3.0, 1.0, 4.0);
    for (int x = 0; x < 12; ++x)
        QCOMPARE(outlineCoverage(left, x, 0.0), outlineCoverage(plain, x, 0.0));
    const OutlineGeometry right = geometry(QSizeF(100.0, 40.0), 3.0, 1.0, 4.0, 90.0, 50.0);
    QCOMPARE(right.gapStart, 270.0);
    QCOMPARE(right.gapEnd, 288.0);
    // a gap entirely in a corner is none
    const OutlineGeometry inCorner = geometry(QSizeF(100.0, 40.0), 3.0, 1.0, 4.0, 0.0, 3.0);
    QVERIFY(inCorner.gapEnd <= inCorner.gapStart);
}

void tst_OutlineCoverage::cornersAgainstTheReference_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<double>("radius");
    QTest::addColumn<double>("width");
    QTest::addColumn<double>("gapStart");
    QTest::addColumn<double>("gapExtent");
    // the most corner pixels the model may get wrong, by more than 2 and by more than 8 of
    // 255 in a channel; what it gets now
    QTest::addColumn<int>("over2");
    QTest::addColumn<int>("over8");

    // the outlined icon button: a circle of radius 20 at (28, 20)
    QTest::newRow("icon_button outlined") << "icon_button/outlined.enabled.macos.light" << 1e6
                                          << 1.0 << 0.0 << 0.0 << 292 << 37;
    // the outlined button: a stadium at x = 38.691, a fractional device pixel
    QTest::newRow("outlined_button ios") << "outlined_button/label.enabled.ios.light" << 1e6
                                         << 1.0 << 0.0 << 0.0 << 292 << 39;
    QTest::newRow("outlined_button macos dark")
            << "outlined_button/label.enabled.macos.dark" << 1e6 << 1.0 << 0.0 << 0.0 << 216
            << 51;
    // the outlined text field: radius 4, width 1, and width 2 with the label's gap
    // (12 to 50.861: the label at 36 with gapPadding 4, input_border.dart:563)
    QTest::newRow("text_field enabled") << "text_field/outlined.enabled.macos.light" << 4.0
                                        << 1.0 << 0.0 << 0.0 << 49 << 11;
    QTest::newRow("text_field focused") << "text_field/outlined.focused.ios.light" << 4.0
                                        << 2.0 << 12.0 << 38.861 << 43 << 9;
    QTest::newRow("text_field focused dark") << "text_field/outlined.focused.macos.dark"
                                             << 4.0 << 2.0 << 12.0 << 38.861 << 59 << 16;
}

void tst_OutlineCoverage::cornersAgainstTheReference()
{
    // The reference picture against the model: every pixel of the outline's band is the
    // background, the stroke's color and the color inside, mixed by the model's coverage.
    // The stroke's color is that of a solid pixel in the middle of the left edge; the color
    // inside is taken a little further inside along the edge's normal, so that a state
    // layer under the label does not count. Straight edges and the ends of the gap must be
    // exact (at most 2 off); in the corners the model may miss as many pixels as it misses
    // now, which is about a third of what the exact ring of two rounded rectangles misses.
    QFETCH(QString, name);
    QFETCH(double, radius);
    QFETCH(double, width);
    QFETCH(double, gapStart);
    QFETCH(double, gapExtent);
    QFETCH(int, over2);
    QFETCH(int, over8);

    const QString base = QFINDTESTDATA("../../../tools/golden/reference/" + name + ".png");
    QVERIFY2(!base.isEmpty(), qPrintable(name));
    const QImage image = QImage(base).convertToFormat(QImage::Format_ARGB32);
    QFile file(QString(base).replace(".png", ".json"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonObject meta = QJsonDocument::fromJson(file.readAll()).object();
    const double ratio = meta["dpr"].toDouble();
    const QJsonObject parts = meta["parts"].toObject();
    const QJsonArray rect = parts["container"].toObject()["rect"].toArray();
    const QRectF box(rect[0].toDouble() * ratio, rect[1].toDouble() * ratio,
                     rect[2].toDouble() * ratio, rect[3].toDouble() * ratio);
    // the floating label's glyphs lie in the gap: left out
    QRectF label;
    if (parts.contains("label")) {
        const QJsonArray r = parts["label"].toObject()["rect"].toArray();
        label = QRectF(r[0].toDouble() * ratio, r[1].toDouble() * ratio,
                       r[2].toDouble() * ratio, r[3].toDouble() * ratio);
    }
    const OutlineGeometry g = geometry(box.size() / ratio, ratio, width, radius, gapStart,
                                       gapExtent);
    const double r = g.radii[0];
    OutlineGeometry filled = g;
    filled.stroke = std::min(g.width, g.height) / 2.0;
    filled.gapEnd = filled.gapStart;

    const QColor background = image.pixelColor(1, 1);
    const QColor stroke = image.pixelColor(int(box.left() + g.stroke / 2.0),
                                           int(box.top() + g.height / 2.0));
    int cornerOver2 = 0;
    int cornerOver8 = 0;
    int straightOver2 = 0;
    for (int py = int(box.top()) - 1; py <= int(box.bottom()) + 1; ++py) {
        for (int px = int(box.left()) - 1; px <= int(box.right()) + 1; ++px) {
            const double x = px - box.left();
            const double y = py - box.top();
            const QPointF middle(x + 0.5, y + 0.5);
            // the nearest point of the center lines of the corners' circles: the band of
            // the outline lies within the stroke plus 2 of it
            const QPointF center(std::clamp(middle.x(), r, g.width - r),
                                 std::clamp(middle.y(), r, g.height - r));
            const QPointF away = middle - center;
            const double fromCenter = std::hypot(away.x(), away.y());
            const bool atCorner = middle.x() < r || middle.x() > g.width - r;
            const bool inCorner = atCorner && (middle.y() < r || middle.y() > g.height - r);
            const double depth = inCorner || r <= 0.0 ? r - fromCenter
                                                      : std::min({ middle.x(), middle.y(),
                                                                   g.width - middle.x(),
                                                                   g.height - middle.y() });
            if (depth > g.stroke + 2.0 || depth < -2.0)
                continue;
            if (!label.isNull() && label.intersects(QRectF(px, py, 1.0, 1.0)))
                continue;
            // the color under the stroke, further inside
            QPointF inward = -away / std::max(fromCenter, 1e-9);
            if (!inCorner) {
                const double toLeft = middle.x();
                const double toRight = g.width - middle.x();
                const double toTop = middle.y();
                const double toBottom = g.height - middle.y();
                const double least = std::min({ toLeft, toRight, toTop, toBottom });
                inward = least == toLeft ? QPointF(1, 0)
                        : least == toRight ? QPointF(-1, 0)
                        : least == toTop ? QPointF(0, 1)
                                         : QPointF(0, -1);
            }
            const QPointF under = QPointF(px + 0.5, py + 0.5)
                    + inward * (g.stroke + 3.0 - std::max(depth, 0.0));
            const QColor inside = image.pixelColor(int(under.x()), int(under.y()));

            const double outer = outlineCoverage(filled, x, y);
            const double c = outlineCoverage(g, x, y);
            const auto mix = [&](int b, int s, int i) {
                return int(std::lround(b * (1.0 - outer) + s * c + i * (outer - c)));
            };
            const QColor seen = image.pixelColor(px, py);
            const int off = std::max(
                    { qAbs(mix(background.red(), stroke.red(), inside.red()) - seen.red()),
                      qAbs(mix(background.green(), stroke.green(), inside.green())
                           - seen.green()),
                      qAbs(mix(background.blue(), stroke.blue(), inside.blue())
                           - seen.blue()) });
            if (inCorner) {
                cornerOver2 += off > 2;
                cornerOver8 += off > 8;
            } else if (off > 2) {
                ++straightOver2;
                qWarning("straight edge pixel (%d, %d) off by %d", px, py, off);
            }
        }
    }
    qInfo("%s: corner pixels off by more than 2: %d, by more than 8: %d", qPrintable(name),
          cornerOver2, cornerOver8);
    QCOMPARE(straightOver2, 0);
    QVERIFY(cornerOver2 <= over2);
    QVERIFY(cornerOver8 <= over8);
}

QTEST_MAIN(tst_OutlineCoverage)
#include "tst_outlinecoverage.moc"
