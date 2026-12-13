// SPDX-License-Identifier: BSD-3-Clause
#include "textfield/composedtext.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtGui/QInputMethodEvent>

namespace Material3 {

void (*ComposedText::commitOnPlatform)() = [] { QGuiApplication::inputMethod()->commit(); };

ComposedText::ComposedText(QObject *parent) : QObject(parent) { }

void ComposedText::commit()
{
    QObject *input = QGuiApplication::focusObject();
    if (!input)
        return;
    QInputMethodQueryEvent query(Qt::ImEnabled);
    QCoreApplication::sendEvent(input, &query);
    if (query.value(Qt::ImEnabled).toBool())
        commitOnPlatform();
}

} // namespace Material3
