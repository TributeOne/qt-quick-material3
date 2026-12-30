// SPDX-License-Identifier: BSD-3-Clause
#include "../checkbox/markpixels.h"

#include <cstdlib>

// The field of a DatePickerDialog while it fades, as the graphics card draws it, without a
// window (checkbox/markpixels.h). It fades as one picture, a layer, and Qt draws a layer into the
// bounds of its item, however large the picture is: a picture with more on it than the item has
// room for comes out squeezed, and without the room the label is cut off. Only pixels tell either,
// and the software renderer has no layers.
//
// In a window that is never shown the contents have no way to go (motion/itemseen.h), so the test
// sets the opacity itself; the ways are in tst_datepickerdialogspring.cpp.
class tst_DatePickerDialogPixels : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void fieldFadesAsItIs();
};

void tst_DatePickerDialogPixels::initTestCase()
{
    SKIP_UNLESS_MARK_PIXELS();
}

void tst_DatePickerDialogPixels::fieldFadesAsItIs()
{
    MarkScene scene("Item { width: 400; height: 400\n"
                    "DatePickerDialog { objectName: \"dialog\"; landscape: false\n"
                    "Theme.styleVariant: Theme.Material3Expressive\n"
                    "Theme.platform: Theme.MacOS; locale: Qt.locale(\"en_US\")\n"
                    "initialEntryMode: DatePickerDialog.Input\n"
                    "firstDate: new Date(2016, 0, 1); lastDate: new Date(2016, 11, 31)\n"
                    "initialDate: new Date(2016, 0, 15) } }");
    QVERIFY2(scene.isValid(), "the page does not load");
    // the window gives its content item a size only once it is shown, and the overlay of the
    // popups has that size
    scene.root()->window()->contentItem()->setSize(scene.root()->size());
    auto *dialog = scene.find<QObject>(QStringLiteral("dialog"));
    QVERIFY(dialog);
    QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
    scene.step(0);
    scene.step(400);
    QVERIFY(dialog->property("opened").toBool());
    QCOMPARE(dialog->property("height").toDouble(), 270.0);
    const auto *field = dialog->property("inputField").value<QQuickItem *>();
    const auto *line = dialog->property("dividerItem").value<QQuickItem *>();
    QVERIFY(field && line);
    // what fades: the item in the box of the two contents, which the header with its line is beside
    const QQuickItem *body = line->parentItem();
    while (!body->isAncestorOf(field))
        body = body->parentItem();
    QQuickItem *fading = field->parentItem();
    while (fading->parentItem()->parentItem() != body)
        fading = fading->parentItem();
    fading->setOpacity(0.95);
    scene.step(0);

    const QImage image = scene.grab();
    QVERIFY(!image.isNull());
    const double pixel = 1.0 / image.devicePixelRatio();
    const QPointF from = field->mapToScene({});
    const QPointF to = field->mapToScene({ field->width(), field->height() });
    const QColor ground = SteppedScene::colorAt(image, from.x() - 8, from.y() + 28);
    const auto isInk = [&](double x, double y) {
        const QColor color = SteppedScene::colorAt(image, x, y);
        return std::abs(color.red() - ground.red()) + std::abs(color.green() - ground.green())
                + std::abs(color.blue() - ground.blue()) > 60;
    };
    // down the left side of the outline, which has the corners' radius of 4 at its ends
    double first = -1.0;
    double last = -1.0;
    for (double y = from.y() - 16; y < to.y() + 16; y += pixel) {
        if (!isInk(from.x() + 0.5, y))
            continue;
        if (first < 0.0)
            first = y;
        last = y;
    }
    const QString seen = QStringLiteral("the side goes from %1 to %2, the field from %3 to %4")
                                 .arg(first).arg(last).arg(from.y()).arg(to.y());
    QVERIFY2(first >= from.y() - 1 && first <= from.y() + 6, qPrintable(seen));
    QVERIFY2(last <= to.y() + 1 && last >= to.y() - 6, qPrintable(seen));
    // the upper half of the label lies above the field
    bool label = false;
    for (double y = from.y() - 6; y < from.y() - 2; y += pixel) {
        for (double x = from.x() + 12; x < from.x() + 72; x += pixel)
            label = label || isInk(x, y);
    }
    QVERIFY2(label, "the label is cut off at the upper edge of the field");
}

int main(int argc, char *argv[])
{
    return markPixelsMain<tst_DatePickerDialogPixels>(argc, argv);
}

#include "tst_datepickerdialogpixels.moc"
