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
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
        // a second finger ends it at once, with the loupe and the floating cursor, where
        // endsOnSecondFinger: native on iOS (decision 0024)
        if (m_endsOnSecondFinger && pointer->pointCount() > 1) {
            stop();
            emit canceled();
            emit ended();
            break;
        }
        emit moved(m_editor->mapFromScene(pointer->points().constFirst().position()));
        break;
    case QEvent::TabletMove:
    case QEvent::MouseMove:
        // in the window's coordinates, which are the scene's: scenePosition() of an event that
        // has not reached the scene yet is not (offscreen, it was the place on the screen)
        emit moved(m_editor->mapFromScene(pointer->points().constFirst().position()));
        break;
    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
    case QEvent::TabletRelease:
    case QEvent::MouseButtonRelease:
        stop();
        emit ended();
        break;
    default:
        break;
    }
    return false;
}

} // namespace Material3
