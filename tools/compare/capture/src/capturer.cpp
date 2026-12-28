// SPDX-License-Identifier: BSD-3-Clause

#include "capturer.h"

#include "animationdriver.h"

#include <QtCore/QDir>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QLockFile>
#include <QtCore/QMetaEnum>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QTextStream>
#include <QtCore/QThread>
#include <QtGui/QGuiApplication>
#include <QtGui/QScreen>
#include <QtGui/QSurfaceFormat>
#include <QtQml/QJSValue>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlError>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtTest/QTest>

#include <qpa/qwindowsysteminterface.h>
#include <qpa/qwindowsysteminterface_p.h>
#include <QtGui/private/qguiapplication_p.h>
#include <QtGui/private/qhighdpiscaling_p.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#if __has_include(<execinfo.h>)
#  include <execinfo.h>
#  define MATERIAL3_CAPTURE_BACKTRACE
#endif
#include <memory>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace {

// Animation time moves in steps of this size up to a time point, with a frame
// after each step, like an app that renders a frame every millisecond. A
// frame is what starts an Animator, and what a chained animation reacts to.
constexpr int stepMs = 1;

// A state without a time point is captured settled: this much animation time
// after the state was applied, by which every finite animation has to be
// over. Scenes with endless animations only have states with a time point.
constexpr int settleMs = 3000;
constexpr int settleStepMs = 10;

// The first picture of a series is the scene at rest: after the settle time
// this much more passes, and the picture has to stay as it is.
constexpr int restCheckMs = 100;

// "released-<ms>" lifts the pointer this long after it went down.
constexpr int releaseAfterMs = 200;

// The time of the first event of a gesture, in milliseconds. Its events have
// times of their own, counted from here: Qt takes a time of 0 for no time.
constexpr ulong gestureEpochMs = 1000;

constexpr int maxAttempts = 3;
constexpr int exposeTimeoutMs = 10000;

// console.warn() and console.error() of a scene arrive here, not through
// QQmlEngine::warnings.
QStringList *consoleWarnings = nullptr;
QtMessageHandler previousHandler = nullptr;

void messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    const bool fromConsole = context.category && qstrcmp(context.category, "qml") == 0;
    if (consoleWarnings && fromConsole && (type == QtWarningMsg || type == QtCriticalMsg))
        consoleWarnings->append(message);
    if (previousHandler)
        previousHandler(type, context, message);
}

// MATERIAL3_CAPTURE_TRACE=1 writes what happens to the capture window to
// stderr, each line with the milliseconds of the wall clock since the first.
bool tracing()
{
    static const bool on = qEnvironmentVariableIntValue("MATERIAL3_CAPTURE_TRACE") > 0;
    return on;
}

void trace(const QString &line)
{
    static QElapsedTimer clock;
    if (!clock.isValid())
        clock.start();
    QTextStream(stderr) << "trace " << clock.elapsed() << " ms  " << line << Qt::endl;
}

QString eventName(const QEvent *event)
{
    const char *name = QMetaEnum::fromType<QEvent::Type>().valueToKey(event->type());
    return u"%1%2"_s.arg(name ? QString::fromLatin1(name) : QString::number(event->type()),
                         event->spontaneous() ? u" spontaneous"_s : QString());
}

// Every event to the application, to the capture window and to the target.
class TraceFilter : public QObject
{
public:
    using QObject::QObject;

    QObject *window = nullptr;
    QObject *target = nullptr;

protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        const char *who = object == qApp ? "application"
                : object == window       ? "window"
                : object == target       ? "target"
                                         : nullptr;
        if (who && event->type() != QEvent::MetaCall)
            trace(u"event to %1: %2"_s.arg(QLatin1StringView(who), eventName(event)));
        return false;
    }
};

TraceFilter *traceFilter = nullptr;

void pump()
{
    QCoreApplication::processEvents();
}

double rounded(double value)
{
    return std::round(value * 1000.0) / 1000.0;
}

// Keeps the user's own mouse and keyboard out of the capture window: only
// the input the program synthesizes (inside an Own scope) reaches the scene.
//
// It also keeps the window from rendering by itself once holdFrames() was
// called: the only frames are then the ones the program takes. A frame of the
// window's own, at a moment the display chooses, would let Qt Quick deliver
// what it delivers with a frame (a hover at the place of a touch, for
// example) at that moment.
class InputGuard : public QObject
{
public:
    explicit InputGuard(QWindow *window) : QObject(window) { window->installEventFilter(this); }

    class Own
    {
    public:
        explicit Own(InputGuard *guard) : m_guard(guard) { ++m_guard->m_own; }
        ~Own() { --m_guard->m_own; }
        Q_DISABLE_COPY_MOVE(Own)

    private:
        InputGuard *m_guard;
    };

    void holdFrames() { m_holdFrames = true; }

    // From now on the window has to keep the focus.
    void watchFocus() { m_watchFocus = true; }
    bool lostFocus() const { return m_lostFocus; }

    // From now on the window has to stay exposed. What the desktop covers for a moment only is
    // exposed again when the capture ends, so a loss is remembered.
    void watchExposure(const QWindow *window) { m_watchedExposure = window; }
    bool lostExposure() const { return m_lostExposure; }

protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        const bool dropped = filtered(object, event);
        if (tracing() && event->type() != QEvent::MetaCall) {
            trace(u"guard %1 %2%3"_s.arg(dropped ? u"drops"_s : u"passes"_s, eventName(event),
                                         m_own > 0 ? u" (own)"_s : QString()));
        }
        return dropped;
    }

