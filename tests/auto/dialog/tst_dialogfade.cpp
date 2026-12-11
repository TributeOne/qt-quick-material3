// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "motion/easings.h"

#include <QtQuick/QQuickWindow>

using Material3::Cubic;

// The style's Dialog at moments of its opening and closing, on the test's own clock
// (ink/steppedscene.h): the opacity of the dialog and the pixels of its scrim and its
// surface. The dialog draws no shader, so all of it is drawn offscreen too.
//
// The source: the dialog fades within 150 ms (dialog.dart:1843) along easeOut, also when
// it closes (dialog.dart:1855-1856), where the curve is applied to a value that runs from
// 1 to 0 (flutter: animation/animations.dart:434-437); the scrim, the color scheme's scrim
// at 32 % (dialog.dart:1642-1648, generated/dialog_defaults_m3.g.dart:36), fades in the
// same time along ease applied to that value in both directions (flutter:
// widgets/routes.dart:1872, 2303-2313). Framework lines read at 3.41.7. easeOut is
// Cubic(0.0, 0.0, 0.58, 1.0) and ease Cubic(0.25, 0.1, 0.25, 1.0) (flutter:
// animation/curves.dart:1513, 1623).
//
// The scene is the reference's: 360 x 320 (tools/golden/SCENES.md "alert_dialog"), over
// the light or the dark surface of the color scheme, which is what the reference's pictures
// have beside the dialog.
class tst_DialogFade : public QObject
{
    Q_OBJECT

private slots:
    void opening_data();
    void opening();
    void closing_data();
    void closing();
    void colors_data();
    void colors();
    void scaleStaysOne();
};

static QByteArray dialogScene(bool dark)
{
    return QByteArray("import QtQuick.Controls\n"
                      "Item { id: root; width: 360; height: 320\n"
                      "Theme.platform: Theme.MacOS\n"
                      "Theme.brightness: ")
            + (dark ? "Theme.Dark" : "Theme.Light")
            + "\n"
              "Rectangle { anchors.fill: parent; color: root.Theme.colorScheme.surface }\n"
              "function openDialog() { dialog.open() }\n"
              "function closeDialog() { dialog.close() }\n"
              "AlertDialog { id: dialog; objectName: \"dialog\"\n"
              // the window of a QQuickView has no theme for a popup to follow
              "Theme.platform: Theme.MacOS\n"
              "Theme.brightness: root.Theme.brightness\n"
              "title: \"Title\"; content: \"Supporting text\"\n"
              "} }";
}

static QObject *dialogOf(const SteppedScene &scene)
{
    return scene.find<QObject>(QStringLiteral("dialog"));
}

static void call(const SteppedScene &scene, const char *function)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
}

// Qt's BezierSpline easing solves the curve approximately: a few 1e-5 off the exact cubic
static constexpr qreal curveTolerance = 0.001;

static const Cubic easeOut{0.0, 0.0, 0.58, 1.0};
static const Cubic ease{0.25, 0.1, 0.25, 1.0};

// The red of a pixel of the scrim over the light surface #fef7ff with the scrim's opacity
// times the given share
static qreal scrimRed(qreal share)
{
    return 0xfe * (1.0 - 0.32 * share);
}

void tst_DialogFade::opening_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("progress"); // of the controller, 0 to 1

    QTest::newRow("0") << 0 << 0.0;
    QTest::newRow("30") << 30 << 0.2;
    QTest::newRow("50") << 50 << 1.0 / 3.0;
    QTest::newRow("100") << 100 << 2.0 / 3.0;
    QTest::newRow("150") << 150 << 1.0;
}

void tst_DialogFade::opening()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, progress);

    SteppedScene scene(dialogScene(false));
    QVERIFY(scene.isValid());
    QObject *dialog = dialogOf(scene);
    QVERIFY(dialog);
    call(scene, "openDialog");
    scene.step(0);
    scene.step(milliseconds);

    QVERIFY2(qAbs(dialog->property("opacity").toDouble() - easeOut.transform(progress))
                     < curveTolerance,
             qPrintable(QString::number(dialog->property("opacity").toDouble())));
    QCOMPARE(dialog->property("opened").toBool(), milliseconds == 150);

    // the scrim beside the dialog, along ease; the surface below shows through it
    const QImage image = scene.grab();
    const QColor beside = SteppedScene::colorAt(image, 10, 10);
    const qreal expected = scrimRed(ease.transform(progress));
    QVERIFY2(qAbs(beside.red() - expected) <= 1.0,
             qPrintable(QStringLiteral("%1, expected %2").arg(beside.red()).arg(expected)));
}

