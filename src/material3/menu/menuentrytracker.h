// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include "menugroup.h"

#include <QtQml/qqmlcomponent.h>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QHash>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointer>

namespace Material3 {

class MenuGroups;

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
    // What Menu.qml needs with Material 3 Expressive: with expressive the groups and the places
    // are found too, and followed. Without it they are empty.
    Q_PROPERTY(bool expressive READ isExpressive WRITE setExpressive NOTIFY expressiveChanged FINAL)
    // Whether the MenuGroups of the menu are set apart (Menu.grouped)
    Q_PROPERTY(bool apart READ isApart WRITE setApart NOTIFY apartChanged FINAL)
    // Whether the places are not known to be seen (MenuItemContainer.qml): every entry is one in
    // the middle then
    Q_PROPERTY(bool plain READ isPlain WRITE setPlain NOTIFY plainChanged FINAL)
    Q_PROPERTY(QList<qreal> groupTops READ groupTops NOTIFY groupsChanged FINAL)
    Q_PROPERTY(QList<qreal> groupBottoms READ groupBottoms NOTIFY groupsChanged FINAL)
    Q_PROPERTY(qreal length READ length NOTIFY groupsChanged FINAL)
    Q_PROPERTY(bool grouped READ isGrouped NOTIFY groupedChanged FINAL)
    // The group of the first entries of the menu where any of them is shown: its title is above
    // them, and no edge is (menugroups.h). Null in a menu that begins with other entries.
    Q_PROPERTY(Material3::MenuGroup *leadingGroup READ leadingGroup NOTIFY leadingGroupChanged FINAL)
    QML_ELEMENT

public:
    // The place of an entry among the shown entries of its group, which is written into the
    // placeInGroup of each MenuItem when it changes: an entry that comes changes the places of
    // one or two others, however many there are. Only a MenuItem counts, not a separator or
    // another item, as in the origin's sample (compose material3:
    // MenuDefaults.kt:219-229); the only one has none of the two, as it has the shape of one in
    // the middle (MenuDefaults.kt:220-222, 892-900)
    enum Place {
        Middle = 0,
        First = 1,
        Last = 2,
    };
    Q_ENUM(Place)

    // What is shown around the edge of a group (MenuGroupEdge.qml)
    enum Surroundings {
        Alone = 0,
        Follows = 1,
        Leads = 2,
    };
    Q_ENUM(Surroundings)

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

    bool isExpressive() const { return m_expressive; }
    bool isPlain() const { return m_plain; }
    void setPlain(bool plain);
    bool isApart() const { return m_apart; }
    void setApart(bool apart);
    void setExpressive(bool expressive);
    // Where the surface of each group begins and ends, measured from the top of the first
    // entry: 2 above its first entry, or its title, and 2 below its last one, with 2 between
    // two groups. A group none of whose entries is shown is none.
    QList<qreal> groupTops() const { return m_groupTops; }
    QList<qreal> groupBottoms() const { return m_groupBottoms; }
    MenuGroup *leadingGroup() const { return m_leadingGroup; }
    // The first of the items before an entry that belong to it for the eye, the edge with the
    // title of its group and entries that are hidden; the entry itself where there is none
    Q_INVOKABLE int leadOf(int index) const;
    // Whether the menu has a MenuGroup
    bool isGrouped() const { return m_groups; }
    // The height of all entries. The list has it only once it has laid out all of them: until
    // then it takes the others to be as high as those it has.
    qreal length() const { return m_length; }

    // Whether a MenuGroup of the menu is not among its entries yet, and putting them there; the
    // edges are made of the component (menugroups.h)
    Q_INVOKABLE static bool hasNewGroups(QObject *menu);
    Q_INVOKABLE void takeGroups(QObject *menu, QQmlComponent *edge);

signals:
    void modelChanged();
    void entriesChanged();
    void implicitWidthChanged();
    void expressiveChanged();
    void plainChanged();
    void apartChanged();
    void groupsChanged();
    void leadingGroupChanged();
    void groupedChanged();

public slots:
    // Looks at the entries anew. By itself it does when one comes, goes, hides or changes its
    // size; an entry that was hidden before the menu was ever shown tells nothing.
    void update();

private slots:
    void rescan();

private:
    void updateEdges();
    void updateGroups();
    bool isHidden(const QPointer<QQuickItem> &entry) const;
    void follow(QQuickItem *entry);
    static void place(QQuickItem *entry, int place);

    QPointer<QObject> m_model;
    QList<QPointer<QQuickItem>> m_entries;
    // what was last found for an entry while its parent was shown
    QHash<QQuickItem *, bool> m_hidden;
    int m_count = 0;
    QList<int> m_indexes;
    qreal m_implicitWidth = 0.0;
    bool m_expressive = false;
    bool m_plain = false;
    bool m_apart = true;
    QList<qreal> m_groupTops;
    QList<qreal> m_groupBottoms;
    qreal m_length = 0.0;
    // null in a menu without a MenuGroup
    MenuGroups *m_groups = nullptr;
    QPointer<MenuGroup> m_leadingGroup;
};

} // namespace Material3
