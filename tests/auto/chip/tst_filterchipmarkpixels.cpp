// SPDX-License-Identifier: BSD-3-Clause
#include "../checkbox/markpixels.h"

// The check mark of a FilterChip as it is drawn while it draws itself, in steps of a
// millisecond: the ink of the mark follows the length of its strokes in every picture, as
// that of the source's does, whose painter strokes a path with antialiased ends
// (chip.dart:2119-2148). The pictures are drawn by the graphics card without a window
// (checkbox/markpixels.h).
class tst_FilterChipMarkPixels : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void inkFollowsTheStrokes();
};

static QQuickItem *part(QQuickItem *item, const char *name)
{
    return item->property(name).value<QQuickItem *>();
}

void tst_FilterChipMarkPixels::initTestCase()
{
    SKIP_UNLESS_MARK_PIXELS();
}

void tst_FilterChipMarkPixels::inkFollowsTheStrokes()
{
    MarkScene scene("Item { width: 240; height: 80\n"
                    "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light\n"
                    "FilterChip { objectName: \"chip\"; x: 20; y: 20; text: \"Albums\" } }");
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    scene.step(16);
    QVERIFY(chip->setProperty("checked", true));
    scene.step(0);
    QQuickItem *content = part(chip, "contentItem");
    QVERIFY(content);
    MarkCourse course(content->property("checkmarkStrokeWidth").toDouble());
    QList<QPointF> before;
    for (int at = 1; at < 195; ++at) {
        scene.step(1);
        const QList<QPointF> line = content->property("checkmarkPoints").value<QList<QPointF>>();
        if (line.size() < 2 || line == before)
            continue;
        before = line;
        // the square of the mark, which comes in with its slot while the first of the mark
        // is drawn (chip.dart:44-48, 2030), and the container at a place of it that the mark
        // does not come to
        QQuickItem *square = part(chip, "checkmarkItem");
        QVERIFY(square);
        const QPointF corner = square->mapToItem(scene.root(), QPointF());
        const QPointF containerAt = corner + QPointF(0.22, 0.22) * square->width();
        const QColor mark = content->property("checkmarkStrokeColor").value<QColor>();
        QCOMPARE(mark.alpha(), 255);
        course.add(line,
                   markInk(scene.grab(), QRectF(corner, square->size()), containerAt, mark));
    }
    QVERIFY2(course.firstPictures() >= 5, qPrintable(QString::number(course.firstPictures())));
    QVERIFY2(course.secondPictures() >= 20,
             qPrintable(QString::number(course.secondPictures())));
    QCOMPARE(course.still(), 0);
    QVERIFY2(course.missed() < course.allowed(),
             qPrintable(QStringLiteral("a picture's ink is %1 pixels off its gain")
                                .arg(course.missed())));
}

int main(int argc, char *argv[])
{
    return markPixelsMain<tst_FilterChipMarkPixels>(argc, argv);
}

#include "tst_filterchipmarkpixels.moc"
