// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "../ink/steppedscene.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QColor>
#include <QtCore/QLineF>
#include <QtCore/QRectF>

#include <algorithm>
#include <cmath>

// For the tests that look at a check mark while it draws itself (this part's and the part
// chip's): pictures drawn by the graphics card without a window, at the device pixel ratio
// 3 and at moments of the test's own clock (ink/steppedscene.h), and how much of a picture
// is the mark's color.
//
// The window of such a scene is never shown, and QQuickWindow::grabWindow() draws one that
// is not visible into a texture. So these tests always run with the platform plugin
// offscreen, whose screen has the ratio 1 whatever screens the machine has, and the scale
// factor 3 gives the ratio. With that plugin Qt Quick takes its software renderer unless the
// scene graph's backend is named, which the main function markPixelsMain() does. Where no
// graphics card draws, such a test skips as a whole: SKIP_UNLESS_MARK_PIXELS() in its
// initTestCase.
//
// Each grab of a window that is not shown builds the scene anew, and a shape whose path is
// the same as at the grab before is then not drawn again (Qt 6.11.3), whatever draws it: a
// test grabs only pictures of a mark that has changed. And a program keeps to a few hundred
// grabs: after about 350 of them the pictures of one program came out blank (Qt 6.11.3,
// Metal).

constexpr double markPixelsRatio = 3.0;

class MarkScene
{
public:
    // The scene is the given QML, an Item; the window is white and as large as the item
    explicit MarkScene(const QByteArray &qml)
    {
        m_view.setColor(Qt::white);
        QQmlComponent component(m_view.engine());
        component.setData("import QtQuick\nimport Material3\n" + qml, QUrl());
        m_root = qobject_cast<QQuickItem *>(component.create());
        if (!m_root) {
            qWarning().noquote() << component.errorString();
            return;
        }
        m_view.setContent(QUrl(), nullptr, m_root);
        m_view.resize(m_root->size().toSize());
        step(0);
    }

    bool isValid() const { return m_root; }
    QQuickItem *root() const { return m_root; }

    template <typename T = QQuickItem>
    T *find(const QString &objectName) const
    {
        return m_root->findChild<T *>(objectName);
    }

    // Lets the given time pass for every animation of the scene
    void step(int milliseconds)
    {
        QCoreApplication::processEvents();
        if (milliseconds > 0)
            steppedAnimationDriver()->advanceBy(milliseconds);
        QCoreApplication::processEvents();
    }

    // The scene as the graphics card draws it now, in device pixels; null where none draws
    QImage grab()
    {
        const QImage image = m_view.grabWindow();
        if (m_view.rendererInterface()->graphicsApi() == QSGRendererInterface::Software)
            return {};
        return image.convertToFormat(QImage::Format_ARGB32);
    }

private:
    QQuickView m_view;
    QQuickItem *m_root = nullptr;
};

// Skips the test as a whole where no graphics card draws, and fails at another ratio than 3
#define SKIP_UNLESS_MARK_PIXELS()                                                             \
    do {                                                                                      \
        MarkScene probe("Item { width: 8; height: 8 }");                                      \
        QVERIFY(probe.isValid());                                                             \
        const QImage image = probe.grab();                                                    \
        if (image.isNull())                                                                   \
            QSKIP("needs a window that draws with the graphics card");                        \
        QVERIFY2(qFuzzyCompare(image.devicePixelRatio(), markPixelsRatio),                    \
                 qPrintable(QStringLiteral("The pictures have the device pixel ratio %1, "    \
                                           "not 3.")                                          \
                                    .arg(image.devicePixelRatio())));                         \
    } while (false)

