// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, see
// menugroup.h. Copyright 2022 The Android Open Source Project. Used under the Apache License,
// Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this
// project (BSD-3-Clause, see LICENSE).

#include "menugroup.h"

#include "menugroups.h"

#include <QtQml/qqmlinfo.h>

#include <utility>

namespace Material3 {

MenuGroup::MenuGroup(QObject *parent) : QObject(parent) { }

MenuGroup::~MenuGroup()
{
    // while the entries are still there: those declared in the group are its children and go
    // after this
    const QList<Entry> entries = std::exchange(m_entries, {});
    for (const Entry &entry : entries) {
        if (entry.item)
            disconnect(entry.item, nullptr, this, nullptr);
    }
    if (m_groups) {
        QList<QPointer<QQuickItem>> items;
        for (const Entry &entry : entries)
            items.append(entry.item);
        m_groups->release(this, items);
    }
}

void MenuGroup::setTitle(const QString &title)
{
    if (m_title == title)
        return;
    m_title = title;
    emit titleChanged();
}

QQmlListProperty<QObject> MenuGroup::contentData()
{
    return QQmlListProperty<QObject>(this, nullptr, &MenuGroup::append, &MenuGroup::countOf,
                                     &MenuGroup::at, nullptr);
}

void MenuGroup::append(QQmlListProperty<QObject> *list, QObject *object)
{
    auto *group = static_cast<MenuGroup *>(list->object);
    if (!object)
        return;
    group->m_contentData.append(object);
    if (object->inherits("QQuickRepeater")) {
        qmlWarning(object) << "A Repeater makes no entries in a MenuGroup; use an Instantiator "
                              "with insertItem() and removeItem()";
        return;
    }
    // as a Menu takes what is declared in it; their headers are not public
    if (auto *item = qobject_cast<QQuickItem *>(object))
        group->insert(group->count(), item, item);
    else if (object->inherits("QQuickAction") || object->inherits("QQuickMenu"))
        group->insert(group->count(), object, nullptr);
}

qsizetype MenuGroup::countOf(QQmlListProperty<QObject> *list)
{
    return static_cast<MenuGroup *>(list->object)->m_contentData.size();
}

QObject *MenuGroup::at(QQmlListProperty<QObject> *list, qsizetype index)
{
    return static_cast<MenuGroup *>(list->object)->m_contentData.value(index);
}

int MenuGroup::indexOf(const QObject *item) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (item && (m_entries.at(i).item == item || m_entries.at(i).source == item))
            return i;
    }
    return -1;
}

void MenuGroup::insert(int index, QObject *source, QQuickItem *item)
{
    if (indexOf(source) >= 0)
        return;
    index = qBound(0, index, count());
    m_entries.insert(index, Entry { source, item });
    // destroyed() comes when a QPointer to the object is null already, so the entry is found by
    // what is gone in it
    connect(source, &QObject::destroyed, this, [this] { forget(nullptr); });
    if (m_groups)
        m_groups->insertEntry(this, index);
    emit countChanged();
}

void MenuGroup::forget(const QObject *object)
{
    const qsizetype before = m_entries.size();
    // the item that the menu made for an Action or a Menu that is gone goes with it
    QList<QPointer<QQuickItem>> orphans;
    for (const Entry &entry : std::as_const(m_entries)) {
        if (!entry.source && entry.made && entry.item)
            orphans.append(entry.item);
    }
    m_entries.removeIf([object](const Entry &entry) {
        return !entry.source || (object && (entry.item == object || entry.source == object));
    });
    m_contentData.removeAll(nullptr);
    for (const QPointer<QQuickItem> &item : std::as_const(orphans)) {
        if (m_groups && item)
            m_groups->takeFromMenu(item);
        if (item)
            item->deleteLater();
    }
    if (before != m_entries.size())
        emit countChanged();
}

QQuickItem *MenuGroup::itemAt(int index) const
{
    return index >= 0 && index < m_entries.size() ? m_entries.at(index).item : nullptr;
}

void MenuGroup::addItem(QQuickItem *item)
{
    insertItem(count(), item);
}

void MenuGroup::insertItem(int index, QQuickItem *item)
{
    if (item)
        insert(index, item, item);
}

QQuickItem *MenuGroup::takeItem(int index)
{
    QQuickItem *item = itemAt(index);
    if (!item)
        return nullptr;
    disconnect(item, nullptr, this, nullptr);
    const QPointer<QQuickItem> taken(item);
    m_contentData.removeAll(item);
    forget(item);
    if (m_groups && taken) {
        m_groups->takeFromMenu(taken);
        if (m_groups && m_entries.isEmpty())
            m_groups->groupEmptied();
    }
    return taken;
}

void MenuGroup::removeItem(QQuickItem *item)
{
    const int index = indexOf(item);
    if (index < 0)
        return;
    if (QQuickItem *taken = takeItem(index))
        taken->deleteLater();
}

} // namespace Material3
