// SPDX-License-Identifier: BSD-3-Clause
#include "../checkbox/markpixels.h"

#include <QtCore/QFile>
#include <QtCore/QTemporaryDir>
#include <QtCore/QUrl>

#include <cmath>

// The images of a CircleAvatar as the graphics card draws them, without a window
// (checkbox/markpixels.h): they cover the avatar's box from its middle, are cut to a circle
// with a smooth edge, and one becomes another by the sum of both.
class tst_CircleAvatarPixels : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void coversTheBox_data();
    void coversTheBox();
    void orientation();
    void smoothEdge();
    void halfway();
};

// 48 x 32: teal, amber and the same darker, with 8 of purple at the left and the right end,
// which a square does not show
static const char wide[] =
        "data:image/png;base64,"
        "iVBORw0KGgoAAAANSUhEUgAAADAAAAAgCAIAAADbtmxLAAAAR0lEQVR42u3OMREAIAwEwUiLDpRQ"
        "IgphSMAAKdJR7MxV3/zGivWsmMvOjlb1LxAQEBAQEBDQJ6DMVnNEKyAgICAgICCgT0AXHRL2TOG/"
        "SmQAAAAASUVORK5CYII=";
// A JPEG of 32 x 16, red at the left and blue at the right, whose one entry of metadata says
// that its left side is the top (EXIF orientation 6)
static const char turned[] =
        "data:image/jpeg;base64,"
        "/9j/4QAiRXhpZgAATU0AKgAAAAgAAQESAAMAAAABAAYAAAAAAAD/2wBDAAQEBAQEBAYEBAYJBgYG"
        "CQwJCQkJDA8MDAwMDA8SDw8PDw8PEhISEhISEhIVFRUVFRUZGRkZGRwcHBwcHBwcHBz/2wBDAQQF"
        "BQcHBwwHBwwdFBAUHR0dHR0dHR0dHR0dHR0dHR0dHR0dHR0dHR0dHR0dHR0dHR0dHR0dHR0dHR0d"
        "HR0dHR3/wAARCAAQACADASIAAhEBAxEB/8QAFQABAQAAAAAAAAAAAAAAAAAAAAf/xAAUEAEAAAAA"
        "AAAAAAAAAAAAAAAA/8QAFgEBAQEAAAAAAAAAAAAAAAAACQcI/8QAFBEBAAAAAAAAAAAAAAAAAAAA"
        "AP/aAAwDAQACEQMRAD8Ai4CUt/JCAVQa7//Z";
static const char red[] =
        "data:image/png;base64,"
        "iVBORw0KGgoAAAANSUhEUgAAAAQAAAAECAIAAAAmkwkpAAAAEElEQVR42mP4z8AARwzEcQCukw/x"
        "OF6MEQAAAABJRU5ErkJggg==";
static const char blue[] =
        "data:image/png;base64,"
        "iVBORw0KGgoAAAANSUhEUgAAAAQAAAAECAIAAAAmkwkpAAAAEElEQVR42mNgYPiPhIjiAACOsw/x"
        "W6KAvAAAAABJRU5ErkJggg==";

void tst_CircleAvatarPixels::initTestCase()
{
    SKIP_UNLESS_MARK_PIXELS();
}

static bool loaded(const QQuickItem *avatar, const char *name, int count)
{
    const auto *images = avatar->property(name).value<QQuickItem *>();
    if (!images)
        return false;
    int found = 0;
    const QList<QQuickItem *> children = images->childItems();
    for (const QQuickItem *child : children)
        found += child->property("loaded").toBool() ? 1 : 0;
    return found == count;
}

static QColor at(const QImage &image, double x, double y)
{
    return image.pixelColor(int(x * markPixelsRatio), int(y * markPixelsRatio));
}

static bool near(const QColor &a, const QColor &b, int tolerance = 2)
{
    return std::abs(a.red() - b.red()) <= tolerance && std::abs(a.green() - b.green()) <= tolerance
            && std::abs(a.blue() - b.blue()) <= tolerance;
}

#define COMPARE_COLOR(found, expected)                                                        \
    do {                                                                                      \
        const QColor color = found;                                                           \
        QVERIFY2(near(color, expected), qPrintable(color.name()));                            \
    } while (false)

void tst_CircleAvatarPixels::coversTheBox_data()
{
    QTest::addColumn<QByteArray>("property");
    QTest::addColumn<double>("width");
    QTest::addColumn<double>("height");
    QTest::addColumn<bool>("dense");

    QTest::newRow("background") << QByteArray("backgroundImage") << 40.0 << 40.0 << false;
    QTest::newRow("foreground") << QByteArray("foregroundImage") << 40.0 << 40.0 << false;
    // the picture still covers the whole box, and the circle is in its middle
    QTest::newRow("a wide box") << QByteArray("backgroundImage") << 60.0 << 40.0 << false;
    QTest::newRow("smaller") << QByteArray("backgroundImage") << 12.0 << 12.0 << false;
    // an image for the ratio 2, half as large as its pixels
    QTest::newRow("@2x") << QByteArray("backgroundImage") << 40.0 << 40.0 << true;
}