private:
    bool filtered(QObject *, QEvent *event)
    {
        if (event->type() == QEvent::FocusOut && m_watchFocus)
            m_lostFocus = true;
        // Before the event is dropped below: the window is told its state with this event
        if (event->type() == QEvent::Expose && m_watchedExposure && !m_watchedExposure->isExposed())
            m_lostExposure = true;
        const bool ownFrame = event->type() == QEvent::UpdateRequest
                || event->type() == QEvent::Expose || event->type() == QEvent::Paint;
        if (ownFrame && m_holdFrames)
            return true;
        if (m_own > 0)
            return false;
        switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::Wheel:
        case QEvent::KeyPress:
        case QEvent::KeyRelease:
        case QEvent::NativeGesture:
            return true;
        default:
            return event->isPointerEvent();
        }
    }

    int m_own = 0;
    bool m_holdFrames = false;
    bool m_watchFocus = false;
    bool m_lostFocus = false;
    const QWindow *m_watchedExposure = nullptr;
    bool m_lostExposure = false;
};

// Makes the window forget where it last saw a pointer. Qt Quick hovers what
// lies there again whenever a frame follows a change of the scene.
void forgetPointerPlace(QWindow *window, InputGuard *guard)
{
    const InputGuard::Own own(guard);
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(window, &leave);
}

// The pointer that is down during "pressed-" and "released-": a touch on
// every platform, as on the reference side, so that no hover mixes in.
//
// Qt Quick remembers where a touch was as the place of the mouse, and while
// items change it delivers a hover of the mouse there with a frame: a control
// under the finger can turn hovered. The window is told after each touch event
// that the pointer has left, which forgets the place, so that a touch never
// hovers a control. (A HoverHandler that accepts touch screens still counts
// the finger itself.)
//
// What the press reaches takes a grab of the touch and keeps it until the
// touch is lifted. A grab that ends while the program holds the touch is a
// press that was given up: Qt Quick took the touch away (it does when the
// application stops being the active one), or the scene did. lost() tells.
//
// The touch of a gesture is the same one, with a time for every event (the
// functions that take one): Qt computes a point's velocity from the times of
// its events, and QTest gives an event the time of the wall clock, which is
// another one in every run. An event with a time goes the way QTest sends
// its own, as the platform plugin's report of a touch, with that time.
class Touch
{
public:
    Touch(QWindow *window, QPointingDevice *device, InputGuard *guard)
        : m_window(window), m_device(device), m_guard(guard)
    {
        m_grabs = QObject::connect(
                device, &QPointingDevice::grabChanged, window,
                [this](QObject *, QPointingDevice::GrabTransition transition) {
                    const bool ended = transition == QPointingDevice::UngrabExclusive
                            || transition == QPointingDevice::CancelGrabExclusive
                            || transition == QPointingDevice::UngrabPassive
                            || transition == QPointingDevice::CancelGrabPassive;
                    if (transition == QPointingDevice::GrabExclusive
                        || transition == QPointingDevice::GrabPassive) {
                        m_taken = true;
                    }
                    if (tracing()) {
                        trace(u"touch grab: %1%2"_s.arg(
                                QLatin1StringView(QMetaEnum::fromType<QPointingDevice::GrabTransition>()
                                                          .valueToKey(transition)),
                                m_sending ? u" (own)"_s : QString()));
                    }
                    if (ended && m_down && !m_sending)
                        m_lost = true;
                });
    }
    ~Touch()
    {
        release();
        QObject::disconnect(m_grabs);
    }
    Q_DISABLE_COPY_MOVE(Touch)

    void press(QPoint position)
    {
        m_position = position;
        m_down = true;
        send([&] {
            QTest::touchEvent(m_window, m_device).press(0, m_position.toPoint(), m_window);
        });
    }

    void release()
    {
        if (!m_down)
            return;
        send([&] {
            QTest::touchEvent(m_window, m_device).release(0, m_position.toPoint(), m_window);
        });
        m_down = false;
    }

    void press(QPointF position, ulong time)
    {
        m_position = position;
        m_down = true;
        send([&] { report(QEventPoint::State::Pressed, time); });
    }

    void move(QPointF position, ulong time)
    {
        m_position = position;
        send([&] { report(QEventPoint::State::Updated, time); });
    }

    // Lifts the touch where it is.
    void release(ulong time)
    {
        send([&] { report(QEventPoint::State::Released, time); });
        m_down = false;
    }

    // The press ended before release() was called.
    bool lost() const { return m_lost; }

    // Something took the touch at some time: an item or a pointer handler of
    // the scene began a grab of it.
    bool taken() const { return m_taken; }

private:
    template<typename Event>
    void send(Event event)
    {
        m_sending = true;
        {
            const InputGuard::Own own(m_guard);
            event();
        }
        forgetPlace();
        m_sending = false;
    }

    void forgetPlace() { forgetPointerPlace(m_window, m_guard); }

    // One event of the touch at the time, handled at once: what
    // QTest::touchEvent() does, which takes the time from the wall clock
    // (Qt 6.11.3: qtestsupport_gui.cpp, QTouchEventSequence::commit();
    // qwindowsysteminterface.cpp, qt_handleTouchEventv2()).
    void report(QEventPoint::State state, ulong time)
    {
        QWindowSystemInterface::TouchPoint point;
        point.id = 0;
        point.state = state;
        point.pressure = state == QEventPoint::State::Released ? 0 : 1;
        QRectF area;
        area.moveCenter(m_window->mapToGlobal(m_position));
        point.area = QHighDpi::toNativePixels(area, m_window);
        QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(
                m_window, time, m_device, { point });
    }

    QWindow *m_window;
    QPointingDevice *m_device;
    InputGuard *m_guard;
    QMetaObject::Connection m_grabs;
    QPointF m_position;
    bool m_down = false;
    bool m_sending = false; // a grab that ends now ends by the program's event
    bool m_lost = false;
    bool m_taken = false;
};

