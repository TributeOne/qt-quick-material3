// SPDX-License-Identifier: BSD-3-Clause
#include "markpixels.h"

// The check mark of the style's CheckBox as it is drawn while it draws itself, in steps of
// a millisecond: the ink of the mark follows the length of its strokes in every picture, as
// that of the source's does, whose painter strokes a path with antialiased ends
// (checkbox.dart:779-784, 818-847). The pictures are drawn by the graphics card without a
// window (markpixels.h).
class tst_CheckBoxMarkPixels : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void inkFollowsTheStrokes();
};

// The box of 18 in the middle of the 40 of a check box that is not padded
static constexpr double origin = 11.0;

static QList<QPointF> points(const QObject *indicator)
{
    QList<QPointF> result;
    const QVariant value = indicator->property("markPoints");
    if (value.canConvert<QList<QPointF>>())
        return value.value<QList<QPointF>>();
    for (const QVariant &point : value.toList())
        result.append(point.toPointF());
    return result;
}

void tst_CheckBoxMarkPixels::initTestCase()
{
    SKIP_UNLESS_MARK_PIXELS();
}

void tst_CheckBoxMarkPixels::inkFollowsTheStrokes()
{
    MarkScene scene("Item { width: 40; height: 40\n"
                    "Theme.platform: Theme.MacOS\n"
                    "Theme.brightness: Theme.Light\n"
                    "CheckBoxIndicator { objectName: \"indicator\" }\n}");
    QVERIFY(scene.isValid());
    QObject *indicator = scene.find<QObject>(QStringLiteral("indicator"));
    QVERIFY(indicator);
    scene.step(16);
    QVERIFY(indicator->setProperty("checkState", Qt::Checked));
    scene.step(0);

    // The inside of the box without its outermost 1.5, which the box gives up and takes back
    // on its way (checkbox.dart:761-770) and the mark does not reach; the fill, which is
    // there from the first quarter on, at a place the mark does not come to
    const QRectF inside(origin + 1.5, origin + 1.5, 15.0, 15.0);
    const QPointF fillAt(origin + 4.0, origin + 4.0);
    MarkCourse course(indicator->property("strokeWidth").toDouble());
    QList<QPointF> before;
    for (int at = 1; at < 200; ++at) {
        scene.step(1);
        const QList<QPointF> line = points(indicator);
        if (line.size() < 2 || line == before)
            continue;
        before = line;
        const QColor mark = indicator->property("checkColor").value<QColor>();
        QCOMPARE(mark.alpha(), 255);
        course.add(line, markInk(scene.grab(), inside, fillAt, mark));
    }
    QVERIFY2(course.firstPictures() >= 10, qPrintable(QString::number(course.firstPictures())));
    QVERIFY2(course.secondPictures() >= 20,
             qPrintable(QString::number(course.secondPictures())));
    QCOMPARE(course.still(), 0);
    QVERIFY2(course.missed() < course.allowed(),
             qPrintable(QStringLiteral("a picture's ink is %1 pixels off its gain")
                                .arg(course.missed())));
}

int main(int argc, char *argv[])
{
    return markPixelsMain<tst_CheckBoxMarkPixels>(argc, argv);
}

#include "tst_checkboxmarkpixels.moc"