void tst_CircleAvatarPixels::coversTheBox()
{
    QFETCH(QByteArray, property);
    QFETCH(double, width);
    QFETCH(double, height);
    QFETCH(bool, dense);

    QTemporaryDir directory;
    QByteArray source = wide;
    if (dense) {
        QFile file(directory.filePath(QStringLiteral("picture@2x.png")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QByteArray::fromBase64(source.mid(source.indexOf(',') + 1)));
        file.close();
        source = QUrl::fromLocalFile(directory.filePath(QStringLiteral("picture.png"))).toEncoded();
    }

    MarkScene scene("Item { width: 80; height: 60\nCircleAvatar { objectName: \"avatar\"\n"
                    "x: 10; y: 10; width: " + QByteArray::number(width) + "; height: "
                    + QByteArray::number(height) + "\n" + property + ": \"" + source + "\" } }");
    QVERIFY(scene.isValid());
    const QQuickItem *avatar = scene.find(QStringLiteral("avatar"));
    QTRY_VERIFY(loaded(avatar, property + "Item", 1));
    const QImage image = scene.grab();
    const double middleX = 10 + width / 2;
    const double middleY = 10 + height / 2;
    const double radius = std::min(width, height) / 2;
    const double some = radius * 0.4;
    COMPARE_COLOR(at(image, middleX - some, middleY - some), QColor(0, 128, 128));
    COMPARE_COLOR(at(image, middleX + some, middleY - some), QColor(240, 180, 0));
    COMPARE_COLOR(at(image, middleX - some, middleY + some), QColor(0, 64, 64));
    COMPARE_COLOR(at(image, middleX + some, middleY + some), QColor(120, 90, 0));
    // the purple ends are cut off: at the ends of the circle there is none
    COMPARE_COLOR(at(image, middleX - radius + 1.5, middleY - 1), QColor(0, 128, 128));
    COMPARE_COLOR(at(image, middleX + radius - 1.5, middleY - 1), QColor(240, 180, 0));
    // outside the circle, in the box
    COMPARE_COLOR(at(image, middleX - radius + 0.5, middleY - radius + 0.5), QColor(Qt::white));
    COMPARE_COLOR(at(image, middleX + radius - 0.5, middleY + radius - 0.5), QColor(Qt::white));
}

// The orientation that a file names, as a phone's pictures do, is applied, and the turned image
// covers the box (flutter: engine/src/flutter/lib/ui/painting/image_generator.cc:155-188)
void tst_CircleAvatarPixels::orientation()
{
    MarkScene scene(QByteArray("Item { width: 60; height: 60\n"
                               "CircleAvatar { objectName: \"avatar\"; x: 10; y: 10\n"
                               "foregroundImage: \"")
                    + turned + "\" } }");
    QVERIFY(scene.isValid());
    const QQuickItem *avatar = scene.find(QStringLiteral("avatar"));
    QTRY_VERIFY(loaded(avatar, "foregroundImageItem", 1));
    const QImage image = scene.grab();
    for (const double x : { 20.0, 30.0, 40.0 }) {
        COMPARE_COLOR(at(image, x, 20), QColor(255, 0, 0));
        COMPARE_COLOR(at(image, x, 40), QColor(0, 0, 255));
    }
}

// The circle is as large as it should be, and along its edge there are pixels between the image
// and the ground
void tst_CircleAvatarPixels::smoothEdge()
{
    MarkScene scene(QByteArray("Item { width: 60; height: 60\n"
                               "CircleAvatar { objectName: \"avatar\"; x: 10; y: 10\n"
                               "backgroundColor: \"transparent\"; foregroundImage: \"")
                    + red + "\" } }");
    QVERIFY(scene.isValid());
    const QQuickItem *avatar = scene.find(QStringLiteral("avatar"));
    QTRY_VERIFY(loaded(avatar, "foregroundImageItem", 1));
    const QImage image = scene.grab();
    double area = 0;
    int between = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const double ink = (255 - image.pixelColor(x, y).green()) / 255.0;
            area += ink;
            between += ink > 0.05 && ink < 0.95 ? 1 : 0;
        }
    }
    // A circle, and not the eight curves that Qt makes of one, which cover 0.3 % more
    const double circle = M_PI * 60 * 60;
    QVERIFY2(std::abs(area - circle) < 0.0015 * circle,
             qPrintable(QString::number(area / circle, 'f', 5)));
    QVERIFY2(between > 200, qPrintable(QString::number(between)));
}

void tst_CircleAvatarPixels::halfway()
{
    MarkScene scene(QByteArray("Item { width: 60; height: 60\n"
                               "CircleAvatar { objectName: \"avatar\"; x: 10; y: 10\n"
                               "backgroundImage: \"")
                    + red + "\" } }");
    QVERIFY(scene.isValid());
    QQuickItem *avatar = scene.find(QStringLiteral("avatar"));
    QTRY_VERIFY(loaded(avatar, "backgroundImageItem", 1));
    avatar->setProperty("backgroundImage", QUrl(QString::fromLatin1(blue)));
    QTRY_VERIFY(loaded(avatar, "backgroundImageItem", 2));
    scene.step(0);
    scene.step(100);
    COMPARE_COLOR(at(scene.grab(), 30, 30), QColor(128, 0, 128));
}

int main(int argc, char *argv[])
{
    return markPixelsMain<tst_CircleAvatarPixels>(argc, argv);
}

#include "tst_circleavatarpixels.moc"
