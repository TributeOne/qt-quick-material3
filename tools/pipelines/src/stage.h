// SPDX-License-Identifier: BSD-3-Clause

#ifndef MATERIAL3_PIPELINES_STAGE_H
#define MATERIAL3_PIPELINES_STAGE_H

#include "animationdriver.h"

#include <QtCore/QSize>
#include <QtGui/QImage>
#include <QtQuick/QQuickRenderControl>
#include <QtQuick/QQuickWindow>

#include <memory>

QT_BEGIN_NAMESPACE
class QPointingDevice;
QT_END_NAMESPACE

// A window that is never shown: Qt Quick draws it with Metal into a texture of the format a
// window on the screen has. The events go to it as a window system would send them, and it has
// the focus.
class Stage
{
public:
    // Once, before the first stage: the GPU, as an id<MTLDevice>, or null
    static void *device();

    Stage(QSize size, int samples, StepDriver *driver, QPointingDevice *touchScreen);
    ~Stage();
    Q_DISABLE_COPY_MOVE(Stage)

    bool isValid() const { return m_valid; }
    QQuickWindow *window() { return &m_window; }

    // One picture, if anything has changed since the last one
    void draw();
    // Lets the time of the animations go on, with a picture every sixteenth millisecond
    void advance(int milliseconds);

    // What the last picture shows
    QImage picture() const;

    void press(QPointF position);
    void move(QPointF position);
    void release();
    void hover(QPointF position);
    void leave();
    void key(int key, const QString &text = {});

private:
    void touch(QEventPoint::State state);

    struct Target;

    QQuickRenderControl m_control;
    QQuickWindow m_window;
    std::unique_ptr<Target> m_target;
    StepDriver *m_driver;
    QPointingDevice *m_touchScreen;
    QPointF m_position;
    bool m_down = false;
    bool m_changed = true;
    bool m_valid = false;
};

#endif