// Keeps the desktop's word on whether the application is the active one away
// from Qt. The platform plugin reports the application as inactive whenever
// another application is activated, and Qt Quick then takes every held
// pointer away from its item: a press would end in the middle of a capture,
// at a moment the desktop chooses. No event reaches the window on that way,
// so the InputGuard cannot stop it; the reports are dropped where the plugin
// hands them to Qt. Inside the process the application is the active one from
// start to end, as the capture window has the focus from start to end.
class ApplicationStateGuard : public QWindowSystemEventHandler
{
public:
    ApplicationStateGuard()
    {
        QWindowSystemInterface::handleApplicationStateChanged<
                QWindowSystemInterface::SynchronousDelivery>(Qt::ApplicationActive);
        QWindowSystemInterfacePrivate::installWindowSystemEventHandler(this);
    }
    ~ApplicationStateGuard() override
    {
        QWindowSystemInterfacePrivate::removeWindowSystemEventhandler(this);
    }
    Q_DISABLE_COPY_MOVE(ApplicationStateGuard)

    bool sendEvent(QWindowSystemInterfacePrivate::WindowSystemEvent *event) override
    {
        if (event->type == QWindowSystemInterfacePrivate::ApplicationStateChanged) {
            if (tracing()) {
                const auto *change = static_cast<
                        QWindowSystemInterfacePrivate::ApplicationStateChangedEvent *>(event);
                trace(u"the desktop reports application state %1: dropped"_s.arg(
                        int(change->newState)));
            }
            return true;
        }
        return QWindowSystemEventHandler::sendEvent(event);
    }
};

// Turns what Scene.measure() returned into the "parts" of a measure file.
//
// At a time point (clip is set) a part is what is inside the scene's box, as
// on the reference side: on its way in, a part may still be partly outside
// (a snack bar rising from the bottom edge), and what is measured is what is
// seen. A part that is not in the scene at all is an error then. The baseline
// of a text part stays where the line has it. In a settled state nothing is
// clipped.
QString readParts(const QVariant &measured, QSizeF scene, bool clip, QJsonObject *parts)
{
    QVariant plain = measured;
    if (plain.metaType() == QMetaType::fromType<QJSValue>())
        plain = plain.value<QJSValue>().toVariant();
    const QVariantMap map = plain.toMap();
    for (auto it = map.cbegin(); it != map.cend(); ++it) {
        const QVariantMap part = it.value().toMap();
        const QString kind = part.value(u"kind"_s).toString();
        if (kind != "surface"_L1 && kind != "text"_L1 && kind != "icon"_L1)
            return u"part \"%1\" was not made with surface(), text() or icon()"_s.arg(it.key());
        const QVariantList rect = part.value(u"rect"_s).toList();
        QList<double> numbers;
        for (const QVariant &number : rect) {
            if (!std::isfinite(number.toDouble()))
                return u"part \"%1\" has no finite rectangle"_s.arg(it.key());
            numbers.append(number.toDouble());
        }
        if (numbers.size() != 4)
            return u"part \"%1\" has no rectangle"_s.arg(it.key());
        if (clip) {
            const double left = numbers.at(0);
            const double top = numbers.at(1);
            const double right = left + numbers.at(2);
            const double bottom = top + numbers.at(3);
            // Touching the scene's edge from outside is not being in it.
            if (right <= 0 || left >= scene.width() || bottom <= 0 || top >= scene.height()) {
                return u"part \"%1\" at %2, %3, %4 x %5 is outside the scene of %6 x %7"_s
                        .arg(it.key())
                        .arg(rounded(left))
                        .arg(rounded(top))
                        .arg(rounded(numbers.at(2)))
                        .arg(rounded(numbers.at(3)))
                        .arg(scene.width())
                        .arg(scene.height());
            }
            numbers[0] = qMax(left, 0.0);
            numbers[1] = qMax(top, 0.0);
            numbers[2] = qMin(right, scene.width()) - numbers.at(0);
            numbers[3] = qMin(bottom, scene.height()) - numbers.at(1);
        }
        QJsonArray box;
        for (const double number : std::as_const(numbers))
            box.append(rounded(number));
        QJsonObject entry { { "kind"_L1, kind }, { "rect"_L1, box } };
        if (kind == "text"_L1)
            entry.insert("baseline"_L1, rounded(part.value(u"baseline"_s).toDouble()));
        parts->insert(it.key(), entry);
    }
    return {};
}

QString writeFile(const QString &path, const QByteArray &content)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(content) != content.size() || !file.commit())
        return u"cannot write %1: %2"_s.arg(path, file.errorString());
    return {};
}

QString writePicture(const QString &path, const QImage &picture)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || !picture.save(&file, "PNG") || !file.commit())
        return u"cannot write %1: %2"_s.arg(path, file.errorString());
    return {};
}

// Turns the "markers" of a scene into the "parts" of a series: the color each
// part is drawn in, by which the pictures are measured. They have to be the
// colors of the track, which the original's side is measured by: a part in
// another color would be looked for in vain.
QString readMarkers(const QQuickItem *scene, const QJsonObject &expected, QJsonObject *parts)
{
    QVariant markers = scene->property("markers");
    if (markers.metaType() == QMetaType::fromType<QJSValue>())
        markers = markers.value<QJSValue>().toVariant();
    const QVariantMap map = markers.toMap();
    for (auto it = map.cbegin(); it != map.cend(); ++it) {
        const QString color = markerColor(it.value().toString());
        if (color.isEmpty())
            return u"marker \"%1\" is no color of the form #RRGGBB"_s.arg(it.key());
        parts->insert(it.key(), QJsonObject { { "color"_L1, color } });
    }
    if (parts->isEmpty())
        return u"the scene declares no markers, the colors its parts are drawn in"_s;
    const auto listed = [](const QJsonObject &parts) {
        QStringList list;
        for (auto it = parts.constBegin(); it != parts.constEnd(); ++it) {
            list.append(it.key() + u' '
                        + markerColor(it.value().toObject().value("color"_L1).toString()));
        }
        return list.join(u", "_s);
    };
    if (listed(*parts) != listed(expected)) {
        return u"the scene marks %1, the track %2: a part has one color on both sides"_s
                .arg(listed(*parts), listed(expected));
    }
    return {};
}

} // namespace

