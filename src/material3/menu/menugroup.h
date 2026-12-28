// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the group of a
// menu, its DropdownMenuGroup (commonMain/androidx/compose/material3/Menu.kt), as an object that
// holds entries. Copyright 2022 The Android Open Source Project. Used under the Apache License,
// Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this
// project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmllist.h>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QString>

namespace Material3 {

class MenuGroups;

// A group of entries of a Menu: the origin's DropdownMenuGroup (compose material3:
// Menu.kt:275-307) with the label of its MenuDefaults.DropdownMenuGroupLabel (compose
// material3: MenuDefaults.kt:311-333).
//
//     Menu {
//         MenuGroup {
//             title: qsTr("Edit")
//
//             MenuItem { text: qsTr("Rename"); icon.name: "edit"; onTriggered: ... }
//             MenuItem { text: qsTr("Delete"); icon.name: "delete"; onTriggered: ... }
//         }
//
//         MenuGroup {
//             MenuItem { text: qsTr("Show hidden files"); checkable: true }
//         }
//     }
//
// With Theme.Material3Expressive each group is a surface of its own (Menu.qml). With
// Theme.Material3, whose menu has no groups, the entries of all groups lie on the one surface
// with a divider between two groups, and the title is not shown.
//
// With Menu.grouped false the entries of all groups stand in the menu as if they had none.
//
// It is no item: the entries are the menu's, one after the other, so that the keys, the closing
// on a chosen entry and what assistive technology is told are those of any menu. The menu
// takes the groups that are declared in it when it is complete, and those that come to its
// contentData later when it next opens; one that is added in the menu's onAboutToShow comes with
// the opening after that. menu.count and menu.itemAt() know the entries of all groups and,
// between two groups that have entries, a separator of the menu's own.
//
// - title: the label above the entries, none while it is empty.
// - contentData, the default property: the entries and what else is declared in the group. A
//   MenuItem, a MenuSeparator or any item is an entry, an Action and a Menu become one as in a
//   Menu. A Repeater does not work in a group, since it has no item to put its items beside; an
//   Instantiator does, with insertItem() and removeItem().
// - count, itemAt(), addItem(), insertItem(), takeItem() and removeItem() are those of a Menu,
//   with the places in the group: removeItem() destroys the item, takeItem() hands it over. They
//   work before the menu has taken the group and while it is open.
//
// An entry that is destroyed leaves the group and the menu. A group that is destroyed takes its
// entries out of the menu: those declared in it go with it, an item that addItem() or
// insertItem() was given stays its owner's.
class MenuGroup : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged FINAL)
    Q_PROPERTY(QQmlListProperty<QObject> contentData READ contentData FINAL)
    Q_PROPERTY(int count READ count NOTIFY countChanged FINAL)
    Q_CLASSINFO("DefaultProperty", "contentData")
    QML_ELEMENT

public:
    explicit MenuGroup(QObject *parent = nullptr);
    ~MenuGroup() override;

    QString title() const { return m_title; }
    void setTitle(const QString &title);
    QQmlListProperty<QObject> contentData();
    int count() const { return int(m_entries.size()); }

    Q_INVOKABLE QQuickItem *itemAt(int index) const;
    Q_INVOKABLE void addItem(QQuickItem *item);
    Q_INVOKABLE void insertItem(int index, QQuickItem *item);
    Q_INVOKABLE QQuickItem *takeItem(int index);
    Q_INVOKABLE void removeItem(QQuickItem *item);

signals:
    void titleChanged();
    void countChanged();

private:
    friend class MenuGroups;

    // What an entry was made of: the item itself, or an Action or a Menu, for which the menu
    // makes the item once it has the group
    struct Entry
    {
        QPointer<QObject> source;
        QPointer<QQuickItem> item;
        // whether the menu has made the item
        bool made = false;
    };

    static void append(QQmlListProperty<QObject> *list, QObject *object);
    static qsizetype countOf(QQmlListProperty<QObject> *list);
    static QObject *at(QQmlListProperty<QObject> *list, qsizetype index);

    void insert(int index, QObject *source, QQuickItem *item);
    int indexOf(const QObject *item) const;
    // Forgets the entry of an item or a source, which is no longer in the menu
    void forget(const QObject *object);

    QString m_title;
    QList<QPointer<QObject>> m_contentData;
    QList<Entry> m_entries;
    QPointer<MenuGroups> m_groups;
};

} // namespace Material3
