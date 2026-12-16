// SPDX-License-Identifier: BSD-3-Clause
#include "passwordentry.h"

#include "textfield/editorhints.h"

#include <QtGui/QInputMethodEvent>

namespace Material3 {

// TextInput.Password, an enumeration of a private class of Qt's
static constexpr int password = 2;

PasswordEntry::PasswordEntry(QObject *parent) : QObject(parent) { }

void PasswordEntry::watch(QObject *input)
{
    if (input)
        input->installEventFilter(this);
}

bool PasswordEntry::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::InputMethodQuery)
        return false;
    auto *query = static_cast<QInputMethodQueryEvent *>(event);
    if (!(query->queries() & Qt::ImHints) || watched->property("echoMode").toInt() != password)
        return false;
    // the input answers first, and the other filters on it (addInputMethodHints())
    return addInputMethodHints(watched, event, int(Qt::ImhHiddenText), m_answering);
}

} // namespace Material3
