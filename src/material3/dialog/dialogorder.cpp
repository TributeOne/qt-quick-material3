// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the order of the parts of its AlertDialog
// (dialog.dart:936-941).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "dialogorder.h"

namespace Material3 {

DialogOrder::DialogOrder(QObject *parent) : QObject(parent) { }

void DialogOrder::stackLast(QQuickItem *item)
{
    if (!item || !item->parentItem())
        return;
    const QList<QQuickItem *> siblings = item->parentItem()->childItems();
    QQuickItem *last = siblings.isEmpty() ? nullptr : siblings.constLast();
    if (last && last != item)
        item->stackAfter(last);
}

} // namespace Material3
