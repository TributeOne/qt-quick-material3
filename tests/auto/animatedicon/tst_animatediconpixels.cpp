// SPDX-License-Identifier: BSD-3-Clause
#include "../checkbox/markpixels.h"

#include "animatedicon/animatedicondata_p.h"
#include "animatedicon/animatediconframe.h"
#include "animatedicon/animatedicons.h"
#include "icons/icondata.h"

#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QRawFont>

#include <cmath>

using namespace Material3;

// An AnimatedIcon as the graphics card draws it, without a window (checkbox/markpixels.h):
// sharp where it stands still, and between the ends the area that the original's numbers
// cover, which tst_animatediconframe.cpp compares.
class tst_AnimatedIconPixels : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void pause();
    void play();
    void covers_data();
    void covers();
    void translucent();
    void besideTheNamedIcons_data();
    void besideTheNamedIcons();
};

void tst_AnimatedIconPixels::initTestCase()
{
    SKIP_UNLESS_MARK_PIXELS();
}

static QByteArray iconAt(double progress, double size, const QByteArray &color = "#000000",
                         double at = 0.0)
{
    return "Item { width: 40; height: 40; AnimatedIcon { icon: AnimatedIcons.PlayPause\n"
           "x: " + QByteArray::number(at) + "; y: " + QByteArray::number(at)
            + "; progress: " + QByteArray::number(progress, 'g', 17)
            + "; size: " + QByteArray::number(size) + "; color: \"" + color + "\" } }";
}

// How much of a pixel is black, from 0 to 1
static double ink(const QImage &image, int x, int y)
{
    return (255 - image.pixelColor(x, y).red()) / 255.0;
}

// At 24 and the ratio 3 a unit of the data is one and a half pixels, and both bars, from 12
// to 20 and from 28 to 36 and from 10 to 38 downwards, end on whole pixels: no pixel is grey
void tst_AnimatedIconPixels::pause()
{
    MarkScene scene(iconAt(1, 24));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    for (int y = 0; y < 72; ++y) {
        for (int x = 0; x < 72; ++x) {
            const bool inside = y >= 15 && y < 57
                    && ((x >= 18 && x < 30) || (x >= 42 && x < 54));
            const double expected = inside ? 1.0 : 0.0;
            QVERIFY2(std::abs(ink(image, x, y) - expected) <= 0.02,
                     qPrintable(QStringLiteral("(%1, %2): %3")
                                        .arg(x)
                                        .arg(y)
                                        .arg(ink(image, x, y))));
        }
    }
}

// The triangle: its left edge at 16.046875 of 48, 24.0703 pixels, is one column wide, the tip
// lies at 37.984, and the two halves show no seam where they meet at the middle
void tst_AnimatedIconPixels::play()
{
    MarkScene scene(iconAt(0, 24));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    for (const int y : { 22, 30, 35, 36, 37, 42, 49 }) {
        QVERIFY2(ink(image, 23, y) <= 0.02, qPrintable(QString::number(ink(image, 23, y))));
        // Qt's renderer smooths over a pixel's width around an edge, a little more than the
        // pixel is covered
        QVERIFY2(std::abs(ink(image, 24, y) - 0.93) <= 0.08,
                 qPrintable(QString::number(ink(image, 24, y))));
        QVERIFY2(ink(image, 25, y) >= 0.98, qPrintable(QString::number(ink(image, 25, y))));
    }
    for (int x = 26; x < 50; ++x)
        QVERIFY2(ink(image, x, 35) >= 0.98 && ink(image, x, 36) >= 0.98,
                 qPrintable(QString::number(x)));
    QVERIFY(ink(image, 57, 35) <= 0.02 && ink(image, 57, 36) <= 0.02);
}

// The same paths filled by another renderer, QPainter's
static QImage painted(double progress, double size, double at)
{
    QImage image(int(40 * markPixelsRatio), int(40 * markPixelsRatio), QImage::Format_ARGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    const AnimatedIconData &icon = animatedIconData()[AnimatedIcons::PlayPause];
    painter.scale(markPixelsRatio, markPixelsRatio);
    painter.translate(at, at);
    painter.scale(size / 48, size / 48);
    for (const AnimatedIconPath &path : icon.paths) {
        QPainterPath outline;
        outline.setFillRule(Qt::WindingFill);
        const auto contours = AnimatedIconMotion::contours(path, progress);
        for (const auto &contour : contours) {
            outline.moveTo(contour.first().anchor0X, contour.first().anchor0Y);
            for (const CubicBezier &curve : contour) {
                outline.cubicTo(curve.control0X, curve.control0Y, curve.control1X,
                                curve.control1Y, curve.anchor1X, curve.anchor1Y);
            }
            outline.closeSubpath();
        }
        painter.fillPath(outline,
                         QColor::fromRgbF(0, 0, 0,
                                          float(AnimatedIconMotion::opacity(path, progress))));
    }
    return image;
}

void tst_AnimatedIconPixels::covers_data()
{
    QTest::addColumn<double>("progress");
    QTest::addColumn<double>("size");
    QTest::addColumn<double>("at");
    for (const double progress : { 0.0, 0.1, 0.25, 0.3, 0.5, 0.75, 0.9, 1.0 })
        QTest::addRow("%g, 24", progress) << progress << 24.0 << 0.0;
    QTest::newRow("0.5, 32 between pixels") << 0.5 << 32.0 << 3.21;
    QTest::newRow("0, 32 between pixels") << 0.0 << 32.0 << 3.21;
    QTest::newRow("1, 32 between pixels") << 1.0 << 32.0 << 3.21;
}

void tst_AnimatedIconPixels::covers()
{
    QFETCH(double, progress);
    QFETCH(double, size);
    QFETCH(double, at);
    MarkScene scene(iconAt(progress, size, "#000000", at));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    const QImage expected = painted(progress, size, at);
    QCOMPARE(image.size(), expected.size());
    double total = 0;
    double difference = 0;
    double squares = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const double off = ink(image, x, y) - ink(expected, x, y);
            total += ink(expected, x, y);
            difference += off;
            squares += off * off;
        }
    }
    const QString numbers = QStringLiteral("ink %1, off by %2, squares %3")
                                    .arg(total)
                                    .arg(difference)
                                    .arg(squares);
    QVERIFY2(std::abs(difference) <= total * 0.01, qPrintable(numbers));
    // Written as the curves they are, the straight edges on the way are cut hard along the
    // pixels, and this is 0.78 to 2.4 between the ends (AnimatedIconMotion::svgPath()); as the
    // lines they are it is below 0.45
    QVERIFY2(squares <= 0.6, qPrintable(numbers));
}