// One scene in its window, from the moment the window is shown until the
// capture is over. Time moves by the animation driver alone, and the only
// frames are the ones taken here.
struct Capturer::Stage
{
    // Declared first: released when the window is gone.
    std::unique_ptr<QLockFile> turn;
    // Declared in this order: the scene goes before the guard and the window.
    std::unique_ptr<QObject> hostObject;
    QQuickWindow *window = nullptr;
    std::unique_ptr<InputGuard> guard;
    std::unique_ptr<QObject> sceneObject;
    QQuickItem *scene = nullptr;
    QString frameError;
    QImage picture; // the last frame
    bool reportsCovered = false; // for the self-test, see advance()
    // The finger of a gesture. Declared last: it is lifted before the scene goes.
    std::unique_ptr<Touch> touch;

    // One frame of the scene as it is now. Events are handled before it, and
    // after it too: what a frame starts (a popup's transition, for example)
    // registers with the animation system through the event loop, and has to
    // be there before time moves on, or it would lose the next step.
    void frame()
    {
        pump();
        picture = window->grabWindow();
        if (picture.isNull() && frameError.isEmpty())
            frameError = u"the window could not be grabbed (covered, or the screen is locked?)"_s;
        pump();
    }

    void advance(StepDriver *driver, int milliseconds, int step)
    {
        for (int elapsed = 0; elapsed < milliseconds && frameError.isEmpty(); elapsed += step) {
            driver->advanceBy(qMin(step, milliseconds - elapsed));
            if (std::exchange(reportsCovered, false)) {
                // What Qt is told of a window that another one covers for a moment. Qt asks
                // the window of the platform plugin whether it is exposed and not the region,
                // and this one is: so the report says itself that it is not.
                const QRect all(QPoint(), window->size());
                QWindowSystemInterfacePrivate::ExposeEvent covered(window, QRegion());
                covered.isExposed = false;
                QGuiApplicationPrivate::processWindowSystemEvent(&covered);
                QWindowSystemInterfacePrivate::ExposeEvent uncovered(window, all);
                uncovered.isExposed = true;
                QGuiApplicationPrivate::processWindowSystemEvent(&uncovered);
            }
            frame();
        }
    }

    // Why the capture is not what the scene looks like: empty when nothing disturbed it. A
    // component may show a change at once where nobody sees it, and a covered window is that.
    QString disturbance() const
    {
        if (guard->lostExposure()) {
            return u"the capture window was covered during the capture: for a while it was not "
                    "exposed on the desktop"_s;
        }
        if (guard->lostFocus()) {
            return u"another window took the focus from the capture window during the "
                    "capture"_s;
        }
        return {};
    }
};

Capturer::Capturer(const CaptureOptions &options, const Index &index, StepDriver *driver,
                   QObject *parent)
    : QObject(parent),
      m_options(options),
      m_index(index),
      m_driver(driver),
      m_touchScreen(QTest::createTouchDevice()),
      m_applicationState(std::make_unique<ApplicationStateGuard>())
{
    connect(&m_engine, &QQmlEngine::warnings, this, [this](const QList<QQmlError> &warnings) {
        for (const QQmlError &warning : warnings)
            m_warnings.append(warning.toString());
    });
    consoleWarnings = &m_warnings;
    previousHandler = qInstallMessageHandler(messageHandler);
    // For the self-test, see run().
    m_reportsDeactivation =
            qEnvironmentVariable("MATERIAL3_CAPTURE_SELFTEST") == "deactivate-during-press"_L1;
    m_reportsCovered =
            qEnvironmentVariable("MATERIAL3_CAPTURE_SELFTEST") == "cover-during-capture"_L1;
    if (qEnvironmentVariable("MATERIAL3_CAPTURE_SELFTEST") == "short-turn"_L1)
        m_turnTimeoutMs = 500;
    if (tracing()) {
        traceFilter = new TraceFilter(this);
        qApp->installEventFilter(traceFilter);
        connect(qGuiApp, &QGuiApplication::focusWindowChanged, this, [](QWindow *window) {
            trace(u"focus window is now %1"_s.arg(
                    window ? QString::fromLatin1(window->metaObject()->className()) : u"null"_s));
        });
        connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
                [](Qt::ApplicationState state) {
                    trace(u"application state is now %1"_s.arg(int(state)));
                });
    }
}

void Capturer::traceTarget()
{
    if (!m_tracedTarget)
        return;
    const bool pressed = m_tracedTarget->property("pressed").toBool();
    trace(u"target: pressed %1, down %2, at %3 ms of animation time"_s
                  .arg(pressed)
                  .arg(m_tracedTarget->property("down").toBool())
                  .arg(m_driver->elapsed()));
#ifdef MATERIAL3_CAPTURE_BACKTRACE
    if (!pressed) {
        void *frames[48];
        backtrace_symbols_fd(frames, backtrace(frames, 48), 2);
    }
#endif
}

Capturer::~Capturer()
{
    qInstallMessageHandler(previousHandler);
    consoleWarnings = nullptr;
    delete m_touchScreen;
}

CaptureOutcome Capturer::capture(const SceneEntry &scene, const QString &state)
{
    const QString file = QDir(m_options.scenesDir).filePath(scene.id + ".qml"_L1);
    if (!QFileInfo::exists(file))
        return { CaptureOutcome::NotImplemented, {} };

    Shot shot;
    return attempt(
            scene.id + u' ' + state,
            [&] {
                shot = Shot();
                return run(scene, state, file, &shot);
            },
            [&] { return write(scene, state, shot); });
}