// How much of a rectangle of the scene is the mark's color, in device pixels: the share of
// each pixel on the way from the ground, the color at the given point of the scene, to the
// color of the mark
inline double markInk(const QImage &image, const QRectF &rectangle, const QPointF &groundAt,
                      const QColor &mark)
{
    const QColor ground = image.pixelColor(int(groundAt.x() * markPixelsRatio),
                                           int(groundAt.y() * markPixelsRatio));
    const double way[3] = { double(mark.red() - ground.red()),
                            double(mark.green() - ground.green()),
                            double(mark.blue() - ground.blue()) };
    const double length = way[0] * way[0] + way[1] * way[1] + way[2] * way[2];
    const QRect pixels = QRectF(rectangle.topLeft() * markPixelsRatio,
                                rectangle.size() * markPixelsRatio)
                                 .toAlignedRect()
                                 .intersected(image.rect());
    double sum = 0;
    for (int y = pixels.top(); y <= pixels.bottom(); ++y) {
        for (int x = pixels.left(); x <= pixels.right(); ++x) {
            const QRgb pixel = image.pixel(x, y);
            sum += ((qRed(pixel) - ground.red()) * way[0]
                    + (qGreen(pixel) - ground.green()) * way[1]
                    + (qBlue(pixel) - ground.blue()) * way[2])
                    / length;
        }
    }
    return sum;
}

// The pictures of a check mark that draws itself, one after the other: whether the ink of
// each follows what its strokes have gained in area since the picture before. The source's
// painter strokes a path with antialiased ends (checkbox.dart:779-784; chip.dart:2119-2122),
// so its ink grows with the length. A stroke whose ends are cut hard along the pixels
// advances in whole rows of pixels instead: the end of a stroke that runs at 45 degrees
// gains 0.71 of its width in pixels at once, every 0.71 pixels of its way, and nothing
// between.
class MarkCourse
{
public:
    // The stroke's width, in the scene's units
    explicit MarkCourse(double strokeWidth)
        : m_width(strokeWidth * markPixelsRatio)
    {
    }

    // The next picture: the points of the mark's strokes, two or three, in the scene's units,
    // and its ink. Pictures around the corner are left out, where the two strokes and their
    // join cover each other in part; beyond it the join adds what the strokes share.
    void add(const QList<QPointF> &line, double ink)
    {
        const double firstLength = QLineF(line.at(0), line.at(1)).length() * markPixelsRatio;
        const double secondLength =
                line.size() > 2 ? QLineF(line.at(1), line.at(2)).length() * markPixelsRatio : 0.0;
        if (firstLength < m_width || (line.size() > 2 && secondLength < m_width))
            return;
        const double area = m_width * (firstLength + secondLength);
        Stroke &stroke = line.size() > 2 ? m_second : m_first;
        if (stroke.pictures > 0) {
            stroke.missed = std::max(stroke.missed,
                                     std::abs((ink - stroke.ink) - (area - stroke.area)));
            // the end has moved by a tenth of a pixel or more, and the picture is the same
            if (area - stroke.area >= 0.1 * m_width && ink - stroke.ink < 0.1)
                ++stroke.still;
        }
        stroke.ink = ink;
        stroke.area = area;
        ++stroke.pictures;
    }

    int firstPictures() const { return m_first.pictures; }
    int secondPictures() const { return m_second.pictures; }
    // How many pictures were the same as the one before although the mark's end had moved
    int still() const { return m_first.still + m_second.still; }
    // By how many pixels the ink of a picture missed its gain, at most
    double missed() const { return std::max(m_first.missed, m_second.missed); }
    // What may be missed: half of the row of pixels that a hard end gains at once
    double allowed() const { return m_width * M_SQRT1_2 / 2.0; }

private:
    struct Stroke
    {
        double ink = 0;
        double area = 0;
        double missed = 0;
        int pictures = 0;
        int still = 0;
    };
    double m_width;
    Stroke m_first;
    Stroke m_second;
};

template <typename Test>
int markPixelsMain(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_SCALE_FACTOR", "3");
    // not the software renderer that the platform plugin offscreen would get
    QQuickWindow::setSceneGraphBackend(QStringLiteral("rhi"));
    return steppedSceneMain<Test>(argc, argv);
}
