// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QHash>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointer>

namespace Material3 {

// The inside of the style's Menu, and nothing an app uses: it may change with Menu.qml at
// any time. It follows the entries of a menu's contentModel and says what the menu needs
// of them as a whole: how many are shown, which place each has among those, and how wide
// the widest of them asks to be.
//
// An entry an app hides (visible: false) is none of the menu's entries here, as if it were
// not in the menu: it is not counted, has the index -1 and does not make the menu wider.
// Whether an item is hidden by itself can be told only while its parent is shown, because
// an item below a hidden one reads as not visible too. A closed menu's entries are below a
// hidden item, so what was found while the menu was last open is kept until it opens
// again, and an entry that was never seen in an open menu counts as shown.
class MenuEntryTracker : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QObject *model READ model WRITE setModel NOTIFY modelChanged FINAL)
    Q_PROPERTY(int count READ count NOTIFY entriesChanged FINAL)
    Q_PROPERTY(QList<int> indexes READ indexes NOTIFY entriesChanged FINAL)
    Q_PROPERTY(qreal implicitWidth READ implicitWidth NOTIFY implicitWidthChanged FINAL)
    QML_ELEMENT

public:
    explicit MenuEntryTracker(QObject *parent = nullptr);

    // The menu's contentModel: an ObjectModel, read through its count and its get()
    QObject *model() const { return m_model; }
    void setModel(QObject *model);

    // The number of entries that are shown
    int count() const { return m_count; }
    // For each object of the model the place it has among the entries that are shown, or
    // -1 for one that is hidden or is no item
    QList<int> indexes() const { return m_indexes; }
    // The largest implicit width of the entries that are shown
    qreal implicitWidth() const { return m_implicitWidth; }

signals:
    void modelChanged();
    void entriesChanged();
    void implicitWidthChanged();

private slots:
    void rescan();
    void update();

private:
    QPointer<QObject> m_model;
    QList<QPointer<QQuickItem>> m_entries;
    // what was last found for an entry while its parent was shown
    QHash<QQuickItem *, bool> m_hidden;
    int m_count = 0;
    QList<int> m_indexes;
    qreal m_implicitWidth = 0.0;
};

} // namespace Material3
