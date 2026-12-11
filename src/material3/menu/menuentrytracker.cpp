// SPDX-License-Identifier: BSD-3-Clause

#include "menuentrytracker.h"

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

    for (const QPointer<QQuickItem> &entry : std::as_const(m_entries)) {
        if (entry && !entries.contains(entry)) {
            disconnect(entry, nullptr, this, nullptr);
            m_hidden.remove(entry);
        }
    }
    for (const QPointer<QQuickItem> &entry : std::as_const(entries)) {
        if (entry && !m_entries.contains(entry)) {
            connect(entry, &QQuickItem::visibleChanged, this, &MenuEntryTracker::update);
            connect(entry, &QQuickItem::implicitWidthChanged, this, &MenuEntryTracker::update);
            connect(entry, &QObject::destroyed, this, [this](QObject *object) {
                m_hidden.remove(static_cast<QQuickItem *>(object));
            });
        }
    }
    m_entries = entries;
    update();
}

void MenuEntryTracker::update()
{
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
}

} // namespace Material3
