// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the tile without onTap and onLongPress of its
// ListTile (list_tile.dart:987-990), whose InkWell has no gesture recognizer then
// (ink_well.dart:1349-1376).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QObject>
#include <QtCore/QPointer>

namespace Material3 {

// Keeps the presses from the button that a tile is in Qt's templates, and nothing an app
// uses: it may change with ListTile.qml, ItemDelegate.qml and chip/PassiveChip.qml at any
// time. Card keeps them from
// its Pane with it, always.
//
// The template accepts the left mouse button and touches from its construction on, and QML
// cannot change that. While active is true the target accepts neither: Qt Quick offers it no
// press, and whoever asks what a press at a point would reach, as a scroller does that lets
// a drag begin at once where nothing else takes the press, does not find the tile. A
// pointer handler on an item makes the item accept every mouse button (Qt 6.11.3,
// QQuickItemPrivate::addPointerHandler()), an app's tooltip or handler on the tile for
// example: a press that arrives all the same is ignored before the template sees it.
//
// The press goes on to what lies behind the target then. A press that began before active
// became true ends as it would have.
//
// A target that has the focus gives it up when active becomes true, as an InkWell that can have
// none any more does (ink_well.dart:1397-1398), and the keys go to what is around it. Not a
// focus scope, as Card is: its focus is that of what is in it. activeChanged comes after that,
// so a focusPolicy bound to active follows: an item that has the focus cannot be taken out of
// the tab chain (Qt 6.11.3: QQuickItem::setActiveFocusOnTab()).
class PressBlocker : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *target READ target WRITE setTarget NOTIFY targetChanged FINAL)
    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged FINAL)
    QML_ELEMENT

public:
    explicit PressBlocker(QObject *parent = nullptr);

    QQuickItem *target() const { return m_target; }
    void setTarget(QQuickItem *target);
    bool isActive() const { return m_active; }
    void setActive(bool active);

signals:
    void targetChanged();
    void activeChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void block();
    void release();

    QPointer<QQuickItem> m_target;
    bool m_active = false;
    // What the target accepted before
    bool m_touch = false;
};

} // namespace Material3