CaptureOutcome Capturer::captureSeries(const TrackEntry &track)
{
    // Nothing of an earlier series stays, whatever becomes of this capture.
    // The header goes first: a series with its header is a whole one, also
    // when the program is stopped right here.
    const QDir dir(seriesDir(track));
    QStringList earlier = dir.entryList({ u"frame_????.png"_s }, QDir::Files);
    if (dir.exists(u"series.json"_s))
        earlier.prepend(u"series.json"_s);
    for (const QString &name : std::as_const(earlier)) {
        if (!QFile::remove(dir.filePath(name))) {
            return { CaptureOutcome::Failed,
                     u"cannot remove %1 of an earlier run"_s.arg(dir.filePath(name)) };
        }
    }

    const QString file = QDir(m_options.scenesDir).filePath(track.id + ".qml"_L1);
    if (!QFileInfo::exists(file))
        return { CaptureOutcome::NotImplemented, {} };

    Series series;
    return attempt(
            track.id + u' ' + track.motionScheme,
            [&] {
                series = Series();
                return runSeries(track, file, &series);
            },
            [&] { return writeSeries(track, series); });
}

CaptureOutcome Capturer::attempt(const QString &name, const std::function<QString()> &run,
                                 const std::function<QString()> &write)
{
    // A capture during which another window took the focus or covered the
    // capture window, or during which the press ended before the program
    // lifted the touch, is not what the scene looks like in that state. It is
    // taken again, a few times, and fails when it was disturbed every time.
    QString error;
    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        if (attempt > 0) {
            QTextStream(stderr) << "material3_capture: " << name << " is taken again: " << error
                                << Qt::endl;
        }
        m_warnings.clear();
        m_interrupted = false;
        m_skipped.clear();
        error = run();
        if (!m_interrupted)
            break;
    }
    if (!m_skipped.isEmpty()) {
        m_warnings.clear();
        return { CaptureOutcome::Skipped, std::exchange(m_skipped, QString()) };
    }
    QStringList problems;
    if (!error.isEmpty())
        problems.append(error);
    // A warning makes the capture fail even when a picture came out of it.
    problems.append(m_warnings);
    m_warnings.clear();
    if (problems.isEmpty()) {
        const QString writeError = write();
        if (!writeError.isEmpty())
            problems.append(writeError);
    }
    if (problems.isEmpty())
        return { CaptureOutcome::Captured, {} };
    return { CaptureOutcome::Failed, problems.join(u'\n') };
}

QString Capturer::run(const SceneEntry &entry, const QString &state, const QString &file,
                      Shot *shot)
{
    // "<name>-<4 digits>" is a time point: the capture is taken that many
    // milliseconds after the state was applied. "pressed" and "released" are
    // applied by the program, every other name by the scene when it is created.
    static const QRegularExpression timed(u"^(.+)-(\\d{4})$"_s);
    const QRegularExpressionMatch timedMatch = timed.match(state);
    const bool pressed = timedMatch.captured(1) == "pressed"_L1;
    const bool released = timedMatch.captured(1) == "released"_L1;
    if (!timedMatch.hasMatch() && (state.startsWith("pressed-"_L1) || state.startsWith("released-"_L1)))
        return u"state \"%1\": the time needs four digits, as in pressed-0150"_s.arg(state);
    const bool hoveredFocused = state == "hovered_focused"_L1;
    const bool hovered = hoveredFocused || state == "hovered"_L1;
    const bool focused = hoveredFocused || state == "focused"_L1;

    Stage stage;
    const QString openError = open(&stage, entry.size, file, state);
    if (!openError.isEmpty() || !m_skipped.isEmpty())
        return openError;
    QQuickWindow &window = *stage.window;
    InputGuard &guard = *stage.guard;
    QQuickItem *scene = stage.scene;
    const QString &frameError = stage.frameError;
    const auto frame = [&] { stage.frame(); };
    const auto advance = [&](int milliseconds, int step) {
        stage.advance(m_driver, milliseconds, step);
    };

    // Declared after the scene: the pointer is lifted before the scene goes.
    Touch touch(&window, m_touchScreen, &guard);

    // The new window may have been told that the pointer is over it, at the
    // place the capture before this one left it.
    forgetPointerPlace(&window, &guard);
    frame();

    QQuickItem *target = scene->property("target").value<QQuickItem *>();
    if ((hovered || focused || pressed || released) && !target)
        return u"state \"%1\" needs the scene's target"_s.arg(state);
    if (tracing()) {
        trace(u"capture of %1 %2 begins, at %3 ms of animation time"_s.arg(entry.id, state)
                      .arg(m_driver->elapsed()));
        traceFilter->window = &window;
        traceFilter->target = target;
        m_tracedTarget = target;
        if (target && target->metaObject()->indexOfSignal("pressedChanged()") >= 0) {
            connect(target, SIGNAL(pressedChanged()), this, SLOT(traceTarget()));
            connect(target, SIGNAL(downChanged()), this, SLOT(traceTarget()));
        }
    }
    // The center of an item in the window, which is where an item inside a
    // popup of the window is too.
    const auto centerOf = [](const QQuickItem *item) {
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    };
    // Qt drops a mouse move that does not change the position, and the
    // capture before this one may have left the pointer right here. So the
    // pointer comes in from outside the window.
    const auto moveMouseTo = [&](QPoint position) {
        const InputGuard::Own own(&guard);
        QTest::mouseMove(&window, QPoint(-1, -1));
        QTest::mouseMove(&window, position);
    };

    if (focused)
        target->forceActiveFocus(Qt::TabFocusReason);
    if (hovered) {
        moveMouseTo(centerOf(target));
    } else if (pressed || released) {
        // The touch goes down at the target's center, or at the scene's
        // press point, which counts from the target's top left corner.
        QPoint position = centerOf(target);
        QVariant pressPoint = scene->property("pressPoint");
        if (pressPoint.metaType() == QMetaType::fromType<QJSValue>())
            pressPoint = pressPoint.value<QJSValue>().toVariant();
        if (!pressPoint.isNull()) {
            if (pressPoint.metaType() != QMetaType::fromType<QPointF>())
                return u"pressPoint is not a point, as Qt.point(24, 16) is"_s;
            position = target->mapToScene(pressPoint.toPointF()).toPoint();
        }
        if (tracing())
            trace(u"the program puts the touch down"_s);
        touch.press(position);
        if (m_reportsDeactivation) {
            // What the platform plugin reports when another application
            // becomes the active one, on the way the plugin reports it.
            QWindowSystemInterface::handleApplicationStateChanged(Qt::ApplicationActive);
            QWindowSystemInterface::handleApplicationStateChanged(Qt::ApplicationInactive);
        }
        frame();
        if (released) {
            advance(releaseAfterMs, stepMs);
            if (tracing())
                trace(u"the program lifts the touch"_s);
            touch.release();
            frame();
        }
    }
    if (timedMatch.hasMatch())
        advance(timedMatch.captured(2).toInt(), stepMs);
    else
        advance(settleMs, settleStepMs);

    // A settled state of the scene's own may name an item for the mouse to
    // rest on, which the scene has only now: an item of a menu it opened.
    const bool driven = hovered || focused || pressed || released;
    if (!driven && !timedMatch.hasMatch()) {
        if (const auto *pointerTarget = scene->property("pointerTarget").value<QQuickItem *>()) {
            moveMouseTo(centerOf(pointerTarget));
            advance(settleMs, settleStepMs);
        }
    }

    frame();
    if (tracing()) {
        trace(u"capture ends, at %1 ms of animation time"_s.arg(m_driver->elapsed()));
        traceTarget();
    }
    // First: a covered window may be what a frame could not be grabbed for
    if (const QString disturbance = stage.disturbance(); !disturbance.isEmpty()) {
        m_interrupted = true;
        return disturbance;
    }
    if (!frameError.isEmpty())
        return frameError;
    if (touch.lost()) {
        m_interrupted = true;
        return u"the press was given up before the program lifted the touch: the touch was "
                "taken away from what it pressed, by Qt Quick or by the scene itself"_s;
    }
    if (focused && !target->hasActiveFocus())
        return u"the target did not get active focus"_s;

    QVariant measured;
    if (!QMetaObject::invokeMethod(scene, "measure", Q_RETURN_ARG(QVariant, measured)))
        return u"the scene could not be measured"_s;
    const QString partsError =
            readParts(measured, QSizeF(entry.size), timedMatch.hasMatch(), &shot->parts);
    if (!partsError.isEmpty())
        return partsError;

    if (m_options.measuresOnly)
        return {};
    const QSize pixels = entry.size * m_index.dpr;
    const QImage &picture = stage.picture;
    if (picture.size() != pixels) {
        return u"the picture is %1 x %2 pixels instead of %3 x %4"_s.arg(picture.width())
                .arg(picture.height())
                .arg(pixels.width())
                .arg(pixels.height());
    }
    shot->picture = picture.convertToFormat(QImage::Format_RGBA8888);
    return {};
}

