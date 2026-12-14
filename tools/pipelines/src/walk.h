// SPDX-License-Identifier: BSD-3-Clause

#ifndef MATERIAL3_PIPELINES_WALK_H
#define MATERIAL3_PIPELINES_WALK_H

#include "index.h"
#include "pipelinelog.h"
#include "stage.h"

#include <QtCore/QSet>
#include <QtQml/QQmlEngine>

#include <functional>

// What one walk through a scene or a page asked for, in a window of its own
struct Drawing
{
    QString part; // the component of the scene, or the page
    QString where; // everything that says which scene or page it was
    QSet<PipelineLog::Id> atOnce; // in the first picture
    QSet<PipelineLog::Id> later; // only in one after it: states, fades, popups
};

// Draws the scenes of tools/compare and the pages of the gallery, and collects the kinds
class Walk
{
public:
    // pictures is the directory for a picture of each state, at its time point, and of each
    // control of a page, or empty for none
    Walk(int samples, const QString &pictures, StepDriver *driver);
    ~Walk();
    Q_DISABLE_COPY_MOVE(Walk)

    // Text, icons and plain and rounded rectangles: what every app draws from its start
    bool basics();
    // The style's ShaderWarmup alone in a window, whose kinds are those that no part may go
    // beyond. Fails as well when anything of it is to be seen on a white or a black window.
    bool warmup();
    // One scene in one state, and the end of what the state has begun
    bool scene(const SceneEntry &entry, const QString &file, const QString &state,
               const QString &platform, const QString &theme);
    // One page of the gallery, opened from its start page: its controls one after the other,
    // hovered, focused and pressed, with the popups they open. index counts in pageTitles().
    bool page(int index, const QString &platform, const QString &theme);
    QStringList pageTitles();

    const QList<Drawing> &drawings() const { return m_drawings; }

private:
    std::unique_ptr<Stage> stage(QSize size, const QString &platform, const QString &theme);
    // Draws the first picture, then does the rest
    void record(Stage *stage, const QString &part, const QString &where,
                const std::function<void()> &rest);
    void exercise(Stage *stage, QQuickItem *control);
    void keep(Stage *stage, const QString &name);
    bool failed(const QString &what);

    int m_samples;
    QString m_pictures;
    StepDriver *m_driver;
    QPointingDevice *m_touchScreen;
    QQmlEngine m_engine;
    QList<Drawing> m_drawings;
};

#endif
