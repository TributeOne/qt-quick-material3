// SPDX-License-Identifier: BSD-3-Clause

#include "capturer.h"

#include "animationdriver.h"

#include <QtCore/QDir>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QMetaEnum>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QTextStream>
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

#include <cmath>
#if __has_include(<execinfo.h>)
#  include <execinfo.h>
#  define MATERIAL3_CAPTURE_BACKTRACE
#endif
#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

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

// "released-<ms>" lifts the pointer this long after it went down.
constexpr int releaseAfterMs = 200;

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
        send([&] { QTest::touchEvent(m_window, m_device).press(0, m_position, m_window); });
    }

    void release()
    {
        if (!m_down)
            return;
        send([&] { QTest::touchEvent(m_window, m_device).release(0, m_position, m_window); });
        m_down = false;
    }

    // The press ended before release() was called.
    bool lost() const { return m_lost; }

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

    QWindow *m_window;
    QPointingDevice *m_device;
    InputGuard *m_guard;
    QMetaObject::Connection m_grabs;
    QPoint m_position;
    bool m_down = false;
    bool m_sending = false; // a grab that ends now ends by the program's event
    bool m_lost = false;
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

} // namespace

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

    // A capture during which another window took the focus, or during which
    // the press ended before the program lifted the touch, is not what the
    // scene looks like in that state. It is taken again, a few times, and
    // fails when it was disturbed every time.
    Shot shot;
    QString error;
    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        if (attempt > 0) {
            QTextStream(stderr) << "material3_capture: " << scene.id << " " << state
                                << " is taken again: " << error << Qt::endl;
        }
        m_warnings.clear();
        m_interrupted = false;
        m_skipped.clear();
        shot = Shot();
        error = run(scene, state, file, &shot);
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
        const QString writeError = write(scene, state, shot);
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

    if (!m_driver->isRunning()) {
        pump();
        if (!m_driver->isRunning())
            return u"the animation driver is not running, time would follow the wall clock"_s;
    }

    // The host is a frameless window of exactly the scene's box: what the
    // window shows is the scene, together with the popups it opens in the
    // window's overlay. The guard drops the input of the real mouse and
    // keyboard, so that they cannot hover, press or type anything while a
    // capture runs.
    QQmlComponent hostComponent(&m_engine);
    hostComponent.loadFromModule("Material3Compare", "Host");
    std::unique_ptr<QObject> hostObject(hostComponent.createWithInitialProperties({
            { u"platform"_s, m_options.platform },
            { u"theme"_s, m_options.theme },
            // Empty is the platform's own family.
            { u"fontFamily"_s, m_options.font == "roboto"_L1 ? u"Roboto"_s : QString() },
    }));
    QQuickWindow *host = qobject_cast<QQuickWindow *>(hostObject.get());
    if (!host)
        return u"the host window could not be created: %1"_s.arg(hostComponent.errorString());
    QQuickWindow &window = *host;
    InputGuard guard(&window);
    // The window never asks the desktop for the keyboard focus; see below.
    window.setFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint
                    | Qt::WindowDoesNotAcceptFocus);
    QSurfaceFormat format = window.format();
    format.setSwapInterval(0);
    window.setFormat(format);
    const QScreen *screen = QGuiApplication::primaryScreen();
    window.setGeometry(QRect(screen ? screen->availableGeometry().topLeft() : QPoint(), entry.size));
    window.show();
    if (!QTest::qWaitForWindowExposed(&window, exposeTimeoutMs))
        return u"the capture window was not exposed (screen locked or asleep?)"_s;
    if (window.size() != entry.size) {
        return u"the window is %1 x %2 instead of %3 x %4"_s.arg(window.width())
                .arg(window.height())
                .arg(entry.size.width())
                .arg(entry.size.height());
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
    guard.holdFrames();

    QString frameError;
    QImage picture;
    // One frame of the scene as it is now. Events are handled before it, and
    // after it too: what a frame starts (a popup's transition, for example)
    // registers with the animation system through the event loop, and has to
    // be there before time moves on, or it would lose the next step.
    const auto frame = [&] {
        pump();
        picture = window.grabWindow();
        if (picture.isNull() && frameError.isEmpty())
            frameError = u"the window could not be grabbed (covered, or the screen is locked?)"_s;
        pump();
    };
    const auto advance = [&](int milliseconds, int step) {
        for (int elapsed = 0; elapsed < milliseconds && frameError.isEmpty(); elapsed += step) {
            m_driver->advanceBy(qMin(step, milliseconds - elapsed));
            frame();
        }
    };

    // An ApplicationWindow has a content item of its own below the window's.
    QQuickItem *content = window.property("contentItem").value<QQuickItem *>();
    if (!content)
        content = window.contentItem();
    if (content->size() != QSizeF(entry.size)) {
        return u"the window's content is %1 x %2 instead of %3 x %4"_s.arg(content->width())
                .arg(content->height())
                .arg(entry.size.width())
                .arg(entry.size.height());
    }

    QQmlComponent component(&m_engine, QUrl::fromLocalFile(file));
    std::unique_ptr<QObject> sceneObject(component.createWithInitialProperties({
            { u"parent"_s, QVariant::fromValue(content) },
            { u"width"_s, entry.size.width() },
            { u"height"_s, entry.size.height() },
            { u"sceneState"_s, state },
            { u"platform"_s, m_options.platform },
            { u"theme"_s, m_options.theme },
    }));
    if (!sceneObject)
        return component.errorString().trimmed();
    QQuickItem *scene = qobject_cast<QQuickItem *>(sceneObject.get());
    if (!scene || scene->metaObject()->indexOfMethod("measure()") < 0)
        return u"the root of %1 is not a Scene"_s.arg(file);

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
    if (!frameError.isEmpty())
        return frameError;
    if (guard.lostFocus()) {
        m_interrupted = true;
        return u"another window took the focus from the capture window during the capture"_s;
    }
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
    if (picture.size() != pixels) {
        return u"the picture is %1 x %2 pixels instead of %3 x %4"_s.arg(picture.width())
                .arg(picture.height())
                .arg(pixels.width())
                .arg(pixels.height());
    }
    shot->picture = picture.convertToFormat(QImage::Format_RGBA8888);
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

    QSaveFile file(dir.filePath(u"qt.png"_s));
    if (!file.open(QIODevice::WriteOnly) || !shot.picture.save(&file, "PNG") || !file.commit())
        return u"cannot write %1: %2"_s.arg(file.fileName(), file.errorString());
    return {};
}