// All capture windows stay on top in the same corner of the desktop, so the window of another
// run would cover this one. Runs that overlap, of any build on this computer, take turns: one
// window at a time. Without a desktop there is nothing to wait for.
QString Capturer::takeTurn(Stage *stage)
{
    if (QGuiApplication::platformName() == "offscreen"_L1)
        return {};
    // One wait is enough: what holds the window for that long holds it for the next scene too
    if (!m_turnError.isEmpty())
        return m_turnError;
    // Several times as long as a run that waits sleeps between two tries: it gets its turn
    // between two captures of this one, however many there are
    if (m_hadTurn)
        QThread::sleep(10ms);
    stage->turn = std::make_unique<QLockFile>(
            QDir::temp().filePath(u"material3_capture.window.lock"_s));
    // The lock of a program that is gone is taken over at once. The time is for a file without
    // the number of its program, left by one that ended while it wrote it; no capture takes
    // as long.
    stage->turn->setStaleLockTime(5min);
    QElapsedTimer waited;
    waited.start();
    while (!stage->turn->tryLock()) {
        if (stage->turn->error() != QLockFile::LockFailedError) {
            m_turnError = u"the lock file %1 of the capture window could not be made"_s.arg(
                    stage->turn->fileName());
        } else if (waited.hasExpired(m_turnTimeoutMs)) {
            m_turnError = u"another capture program kept its window open for more than %1 s "
                           "(lock file %2)"_s
                                  .arg(m_turnTimeoutMs / 1000.0)
                                  .arg(stage->turn->fileName());
        }
        if (!m_turnError.isEmpty())
            return m_turnError;
        QThread::sleep(2ms);
    }
    m_hadTurn = true;
    return {};
}

