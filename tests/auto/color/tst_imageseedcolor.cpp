// SPDX-License-Identifier: BSD-3-Clause
// Derived from the reference program tools/color_reference/bin/image_seed_reference.dart of this
// project: the images are the ones it makes.
#include "color/colorquantizer.h"
#include "color/imageseedcolor.h"

#include <QtCore/QFile>
#include <QtCore/QThread>
#include <QtGui/QColor>
#include <QtGui/QColorSpace>
#include <QtGui/QImage>
#include <QtTest/QTest>

#include <memory>
#include <vector>

using namespace Material3;

// The seed color of an image, step by step against the reference data that the Dart program in
// tools/color_reference printed from the source's own color package: the numbers of its random
// generator, the colors its first quantizer starts the second one with, the colors with their
// populations and the seed. Everything is compared exactly.
class tst_ImageSeedColor : public QObject
{
    Q_OBJECT

private slots:
    void randomNumbers();
    void matchesTheReference_data();
    void matchesTheReference();
    void formatDoesNotMatter_data();
    void formatDoesNotMatter();
    void fallback();
    void noPixels();
    void narrowImage();
    void colorSpace();
    void anyThread();
};

static QList<QList<QByteArray>> readTable(const QString &path, const QByteArray &header)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)
        || file.readLine().trimmed() != header)
        return {};
    QList<QList<QByteArray>> rows;
    while (!file.atEnd())
        rows.append(file.readLine().trimmed().split(','));
    return rows;
}

// The generator of the program's noise
class Noise
{
public:
    int next()
    {
        m_state = (m_state * 1103515245 + 12345) & 0x7fffffff;
        return int((m_state >> 16) & 0xff);
    }

private:
    quint64 m_state = 42;
};

// A pixel of the program's images, AARRGGBB with premultiplied alpha
static QRgb pixelOf(const QByteArray &pattern, int x, int y, int width, int height, Noise &noise)
{
    const int u = x * 255 / qMax(1, width - 1);
    const int v = y * 255 / qMax(1, height - 1);
    if (pattern == "gradient")
        return qRgb(u, v, 255 - u);
    if (pattern == "narrowGradient")
        return qRgb(120 + u / 8, 60 + v / 8, 90 + (u + v) / 32);
    if (pattern == "oneColor")
        return qRgb(0xB3, 0x26, 0x1E);
    if (pattern == "oneGrey")
        return qRgb(0x80, 0x80, 0x80);
    if (pattern == "twoColors")
        return x * 3 < width ? qRgb(0x00, 0x6A, 0x6A) : qRgb(0xF2, 0xB8, 0xB5);
    if (pattern == "stripes") {
        static const QRgb colors[] = { 0xFFFF0000, 0xFF00FF00, 0xFF0000FF, 0xFFFFFF00,
                                       0xFF00FFFF, 0xFFFF00FF, 0xFF804000, 0xFF004080 };
        return colors[x * 8 / width];
    }
    if (pattern == "closeColors")
        return qRgb(100 + x * 10 / width, 40 + y * 10 / height, 160);
    if (pattern == "unevenColors") {
        const int i = (x * y) % 100;
        return qRgb(20 + i * 2, 200 - i, (i * 37) % 256);
    }
    if (pattern == "noise") {
        const int red = noise.next();
        const int green = noise.next();
        return qRgb(red, green, noise.next());
    }
    if (pattern == "darkNoise") {
        const int red = noise.next() / 8;
        const int green = noise.next() / 10;
        return qRgb(red, green, noise.next() / 6);
    }
    if (pattern == "greyRamp")
        return qRgb(u, u, u);
    if (pattern == "greyNoise") {
        const int grey = noise.next();
        return qRgb(grey, grey, grey);
    }
    if (pattern == "accent") {
        if (x * 12 < width && y * 6 < height)
            return qRgb(0xE0, 0x40 + noise.next() / 16, 0x20);
        const int grey = 40 + noise.next() / 2;
        return qRgb(grey, grey, grey);
    }
    if (pattern == "areas") {
        const int area = (x * 3 / width) + 3 * (y * 3 / height);
        const int n = noise.next() / 12;
        return qRgb(30 + area * 22 + n, 180 - area * 15 + n, 60 + (area * 71) % 160 + n);
    }
    if (pattern == "halfTransparent") {
        const int a = x % 2 == 0 ? 255 : 128;
        return qRgba(noise.next() * a / 255, 60 * a / 255, v * a / 255, a);
    }
    if (pattern == "translucent")
        return qRgba(u * 100 / 255, 20, v * 100 / 255, 100);
    if (pattern == "transparent")
        return 0;
    qFatal("no such pattern: %s", pattern.constData());
}

static QImage imageOf(const QByteArray &pattern, int width, int height)
{
    QImage image(width, height, QImage::Format_ARGB32_Premultiplied);
    Noise noise;
    for (int y = 0; y < height; ++y) {
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < width; ++x)
            line[x] = pixelOf(pattern, x, y, width, height, noise);
    }
    return image;
}

static QByteArray hex(QRgb color)
{
    return QByteArray::number(color, 16).rightJustified(8, '0').toUpper();
}

static QRgb swapped(QRgb color)
{
    return qRgba(qBlue(color), qGreen(color), qRed(color), qAlpha(color));
}

