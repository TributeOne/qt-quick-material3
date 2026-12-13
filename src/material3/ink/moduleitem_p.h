// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtCore/QVariantMap>

QT_BEGIN_NAMESPACE
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// An item of one of the module's QML types, made by the program for an item when it is first
// needed, so that an item that never needs it carries no Component either. It belongs to owner
// and has no parent item yet; null with a warning when it cannot be made.
QQuickItem *createModuleItem(const char *type, QQuickItem *owner, const QVariantMap &properties);

} // namespace Material3
