// SPDX-License-Identifier: BSD-3-Clause
#include "moduleitem_p.h"

#include <QtQuick/QQuickItem>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlEngine>
#include <QtCore/QDebug>

namespace Material3 {

QQuickItem *createModuleItem(const char *type, QQuickItem *owner, const QVariantMap &properties)
{
    QQmlEngine *engine = qmlEngine(owner);
    if (!engine)
        return nullptr;
    QQmlComponent component(engine);
    component.loadFromModule("Material3", type);
    QObject *object = component.createWithInitialProperties(properties, qmlContext(owner));
    auto *item = qobject_cast<QQuickItem *>(object);
    if (!item) {
        qWarning().noquote() << component.errorString();
        delete object;
        return nullptr;
    }
    item->setParent(owner);
    return item;
}

} // namespace Material3
