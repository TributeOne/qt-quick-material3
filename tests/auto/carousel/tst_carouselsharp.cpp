// SPDX-License-Identifier: BSD-3-Clause
#include "../checkbox/markpixels.h"

#include <QtCore/QProcess>
#include <QtCore/QProcessEnvironment>

#include <cmath>
#include <cstdio>

// That what is in an item of a CarouselView is as sharp as without the picture its corners are cut
// out of, wherever the carousel lies and at pixel ratios that are no whole number, where a unit is
// no whole number of pixels: drawn by the graphics card without a window (checkbox/markpixels.h).
// The ratio is the process's: the program runs itself once for each one, with QT_SCALE_FACTOR.
class tst_CarouselSharp : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void sharp_data();
    void sharp();
};

static const char ratioVariable[] = "MATERIAL3_CAROUSEL_RATIO";

// 1.25 and 1.5: scaled desktops. 2.625: a phone of 420 dpi. 3: a phone
static constexpr double ratios[] = { 1.25, 1.5, 2.625, 3.0 };

void tst_CarouselSharp::initTestCase()
{
    MarkScene probe("Item { width: 8; height: 8 }");
    QVERIFY(probe.isValid());
    const QImage image = probe.grab();
    if (image.isNull())
        QSKIP("needs a window that draws with the graphics card");
    QCOMPARE(image.devicePixelRatio(), qEnvironmentVariable(ratioVariable).toDouble());
}

void tst_CarouselSharp::sharp_data()
{
    QTest::addColumn<QPointF>("origin");
    QTest::addColumn<double>("width");
    QTest::addColumn<double>("place");

    QTest::newRow("at the edge") << QPointF(0, 0) << 220.0 << 0.0;
    QTest::newRow("inside") << QPointF(10, 10) << 220.0 << 0.0;
    QTest::newRow("inside, scrolled") << QPointF(10, 10) << 220.0 << 40.0;
    QTest::newRow("inside, scrolled by a part of a pixel") << QPointF(10, 10) << 220.0 << 40.2;
    QTest::newRow("between two pixels") << QPointF(10.2, 3.4) << 220.0 << 0.0;
    QTest::newRow("between two pixels, scrolled") << QPointF(10.2, 3.4) << 220.0 << 40.2;
    QTest::newRow("a width between two pixels") << QPointF(10, 10) << 211.3 << 40.2;
}

void tst_CarouselSharp::sharp()
{
    QFETCH(QPointF, origin);
    QFETCH(double, width);
    QFETCH(double, place);
    QImage images[2];
    for (int i = 0; i < 2; ++i) {
        // The window is a whole number of pixels at every ratio: one that is not is itself drawn
        // stretched, by a part of a pixel, and its texts are not where the picture has them
        MarkScene scene("Item { width: 240; height: 80\n"
                        "CarouselView { objectName: \"view\"; height: 60; padding: 0; radius: 20\n"
                        "itemExtent: 100; itemClip: "
                        + QByteArray(i == 0 ? "true" : "false")
                        + "\nRepeater { model: 5\nRectangle { Text { x: 10; y: 22\n"
                          "text: \"Hamburg\"; font.pixelSize: 11 } } } } }");
        QVERIFY(scene.isValid());
        auto *view = scene.find(QStringLiteral("view"));
        view->setWidth(width);
        scene.grab();
        view->setPosition(origin);
        // QQuickWindow::grabWindow() does not tell it. That a window which is shown does, and in
        // time, is in tst_carouselview.cpp (pictureFollowsAPage).
        emit view->window()->afterAnimating();
        view->property("flickable").value<QQuickItem *>()->setProperty("contentX", place);
        images[i] = scene.grab();
    }
    const double ratio = images[0].devicePixelRatio();
    int most = 0;
    int dark = 0;
    // where the edges are straight, and not at them: they are smooth in one and steps in the other
    for (int row = int((origin.y() + 22) * ratio); row < int((origin.y() + 38) * ratio); ++row) {
        for (int column = 0; column < images[0].width(); ++column) {
            const double along = (column + 0.5) / ratio - origin.x();
            const double edge = std::fmod(along + place + 100, 100);
            const double near = 1.5 / ratio;
            if (edge < near || edge > 100 - near || along < near || along > width - near)
                continue;
            const int cut = images[0].pixelColor(column, row).green();
            const int straight = images[1].pixelColor(column, row).green();
            most = std::max(most, std::abs(cut - straight));
            dark += straight < 128;
        }
    }
    QVERIFY2(dark > 40, qPrintable(QString::number(dark)));
    QVERIFY2(most <= 2, qPrintable(QString::number(most)));
}

static int runAtEachRatio(int argc, char *argv[])
{
    const QCoreApplication app(argc, argv);
    int failed = 0;
    for (const double ratio : ratios) {
        const QString text = QString::number(ratio);
        std::printf("ratio %s\n", qPrintable(text));
        std::fflush(stdout);
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert(QLatin1StringView(ratioVariable), text);
        environment.insert(QStringLiteral("QT_SCALE_FACTOR"), text);
        environment.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
        QProcess run;
        run.setProcessEnvironment(environment);
        run.setProcessChannelMode(QProcess::ForwardedChannels);
        run.start(QCoreApplication::applicationFilePath(), QCoreApplication::arguments().mid(1));
        if (!run.waitForFinished(-1) || run.exitStatus() != QProcess::NormalExit
            || run.exitCode() != 0)
            ++failed;
    }
    return failed;
}

int main(int argc, char *argv[])
{
    if (!qEnvironmentVariableIsSet(ratioVariable))
        return runAtEachRatio(argc, argv);
    // not the software renderer that the platform plugin offscreen would get
    QQuickWindow::setSceneGraphBackend(QStringLiteral("rhi"));
    return steppedSceneMain<tst_CarouselSharp>(argc, argv);
}

#include "tst_carouselsharp.moc"
