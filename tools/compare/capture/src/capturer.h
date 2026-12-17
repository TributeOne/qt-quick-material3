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

private slots:
    void traceTarget();

private:
    struct Shot
    {
        QImage picture;
        QJsonObject parts;
    };

    QString run(const SceneEntry &scene, const QString &state, const QString &file, Shot *shot);
    QString write(const SceneEntry &scene, const QString &state, const Shot &shot) const;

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
    bool m_interrupted = false; // the last run() lost the window's focus or its press
};

#endif