QString Capturer::open(Stage *stage, QSize size, const QString &file, const QString &state,
                       const QVariantMap &hostProperties)
{
    if (!m_driver->isRunning()) {
        pump();
        if (!m_driver->isRunning())
            return u"the animation driver is not running, time would follow the wall clock"_s;
    }

    if (const QString turnError = takeTurn(stage); !turnError.isEmpty())
        return turnError;

    // The host is a frameless window of exactly the scene's box: what the
    // window shows is the scene, together with the popups it opens in the
    // window's overlay. The guard drops the input of the real mouse and
    // keyboard, so that they cannot hover, press or type anything while a
    // capture runs.
    QQmlComponent hostComponent(&m_engine);
    hostComponent.loadFromModule("Material3Compare", "Host");
    QVariantMap properties {
        { u"platform"_s, m_options.platform },
        { u"theme"_s, m_options.theme },
        // Empty is the platform's own family.
        { u"fontFamily"_s, m_options.font == "roboto"_L1 ? u"Roboto"_s : QString() },
    };
    properties.insert(hostProperties);
    stage->hostObject.reset(hostComponent.createWithInitialProperties(properties));
    QQuickWindow *host = qobject_cast<QQuickWindow *>(stage->hostObject.get());
    if (!host)
        return u"the host window could not be created: %1"_s.arg(hostComponent.errorString());
    stage->window = host;
    QQuickWindow &window = *host;
    stage->guard = std::make_unique<InputGuard>(&window);
    InputGuard &guard = *stage->guard;
    // The window never asks the desktop for the keyboard focus; see below.
    window.setFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint
                    | Qt::WindowDoesNotAcceptFocus);
    QSurfaceFormat format = window.format();
    format.setSwapInterval(0);
    window.setFormat(format);
    const QScreen *screen = QGuiApplication::primaryScreen();
    window.setGeometry(QRect(screen ? screen->availableGeometry().topLeft() : QPoint(), size));
    window.show();
    if (!QTest::qWaitForWindowExposed(&window, exposeTimeoutMs))
        return u"the capture window was not exposed (screen locked or asleep?)"_s;
    if (window.size() != size) {
        return u"the window is %1 x %2 instead of %3 x %4"_s.arg(window.width())
                .arg(window.height())
                .arg(size.width())
                .arg(size.height());
    }
    if (!m_options.measuresOnly && window.effectiveDevicePixelRatio() != m_index.dpr) {
        return u"the window's device pixel ratio is %1, captures need %2"_s
                .arg(window.effectiveDevicePixelRatio())
                .arg(m_index.dpr);
    }
    // Items get active focus only in the window that has the focus. Which
    // window that is, the platform plugin tells Qt; here the program tells Qt
    // itself, the way the offscreen plugin answers a request to activate. So
    // the window has the focus for everything inside this process, whichever
    // application is the active one on the desktop, and takes no keyboard
    // focus from it.
    QWindowSystemInterface::handleFocusWindowChanged<QWindowSystemInterface::SynchronousDelivery>(
            &window, Qt::ActiveWindowFocusReason);
    if (QGuiApplication::focusWindow() != &window)
        return u"the capture window did not get the focus inside the program"_s;
    guard.watchFocus();
    guard.watchExposure(&window);
    guard.holdFrames();
    stage->reportsCovered = m_reportsCovered;

    // An ApplicationWindow has a content item of its own below the window's.
    QQuickItem *content = window.property("contentItem").value<QQuickItem *>();
    if (!content)
        content = window.contentItem();
    if (content->size() != QSizeF(size)) {
        return u"the window's content is %1 x %2 instead of %3 x %4"_s.arg(content->width())
                .arg(content->height())
                .arg(size.width())
                .arg(size.height());
    }

    QQmlComponent component(&m_engine, QUrl::fromLocalFile(file));
    stage->sceneObject.reset(component.createWithInitialProperties({
            { u"parent"_s, QVariant::fromValue(content) },
            { u"width"_s, size.width() },
            { u"height"_s, size.height() },
            { u"sceneState"_s, state },
            { u"platform"_s, m_options.platform },
            { u"theme"_s, m_options.theme },
    }));
    if (!stage->sceneObject)
        return component.errorString().trimmed();
    QQuickItem *scene = qobject_cast<QQuickItem *>(stage->sceneObject.get());
    if (!scene || scene->metaObject()->indexOfMethod("measure()") < 0)
        return u"the root of %1 is not a Scene"_s.arg(file);
    stage->scene = scene;

    // The clipboard the scene declares (Scene.qml), before the first frame: what reads it
    // follows its change
    if (scene->metaObject()->indexOfProperty("clipboard") >= 0) {
        const QVariant clipboard = scene->property("clipboard");
        if (clipboard.metaType() != QMetaType::fromType<QString>())
            return u"the scene's clipboard is not a string"_s;
        if (!m_clipboard.usable()) {
            m_skipped = u"the scene needs the clipboard, which is left alone: "_s
                    + m_clipboard.reason();
            return {};
        }
        if (!m_clipboard.apply(clipboard.toString())) {
            m_skipped = u"the scene needs the clipboard, which did not take its text"_s;
            return {};
        }
    }
    return {};
}

QString Capturer::runSeries(const TrackEntry &track, const QString &file, Series *series)
{
    Stage stage;
    const QString openError = open(&stage, track.size, file, u"enabled"_s,
                                   { { u"styleVariant"_s, u"expressive"_s },
                                     { u"motionScheme"_s, track.motionScheme } });
    if (!openError.isEmpty() || !m_skipped.isEmpty())
        return openError;
    const QString markersError = readMarkers(stage.scene, track.parts, &series->parts);
    if (!markersError.isEmpty())
        return markersError;

    const QSize pixels = track.size * m_index.dpr;
    const auto keep = [&]() -> QString {
        if (!stage.frameError.isEmpty())
            return stage.frameError;
        if (stage.picture.size() != pixels) {
            return u"picture %1 is %2 x %3 pixels instead of %4 x %5"_s.arg(series->pictures.size())
                    .arg(stage.picture.width())
                    .arg(stage.picture.height())
                    .arg(pixels.width())
                    .arg(pixels.height());
        }
        series->pictures.append(stage.picture.convertToFormat(QImage::Format_RGBA8888));
        return {};
    };

    forgetPointerPlace(stage.window, stage.guard.get());
    stage.frame();
    // The first picture is the scene at rest, as a state without a time point
    // is: a scene that begins shown (an open sheet) has come in by then. With
    // a gesture the scene is at rest when the finger goes down, and the first
    // picture has the finger down where the gesture left it.
    const bool dragged = !track.gesture.isEmpty();
    stage.advance(m_driver, settleMs, settleStepMs);
    const QImage settled = stage.picture;
    stage.advance(m_driver, restCheckMs, restCheckMs);
    QString error = dragged ? stage.frameError : keep();
    if (error.isEmpty() && stage.picture != settled) {
        error = u"the scene is not at rest after the settle time of %1 ms: its picture still "
                 "changes, and the first picture of a series is the scene before its motion"_s
                        .arg(settleMs);
    }
    if (error.isEmpty() && dragged) {
        drag(&stage, track);
        error = keep();
        // A finger that nothing took did not reach the scene: its pictures
        // would show a scene at rest, which is what a scene that is expected
        // to stand still shows too.
        if (error.isEmpty() && !stage.touch->taken()) {
            error = u"nothing in the scene took the touch of the gesture: no item and no "
                     "pointer handler began a grab of it, at the gesture's points the finger "
                     "reaches nothing"_s;
        }
    }
    if (error.isEmpty())
        error = trigger(&stage, track);
    // A frame at the moment of the trigger, which is not kept: what the
    // trigger starts is under way before time moves, as after a press.
    stage.frame();
    while (error.isEmpty() && series->pictures.size() < track.frames) {
        stage.advance(m_driver, track.stepMs, track.stepMs);
        error = keep();
    }
    if (const QString disturbance = stage.disturbance(); !disturbance.isEmpty()) {
        m_interrupted = true;
        return disturbance;
    }
    if (stage.touch && stage.touch->lost()) {
        m_interrupted = true;
        return u"the touch of the gesture was taken away before the program lifted it, by Qt "
                "Quick or by the scene itself"_s;
    }
    // A scene that is expected to stand still ("still" in its track) has no
    // motion to show; what moves all the same is in its pictures.
    if (error.isEmpty() && !track.still && series->pictures.size() > 1
        && std::all_of(series->pictures.cbegin() + 1, series->pictures.cend(),
                       [&](const QImage &picture) { return picture == series->pictures.first(); })) {
        return u"the scene does not move: no picture differs from the first. Its motion has to "
                "begin %1"_s.arg(dragged ? u"when the finger of the gesture is lifted"_s
                                         : u"when \"triggered\" turns true"_s);
    }
    return error;
}

