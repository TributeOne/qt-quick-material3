// SPDX-License-Identifier: BSD-3-Clause
#include "textfield/editorhints.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtGui/QInputMethodQueryEvent>
#include <QtCore/QCoreApplication>

namespace Material3 {

bool addInputMethodHints(QObject *watched, QEvent *event, int hints, QObject *&answering)
{
    if (event->type() != QEvent::InputMethodQuery || answering == watched)
        return false;
    auto *query = static_cast<QInputMethodQueryEvent *>(event);
    if (!(query->queries() & Qt::ImHints))
        return false;
    // The other filters and the item answer first. An event filter that returned false would
    // see its hints replaced by the item's, and one that called the item's event() itself
    // would hide the event from the filters installed before it.
    answering = watched;
    QCoreApplication::sendEvent(watched, event);
    answering = nullptr;
    query->setValue(Qt::ImHints, query->value(Qt::ImHints).toInt() | hints);
    query->accept();
    return true;
}

EditorHints::EditorHints(QObject *parent) : QObject(parent) { }

void EditorHints::setTarget(QQuickItem *target)
{
    if (m_target == target)
        return;
    watch(false);
    m_target = target;
    watch(m_hints != 0);
    emit targetChanged();
}

void EditorHints::setHints(int hints)
{
    if (m_hints == hints)
        return;
    m_hints = hints;
    watch(m_hints != 0);
    // The platform asks again; Qt's plugin for iOS takes the new hints with the next focus
    if (m_target && m_target->hasActiveFocus())
        QGuiApplication::inputMethod()->update(Qt::ImHints);
    emit hintsChanged();
}

void EditorHints::watch(bool watched)
{
    if (!m_target)
        return;
    if (watched)
        m_target->installEventFilter(this);
    else
        m_target->removeEventFilter(this);
}

bool EditorHints::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_target)
        return false;
    return addInputMethodHints(watched, event, m_hints, m_answering);
}

} // namespace Material3
