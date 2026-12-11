// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtGui/QFontDatabase>

// The SnackBar's shadow, in a real window only: a shader draws it (ElevationShadow), and
// the platform offscreen draws no shaders. The bar has the elevation 6, but the source
// clips the bar with its animation to the box it lays it out in (ClipRect,
// snack_bar.dart:901), and so does the popup here (clip):
// - the fixed bar's box is the bar: nothing of its shadow is seen
//   (text.enabled.macos.light.png: the scene's color right above the bar);
// - the floating bar's box is the bar with its margin, the whole width of the parent and
//   from 5 above the bar to 10 below it: the shadow is seen below the bar and beside it,
//   and ends at the parent's bottom edge (floating.enabled.macos.light.png: darker than
//   the scene down to y 159.9, the scene's color from y 160).
//
// What the reference's pixels have, as the drop of the red channel below the scene's
// color (254) at x 180: 55 at y 151, 7 at y 159.5; at x 346 (beside the bar) 16 at y 151.
// The strength of the shadow is ElevationShadow's; here it is only asserted that the
// shadow is there and where it is cut.
class tst_SnackBarShadow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void fixedBarShowsNoShadow();
    void floatingShadowEndsAtTheParentsEdge();
};

static QByteArray scene(bool floating)
{
    return "Item { id: root; width: 360; height: " + QByteArray(floating ? "176" : "160")
            + "\n"
              "function openBar() { bar.open() }\n"
              "Item { width: 360; height: 160\n"
              "SnackBar { id: bar; objectName: \"bar\"; content: \"Supporting text\"\n"
              "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light\n"
            + QByteArray(floating ? "behavior: SnackBar.Floating\n" : "") + "} } }";
}

// The drop of the red channel below white at a point of the scene
static int drop(const QImage &image, qreal x, qreal y)
{
    return 255 - SteppedScene::colorAt(image, x, y).red();
}

static QImage openedBar(SteppedScene &scene)
{
    QMetaObject::invokeMethod(scene.root(), "openBar");
    scene.step(0);
    scene.step(250);
    return scene.grab();
}

void tst_SnackBarShadow::initTestCase()
{
    if (QGuiApplication::platformName() == QLatin1String("offscreen"))
        QSKIP("needs a window that draws with the graphics card");
}

void tst_SnackBarShadow::fixedBarShowsNoShadow()
{
    SteppedScene scene(::scene(false));
    QVERIFY(scene.isValid());
    QVERIFY(scene.drawsShaders());
    const QImage image = openedBar(scene);
    for (qreal y : { 100.0, 108.0, 111.5 }) {
        for (qreal x : { 2.0, 180.0, 358.0 })
            QVERIFY2(drop(image, x, y) == 0,
                     qPrintable(QStringLiteral("%1, %2: %3").arg(x).arg(y).arg(drop(image, x, y))));
    }
    // the bar itself
    QCOMPARE(SteppedScene::colorAt(image, 180, 113), QColor(0x32, 0x2f, 0x35));
}

void tst_SnackBarShadow::floatingShadowEndsAtTheParentsEdge()
{
    SteppedScene scene(::scene(true));
    QVERIFY(scene.isValid());
    QVERIFY(scene.drawsShaders());
    const QImage image = openedBar(scene);
    const int below = drop(image, 180, 151);
    const int edge = drop(image, 180, 159.5);
    const int beside = drop(image, 346, 151);
    qInfo("drop below %d (reference 55), at the edge %d (reference 7), beside %d (reference 16)",
          below, edge, beside);
    QVERIFY2(below > 20, qPrintable(QString::number(below)));
    QVERIFY2(edge > 0, qPrintable(QString::number(edge)));
    QVERIFY2(beside > 0, qPrintable(QString::number(beside)));
    // cut at the parent's bottom edge, 10 below the bar
    for (qreal y : { 160.5, 165.0, 175.0 }) {
        for (qreal x : { 20.0, 180.0, 340.0 })
            QVERIFY2(drop(image, x, y) == 0,
                     qPrintable(QStringLiteral("%1, %2: %3").arg(x).arg(y).arg(drop(image, x, y))));
    }
    // and 5 above it, where the box begins
    QVERIFY2(drop(image, 180, 96.5) == 0, qPrintable(QString::number(drop(image, 180, 96.5))));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SnackBarShadow>(argc, argv);
}

#include "tst_snackbarshadow.moc"
