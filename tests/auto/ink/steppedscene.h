// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQuick/QSGRendererInterface>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtGui/QGuiApplication>
#include <QtGui/QImage>
#include <QtGui/QPointerEvent>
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
//
// A press of a control in a real window is given up when another application becomes
// active meanwhile: the application turns inactive, the window loses its activation and
// with it the grab, and the control is no longer pressed. That is a disturbance of the
// test, not a wrong result. A scene watches the application's state from its creation on,
// and a test that presses checks SKIP_IF_ACTIVATION_LOST(scene) after the press and before
// what it asserts about it: the test is skipped, to be run again, instead of failing.
// An application that has not been active yet, as before the first window of the program,
// has lost nothing. Offscreen no other application can take the activation away, so there
// the test fails: a test that is skipped every time would never be missed.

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

// Whether an application that was active has not been so at some moment since
class ActivationWatch
{
public:
    explicit ActivationWatch(Qt::ApplicationState state) { stateChanged(state); }

    void stateChanged(Qt::ApplicationState state)
    {
        if (state == Qt::ApplicationActive)
            m_wasActive = true;
        else if (m_wasActive)
            m_lost = true;
    }
    bool lost() const { return m_lost; }

private:
    bool m_wasActive = false;
    bool m_lost = false;
};

// Whether the window holds a finger's move back. Qt Quick keeps an event in which no finger is
// pressed or lifted until the window's next frame, or until the next press or lift (Qt 6.11.3:
// qquickdeliveryagent.cpp:1675-1700, 1778-1784, 1859-1866), and a frame comes in real time.
// After a cancel it may say so although nothing is held, which costs a frame.
class HeldMoves : public QObject
{
public:
    explicit HeldMoves(QQuickWindow *window)
    {
        window->installEventFilter(this);
        // the window gives the move on before it makes the frame
        connect(window, &QQuickWindow::afterAnimating, this, [this] { m_held = false; });
    }
    bool held() const { return m_held; }

    bool eventFilter(QObject *, QEvent *event) override
    {
        if (event->type() == QEvent::TouchBegin || event->type() == QEvent::TouchUpdate
            || event->type() == QEvent::TouchEnd) {
            const auto states = static_cast<QTouchEvent *>(event)->touchPointStates();
            m_held = !qEnvironmentVariableIsSet("QML_NO_TOUCH_COMPRESSION")
                && !(states & (QEventPoint::Pressed | QEventPoint::Released));
        }
        return false;
    }

private:
    bool m_held = false;
};

class SteppedScene
{
public:
    // The scene is the given QML, an Item; the window is white and as large as the item.
    // An animation that never ends keeps the driver in use, so that it is not stopped and
    // started around the animations a test looks at.
    explicit SteppedScene(const QByteArray &qml)
    {
        m_stateWatch = QObject::connect(qGuiApp, &QGuiApplication::applicationStateChanged,
                                        [this](Qt::ApplicationState state) {
                                            applicationStateChanged(state);
                                        });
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

    ~SteppedScene() { QObject::disconnect(m_stateWatch); }
    SteppedScene(const SteppedScene &) = delete;
    SteppedScene &operator=(const SteppedScene &) = delete;

    bool isValid() const { return m_root && m_keeper; }

    // A new state of the application. Connected to QGuiApplication's signal of the same
    // name; a test of the guard calls it itself.
    void applicationStateChanged(Qt::ApplicationState state) { m_activation.stateChanged(state); }

    // Whether the application stopped being the active one at some moment since the scene
    // was made (see SKIP_IF_ACTIVATION_LOST)
    bool lostActivation() const { return m_activation.lost(); }
    QQuickItem *root() const { return m_root; }

    template <typename T = QQuickItem>
    T *find(const QString &objectName) const
    {
        return m_root->objectName() == objectName ? qobject_cast<T *>(m_root)
                                                  : m_root->findChild<T *>(objectName);
    }

    // Whether the window draws with a graphics API, not with the software renderer, which
    // leaves out a ShaderEffect (it is what the platform plugin offscreen has)
    bool drawsShaders() const
    {
        return m_view.rendererInterface()->graphicsApi() != QSGRendererInterface::Software;
    }

    // Draws a frame, with which the window gives on a move that it held back. No time passes for
    // the animations.
    void frame()
    {
        QSignalSpy frames(&m_view, &QQuickWindow::afterAnimating);
        m_view.update();
        QVERIFY2(!frames.isEmpty() || frames.wait(5000),
                 "The window of the scene draws no frame, is it covered or hidden?");
        QCoreApplication::processEvents();
    }

    // Lets the given time pass for every animation of the scene. A move of a finger that the
    // window holds back is delivered before; one held by a popup's own window is not.
    void step(int milliseconds)
    {
        // a move that is still queued is held back only once it is delivered
        QCoreApplication::processEvents();
        if (m_moves.held())
            frame();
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
    QMetaObject::Connection m_stateWatch;
    ActivationWatch m_activation { QGuiApplication::applicationState() };
    QQuickView m_view;
    HeldMoves m_moves { &m_view };
    QQuickItem *m_root = nullptr;
    std::unique_ptr<QObject> m_keeper;
};

// Ends the test as skipped when the application lost its activation while the scene
// existed, which gives up a press; offscreen as failed (see above)
#define SKIP_IF_ACTIVATION_LOST(scene)                                                        \
    do {                                                                                      \
        if ((scene).lostActivation()) {                                                       \
            if (QGuiApplication::platformName() == QLatin1String("offscreen"))                \
                QFAIL("The application lost the activation offscreen.");                      \
            QSKIP("The application lost the activation during the press; rerun.");            \
        }                                                                                     \
    } while (false)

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
