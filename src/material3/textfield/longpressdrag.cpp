// SPDX-License-Identifier: BSD-3-Clause
#include "textfield/longpressdrag.h"

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtGui/QEventPoint>
#include <QtGui/QMouseEvent>
#include <QtCore/QEvent>

namespace Material3 {

LongPressDrag::LongPressDrag(QObject *parent) : QObject(parent) { }

LongPressDrag::~LongPressDrag()
{
    stop();
}

void LongPressDrag::setEditor(QQuickItem *editor)
{
    if (m_editor == editor)
        return;
    stop();
    m_editor = editor;
    emit editorChanged();
}

void LongPressDrag::hold()
{
    if (!m_editor || !m_editor->window() || m_holding)
        return;
    m_keptMouse = m_editor->keepMouseGrab();
    m_keptTouch = m_editor->keepTouchGrab();
    m_editor->setKeepMouseGrab(true);
    m_editor->setKeepTouchGrab(true);
    m_window = m_editor->window();
    m_window->installEventFilter(this);
    setHolding(true);
}

// A touch: the finger of the long press moves it and its lift ends it; another finger that is
// pressed and lifted while it holds is a tap of its own, and moves nothing (decision 0024).
// The finger is the one that was down when the long press was recognized: the first point
// of the first touch event that is not a press.
void LongPressDrag::touched(const QTouchEvent *touch)
{
    if (m_pointId < 0) {
        for (const QEventPoint &point : touch->points()) {
            if (point.state() != QEventPoint::Pressed) {
                m_pointId = point.id();
                break;
            }
        }
    }
    for (const QEventPoint &point : touch->points()) {
        if (point.id() == m_pointId) {
            if (point.state() == QEventPoint::Released) {
                stop();
                emit ended();
                return;
            }
            if (point.state() == QEventPoint::Updated)
                emit moved(m_editor->mapFromScene(point.position()));
        } else if (point.state() == QEventPoint::Pressed) {
            m_others.append(point.id());
        } else if (point.state() == QEventPoint::Released && m_others.removeOne(point.id())) {
            emit otherTapped();
        }
    }
}

void LongPressDrag::stop()
{
    if (!m_holding)
        return;
    if (m_editor) {
        m_editor->setKeepMouseGrab(m_keptMouse);
        m_editor->setKeepTouchGrab(m_keptTouch);
    }
    if (m_window)
        m_window->removeEventFilter(this);
    m_window = nullptr;
    m_pointId = -1;
    m_others.clear();
    setHolding(false);
}

void LongPressDrag::setHolding(bool holding)
{
    if (m_holding == holding)
        return;
    m_holding = holding;
    emit holdingChanged();
}

bool LongPressDrag::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_window || !m_holding || !m_editor || !event->isPointerEvent())
        return false;
    const auto *pointer = static_cast<const QPointerEvent *>(event);
    if (pointer->points().isEmpty())
        return false;
    if (event->type() == QEvent::TouchBegin || event->type() == QEvent::TouchUpdate) {
        touched(static_cast<const QTouchEvent *>(event));
        return false;
    }
    switch (event->type()) {
    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
    case QEvent::TabletRelease:
    case QEvent::MouseButtonRelease:
        stop();
        emit ended();
        break;
    case QEvent::TabletMove:
    case QEvent::MouseMove:
        // in the window's coordinates, which are the scene's: scenePosition() of an event that
        // has not reached the scene yet is not (offscreen, it was the place on the screen)
        emit moved(m_editor->mapFromScene(pointer->points().constFirst().position()));
        break;
    default:
        break;
    }
    return false;
}

} // namespace Material3
