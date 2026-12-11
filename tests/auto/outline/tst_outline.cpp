// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "outline/outlinecoverage.h"

#include <QtGui/QScreen>
#include <QtCore/QProcess>
#include <QtCore/QProcessEnvironment>

#include <algorithm>
#include <cmath>
#include <cstdio>

using Material3::OutlineGeometry;
using Material3::outlineCoverage;
using Material3::outlineGeometry;

// Outline as it is drawn: the pixels of outline.frag against outlineCoverage(), which the
// shader mirrors. These need a window that draws with a graphics API; with the software
// renderer (the platform plugin offscreen) a ShaderEffect is not drawn, and the tests skip.
//
// The picture depends on the device pixel ratio, so the program runs the tests once for each
// of the ratios 1, 2 and 3, whatever screen it starts on: started without the variable
// MATERIAL3_OUTLINE_TEST_RATIO it starts itself three times, with that variable and with
// QT_SCALE_FACTOR set so that the screen's ratio times the factor is the wanted one, and
// fails when one of them fails. Each run checks that its window got that ratio.
//
// A run skips as a whole when its window does not draw shaders. When all three do, the
// program that started them reports it with the text every test of the module uses that
// skips as a whole for want of a window (tests/auto/CMakeLists.txt), and CTest shows the
// test as skipped. The runs themselves use another text, so that one run that skips beside
// another that fails does not make the test count as skipped.
static const char ratioVariable[] = "MATERIAL3_OUTLINE_TEST_RATIO";
static bool allRunsSkipped = false;

class tst_Outline : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void pixelsFollowTheModel_data();
    void pixelsFollowTheModel();
    void translucentColor();
    void nothingWithoutWidth();
};

// An outline on white in a scene of 200 by 100, its box at a fractional place, black unless
// the properties say otherwise
static QByteArray sceneWith(const QByteArray &properties)
{
    const QByteArray color = properties.contains("color:") ? "" : "color: \"black\"\n";
    return "Item { width: 200; height: 100\n"
           "Outline { objectName: \"outline\"; x: 20.3; y: 20.6; width: 150.4; height: 52\n"
            + color + properties + " } }";
}

static double wantedRatio()
{
    return qEnvironmentVariable(ratioVariable).toDouble();
}

// The window's picture, after the check that it has the ratio this run is for
static bool grabAtWantedRatio(SteppedScene &scene, QImage *image)
{
    *image = scene.grab();
    if (qAbs(image->devicePixelRatio() - wantedRatio()) > 1e-6) {
        qWarning("The window has the device pixel ratio %g, not %g: it lies on a screen of "
                 "another ratio than the primary one.",
                 image->devicePixelRatio(), wantedRatio());
        return false;
    }
    return true;
}

struct Comparison
{
    int compared = 0;
    int offBy3 = 0;
    int worst = 0;
};

// Every pixel of the window against what the model gives for the outline of the given
// geometry and alpha, on white. The model is taken at the pixel and at the pixel moved by
// 0.002 device pixels in the four diagonal directions, and a pixel is off by its distance
// from the range of those: an end of a chord can lie within a thousandth of a pixel of a
// place where Skia's snapping jumps (it does in the stadium at ratio 1), and the shader
// works in single precision.
static Comparison compare(const QImage &image, const QQuickItem *outline, double alpha,
                          double width, double radius, double gapStart, double gapExtent)
{
    const double ratio = image.devicePixelRatio();
    const OutlineGeometry g =
            outlineGeometry(outline->size(), ratio, width, radius, radius, radius, radius,
                            gapStart, gapExtent);
    const double ox = outline->x() * ratio;
    const double oy = outline->y() * ratio;
    constexpr double nudge = 0.002;
    Comparison result;
    for (int py = 0; py < image.height(); ++py) {
        for (int px = 0; px < image.width(); ++px) {
            int low = 255;
            int high = 0;
            for (const auto &[dx, dy] : { std::pair { 0.0, 0.0 }, std::pair { nudge, nudge },
                                          std::pair { nudge, -nudge },
                                          std::pair { -nudge, nudge },
                                          std::pair { -nudge, -nudge } }) {
                const double c = outlineCoverage(g, px - ox + dx, py - oy + dy);
                const int expected = int(std::lround(255.0 * (1.0 - alpha * c)));
                low = std::min(low, expected);
                high = std::max(high, expected);
            }
            const int seen = image.pixelColor(px, py).red();
            const int off = seen < low ? low - seen : seen > high ? seen - high : 0;
            ++result.compared;
            result.offBy3 += off > 3;
            result.worst = std::max(result.worst, off);
        }
    }
    return result;
}

void tst_Outline::initTestCase()
{
    if (allRunsSkipped)
        QSKIP("needs a window that draws with the graphics card");
    QVERIFY2(wantedRatio() > 0.0, "started without a ratio; main() starts one run per ratio");
    qInfo("device pixel ratio %g", wantedRatio());
    SteppedScene scene(sceneWith(""));
    QVERIFY(scene.isValid());
    if (!scene.drawsShaders())
        QSKIP("A ShaderEffect is not drawn by the software renderer.");
}

