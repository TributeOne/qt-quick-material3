// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <QtQml/qqmlcomponent.h>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QHash>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QSet>

namespace Material3 {

class MenuGroup;

// The inside of the style's Menu, and nothing an app uses: it may change with Menu.qml at any
// time. It puts the entries of the MenuGroups of a menu among the menu's own entries, one after
// the other, and keeps them there. A menu has one from the first group on.
//
// The menu's template takes any object as its contentData, keeps those that are no items in the
// order of their declaration, and shows only the items (doc.qt.io/qt-6/
// qml-qtquick-controls-menu.html#contentData-prop). So a group is found there, between the
// entries around it. The template's own functions are called through the meta object: its class
// is not public.
//
// A run is the entries of one group that follow each other, or those without a group. Between
// two runs lies an edge, an item made of the component edge: the room between two groups, with
// the title of the second one. It is a MenuSeparator, and there is none before the first run,
// behind the last one, or for a group without entries: a menu that is shown natively
// (docs/decisions/0022) shows every separator it has, whatever its visible says, and has no
// entry for an item that is neither a MenuItem nor a separator (Qt 6.11.3, found by test:
// tests/auto/menu/tst_menunative.cpp). The title of the first run is no entry therefore
// (MenuEntries.qml).
//
// The order of the groups and of the entries without one is kept beside the menu, so that a
// group whose entries are all gone gets new ones at its place.
class MenuGroups : public QObject
{
    Q_OBJECT
    // The menu whose groups these are
    Q_PROPERTY(QObject *menu READ menu CONSTANT FINAL)

public:
    // Whether an object declared in a menu is a group that no menu has yet
    static bool hasNewGroups(QObject *menu);

    MenuGroups(QObject *menu, QQmlComponent *edge, QObject *parent);
    ~MenuGroups() override;

    QObject *menu() const { return m_menu; }

    // Takes the groups of the menu's contentData that it has not taken yet
    void adopt();
    bool isEdge(const QQuickItem *item) const;
    // The group of an entry; null for one without a group and for an edge
    MenuGroup *groupOf(const QQuickItem *item) const;
    // Makes the edges fit the entries of the moment: soon, since an entry may have come or gone
    // in the middle of what the template does with it
    void updateSoon();

    // Whether the groups are set apart (Menu.grouped). While they are not there is no edge, and
    // the entries of all groups are one run with the others.
    void setApart(bool apart);

    // For MenuGroup
    void insertEntry(MenuGroup *group, int index);
    void takeFromMenu(QQuickItem *item);
    // Its separator goes at once: a menu that is shown natively shows it
    void groupEmptied();
    void release(MenuGroup *group, const QList<QPointer<QQuickItem>> &entries);

private:
    // A group, or an entry without one, at its place among the others
    struct Place
    {
        QPointer<MenuGroup> group;
        QPointer<QQuickItem> item;
    };

    // The items of the menu in the order of its entries
    QList<QQuickItem *> entries() const;
    QHash<const QQuickItem *, MenuGroup *> owners() const;
    void insertIntoMenu(int index, QQuickItem *item);
    void stackLikeEntry(int index);
    void takeAt(int index);
    // Where the first entry of a group without entries goes
    int placeOf(const MenuGroup *group, const QList<QQuickItem *> &entries) const;
    void putEntry(MenuGroup *group, int index);
    QQuickItem *makeEdge(MenuGroup *group);
    void update();
    void updateEdges();
    void updateOrder();

    QPointer<QObject> m_menu;
    QPointer<QQmlComponent> m_edge;
    QList<Place> m_order;
    QList<QPointer<QQuickItem>> m_edges;
    bool m_updating = false;
    bool m_updateIsDue = false;
    bool m_apart = true;
};

} // namespace Material3
