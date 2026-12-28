// SPDX-License-Identifier: BSD-3-Clause
#include "../checkbox/markpixels.h"

#include <cmath>

// The items of a CarouselView as the graphics card draws them, without a window
// (checkbox/markpixels.h): cut to the rounded corners out of one picture of all of them.
class tst_CarouselPixels : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void corners();
    void shortened();
    void besideWholePixels();
    void colorBelow();
    void vertical();
    void notCut();
    void onePicture();
    void sharp_data();
    void sharp();
};

void tst_CarouselPixels::initTestCase()
{
    SKIP_UNLESS_MARK_PIXELS();
}

static const QColor lime(Qt::green);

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

// Red, lime and blue one after the other, on white
static QByteArray carousel(const QByteArray &more, const QByteArray &item = "color: modelData")
{
    return "Item { width: 240; height: 80\n"
           "CarouselView { objectName: \"view\"; x: 10; y: 10; width: 220; height: 60; padding: 0\n"
            + QByteArray(more.contains("radius:") ? "" : "radius: 20; ")
            + QByteArray(more.contains("backgroundColor:") ? "" : "backgroundColor: \"black\"; ")
            + more
            + "\nRepeater { model: [\"red\", \"lime\", \"blue\", \"red\", \"lime\"]\n"
              "Rectangle { required property string modelData; "
            + item + " } } } }";
}

static void move(const MarkScene &scene, double place)
{
    auto *view = scene.find(QStringLiteral("view"));
    view->property("flickable").value<QQuickItem *>()->setProperty("contentX", place);
}

// A pixel in the corner outside of a radius of 20, and the first one inside of it
static void compareCorner(const QImage &image, double x, double y, int right, int down,
                          const QColor &inside)
{
    COMPARE_COLOR(at(image, x + right * 4, y + down * 4), QColor(Qt::white));
    COMPARE_COLOR(at(image, x + right * 8, y + down * 8), inside);
}

void tst_CarouselPixels::corners()
{
    MarkScene scene(carousel("itemExtent: 100"));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    compareCorner(image, 10, 10, 1, 1, Qt::red);
    compareCorner(image, 110, 10, -1, 1, Qt::red);
    compareCorner(image, 10, 70, 1, -1, Qt::red);
    compareCorner(image, 110, 70, -1, -1, Qt::red);
    compareCorner(image, 110, 10, 1, 1, lime);
    compareCorner(image, 210, 70, -1, -1, lime);
    // the next one has 20 left: its corners are half of that
    COMPARE_COLOR(at(image, 211, 11), QColor(Qt::white));
    COMPARE_COLOR(at(image, 214, 14), QColor(Qt::blue));
    COMPARE_COLOR(at(image, 220, 40), QColor(Qt::blue));
    // up to the edge between two
    COMPARE_COLOR(at(image, 109.5, 40), QColor(Qt::red));
    COMPARE_COLOR(at(image, 110.5, 40), lime);
}

// On its way out an item is cut anew, and nothing of the one beside it is seen in it
void tst_CarouselPixels::shortened()
{
    MarkScene scene(carousel("itemExtent: 100"));
    QVERIFY(scene.isValid());
    scene.grab();
    move(scene, 40);
    const QImage image = scene.grab();
    compareCorner(image, 10, 10, 1, 1, Qt::red);
    compareCorner(image, 70, 10, -1, 1, Qt::red);
    compareCorner(image, 70, 10, 1, 1, lime);
    compareCorner(image, 170, 70, 1, -1, Qt::blue);
    compareCorner(image, 230, 70, -1, -1, Qt::blue);
}

// Between two pixels an edge is a share of both, not a step
void tst_CarouselPixels::besideWholePixels()
{
    MarkScene scene(carousel("itemExtent: 100; backgroundColor: \"red\"", "color: \"red\""));
    QVERIFY(scene.isValid());
    scene.grab();
    auto *view = scene.find(QStringLiteral("view"));
    view->setProperty("rightPadding", 10 + 0.5 / markPixelsRatio);
    const QImage image = scene.grab();
    const int pixel = int(100 * markPixelsRatio) - 1;
    const int y = int(40 * markPixelsRatio);
    COMPARE_COLOR(image.pixelColor(pixel - 1, y), QColor(Qt::red));
    const int green = image.pixelColor(pixel, y).green();
    QVERIFY2(green > 40 && green < 200, qPrintable(QString::number(green)));
    COMPARE_COLOR(image.pixelColor(pixel + 1, y), QColor(Qt::white));
}