// Each path is drawn for itself, as the original draws them (animated_icons.dart:169-171):
// the third one lies over the middle of the triangle, where a translucent color shows twice
void tst_AnimatedIconPixels::translucent()
{
    MarkScene scene(iconAt(0, 24, "#80000000"));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    const double once = 0x80 / 255.0;
    QVERIFY(std::abs(ink(image, 30, 30) - once) <= 0.02);
    QVERIFY(std::abs(ink(image, 30, 35) - (once + (1 - once) * once)) <= 0.02);
    QVERIFY(std::abs(ink(image, 30, 42) - once) <= 0.02);
}

void tst_AnimatedIconPixels::besideTheNamedIcons_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<double>("progress");
    QTest::newRow("play") << QStringLiteral("play_arrow") << 0.0;
    QTest::newRow("pause") << QStringLiteral("pause") << 1.0;
}

// An app that shows the icons of the font elsewhere, or did so here before, sees the same
// signs: at the size 24 no edge lies more than a thirtieth of a pixel from the font's
void tst_AnimatedIconPixels::besideTheNamedIcons()
{
    QFETCH(QString, name);
    QFETCH(double, progress);
    QFont font(IconData::fontFamily(name));
    font.setPixelSize(24);
    const QRawFont raw = QRawFont::fromFont(font);
    const QList<quint32> glyphs = raw.glyphIndexesForString(IconData::glyph(name));
    QCOMPARE(glyphs.size(), 1);
    // the line is as high as the size, all of it above the base line (Icon.qml)
    const QRectF named = raw.pathForGlyph(glyphs.first()).boundingRect().translated(0, 24);

    QRectF animated;
    for (const AnimatedIconPath &path : animatedIconData()[AnimatedIcons::PlayPause].paths) {
        if (AnimatedIconMotion::opacity(path, progress) == 0.0)
            continue;
        const auto contours = AnimatedIconMotion::contours(path, progress);
        for (const CubicBezier &curve : contours.first()) {
            const QPointF at(curve.anchor0X / 2, curve.anchor0Y / 2);
            animated = animated.united({ at, QSizeF(1e-9, 1e-9) });
        }
    }
    const QString numbers = QStringLiteral("named %1 to %2, %3 to %4; animated %5 to %6, %7 to %8")
                                    .arg(named.left())
                                    .arg(named.right())
                                    .arg(named.top())
                                    .arg(named.bottom())
                                    .arg(animated.left())
                                    .arg(animated.right())
                                    .arg(animated.top())
                                    .arg(animated.bottom());
    qInfo().noquote() << numbers;
    for (const double off : { named.left() - animated.left(), named.right() - animated.right(),
                              named.top() - animated.top(), named.bottom() - animated.bottom() })
        QVERIFY2(std::abs(off) <= 1.0 / 30, qPrintable(numbers));

    // and as both are drawn
    MarkScene one("Item { width: 40; height: 40; Icon { color: \"#000000\"; name: \""
                  + name.toUtf8() + "\" } }");
    MarkScene other(iconAt(progress, 24));
    const QImage font3 = one.grab();
    const QImage path3 = other.grab();
    double fontInk = 0;
    double pathInk = 0;
    double most = 0;
    for (int y = 0; y < 72; ++y) {
        for (int x = 0; x < 72; ++x) {
            fontInk += ink(font3, x, y);
            pathInk += ink(path3, x, y);
            most = std::max(most, std::abs(ink(font3, x, y) - ink(path3, x, y)));
        }
    }
    qInfo("ink: named %.1f, animated %.1f; one pixel at most %.2f apart", fontInk, pathInk, most);
    QVERIFY(std::abs(fontInk - pathInk) <= 0.03 * pathInk);
}

int main(int argc, char *argv[])
{
    return markPixelsMain<tst_AnimatedIconPixels>(argc, argv);
}

#include "tst_animatediconpixels.moc"