void tst_ImageSeedColor::randomNumbers()
{
    const auto rows = readTable(QFINDTESTDATA("data/dart_random.csv"), "max,numbers");
    QCOMPARE(rows.size(), 6);
    for (const QList<QByteArray> &row : rows) {
        DartRandom random(0x42688);
        const QList<QByteArray> numbers = row.at(1).split(' ');
        QCOMPARE(numbers.size(), 40);
        for (const QByteArray &number : numbers)
            QCOMPARE(random.nextInt(row.at(0).toLongLong()), number.toLongLong());
    }
}

void tst_ImageSeedColor::matchesTheReference_data()
{
    QTest::addColumn<QList<QByteArray>>("row");
    const auto rows = readTable(
            QFINDTESTDATA("data/image_seeds.csv"),
            "pattern,width,height,scaledWidth,scaledHeight,startingClusters,colors,seed");
    QCOMPARE(rows.size(), 36);
    for (const QList<QByteArray> &row : rows)
        QTest::newRow((row.at(0) + ' ' + row.at(1) + 'x' + row.at(2)).constData()) << row;
}

void tst_ImageSeedColor::matchesTheReference()
{
    QFETCH(const QList<QByteArray>, row);
    const QImage image = imageOf(row.at(0), row.at(1).toInt(), row.at(2).toInt());

    const QList<QRgb> pixels = imageSeedPixels(image);
    QCOMPARE(pixels.size(), row.at(3).toInt() * row.at(4).toInt());

    QByteArrayList startingClusters;
    for (const QRgb color : quantizeWu(pixels, 128))
        startingClusters.append(hex(color));
    QCOMPARE(startingClusters.join(' '), row.at(5));

    // the order counts too
    QByteArrayList colors;
    for (const ColorCount &entry : quantizeCelebi(pixels, 128))
        colors.append(hex(swapped(entry.color)) + ':' + QByteArray::number(entry.count));
    QCOMPARE(colors.join(' '), row.at(6));

    QCOMPARE(hex(imageSeedColor(image).rgba()), row.at(7));
}

void tst_ImageSeedColor::formatDoesNotMatter_data()
{
    QTest::addColumn<QImage::Format>("format");
    QTest::newRow("RGB32") << QImage::Format_RGB32;
    QTest::newRow("ARGB32") << QImage::Format_ARGB32;
    QTest::newRow("RGB888") << QImage::Format_RGB888;
    QTest::newRow("RGBA8888") << QImage::Format_RGBA8888;
    QTest::newRow("RGBA64") << QImage::Format_RGBA64;
}

void tst_ImageSeedColor::formatDoesNotMatter()
{
    QFETCH(const QImage::Format, format);
    const QImage image = imageOf("areas", 300, 200);
    QCOMPARE(imageSeedPixels(image.convertToFormat(format)), imageSeedPixels(image));
}

void tst_ImageSeedColor::fallback()
{
    const QImage grey = imageOf("greyRamp", 112, 112);
    QCOMPARE(imageSeedColor(grey), QColor(0x42, 0x85, 0xF4));
    QCOMPARE(imageSeedColor(grey, Qt::transparent), QColor(Qt::transparent));
    QVERIFY(!imageSeedColor(grey, QColor()).isValid());
    // and only there
    QCOMPARE(imageSeedColor(imageOf("oneColor", 9, 9), Qt::transparent), QColor(0xB3, 0x26, 0x1E));
}

void tst_ImageSeedColor::noPixels()
{
    QVERIFY(imageSeedPixels(QImage()).isEmpty());
    QCOMPARE(imageSeedColor(QImage(), Qt::green), QColor(Qt::green));
}

// The source fails for these, whose scaled image has no row
void tst_ImageSeedColor::narrowImage()
{
    QCOMPARE(imageSeedPixels(imageOf("oneColor", 1000, 2)).size(), 112);
    QCOMPARE(imageSeedPixels(imageOf("oneColor", 1, 2000)).size(), 112);
    QCOMPARE(imageSeedColor(imageOf("oneColor", 1000, 2)), QColor(0xB3, 0x26, 0x1E));
}

void tst_ImageSeedColor::colorSpace()
{
    const QImage image = imageOf("areas", 300, 200).convertToFormat(QImage::Format_RGB32);
    QImage tagged = image;
    tagged.setColorSpace(QColorSpace::SRgb);
    QCOMPARE(imageSeedPixels(tagged), imageSeedPixels(image));

    // the same colors written in another color space are the same colors
    QImage red(20, 20, QImage::Format_RGB32);
    red.fill(QColor(180, 60, 50));
    red.setColorSpace(QColorSpace::SRgb);
    const QImage wide = red.convertedToColorSpace(QColorSpace::DisplayP3);
    QVERIFY(wide.pixel(0, 0) != red.pixel(0, 0));
    const QColor seed = imageSeedColor(wide);
    QVERIFY2(qAbs(seed.red() - 180) <= 1 && qAbs(seed.green() - 60) <= 1
                     && qAbs(seed.blue() - 50) <= 1,
             qPrintable(seed.name()));
}

// Several threads at once, also for the first call in the process: the tables of the color
// library are made then
void tst_ImageSeedColor::anyThread()
{
    const QImage image = imageOf("areas", 640, 640);
    std::vector<QColor> seeds(8);
    std::vector<std::unique_ptr<QThread>> threads;
    for (QColor &seed : seeds) {
        threads.emplace_back(QThread::create([&seed, image] { seed = imageSeedColor(image); }));
        threads.back()->start();
    }
    for (const auto &thread : threads)
        QVERIFY(thread->wait());
    for (const QColor &seed : seeds)
        QCOMPARE(hex(seed.rgba()), "FF2AC048");
}

QTEST_GUILESS_MAIN(tst_ImageSeedColor)
#include "tst_imageseedcolor.moc"
