// SPDX-License-Identifier: BSD-3-Clause
#include "textfield/mouseselection.h"

#include <QtQuick/QQuickItem>
#include <QtGui/QMouseEvent>
#include <QtCore/QEvent>
#include <QtCore/QVariant>

namespace Material3 {

namespace {

// SelectWords of mouseSelectionMode, the same in TextInput and TextEdit
constexpr int selectWords = 1;

} // namespace

MouseSelection::MouseSelection(QObject *parent) : QObject(parent) { }

MouseSelection::~MouseSelection()
{
    setEditor(nullptr);
}

void MouseSelection::setEditor(QQuickItem *editor)
{
    if (m_editor == editor)
        return;
    restoreMode();
    if (m_editor)
        m_editor->removeEventFilter(this);
    m_editor = editor;
    if (m_editor)
        m_editor->installEventFilter(this);
    emit editorChanged();
}

void MouseSelection::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    if (!enabled) {
        restoreMode();
        m_down = false;
        setDragging(false);
    }
    emit enabledChanged();
}

void MouseSelection::setDragging(bool dragging)
{
    if (m_dragging == dragging)
        return;
    m_dragging = dragging;
    emit draggingChanged();
}

void MouseSelection::restoreMode()
{
    if (m_savedMode >= 0 && m_editor)
        m_editor->setProperty("mouseSelectionMode", m_savedMode);
    m_savedMode = -1;
}

bool MouseSelection::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_editor || !m_enabled)
        return false;
    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton)
            break;
        m_down = true;
        if (mouse->modifiers() & Qt::ShiftModifier) {
            emit shiftPressed(mouse->position(), m_editor->property("selectionStart").toInt(),
                              m_editor->property("selectionEnd").toInt(),
                              m_editor->property("cursorPosition").toInt(),
                              m_editor->hasActiveFocus());
        }
        break;
    }
    case QEvent::MouseButtonDblClick: {
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton)
            break;
        m_down = true;
        if (m_savedMode < 0) {
            m_savedMode = m_editor->property("mouseSelectionMode").toInt();
            m_editor->setProperty("mouseSelectionMode", selectWords);
        }
        break;
    }
    case QEvent::MouseMove: {
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        if (m_down && (mouse->buttons() & Qt::LeftButton)) {
            setDragging(true);
            emit dragged(m_editor->mapToScene(mouse->position()));
        }
        break;
    }
    case QEvent::MouseButtonRelease: {
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton)
            break;
        m_down = false;
        restoreMode();
        if (m_dragging) {
            setDragging(false);
            emit dragEnded();
        }
        break;
    }
    default:
        break;
    }
    return false;
}

} // namespace Material3
