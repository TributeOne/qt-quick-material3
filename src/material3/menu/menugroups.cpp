// SPDX-License-Identifier: BSD-3-Clause

#include "menugroups.h"

#include "menugroup.h"

#include <QtQml/qqmlcontext.h>
#include <QtQml/qqmlengine.h>
#include <QtQml/qqmllist.h>
#include <QtCore/QMetaMethod>
#include <QtCore/QScopedValueRollback>

namespace Material3 {

bool MenuGroups::hasNewGroups(QObject *menu)
{
    const QQmlListReference data(menu, "contentData");
    for (qsizetype i = 0; i < data.count(); ++i) {
        const auto *group = qobject_cast<const MenuGroup *>(data.at(i));
        if (group && !group->m_groups)
            return true;
    }
    return false;
}

MenuGroups::MenuGroups(QObject *menu, QQmlComponent *edge, QObject *parent)
    : QObject(parent), m_menu(menu), m_edge(edge)
{
}

MenuGroups::~MenuGroups() = default;

QList<QQuickItem *> MenuGroups::entries() const
{
    QList<QQuickItem *> entries;
    if (!m_menu)
        return entries;
    const int count = m_menu->property("count").toInt();
    entries.reserve(count);
    for (int i = 0; i < count; ++i) {
        QQuickItem *item = nullptr;
        QMetaObject::invokeMethod(m_menu, "itemAt", Q_RETURN_ARG(QQuickItem *, item),
                                  Q_ARG(int, i));
        entries.append(item);
    }
    return entries;
}

QHash<const QQuickItem *, MenuGroup *> MenuGroups::owners() const
{
    QHash<const QQuickItem *, MenuGroup *> owners;
    for (const Place &place : m_order) {
        if (!place.group)
            continue;
        for (const MenuGroup::Entry &entry : std::as_const(place.group->m_entries)) {
            if (entry.item)
                owners.insert(entry.item, place.group);
        }
    }
    return owners;
}

bool MenuGroups::isEdge(const QQuickItem *item) const
{
    return item && m_edges.contains(const_cast<QQuickItem *>(item));
}

MenuGroup *MenuGroups::groupOf(const QQuickItem *item) const
{
    for (const Place &place : m_order) {
        if (place.group && item && place.group->indexOf(item) >= 0)
            return place.group;
    }
    return nullptr;
}

void MenuGroups::insertIntoMenu(int index, QQuickItem *item)
{
    if (!m_menu || !item)
        return;
    QMetaObject::invokeMethod(m_menu, "insertItem", Q_ARG(int, index),
                              Q_ARG(QQuickItem *, item));
    stackLikeEntry(index);
}

// The template orders the entries by the order of their items whenever a Repeater in the menu
// makes one or takes one away (Qt 6.11.3, found by test), and an entry that is inserted has its
// item above all others: here it goes to the place of the entry. Behind the entry before it, so
// before a Repeater whose items follow.
void MenuGroups::stackLikeEntry(int index)
{
    const auto itemAt = [this](int i) {
        QQuickItem *item = nullptr;
        QMetaObject::invokeMethod(m_menu, "itemAt", Q_RETURN_ARG(QQuickItem *, item),
                                  Q_ARG(int, i));
        return item;
    };
    QQuickItem *item = itemAt(index);
    QQuickItem *list = item ? item->parentItem() : nullptr;
    if (!list)
        return;
    QQuickItem *before = index > 0 ? itemAt(index - 1) : nullptr;
    QQuickItem *lowest = list->childItems().first();
    if (before && before->parentItem() == list)
        item->stackAfter(before);
    else if (lowest != item)
        item->stackBefore(lowest);
}

void MenuGroups::takeAt(int index)
{
    QQuickItem *taken = nullptr;
    QMetaObject::invokeMethod(m_menu, "takeItem", Q_RETURN_ARG(QQuickItem *, taken),
                              Q_ARG(int, index));
}

void MenuGroups::takeFromMenu(QQuickItem *item)
{
    const int index = int(entries().indexOf(item));
    if (index < 0)
        return;
    takeAt(index);
    updateSoon();
}

void MenuGroups::groupEmptied()
{
    update();
}

QQuickItem *MenuGroups::makeEdge(MenuGroup *group)
{
    if (!m_edge || !m_menu)
        return nullptr;
    QObject *object = m_edge->createWithInitialProperties(
            { { QStringLiteral("group"), QVariant::fromValue(group) },
              // the menu's list, whose tracker holds this
              { QStringLiteral("entries"),
                QVariant::fromValue(parent() ? parent()->parent() : nullptr) } },
            qmlContext(m_menu));
    auto *item = qobject_cast<QQuickItem *>(object);
    if (!item) {
        delete object;
        return nullptr;
    }
    item->setParent(this);
    QQmlEngine::setObjectOwnership(item, QQmlEngine::CppOwnership);
    return item;
}

// Behind the last entry of what comes before the group in the order. An edge that follows it
// stays behind the new entry: updateEdges() puts them right.
int MenuGroups::placeOf(const MenuGroup *group, const QList<QQuickItem *> &entries) const
{
    qsizetype i = 0;
    while (i < m_order.size() && m_order.at(i).group != group)
        ++i;
    while (--i >= 0) {
        qsizetype last = -1;
        if (m_order.at(i).group) {
            for (const MenuGroup::Entry &entry : std::as_const(m_order.at(i).group->m_entries))
                last = qMax(last, entries.indexOf(entry.item));
        } else if (m_order.at(i).item) {
            last = entries.indexOf(m_order.at(i).item);
        }
        if (last >= 0)
            return int(last) + 1;
    }
    return 0;
}

// Puts an entry of the group beside its neighbors in the menu, unless it is there
void MenuGroups::putEntry(MenuGroup *group, int index)
{
    const QList<QQuickItem *> present = entries();
    const MenuGroup::Entry wanted = group->m_entries.at(index);
    if (wanted.item && present.contains(wanted.item))
        return;
    qsizetype place = -1;
    for (int i = index - 1; i >= 0 && place < 0; --i) {
        if (group->m_entries.at(i).item)
            place = present.indexOf(group->m_entries.at(i).item) + 1;
        if (place == 0)
            place = -1;
    }
    for (int i = index + 1; i < group->m_entries.size() && place < 0; ++i) {
        if (group->m_entries.at(i).item)
            place = present.indexOf(group->m_entries.at(i).item);
    }
    int at = place >= 0 ? int(place) : placeOf(group, present);
    if (wanted.item) {
        insertIntoMenu(at, wanted.item);
        return;
    }
    if (!wanted.source)
        return;
    // the menu makes the item, by its delegate; the argument is the template's own type, which
    // has no public header
    const QByteArray name = wanted.source->inherits("QQuickMenu") ? "insertMenu" : "insertAction";
    const QMetaObject *meta = m_menu->metaObject();
    for (int i = 0; i < meta->methodCount(); ++i) {
        const QMetaMethod method = meta->method(i);
        if (method.name() != name || method.parameterCount() != 2)
            continue;
        QObject *source = wanted.source;
        method.invoke(m_menu, Qt::DirectConnection, QGenericArgument("int", &at),
                      QGenericArgument(method.parameterMetaType(1).name(), &source));
        break;
    }
    const QList<QQuickItem *> after = entries();
    if (after.size() == present.size())
        return;
    group->m_entries[index].item = after.value(at);
    group->m_entries[index].made = true;
    stackLikeEntry(at);
}

void MenuGroups::adopt()
{
    if (!m_menu)
        return;
    QList<MenuGroup *> adopted;
    {
        const QScopedValueRollback<bool> updating(m_updating, true);
        const QQmlListReference data(m_menu, "contentData");
        // what is before a new group: the last declared object that has a place already
        qsizetype before = -1;
        updateOrder();
        for (qsizetype i = 0; i < data.count(); ++i) {
            QObject *object = data.at(i);
            auto *group = qobject_cast<MenuGroup *>(object);
            if (group && !group->m_groups) {
                group->m_groups = this;
                m_order.insert(++before, Place { group, nullptr });
                adopted.append(group);
                continue;
            }
            for (qsizetype j = 0; object && j < m_order.size(); ++j) {
                if (m_order.at(j).group == object || m_order.at(j).item == object)
                    before = j;
            }
        }
        for (MenuGroup *group : std::as_const(adopted)) {
            for (int i = 0; i < group->count(); ++i)
                putEntry(group, i);
        }
    }
    update();
}

void MenuGroups::insertEntry(MenuGroup *group, int index)
{
    if (!m_menu)
        return;
    {
        const QScopedValueRollback<bool> updating(m_updating, true);
        // a group without entries goes to its place in the order, in which the entries of the
        // app's own that came since are places too
        if (group->count() == 1)
            updateOrder();
        putEntry(group, index);
    }
    // an edge is only wanting where the group had no entry
    if (group->count() == 1)
        update();
    else
        updateSoon();
}

void MenuGroups::release(MenuGroup *group, const QList<QPointer<QQuickItem>> &entries)
{
    // the group is half gone: only its address is used
    m_order.removeIf([group](const Place &place) { return place.group == group; });
    for (const QPointer<QQuickItem> &item : entries) {
        if (item)
            takeFromMenu(item);
    }
    updateSoon();
}

void MenuGroups::updateSoon()
{
    if (m_updating || m_updateIsDue)
        return;
    m_updateIsDue = true;
    QMetaObject::invokeMethod(this, [this] {
        if (m_updateIsDue)
            update();
    }, Qt::QueuedConnection);
}

void MenuGroups::setApart(bool apart)
{
    if (m_apart == apart)
        return;
    m_apart = apart;
    if (!m_menu)
        return;
    // The template keeps the number of its current entry when edges before it come or go (Qt
    // 6.11.3, found by test): it is the entry that stays
    const QPointer<QQuickItem> current = entries().value(m_menu->property("currentIndex").toInt());
    update();
    if (m_menu && current)
        m_menu->setProperty("currentIndex", int(entries().indexOf(current)));
}

void MenuGroups::update()
{
    if (!m_menu || m_updating)
        return;
    const QScopedValueRollback<bool> updating(m_updating, true);
    m_updateIsDue = false;
    // an entry the app took out of the menu itself is no entry of the group either
    const QList<QQuickItem *> present = entries();
    const QSet<const QQuickItem *> inMenu(present.cbegin(), present.cend());
    const QList<Place> order = m_order;
    for (const Place &place : order) {
        if (!place.group)
            continue;
        const QList<MenuGroup::Entry> entries = place.group->m_entries;
        for (const MenuGroup::Entry &entry : entries) {
            if (entry.item && !inMenu.contains(entry.item) && place.group)
                place.group->forget(entry.item);
        }
    }
    updateOrder();
    updateEdges();
}

// The order of the entries of the moment, with the groups that have none behind what they were
// behind
void MenuGroups::updateOrder()
{
    const QHash<const QQuickItem *, MenuGroup *> owners = this->owners();
    QList<Place> order;
    QSet<const MenuGroup *> placed;
    const QList<QQuickItem *> present = entries();
    for (QQuickItem *item : present) {
        if (!item || isEdge(item))
            continue;
        MenuGroup *group = owners.value(item);
        if (!group) {
            order.append(Place { nullptr, item });
        } else if (!placed.contains(group)) {
            placed.insert(group);
            order.append(Place { group, nullptr });
        }
    }
    qsizetype behind = -1;
    for (const Place &old : std::as_const(m_order)) {
        if (old.group && !placed.contains(old.group)) {
            placed.insert(old.group);
            order.insert(++behind, old);
            continue;
        }
        for (qsizetype i = 0; i < order.size(); ++i) {
            if ((old.group && order.at(i).group == old.group)
                || (old.item && order.at(i).item == old.item))
                behind = i;
        }
    }
    m_order = order;
}

// One edge between two runs, before the second one, and no other
void MenuGroups::updateEdges()
{
    m_edges.removeAll(nullptr);
    const QHash<const QQuickItem *, MenuGroup *> owners = this->owners();
    const QList<QQuickItem *> present = entries();
    // The run of each entry. One without a group between two entries of the same group, where
    // the app has inserted it, is in the run of that group.
    QList<MenuGroup *> runs;
    qsizetype loose = 0;
    MenuGroup *last = nullptr;
    for (QQuickItem *item : present) {
        MenuGroup *group = isEdge(item) ? nullptr : owners.value(item);
        if (group && group == last) {
            for (qsizetype i = runs.size() - loose; i < runs.size(); ++i)
                runs[i] = group;
        }
        runs.append(group);
        loose = group ? 0 : loose + 1;
        last = group ? group : last;
    }
    int index = 0;
    bool any = false;
    MenuGroup *before = nullptr;
    QPointer<QQuickItem> edge;
    int edgeAt = -1;
    const auto drop = [&](QQuickItem *item, int at) {
        m_edges.removeAll(item);
        takeAt(at);
        item->deleteLater();
        --index;
    };
    for (qsizetype i = 0; i < present.size(); ++i, ++index) {
        QQuickItem *item = present.at(i);
        if (isEdge(item)) {
            if (edge)
                drop(item, index);
            else {
                edge = item;
                edgeAt = index;
            }
            continue;
        }
        const bool wanted = m_apart && any && runs.at(i) != before;
        if (edge && !wanted) {
            drop(edge, edgeAt);
        } else if (edge) {
            edge->setProperty("group", QVariant::fromValue(runs.at(i)));
        } else if (wanted) {
            if (QQuickItem *made = makeEdge(runs.at(i))) {
                m_edges.append(made);
                insertIntoMenu(index++, made);
            }
        }
        edge.clear();
        before = runs.at(i);
        any = true;
    }
    if (edge)
        drop(edge, edgeAt);
}

} // namespace Material3
