// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): see datepickerslot.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "datepickerslot.h"

#include <QtQml/QQmlContext>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlInfo>

#include <utility>

namespace Material3 {

DatePickerSlot::~DatePickerSlot()
{
    giveBack();
}

// What the picker shows is not the app's item's to keep
void DatePickerSlot::giveBack()
{
    if (m_takesShown && m_shown)
        m_shown->setParentItem(m_home);
    m_takesShown = false;
}

void DatePickerSlot::setComponent(QQmlComponent *component)
{
    if (m_component == component)
        return;
    m_component = component;
    if (isComponentComplete())
        make();
    emit componentChanged();
}

void DatePickerSlot::setValues(const QVariantMap &values)
{
    const QVariantMap before = std::exchange(m_values, values);
    if (m_item) {
        for (auto it = values.cbegin(); it != values.cend(); ++it) {
            if (before.value(it.key()) != it.value()
                && m_item->metaObject()->indexOfProperty(qPrintable(it.key())) >= 0)
                m_item->setProperty(qPrintable(it.key()), it.value());
        }
    }
    emit valuesChanged();
}

void DatePickerSlot::setShown(QQuickItem *shown)
{
    if (m_shown == shown)
        return;
    giveBack();
    m_shown = shown;
    if (isComponentComplete())
        make();
    emit shownChanged();
}

void DatePickerSlot::componentComplete()
{
    QQuickItem::componentComplete();
    make();
}

void DatePickerSlot::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size())
        place();
}

void DatePickerSlot::place()
{
    if (m_item)
        m_item->setSize(size());
}

void DatePickerSlot::make()
{
    if (m_item) {
        giveBack();
        m_item->setVisible(false);
        m_item->deleteLater();
        m_item = nullptr;
    }
    if (!m_component) {
        emit itemChanged();
        return;
    }
    const QPointer<QQmlComponent> component(m_component);
    QQmlContext *context = component->creationContext();
    QObject *object = component->beginCreate(context ? context : qmlContext(this));
    auto *made = qobject_cast<QQuickItem *>(object);
    if (!made) {
        if (object) {
            component->completeCreate();
            delete object;
            qmlWarning(this) << "a day and a weekday of a CalendarDatePicker have to be an Item";
        } else {
            qmlWarning(this, component->errors());
        }
        emit itemChanged();
        return;
    }
    const auto has = [made](const QString &name) {
        return made->metaObject()->indexOfProperty(qPrintable(name)) >= 0;
    };
    QVariantMap properties;
    for (auto it = m_values.cbegin(); it != m_values.cend(); ++it) {
        if (has(it.key()))
            properties.insert(it.key(), it.value());
    }
    m_takesShown = m_shown && has(QStringLiteral("child"));
    if (m_takesShown)
        properties.insert(QStringLiteral("child"), QVariant::fromValue(m_shown.data()));
    component->setInitialProperties(made, properties);
    made->setParent(this);
    made->setParentItem(this);
    m_item = made;
    place();
    if (component)
        component->completeCreate();
    if (m_takesShown && m_shown && m_item) {
        m_home = m_shown->parentItem();
        m_shown->setParentItem(m_item);
        // the lowest one: before the others in the same z
        const QList<QQuickItem *> children = m_item->childItems();
        if (children.constFirst() != m_shown)
            m_shown->stackBefore(children.constFirst());
    }
    emit itemChanged();
}

} // namespace Material3
