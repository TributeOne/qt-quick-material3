// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the opening and closing animation of its popup menu
// and the rule for the menu's width, from its _PopupMenu and its _PopupMenuRoute
// (popup_menu.dart), with the framework's curve Interval (Flutter 3.41.7,
// https://github.com/flutter/flutter, animation/curves.dart; the pinned 3.47.9 was not
// at hand).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: the width of a menu and the point it is scaled from, from
// Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Menu.kt). Copyright 2022 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtGui/QFont>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtCore/QRectF>

namespace Material3 {

// The singleton MenuMotion: the popup menu's animation and width as numbers. It is the
// inside of the style's Menu, MenuItem and MenuSeparator and not an interface for apps; it
// may change with them at any time.
//
// Functions of their arguments alone. The menu has one number that runs, its progress:
// from 0 to 1 over the duration while it opens, back to 0 while it closes. Everything that
// is drawn follows from the time, which is the progress bent by the curve of the direction
// (time()), and from the number of entries. Entries are counted as the source counts them:
// every entry, a divider too (popup_menu.dart:719-722).
//
// With unit = 1 / (entries + 1.5) (popup_menu.dart:719-721, 741-743):
// - the surface, with its shadow and its content, fades in over the first third of the
//   time (popup_menu.dart:768, 795-797)
// - its width grows from nothing over [0, unit] (popup_menu.dart:769, 811)
// - its height grows from nothing over [0, unit * entries] (popup_menu.dart:770, 812)
// - entry i fades in over [(i + 1) * unit, (i + 2.5) * unit], the end no later than 1
//   (popup_menu.dart:722-725)
class MenuMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int duration MEMBER duration CONSTANT FINAL)
    Q_PROPERTY(qreal closeIntervalEnd MEMBER closeIntervalEnd CONSTANT FINAL)
    Q_PROPERTY(qreal widthStep MEMBER widthStep CONSTANT FINAL)
    Q_PROPERTY(qreal minWidth MEMBER minWidth CONSTANT FINAL)
    Q_PROPERTY(qreal maxWidth MEMBER maxWidth CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    // The length of the opening in milliseconds (_kMenuDuration, popup_menu.dart:44, 1015).
    // The closing takes as long (flutter: widgets/routes.dart:148).
    static constexpr int duration = 300;
    // Where the curve of the closing ends (_kMenuCloseIntervalEnd, popup_menu.dart:45)
    static constexpr qreal closeIntervalEnd = 2.0 / 3.0;
    // The step, the smallest and the largest width of a menu (_kMenuWidthStep,
    // _kMenuMinWidth, _kMenuMaxWidth, popup_menu.dart:47-49)
    static constexpr qreal widthStep = 56.0;
    static constexpr qreal minWidth = 2.0 * widthStep;
    static constexpr qreal maxWidth = 5.0 * widthStep;

    explicit MenuMotion(QObject *parent = nullptr);

    // The time everything reads, for a progress of 0..1. While the menu opens it is the
    // progress itself (Curves.linear, popup_menu.dart:998). With reverseCurve, while a
    // menu that had opened fully closes, the progress runs back from 1 to 0 and is bent by
    // Interval(0, 2/3) (popup_menu.dart:999-1000): nothing changes during the first third
    // of the closing, then the opening runs backwards in the remaining two thirds. A menu
    // closed while it opens keeps the linear curve (flutter 3.47.9:
    // animation/animations.dart:429-435).
    Q_INVOKABLE static qreal time(qreal progress, bool reverseCurve);

    // The opacity of the surface with all that is on it
    Q_INVOKABLE static qreal surfaceOpacity(qreal time);
    // The shares of the menu's width and height the surface has. A menu without entries
    // has its full height at once.
    Q_INVOKABLE static qreal widthFactor(qreal time, int entries);
    Q_INVOKABLE static qreal heightFactor(qreal time, int entries);
    // The opacity of the entry index of entries. 1 for an index that is none of them.
    Q_INVOKABLE static qreal entryOpacity(qreal time, int index, int entries);

    // The width of a menu whose widest entry asks for entryWidth: rounded up to a whole
    // number of steps (IntrinsicWidth with stepWidth, popup_menu.dart:776; flutter:
    // rendering/proxy_box.dart:664-670), and no less than the smallest and no more than
    // the largest width (popup_menu.dart:772-775).
    Q_INVOKABLE static qreal width(qreal entryWidth);

    // With Material 3 Expressive a menu is as wide as its widest entry asks, without steps, and
    // the container of an entry is between 112 and 280 wide, with 4 on either side (compose
    // material3: Menu.kt:1897, 2057-2061, 2381, 2388-2391).
    Q_INVOKABLE static qreal expressiveWidth(qreal entryWidth);

    // The point of a menu that stays where it is while the menu is scaled, as shares of its
    // width and its height: the middle of what an anchor and the menu have in common, and the
    // edge that is nearer to the anchor where they have nothing in common (compose material3:
    // Menu.kt:2216-2242). Both boxes in the coordinates of one item.
    Q_INVOKABLE static QPointF pivot(const QRectF &anchor, const QRectF &menu);

    // The implicit width of a Text with this text and font, without a Text: so a menu has its
    // width before it has ever been open, when its entries have no labels yet. An app places
    // a menu by it: menu.popup(button, button.width - menu.width, button.height).
    Q_INVOKABLE static qreal textWidth(const QString &text, const QFont &font);
};

} // namespace Material3
