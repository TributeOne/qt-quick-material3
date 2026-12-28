// SPDX-License-Identifier: BSD-3-Clause

#ifndef MATERIAL3_CAPTURE_CAPTURER_H
#define MATERIAL3_CAPTURE_CAPTURER_H

#include "clipboardkeeper.h"
#include "index.h"

#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QStringList>
#include <QtGui/QImage>
#include <QtQml/QQmlEngine>

#include <functional>
#include <memory>

class QPointingDevice;
class QWindowSystemEventHandler;
class StepDriver;

struct CaptureOptions
{
    QString scenesDir;
    QString outDir;
    QString platform;
    QString theme;
    QString font; // "roboto" or "system"
    bool measuresOnly = false;
};

struct CaptureOutcome
{
    enum Status { Captured, NotImplemented, Failed, Skipped };

    Status status = Captured;
    QString error; // for Failed: what QML or the program reported; for Skipped: why
};

// Captures one state of one scene at a time: a new window, a new host and a
// new scene instance for each, so that nothing of one capture reaches the
// next.
class Capturer : public QObject
{
    Q_OBJECT

public:
    Capturer(const CaptureOptions &options, const Index &index, StepDriver *driver,
             QObject *parent = nullptr);
    ~Capturer() override;

    CaptureOutcome capture(const SceneEntry &scene, const QString &state);

    // The motion of a scene as a series: a picture of the scene at rest, then
    // the scene's trigger, then a picture after every step of the track's
    // clock, under Material 3 Expressive with the track's motion scheme. A
    // track with a gesture has the finger put down and moved first, the first
    // picture taken with the finger down, and the lift as its trigger. The
    // series of an earlier run goes when the capture starts: a capture that
    // fails leaves none.
    CaptureOutcome captureSeries(const TrackEntry &track);

private slots:
    void traceTarget();

private:
    struct Shot
    {
        QImage picture;
        QJsonObject parts;
    };

    struct Series
    {
        QList<QImage> pictures;
        QJsonObject parts; // name -> { "color": "#RRGGBB" }, as the scene marks them
    };

    // One scene in its window (capturer.cpp)
    struct Stage;

    // Runs a capture, again while it was disturbed, and writes it when nothing
    // went wrong. The name is for the message that it is taken again.
    CaptureOutcome attempt(const QString &name, const std::function<QString()> &run,
                           const std::function<QString()> &write);
    // Shows the window and makes the scene in it. An empty m_skipped and an
    // empty result mean that the stage is ready for its first frame.
    QString open(Stage *stage, QSize size, const QString &file, const QString &state,
                 const QVariantMap &hostProperties = {});
    QString run(const SceneEntry &scene, const QString &state, const QString &file, Shot *shot);
    QString write(const SceneEntry &scene, const QString &state, const Shot &shot) const;
    QString runSeries(const TrackEntry &track, const QString &file, Series *series);
    void drag(Stage *stage, const TrackEntry &track);
    QString takeTurn(Stage *stage);
    QString trigger(Stage *stage, const TrackEntry &track);
    QString writeSeries(const TrackEntry &track, const Series &series) const;
    QString seriesDir(const TrackEntry &track) const;

    CaptureOptions m_options;
    Index m_index;
    StepDriver *m_driver;
    QPointingDevice *m_touchScreen;
    // Drops what the desktop reports about the application being active.
    std::unique_ptr<QWindowSystemEventHandler> m_applicationState;
    QQmlEngine m_engine;
    // Saved when the run starts, put back when it ends (tests/shared/clipboardkeeper.h)
    ClipboardKeeper m_clipboard;
    QString m_skipped; // why the last run() did not capture its scene
    QStringList m_warnings;
    QPointer<QObject> m_tracedTarget;
    bool m_reportsDeactivation = false; // the self-test's desktop
    bool m_reportsCovered = false; // the same, with a window that covers this one
    int m_turnTimeoutMs = 60000; // how long another program's window is waited for
    bool m_hadTurn = false;
    QString m_turnError; // why there is no turn for the rest of the run
    // The last run() lost the window's focus or its press, or the window was covered
    bool m_interrupted = false;
};

#endif
