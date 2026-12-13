// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the layout of
// its ListBody, the render object RenderListBody (rendering/list_body.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "wrap/childlayout.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QPointer>

#include <utility>

namespace Material3 {

// The rows of a SimpleDialog: one below the other, each as wide as this item and as high as it
// is at that width. The implicit width is that of the widest. Not for apps.
//
// With a mask (a NoPointer) none of the rows, nor anything in them, is found under the pointer:
// every item gets it as its containmentMask, and its own one back when the mask goes. One mask on
// what is around the rows does not do: Qt goes on to the children of an item that does not
// contain the place, and leaves them out by the rectangle alone (Qt 6.11.3:
// qquickdeliveryagent.cpp:2183, qquickitem.cpp:6887).
class SimpleDialogRows : public ChildLayout
{
    Q_OBJECT
    Q_PROPERTY(QObject *mask READ mask WRITE setMask NOTIFY maskChanged FINAL)
    QML_ELEMENT

public:
    explicit SimpleDialogRows(QQuickItem *parent = nullptr);

    QObject *mask() const { return m_mask; }
    void setMask(QObject *mask);

signals:
    void maskChanged();

protected:
    void arrange(const QList<QQuickItem *> &children) override;

private:
    void maskBelow(const QQuickItem *item);

    QPointer<QObject> m_mask;
    // what has the mask, and what it had before
    QList<std::pair<QPointer<QQuickItem>, QPointer<QObject>>> m_masked;
};

} // namespace Material3
