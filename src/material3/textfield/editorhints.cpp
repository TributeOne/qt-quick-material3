// SPDX-License-Identifier: BSD-3-Clause
#include "textfield/editorhints.h"

#include <QtGui/QInputMethodQueryEvent>
#include <QtCore/QCoreApplication>

#include <utility>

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
    if (m_target) {
        disconnect(m_target, SIGNAL(inputMethodHintsChanged()), this, SLOT(targetHintsChanged()));
        const int app = targetHints() & ~m_added;
        const int hints = std::exchange(m_hints, 0);
        apply(app);
        m_hints = hints;
    }
    m_target = target;
    m_added = 0;
    if (m_target) {
        connect(m_target, SIGNAL(inputMethodHintsChanged()), this, SLOT(targetHintsChanged()));
        apply(targetHints());
    }
    emit targetChanged();
}

void EditorHints::setHints(int hints)
{
    if (m_hints == hints)
        return;
    m_hints = hints;
    if (m_target)
        apply(targetHints() & ~m_added);
    emit hintsChanged();
}

// The app wrote the property: what it has now is all its own
void EditorHints::targetHintsChanged()
{
    if (!m_writing)
        apply(targetHints());
}

int EditorHints::targetHints() const
{
    return int(m_target->property("inputMethodHints").value<Qt::InputMethodHints>());
}

void EditorHints::apply(int app)
{
    m_added = m_hints & ~app;
    const int hints = app | m_hints;
    if (hints == targetHints())
        return;
    // The input tells the platform itself (Qt 6.11.3: qquicktextinput.cpp,
    // qquicktextedit.cpp, setInputMethodHints()); Qt's plugin for iOS takes them with the next
    // focus. A write from C++ leaves a binding of the app in place.
    m_writing = true;
    m_target->setProperty("inputMethodHints", QVariant::fromValue(Qt::InputMethodHints(hints)));
    m_writing = false;
}

} // namespace Material3