// What an item leaves free shows the color of the surface, and what reaches out is cut
void tst_CarouselPixels::colorBelow()
{
    MarkScene scene(carousel("itemExtent: 100",
                             "color: \"transparent\"\n"
                             "Rectangle { x: -30; y: 20; width: 80; height: 10\n"
                             "color: parent.modelData }"));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    COMPARE_COLOR(at(image, 60, 20), QColor(Qt::black));
    COMPARE_COLOR(at(image, 40, 35), QColor(Qt::red));
    COMPARE_COLOR(at(image, 90, 35), QColor(Qt::black));
    COMPARE_COLOR(at(image, 120, 35), lime);
}

void tst_CarouselPixels::vertical()
{
    MarkScene scene(carousel("itemExtent: 44; orientation: Qt.Vertical"));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    compareCorner(image, 10, 10, 1, 1, Qt::red);
    compareCorner(image, 230, 54, -1, -1, Qt::red);
    COMPARE_COLOR(at(image, 120, 62), lime);
    COMPARE_COLOR(at(image, 11, 55), QColor(Qt::white));
}

void tst_CarouselPixels::notCut()
{
    MarkScene scene(carousel("itemExtent: 100; itemClip: false"));
    QVERIFY(scene.isValid());
    const QImage image = scene.grab();
    COMPARE_COLOR(at(image, 10.5, 10.5), QColor(Qt::red));
    COMPARE_COLOR(at(image, 110.5, 10.5), lime);
    MarkScene straight(carousel("itemExtent: 100; radius: 0"));
    QVERIFY(straight.isValid());
    COMPARE_COLOR(at(straight.grab(), 10.5, 10.5), QColor(Qt::red));
}

// The corners cost one picture of the size of the carousel, however many items there are, and none
// where nothing is cut
void tst_CarouselPixels::onePicture()
{
    MarkScene scene(carousel("itemExtent: 20"));
    QVERIFY(scene.isValid());
    scene.grab();
    auto *view = scene.find(QStringLiteral("view"));
    int pictures = 0;
    const QList<QQuickItem *> items = view->findChildren<QQuickItem *>();
    for (const QQuickItem *item : items) {
        if (item->inherits("QQuickShaderEffectSource")
            && item->property("sourceItem").value<QQuickItem *>())
            ++pictures;
    }
    QCOMPARE(pictures, 1);
    view->setProperty("radius", 0);
    QCOMPARE(view->property("picture").value<QQuickItem *>()->property("sourceItem")
                     .value<QQuickItem *>(),
             nullptr);
}

void tst_CarouselPixels::sharp_data()
{
    QTest::addColumn<double>("place");
    QTest::addColumn<double>("x");

    QTest::newRow("at rest") << 0.0 << 10.0;
    QTest::newRow("scrolled") << 40.0 << 10.0;
    // a third of a unit is a pixel
    QTest::newRow("scrolled by a pixel") << 40.0 + 1 / markPixelsRatio << 10.0;
    QTest::newRow("scrolled between two pixels") << 40.2 << 10.0;
    QTest::newRow("carousel between two pixels") << 0.0 << 10.2;
    QTest::newRow("carousel between two pixels, scrolled") << 40.2 << 10.45;
}

// What is in an item is the same pixels as without the picture of all items. Not at its edges:
// those are smooth where the item is cut to its shape, and steps without that.
void tst_CarouselPixels::sharp()
{
    QFETCH(double, place);
    QFETCH(double, x);
    const QByteArray item = "color: \"white\"\nText { x: 10; y: 20; text: \"Hamburg\"\n"
                            "font.pixelSize: 11 }";
    QImage images[2];
    for (int i = 0; i < 2; ++i) {
        MarkScene scene(carousel(i == 0 ? "itemExtent: 100" : "itemExtent: 100; itemClip: false",
                                 item));
        QVERIFY(scene.isValid());
        // moved after a picture, as by a page that is scrolled
        scene.grab();
        auto *view = scene.find(QStringLiteral("view"));
        view->setX(x);
        // told by a window that is shown before each picture
        emit view->window()->afterAnimating();
        move(scene, place);
        images[i] = scene.grab();
    }
    // the lines of all items, without the corners
    int most = 0;
    int dark = 0;
    for (int row = int(30 * markPixelsRatio); row < int(50 * markPixelsRatio); ++row) {
        for (int column = 0; column < images[0].width(); ++column) {
            const double along = (column + 0.5) / markPixelsRatio - x;
            const double edge = std::fmod(along + place + 100, 100);
            if (edge < 0.5 || edge > 99.5 || along < 0.5 || along > 219.5)
                continue;
            const QColor a = images[0].pixelColor(column, row);
            const QColor b = images[1].pixelColor(column, row);
            most = std::max(most, std::abs(a.red() - b.red()));
            dark += b.red() < 100;
        }
    }
    QVERIFY(dark > 200);
    QVERIFY2(most <= 2, qPrintable(QString::number(most)));
}

int main(int argc, char *argv[])
{
    return markPixelsMain<tst_CarouselPixels>(argc, argv);
}

#include "tst_carouselpixels.moc"