void tst_DialogFade::closing_data()
{
    QTest::addColumn<int>("milliseconds"); // since close()
    QTest::addColumn<qreal>("progress"); // of the controller, 1 to 0

    QTest::newRow("0") << 0 << 1.0;
    QTest::newRow("50") << 50 << 2.0 / 3.0;
    QTest::newRow("100") << 100 << 1.0 / 3.0;
    QTest::newRow("120") << 120 << 0.2;
}

void tst_DialogFade::closing()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, progress);

    SteppedScene scene(dialogScene(false));
    QVERIFY(scene.isValid());
    QObject *dialog = dialogOf(scene);
    call(scene, "openDialog");
    scene.step(0);
    scene.step(150);
    QVERIFY(dialog->property("opened").toBool());
    call(scene, "closeDialog");
    scene.step(0);
    scene.step(milliseconds);

    QVERIFY2(qAbs(dialog->property("opacity").toDouble() - easeOut.transform(progress))
                     < curveTolerance,
             qPrintable(QString::number(dialog->property("opacity").toDouble())));
    QVERIFY(dialog->property("visible").toBool());
    const QImage image = scene.grab();
    const QColor beside = SteppedScene::colorAt(image, 10, 10);
    const qreal expected = scrimRed(ease.transform(progress));
    QVERIFY2(qAbs(beside.red() - expected) <= 1.0,
             qPrintable(QStringLiteral("%1, expected %2").arg(beside.red()).arg(expected)));

    // at the end nothing is left of either
    scene.step(150 - milliseconds);
    QCOMPARE(dialog->property("visible").toBool(), false);
    QCOMPARE(SteppedScene::colorAt(scene.grab(), 10, 10), QColor(0xfe, 0xf7, 0xff));
}

void tst_DialogFade::colors_data()
{
    QTest::addColumn<bool>("dark");
    QTest::addColumn<QColor>("container");
    QTest::addColumn<QColor>("scrim");

    // the container: surfaceContainerHigh (dialog_defaults_m3.g.dart:27,
    // color_scheme_defaults.g.dart:47, 99), as in actions.enabled.macos.light.png and
    // .dark.png, which have no shadow and no tint beside and below it. The scrim over the
    // surface: (172, 168, 173) and (14, 12, 16) in those pictures, which draw the alpha
    // 0.32 as 82 / 255; 0.32 itself gives 173 in the red over the light surface.
    QTest::newRow("light") << false << QColor(0xec, 0xe6, 0xf0) << QColor(172, 168, 173);
    QTest::newRow("dark") << true << QColor(0x2b, 0x29, 0x30) << QColor(14, 12, 16);
}

void tst_DialogFade::colors()
{
    QFETCH(bool, dark);
    QFETCH(QColor, container);
    QFETCH(QColor, scrim);

    SteppedScene scene(dialogScene(dark));
    QVERIFY(scene.isValid());
    call(scene, "openDialog");
    scene.step(0);
    scene.step(150);
    const QImage image = scene.grab();
    // inside the container, between the title and the content (container 40, 102,
    // 280 x 116; title 126 to 158)
    QCOMPARE(SteppedScene::colorAt(image, 50, 165), container);
    // beside the container, 1 to 14 pixels away, as the note of the reference samples
    const QColor near = SteppedScene::colorAt(image, 38, 160);
    const QColor below = SteppedScene::colorAt(image, 180, 102 + 116 + 10);
    const QColor far = SteppedScene::colorAt(image, 10, 10);
    qInfo().noquote() << "scrim" << far.red() << far.green() << far.blue() << "reference"
                      << scrim.red() << scrim.green() << scrim.blue();
    QCOMPARE(near, far);
    QCOMPARE(below, far);
    QVERIFY2(qAbs(far.red() - scrim.red()) <= 1 && qAbs(far.green() - scrim.green()) <= 1
                     && qAbs(far.blue() - scrim.blue()) <= 1,
             qPrintable(far.name()));
}

// Nothing grows or shrinks (dialog.dart:1357-1364)
void tst_DialogFade::scaleStaysOne()
{
    SteppedScene scene(dialogScene(false));
    QVERIFY(scene.isValid());
    QObject *dialog = dialogOf(scene);
    call(scene, "openDialog");
    scene.step(0);
    for (int i = 0; i < 6; ++i) {
        scene.step(25);
        QCOMPARE(dialog->property("scale").toDouble(), 1.0);
    }
    call(scene, "closeDialog");
    scene.step(0);
    scene.step(75);
    QCOMPARE(dialog->property("scale").toDouble(), 1.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DialogFade>(argc, argv);
}

#include "tst_dialogfade.moc"
