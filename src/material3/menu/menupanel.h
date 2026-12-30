// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the place of a menu beside its anchor, _MenuLayout, the
// labels of shortcuts, _LocalizedShortcutLabeler, and the marks of accelerators,
// MenuAcceleratorLabel (menu_anchor.dart), with the padding of
// generated/menu_defaults_m3.g.dart.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtCore/QRectF>
#include <QtCore/QSizeF>
#include <QtCore/QString>
#include <QtCore/QVariant>
#include <QtQuick/QQuickItem>

namespace Material3 {

// The singleton MenuPanel: what the source's menu anchor, submenus and menu bar have beyond its
// popup menu, as functions of their arguments alone, with letGo(), isAlive() and keepOpen(). It
// is the inside of Menu, MenuItem, MenuBar and MenuBarItem and not an interface for apps; it may
// change with them at any time.
//
// Short reference: MA is menu_anchor.dart.
class MenuPanel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit MenuPanel(QObject *parent = nullptr);

    // The upper left corner of a menu of the given size that belongs to an anchor
    // (MA: _MenuLayout._positionChild()). All in the coordinates of one item; allowed is the
    // window less its insets.
    //
    // beside: the menu of an entry, which begins at the entry's upper end corner; without it, the
    // menu of a MenuAnchor or of a menu bar, which begins at the lower start corner. offset is
    // added to that, its x turned round where mirrored. A menu that does not fit to the side goes
    // to the other side of an entry where it fits there, and is pushed in otherwise; one below an
    // anchor is always pushed in. A menu that does not fit downwards goes above the anchor where
    // it fits there, and is pushed up otherwise.
    Q_INVOKABLE static QPointF place(const QRectF &anchor, const QSizeF &menu,
                                     const QRectF &allowed, const QPointF &offset, bool beside,
                                     bool mirrored);
    // The same for a menu opened at a point (MA: MenuController.open(position)): the point is its
    // upper left corner, in both reading directions. offset counts only where the menu goes above
    // the anchor (MA: 3606-3607).
    Q_INVOKABLE static QPointF placeAt(const QPointF &point, const QRectF &anchor,
                                       const QSizeF &menu, const QRectF &allowed,
                                       const QPointF &offset);

    // The text for a shortcut, an Action's shortcut property: "⇧ ⌘ S" on iOS and macOS,
    // "Ctrl+Shift+S" elsewhere (MA: _LocalizedShortcutLabeler). platform is a Theme.Platform. The
    // names of modifiers and keys are the English ones of the source and of Qt. Empty without a
    // shortcut.
    Q_INVOKABLE static QString shortcut(const QVariant &shortcut, int platform);

    // A text without its marks of accelerators: "&File" is "File" and "R&&D" is "R&D"
    // (MA: MenuAcceleratorLabel.stripAcceleratorMarkers())
    Q_INVOKABLE static QString plain(const QString &text);
    // The key of the letter that is marked, a Qt::Key as Qt reads it, or 0 without one and where
    // the platform has no accelerators (QKeySequence::mnemonic(); macOS)
    Q_INVOKABLE static int letterOf(const QString &text);

    // The item loses the fingers it holds, as when a Flickable takes them: it is no longer pressed
    // and hears nothing of their release (QQuickItem::ungrabTouchPoints(), which QML does not
    // have). Nobody holds them then, and a Flickable around the item can still take them.
    Q_INVOKABLE static void letGo(QQuickItem *item);

    // Whether the functions an object has from its QML file can still be called. A Loader that lets
    // its item go ends the item's context at once and deletes the item later (Qt 6.11.3:
    // qquickloader.cpp, clear()); from then on they are undefined (qqmlvmemetaobject.cpp,
    // method()). An object that is being deleted is not alive either: before the first destructor
    // runs, Qt marks it and all its child objects as deleted, and with destroy() already while it
    // waits for its deleteLater() (qqmlengine.cpp, markAsDeleted()). QML that Qt has compiled to
    // C++ does not see that by "=== null" and throws with the next read (CONTRIBUTING.md, QML).
    Q_INVOKABLE static bool isAlive(const QObject *object);

    // The menu does not close any more when the entry is triggered (MenuItem.closeOnActivate): cuts
    // the connection by which the template does it, every one from that signal to the menu
    Q_INVOKABLE static void keepOpen(QObject *entry, QObject *menu);

    // The padding at the start and at the end of an entry, for the density's width
    // (VisualDensity.horizontal less than 0 takes from the 12, never below 8) and for the font
    // size as a multiple of 14 (menu_defaults_m3.g.dart: _scaledPadding())
    Q_INVOKABLE static qreal padding(qreal densityWidth, qreal fontSizeMultiplier);
    // The space before each further part of an entry (MA: _MenuItemLabel)
    Q_INVOKABLE static qreal spacing(qreal densityWidth);

private:
    static QPointF fit(QPointF place, const QRectF &anchor, const QSizeF &menu,
                       const QRectF &allowed, const QPointF &offset, bool beside);
};

} // namespace Material3
