// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the order of the parts of its AlertDialog, whose
// actions come last (dialog.dart:922-927).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>

namespace Material3 {

// The order of the parts of the style's Dialog, and nothing an app uses: it may change
// with Dialog.qml at any time. ListTile reads what is in a dimmed tile after it in the same way.
//
// Qt Quick Controls puts a popup's header and footer in front of its other children, and
// assistive technology and the Tab key go through the children in their order. The source
// reads the actions last (dialog.dart:922-927), so Dialog.qml puts its footer after the
// content with stackLast(), and then the background again, which Qt puts last.
//
// stackLast() moves the item in its parent's list of children with
// QQuickItem::stackAfter(), which QML cannot call; taking the item out and giving it its
// parent again would also make it the last child. Either way the background must end up
// last again. Found by test with Qt 6.11.3: with the footer after the background, an
// app's item in the background that reaches beyond the dialog, over the whole window,
// got no presses beyond the dialog; with the background last again, it gets them. An
// app's item in the content got them in both orders. As an explanation only: to skip the
// children of an item that a point lies outside of, Qt notes once per item whether all
// of its children, and theirs, lie within its bounds, and keeps that note
// (QQuickItemPrivate::effectivelyClipsEventHandlingChildren() in qquickitem.cpp of
// qtdeclarative 6.11.0); how it works that out depends on the order of the children.
// The background has z -1 (Qt sets it), so the order of the children does not change
// what is drawn.
class DialogOrder : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit DialogOrder(QObject *parent = nullptr);

    // Makes the item the last child of its parent, without taking it out
    Q_INVOKABLE static void stackLast(QQuickItem *item);
};

} // namespace Material3
