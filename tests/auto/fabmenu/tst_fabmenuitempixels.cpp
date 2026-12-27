// SPDX-License-Identifier: BSD-3-Clause
#include "../checkbox/markpixels.h"

#include <cmath>

// An item of a FloatingActionButtonMenu while it fades, as the graphics card draws it,
// without a window (checkbox/markpixels.h): it is one picture, its container not showing
// through its icon, as the origin places it with a layer (compose material3:
// FloatingActionButtonMenu.kt:374), and it is drawn as wide as the menu makes it, to the
// fraction of a pixel: Qt draws the layer of an item as wide as the item's width rounded up
// to whole pixels, so the layer is one of an item inside that does not change its size, and
// the item cuts it at its own width (FloatingActionButtonMenuItem.qml).
class tst_FabMenuItemPixels : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void drawnAtItsWidth_data();
    void drawnAtItsWidth();
};

void tst_FabMenuItemPixels::initTestCase()
{
    SKIP_UNLESS_MARK_PIXELS();
}

// The first and the last column of a row of the scene that is not the white ground, in the
// scene's units
static QPair<double, double> drawn(const QImage &image, double y)
{
    const int row = int(y * markPixelsRatio);
    int first = -1;
    int last = -1;
    for (int x = 0; x < image.width(); ++x) {
        const QColor color = image.pixelColor(x, row);
        if (color.red() < 250 || color.green() < 250) {
            if (first < 0)
                first = x;
            last = x;
        }
    }
    return { first / markPixelsRatio, (last + 1) / markPixelsRatio };
}

void tst_FabMenuItemPixels::drawnAtItsWidth_data()
{
    QTest::addColumn<double>("x");
    QTest::addColumn<double>("share"); // of the item's own width
    QTest::addColumn<double>("opacity");
    QTest::addColumn<bool>("mirrored");

    QTest::newRow("narrower, fading") << 10.4 << 0.61 << 0.8 << false;
    QTest::newRow("narrower, fading, mirrored") << 10.4 << 0.61 << 0.8 << true;
    QTest::newRow("much narrower, fading") << 12.7 << 0.37 << 0.5 << false;
    QTest::newRow("wider than its own, fading") << 10.4 << 1.07 << 0.9 << false;
    QTest::newRow("narrower, at rest") << 10.4 << 0.61 << 1.0 << false;
}

void tst_FabMenuItemPixels::drawnAtItsWidth()
{
    QFETCH(double, x);
    QFETCH(double, share);
    QFETCH(double, opacity);
    QFETCH(bool, mirrored);

    MarkScene scene(QByteArray("Item { width: 320; height: 100\n")
                    + (mirrored ? "LayoutMirroring.enabled: true\n"
                                  "LayoutMirroring.childrenInherit: true\n"
                                : "")
                    + "FloatingActionButtonMenuItem { objectName: \"item\"; y: 10.3\n"
                      "text: \"Reply to it\"; icon.name: \"reply\"\n"
                      "backgroundColor: \"#0000ff\"; foregroundColor: \"#000000\" } }");
    QVERIFY(scene.isValid());
    QQuickItem *item = scene.find(QStringLiteral("item"));
    QVERIFY(item);
    const double width = item->implicitWidth() * share + 0.013;
    item->setX(x);
    item->setWidth(width);
    item->setOpacity(opacity);
    scene.step(0);
    QCOMPARE(item->width(), width);
    const QImage image = scene.grab();
    QVERIFY(!image.isNull());

    // through its middle, where the container is as wide as the item
    const auto [left, right] = drawn(image, 10.3 + 28.0);
    // a pixel of the picture, and the edge that is drawn smoothly over one more
    const double pixel = 1.0 / markPixelsRatio;
    QVERIFY2(std::abs(left - x) <= 2.0 * pixel,
             qPrintable(QStringLiteral("left %1, expected %2").arg(left).arg(x)));
    QVERIFY2(std::abs(right - (x + width)) <= 2.0 * pixel,
             qPrintable(QStringLiteral("right %1, expected %2").arg(right).arg(x + width)));

    // One picture: where the black icon or label lies, the blue of the container does not
    // show through. Of two pictures the darkest pixel would be black at the opacity over the
    // container at the opacity over white, whose blue is far above its red.
    int darkest = 255 * 3;
    QColor found;
    for (int py = int(10.3 * markPixelsRatio); py < int(66.3 * markPixelsRatio); ++py) {
        for (int px = int(x * markPixelsRatio); px < int((x + width) * markPixelsRatio); ++px) {
            const QColor color = image.pixelColor(px, py);
            if (color.red() + color.green() + color.blue() < darkest) {
                darkest = color.red() + color.green() + color.blue();
                found = color;
            }
        }
    }
    const int ground = int(std::lround(255.0 * (1.0 - opacity)));
    QVERIFY2(std::abs(found.red() - ground) <= 6 && std::abs(found.blue() - ground) <= 6,
             qPrintable(found.name()));
}

int main(int argc, char *argv[])
{
    return markPixelsMain<tst_FabMenuItemPixels>(argc, argv);
}

#include "tst_fabmenuitempixels.moc"
