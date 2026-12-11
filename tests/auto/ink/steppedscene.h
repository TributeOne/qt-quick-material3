// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtTest/QTest>
#include <QtGui/QGuiApplication>
#include <QtGui/QImage>
#include <QtCore/QAnimationDriver>

#include <memory>

// For the tests that look at pixels at a moment: a scene in a window whose animations do
// not run by themselves. Time passes when a test says so, in whole milliseconds, so that
// "100 ms after the press" is that exactly, on every machine and under every load. It is
// done the way Qt's own example of rendering off screen does it, with an animation driver
// of the program (doc.qt.io/qt-6/qtquick-rendercontrol-rendercontrol-rhi-example.html).
//
// A test program that uses it has the main function steppedSceneMain(), which chooses the
// render loop that draws in the thread of the program and installs the driver before the
// first window.

class SteppedAnimationDriver : public QAnimationDriver
{
public:
    void advanceBy(int milliseconds)
    {
        m_elapsed += milliseconds;
        advanceAnimation();
    }
    qint64 elapsed() const override { return m_elapsed; }

private:
    qint64 m_elapsed = 0;
};

inline SteppedAnimationDriver *&steppedAnimationDriver()
{
    static SteppedAnimationDriver *driver = nullptr;
    return driver;
}

class SteppedScene
{
public:
    // The scene is the given QML, an Item; the window is white and as large as the item.
    // An animation that never ends keeps the driver in use, so that it is not stopped and
    // started around the animations a test looks at.
    explicit SteppedScene(const QByteArray &qml)
    {
        m_view.setColor(Qt::white);
        m_view.setFlag(Qt::FramelessWindowHint);
        QQmlComponent component(m_view.engine());
        component.setData("import QtQuick\nimport Material3\n" + qml, QUrl());
        m_root = qobject_cast<QQuickItem *>(component.create());
        if (!m_root) {
            qWarning().noquote() << component.errorString();
            return;
        }
        m_view.setContent(QUrl(), nullptr, m_root);
        m_view.resize(m_root->size().toSize());

        QQmlComponent keeper(m_view.engine());
        keeper.setData("import QtQuick\nNumberAnimation { property real value\n"
                       "target: this; property: \"value\"; from: 0; to: 1; duration: 1000\n"
                       "loops: Animation.Infinite; running: true }",
                       QUrl());
        m_keeper.reset(keeper.create());

        m_view.show();
        if (!QTest::qWaitForWindowExposed(&m_view))
            qWarning("The window of the scene was not exposed.");
        step(0);
    }

    bool isValid() const { return m_root && m_keeper; }
    QQuickItem *root() const { return m_root; }

    template <typename T = QQuickItem>
    T *find(const QString &objectName) const
    {
        return m_root->objectName() == objectName ? qobject_cast<T *>(m_root)
                                                  : m_root->findChild<T *>(objectName);
    }

    // Lets the given time pass for every animation of the scene
    void step(int milliseconds)
    {
        // animations that were started since the last step register themselves here
        QCoreApplication::processEvents();
        if (milliseconds > 0)
            steppedAnimationDriver()->advanceBy(milliseconds);
        QCoreApplication::processEvents();
    }

    // The window as it is drawn now, in pixels of the screen
    QImage grab() { return m_view.grabWindow().convertToFormat(QImage::Format_ARGB32); }

    // The color at a point of the scene, given in its own units
    static QColor colorAt(const QImage &image, qreal x, qreal y)
    {
        const qreal ratio = image.devicePixelRatio();
        return image.pixelColor(qBound(0, int(x * ratio), image.width() - 1),
                                qBound(0, int(y * ratio), image.height() - 1));
    }

private:
    QQuickView m_view;
    QQuickItem *m_root = nullptr;
    std::unique_ptr<QObject> m_keeper;
};

template <typename Test>
int steppedSceneMain(int argc, char *argv[])
{
    qputenv("QSG_RENDER_LOOP", "basic");
    QGuiApplication app(argc, argv);
    SteppedAnimationDriver driver;
    driver.install();
    steppedAnimationDriver() = &driver;
    Test test;
    return QTest::qExec(&test, argc, argv);
}
