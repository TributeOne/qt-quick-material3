// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

QT_BEGIN_NAMESPACE
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// The singleton KeptFocus: how a field keeps the focus that an item in its popup was given, such as
// one in the options of an Autocomplete. The inside of the style's controls and not an interface
// for apps.
class KeptFocus : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit KeptFocus(QObject *parent = nullptr);

    // Gives the focus back to the item that had it, before anything heard that it was gone.
    // QQuickItem::forceActiveFocus() goes from the item up, one focus scope after the other, and
    // each step tells what changed (Qt 6.11.3: qquickitem.cpp:5057-5070): in a page with a scope of
    // its own, such as one in a StackView, the first tells the item that it lost the focus. The
    // scopes around it still lead to it; only the outermost lost the focus to the options, so that
    // one alone gets it back.
    Q_INVOKABLE static void giveBack(QQuickItem *item);
};

} // namespace Material3
