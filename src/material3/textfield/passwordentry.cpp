// SPDX-License-Identifier: BSD-3-Clause
#include "passwordentry.h"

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
    // the input answers first
    watched->event(event);
    query->setValue(Qt::ImHints, query->value(Qt::ImHints).toInt() | int(Qt::ImhHiddenText));
    return true;
}

} // namespace Material3