void tst_Outline::pixelsFollowTheModel_data()
{
    QTest::addColumn<double>("width");
    QTest::addColumn<double>("radius");
    QTest::addColumn<double>("gapStart");
    QTest::addColumn<double>("gapExtent");

    QTest::newRow("stadium, width 1") << 1.0 << 1e6 << 0.0 << 0.0;
    QTest::newRow("radius 4, width 2, gap") << 2.0 << 4.0 << 12.0 << 38.861;
    QTest::newRow("radius 12, width 1.37") << 1.37 << 12.0 << 0.0 << 0.0;
}

void tst_Outline::pixelsFollowTheModel()
{
    // The shader computes in single precision what the model computes in double: the
    // pixels agree within 3 of 255.
    QFETCH(double, width);
    QFETCH(double, radius);
    QFETCH(double, gapStart);
    QFETCH(double, gapExtent);

    SteppedScene scene(sceneWith("strokeWidth: " + QByteArray::number(width)
                                 + "; radius: " + QByteArray::number(radius)
                                 + "; gapStart: " + QByteArray::number(gapStart)
                                 + "; gapExtent: " + QByteArray::number(gapExtent)));
    QVERIFY(scene.isValid());
    if (!scene.drawsShaders())
        QSKIP("A ShaderEffect is not drawn by the software renderer.");
    QImage image;
    QVERIFY(grabAtWantedRatio(scene, &image));
    const Comparison result = compare(image, scene.find("outline"), 1.0, width, radius,
                                      gapStart, gapExtent);
    qInfo("pixels off by more than 3: %d of %d, the worst by %d", result.offBy3,
          result.compared, result.worst);
    QCOMPARE(result.offBy3, 0);
}

void tst_Outline::translucentColor()
{
    // onSurface at 12 %, the disabled outline: the stroke at its coverage times the alpha
    SteppedScene scene(sceneWith("radius: 8; color: Qt.rgba(0, 0, 0, 0.12)"));
    QVERIFY(scene.isValid());
    if (!scene.drawsShaders())
        QSKIP("A ShaderEffect is not drawn by the software renderer.");
    QImage image;
    QVERIFY(grabAtWantedRatio(scene, &image));
    const Comparison result =
            compare(image, scene.find("outline"), 0.12, 1.0, 8.0, 0.0, 0.0);
    QCOMPARE(result.offBy3, 0);
}

void tst_Outline::nothingWithoutWidth()
{
    SteppedScene scene(sceneWith("radius: 8; strokeWidth: 0"));
    QVERIFY(scene.isValid());
    if (!scene.drawsShaders())
        QSKIP("A ShaderEffect is not drawn by the software renderer.");
    QImage image;
    QVERIFY(grabAtWantedRatio(scene, &image));
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x)
            QCOMPARE(image.pixelColor(x, y), QColor(Qt::white));
    }
}

// One run of the tests for each ratio, each in a process of its own: the scale factor is
// read once, when the program starts. Their output is passed on.
static int runForEachRatio(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    // the screen's own ratio, without a scale factor this program may have been given
    const double given = qEnvironmentVariableIsSet("QT_SCALE_FACTOR")
            ? qEnvironmentVariable("QT_SCALE_FACTOR").toDouble()
            : 1.0;
    const double screen = app.primaryScreen()->devicePixelRatio() / (given > 0.0 ? given : 1.0);
    int failed = 0;
    int skipped = 0;
    for (const int ratio : { 1, 2, 3 }) {
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert(QString::fromLatin1(ratioVariable), QString::number(ratio));
        environment.insert(QStringLiteral("QT_SCALE_FACTOR"),
                           QString::number(ratio / screen, 'g', 17));
        QProcess run;
        run.setProcessEnvironment(environment);
        run.setProcessChannelMode(QProcess::MergedChannels);
        run.start(QCoreApplication::applicationFilePath(), app.arguments().mid(1));
        const bool finished = run.waitForFinished(-1);
        const QByteArray output = run.readAll();
        std::fwrite(output.constData(), 1, size_t(output.size()), stdout);
        std::fflush(stdout);
        if (!finished || run.exitStatus() != QProcess::NormalExit || run.exitCode() != 0)
            ++failed;
        else if (output.contains("SKIP   : tst_Outline::initTestCase() "))
            ++skipped;
    }
    if (failed == 0 && skipped == 3) {
        allRunsSkipped = true;
        tst_Outline test;
        return QTest::qExec(&test, argc, argv);
    }
    return failed;
}

int main(int argc, char *argv[])
{
    if (!qEnvironmentVariableIsSet(ratioVariable))
        return runForEachRatio(argc, argv);
    return steppedSceneMain<tst_Outline>(argc, argv);
}

#include "tst_outline.moc"
