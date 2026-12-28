// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the layout of
// its ListBody, the render object RenderListBody (rendering/list_body.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "pointermask.h"
#include "wrap/childlayout.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QPointer>

namespace Material3 {

// The rows of a SimpleDialog: one below the other, each as wide as this item and as high as it
// is at that width. The implicit width is that of the widest. Not for apps.
//
// While mask is set, none of the rows, nor anything in them, is found under the pointer. Whatever
// object it is, it means "no pointer" and nothing else: its own contains() is never asked, since
// every item gets a mask of PointerMask, which contains nothing. SimpleDialog gives a NoPointer.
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
    QPointer<QObject> m_mask;
    PointerMask m_pointerMask;
};

} // namespace Material3
