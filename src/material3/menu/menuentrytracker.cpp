// SPDX-License-Identifier: BSD-3-Clause

#include "menuentrytracker.h"

#include "menugroups.h"

#include <QtCore/QMetaProperty>
#include <QtCore/QSet>

#include <QtCore/QMetaObject>
#include <QtCore/QVariant>

namespace Material3 {

MenuEntryTracker::MenuEntryTracker(QObject *parent) : QObject(parent) { }

void MenuEntryTracker::setModel(QObject *model)
{
    if (m_model == model)
        return;
    if (m_model)
        disconnect(m_model, nullptr, this, nullptr);
    m_model = model;
    if (m_model) {
        // The model is Qt's ObjectModel, whose class is not public: its count and its
        // list of children are read as properties. children changes with every insertion,
        // removal and move.
        const QMetaObject *meta = m_model->metaObject();
        if (meta->indexOfSignal("childrenChanged()") >= 0)
            connect(m_model, SIGNAL(childrenChanged()), this, SLOT(rescan()));
        if (meta->indexOfSignal("countChanged()") >= 0)
            connect(m_model, SIGNAL(countChanged()), this, SLOT(rescan()));
    }
    emit modelChanged();
    rescan();
}

void MenuEntryTracker::rescan()
{
    QList<QPointer<QQuickItem>> entries;
    if (m_model) {
        const int count = m_model->property("count").toInt();
        entries.reserve(count);
        for (int i = 0; i < count; ++i) {
            QObject *object = nullptr;
            QMetaObject::invokeMethod(m_model, "get", Q_RETURN_ARG(QObject *, object),
                                      Q_ARG(int, i));
            entries.append(qobject_cast<QQuickItem *>(object));
        }
    }

    // Each insertion comes here: a menu that is filled with many entries looks them up in a set
    const bool many = entries.size() > 16 || m_entries.size() > 16;
    const auto setOf = [many](const QList<QPointer<QQuickItem>> &list) {
        QSet<const QQuickItem *> set;
        if (many) {
            set.reserve(list.size());
            for (const QPointer<QQuickItem> &item : list)
                set.insert(item);
        }
        return set;
    };
    const QSet<const QQuickItem *> now = setOf(entries);
    const QSet<const QQuickItem *> before = setOf(m_entries);
    for (const QPointer<QQuickItem> &entry : std::as_const(m_entries)) {
        if (entry && !(many ? now.contains(entry) : entries.contains(entry))) {
            disconnect(entry, nullptr, this, nullptr);
            m_hidden.remove(entry);
        }
    }
    for (const QPointer<QQuickItem> &entry : std::as_const(entries)) {
        if (entry && !(many ? before.contains(entry) : m_entries.contains(entry))) {
            connect(entry, &QQuickItem::visibleChanged, this, &MenuEntryTracker::update);
            connect(entry, &QQuickItem::implicitWidthChanged, this, &MenuEntryTracker::update);
            connect(entry, &QObject::destroyed, this, [this](QObject *object) {
                m_hidden.remove(static_cast<QQuickItem *>(object));
            });
            follow(entry);
        }
    }
    m_entries = entries;
    if (m_groups)
        m_groups->updateSoon();
    update();
}

bool MenuEntryTracker::hasNewGroups(QObject *menu)
{
    return MenuGroups::hasNewGroups(menu);
}

void MenuEntryTracker::takeGroups(QObject *menu, QQmlComponent *edge)
{
    if (!m_groups) {
        m_groups = new MenuGroups(menu, edge, this);
        m_groups->setApart(m_apart);
        emit groupedChanged();
    }
    m_groups->adopt();
}

bool MenuEntryTracker::isHidden(const QPointer<QQuickItem> &entry) const
{
    if (!entry)
        return true;
    // isVisible() is false below a hidden parent, whatever the entry itself says
    const QQuickItem *parent = entry->parentItem();
    return parent && parent->isVisible() ? !entry->isVisible() : m_hidden.value(entry, false);
}

// The heights are asked with Material 3 Expressive only
void MenuEntryTracker::follow(QQuickItem *entry)
{
    if (m_expressive)
        connect(entry, &QQuickItem::heightChanged, this, &MenuEntryTracker::update,
                Qt::UniqueConnection);
}

void MenuEntryTracker::setExpressive(bool expressive)
{
    if (m_expressive == expressive)
        return;
    m_expressive = expressive;
    for (const QPointer<QQuickItem> &entry : std::as_const(m_entries)) {
        if (!entry)
            continue;
        if (expressive)
            follow(entry);
        else
            disconnect(entry, &QQuickItem::heightChanged, this, &MenuEntryTracker::update);
    }
    emit expressiveChanged();
    update();
}

// Tells each edge what is shown before and behind it (MenuGroupEdge.qml)
void MenuEntryTracker::updateEdges()
{
    bool shownBefore = false;
    for (qsizetype i = 0; i < m_entries.size(); ++i) {
        const QPointer<QQuickItem> entry = m_entries.at(i);
        if (!m_groups->isEdge(entry)) {
            shownBefore = shownBefore || !isHidden(entry);
            continue;
        }
        bool leads = false;
        for (qsizetype j = i + 1; j < m_entries.size() && !m_groups->isEdge(m_entries.at(j)); ++j)
            leads = leads || !isHidden(m_entries.at(j));
        // may change the entries, by the visible of the edge
        entry->setProperty("surroundings",
                           int(shownBefore ? Follows : Alone) | int(leads ? Leads : Alone));
    }
    // the first run: no edge is before it
    MenuGroup *leading = nullptr;
    for (qsizetype i = 0;
         m_apart && i < m_entries.size() && !m_groups->isEdge(m_entries.at(i)); ++i) {
        if (isHidden(m_entries.at(i)))
            continue;
        leading = m_groups->groupOf(m_entries.at(i));
        break;
    }
    if (m_leadingGroup == leading)
        return;
    m_leadingGroup = leading;
    emit leadingGroupChanged();
}

int MenuEntryTracker::leadOf(int index) const
{
    if (index < 0 || index >= m_entries.size())
        return index;
    while (index > 0
           && (isHidden(m_entries.at(index - 1))
               || (m_groups && m_groups->isEdge(m_entries.at(index - 1)))))
        --index;
    return index;
}

void MenuEntryTracker::place(QQuickItem *entry, int place)
{
    // the style's MenuItem has the property; another item is no business of this
    static const char name[] = "placeInGroup";
    const int index = entry->metaObject()->indexOfProperty(name);
    if (index < 0)
        return;
    const QMetaProperty property = entry->metaObject()->property(index);
    if (property.read(entry).toInt() != place)
        property.write(entry, place);
}

void MenuEntryTracker::setApart(bool apart)
{
    if (m_apart == apart)
        return;
    m_apart = apart;
    emit apartChanged();
    if (!m_groups)
        return;
    m_groups->setApart(apart);
    // the title of the first group, also where no edge came or went
    update();
}

void MenuEntryTracker::setPlain(bool plain)
{
    if (m_plain == plain)
        return;
    m_plain = plain;
    emit plainChanged();
    if (m_expressive)
        update();
}

void MenuEntryTracker::updateGroups()
{
    // Above the first entry of a group, below its last one, and between two groups (compose
    // material3: Menu.kt:2378-2379; MenuDefaults.kt:173)
    constexpr qreal padding = 2.0;
    constexpr qreal spacing = 2.0;
    QList<int> places;
    QList<qreal> tops;
    QList<qreal> bottoms;
    qreal y = 0.0;
    // of the group at i: where its surface begins, and its MenuItems that are shown
    qreal top = -padding;
    bool shown = false;
    qreal end = 0.0;
    qsizetype first = -1;
    qsizetype last = -1;
    const QMetaObject *type = nullptr;
    bool isMenuItem = false;
    const auto finish = [&] {
        if (shown) {
            tops.append(top);
            bottoms.append(end + padding);
        }
        if (first >= 0 && first != last) {
            places[first] |= First;
            places[last] |= Last;
        }
        shown = false;
        first = last = -1;
    };
    for (const QPointer<QQuickItem> &entry : std::as_const(m_entries)) {
        places.append(Middle);
        if (!entry)
            continue;
        const qreal height = entry->height();
        if (m_groups && m_groups->isEdge(entry)) {
            finish();
            top = tops.isEmpty() ? y - padding : y + padding + spacing;
        } else if (!isHidden(entry)) {
            shown = true;
            end = y + height;
            // the template's class is not public; most entries are of one type
            if (entry->metaObject() != type) {
                type = entry->metaObject();
                isMenuItem = entry->inherits("QQuickMenuItem");
            }
            if (isMenuItem) {
                last = places.size() - 1;
                if (first < 0)
                    first = last;
            }
        }
        y += height;
    }
    finish();
    for (qsizetype i = 0; i < places.size(); ++i) {
        // a write may take entries away
        if (i < m_entries.size() && m_entries.at(i))
            place(m_entries.at(i), m_plain ? int(Middle) : places.at(i));
    }
    if (tops == m_groupTops && bottoms == m_groupBottoms && y == m_length)
        return;
    m_groupTops = tops;
    m_groupBottoms = bottoms;
    m_length = y;
    emit groupsChanged();
}

void MenuEntryTracker::update()
{
    if (m_groups)
        updateEdges();
    QList<int> indexes;
    indexes.reserve(m_entries.size());
    int count = 0;
    qreal implicitWidth = 0.0;
    for (const QPointer<QQuickItem> &entry : std::as_const(m_entries)) {
        if (!entry) {
            indexes.append(-1);
            continue;
        }
        // isVisible() is false below a hidden parent, whatever the entry itself says
        const QQuickItem *parent = entry->parentItem();
        if (parent && parent->isVisible())
            m_hidden.insert(entry, !entry->isVisible());
        if (m_hidden.value(entry, false)) {
            indexes.append(-1);
            continue;
        }
        indexes.append(count++);
        implicitWidth = qMax(implicitWidth, entry->implicitWidth());
    }

    if (indexes != m_indexes || count != m_count) {
        m_indexes = indexes;
        m_count = count;
        emit entriesChanged();
    }
    if (implicitWidth != m_implicitWidth) {
        m_implicitWidth = implicitWidth;
        emit implicitWidthChanged();
    }
    if (m_expressive)
        updateGroups();
}

} // namespace Material3