// The way of a gesture's finger before the first picture: down at the first
// point, then through the others. Between two points the animation time moves
// by the time between them, in steps of the track's clock at most, as the
// original's clock runs its frames while a finger rests, and each event has
// the time of its point: what the scene computes from the times of events and
// what it animates meanwhile see the same clock, as on the original's side. A
// frame follows every step and every event.
void Capturer::drag(Stage *stage, const TrackEntry &track)
{
    stage->touch = std::make_unique<Touch>(stage->window, m_touchScreen, stage->guard.get());
    stage->touch->press(track.gesture.constFirst().position, gestureEpochMs);
    stage->frame();
    for (qsizetype index = 1; index < track.gesture.size(); ++index) {
        const GesturePoint &point = track.gesture.at(index);
        const int passed = point.timeMs - track.gesture.at(index - 1).timeMs;
        stage->advance(m_driver, passed, track.stepMs);
        stage->touch->move(point.position, gestureEpochMs + ulong(point.timeMs));
        stage->frame();
    }
}

// What sets the motion of a series off, after its first picture. Without a
// gesture the scene's "triggered" turns true, a change of state as the
// original's side makes one. With a gesture the finger that drag() left down
// at the gesture's last point is lifted there, at the time of that point, as
// the original's side lifts it: no time passes between the last move and the
// lift.
QString Capturer::trigger(Stage *stage, const TrackEntry &track)
{
    if (!track.gesture.isEmpty()) {
        stage->touch->release(gestureEpochMs + ulong(track.gesture.constLast().timeMs));
        return {};
    }
    if (!stage->scene->setProperty("triggered", true))
        return u"the scene has no property triggered"_s;
    return {};
}

QString Capturer::write(const SceneEntry &scene, const QString &state, const Shot &shot) const
{
    const QString name = u"%1.%2.%3.%4"_s.arg(scene.id, state, m_options.platform, m_options.theme);
    const QDir dir(QDir(m_options.outDir).filePath(name));
    if (!dir.mkpath(u"."_s))
        return u"cannot create %1"_s.arg(dir.path());

    const QJsonObject measures {
        { "schema"_L1, 1 },
        { "scene"_L1, scene.id },
        { "state"_L1, state },
        { "platform"_L1, m_options.platform },
        { "theme"_L1, m_options.theme },
        { "font"_L1, m_options.font },
        { "size"_L1, QJsonArray { scene.size.width(), scene.size.height() } },
        { "dpr"_L1, m_index.dpr },
        { "parts"_L1, shot.parts },
    };
    const QString error =
            writeFile(dir.filePath(u"qt.json"_s), QJsonDocument(measures).toJson());
    if (!error.isEmpty() || m_options.measuresOnly)
        return error;

    return writePicture(dir.filePath(u"qt.png"_s), shot.picture);
}

QString Capturer::seriesDir(const TrackEntry &track) const
{
    return QDir(m_options.outDir).filePath(track.id + u'.' + track.motionScheme);
}

QString Capturer::writeSeries(const TrackEntry &track, const Series &series) const
{
    const QDir dir(seriesDir(track));
    if (!dir.mkpath(u"."_s))
        return u"cannot create %1"_s.arg(dir.path());
    for (qsizetype frame = 0; frame < series.pictures.size(); ++frame) {
        const QString name = u"frame_%1.png"_s.arg(frame, 4, 10, QChar(u'0'));
        const QString error = writePicture(dir.filePath(name), series.pictures.at(frame));
        if (!error.isEmpty())
            return error;
    }
    // Last: a series with its header is a whole one.
    QJsonObject header {
        { "scene"_L1, track.id },
        { "motionScheme"_L1, track.motionScheme },
        { "source"_L1, u"qt"_s },
        { "stepMs"_L1, track.stepMs },
        { "frames"_L1, series.pictures.size() },
        { "dpr"_L1, m_index.dpr },
        { "size"_L1, QJsonArray { track.size.width(), track.size.height() } },
        { "parts"_L1, series.parts },
    };
    // What the track asked for and the program played, for the record.
    if (!track.gesture.isEmpty())
        header.insert("gesture"_L1, track.gestureHeader);
    if (track.still)
        header.insert("still"_L1, true);
    return writeFile(dir.filePath(u"series.json"_s), QJsonDocument(header).toJson());
}
