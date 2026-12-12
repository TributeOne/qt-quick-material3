// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the row of its ListTile (list_tile.dart) with the
// defaults of Material 3 (generated/list_tile_defaults_m3.g.dart), a tile of one line.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The style's ItemDelegate: a row of a list that looks and behaves as the module's
// ListTile of one line. The source has no widget of this name; what Qt's ItemDelegate is
// there is the bare row of a ListTile (list_tile.dart:391), an InkWell around content of
// the app's choice, so the style's control is that row. An app reaches it with
// QtQuick.Controls in the style Material3:
//
//     ItemDelegate {
//         width: parent.width
//         text: "Inbox"
//         icon.name: "inbox"
//         highlighted: ListView.isCurrentItem
//         onClicked: console.log("tapped")
//     }
//
// Everything of QtQuick.Templates.ItemDelegate keeps its meaning: text, icon.name,
// highlighted, checkable and checked, down, clicked(), pressAndHold(), the paddings and
// contentItem.
//
// - The default content is a ListTile's: text is the title (bodyLarge in onSurface, one
//   line as high as the style's line, list_tile.dart:927-937,
//   generated/list_tile_defaults_m3.g.dart:28), icon.name an Icon at the start as the
//   tile's leading icon, of the size icon.width (24, flutter:
//   widgets/icon_theme_data.dart:52) in the tile's icon color onSurfaceVariant
//   (generated/list_tile_defaults_m3.g.dart:42); icon.color is not used, as a ListTile
//   colors its icons itself. Both are placed by the source's layout of a tile
//   (ListTileLayout): the icon in the least leading width 24, the text after the gap 16
//   (12 at the desktop's density), the text as wide as the room up to the end padding. A
//   text too long for one line wraps, and the row grows, as a ListTile's title.
// - highlighted is a selected ListTile: no fill in Material 3, the text and the icon in the
//   selected color, the color scheme's primary (generated/list_tile_defaults_m3.g.dart:39,
//   list_tile.dart:836, 856-895). A disabled delegate has the theme's disabled color, black
//   or white at 38 %, for both (list_tile.dart:856-895, theme_data.dart:594), takes no
//   input and shows no state. checked is not drawn: a ListTile has no such state.
// - An app's own contentItem replaces the default one and fills the room inside the
//   paddings. The style cannot color an app's items: an app reads highlighted and enabled
//   itself there (Theme.colorScheme.primary for highlighted).
// - The container is ListTile's (ListTileBackground): transparent, with the theme's ink
//   colors of the source's ListTile for hovered (by a mouse, never a finger, HoverSensor),
//   focused (from the keyboard, visualFocus) and pressed, with the splash in its own color.
// - Sizes as a ListTile of one line: at least 56 high, four pixels less per step of the
//   visual density, so 48 on the desktop (list_tile.dart:1499-1507); the paddings 16 at the
//   start and 24 at the end, none above and below (generated/list_tile_defaults_m3.g.dart:13),
//   mirrored with LayoutMirroring.
// - Keyboard: reached with the Tab key, not by a tap (list_tile.dart:993); Space, Return
//   and Enter click it (flutter: widgets/app.dart:1346-1348).
// - interactive false is a ListTile without onTap and onLongPress (list_tile.dart:989-990):
//   the delegate stays enabled with its enabled colors, but takes no tap, long press,
//   toggle, focus or key and shows no state; the items of its content keep their own input.
//   An extra of the style, so an app that sets it imports Material3.
// - For assistive technology it is a list item with text as its name and highlighted as
//   its selected state (list_tile.dart:1003); the line of the text and the icon are no
//   elements of their own.
//
// For measuring and tests, read-only: background is the container; labelItem is the line
// of the text of the default content (as wide as the room, as high as its lines; null
// without text and when the app replaced contentItem); iconItem is the Icon of icon.name
// (the square of its size; null without a name and when the app replaced contentItem).
//
// Not ported: the source's ListTile arguments beyond those of a one-line row with a leading
// icon (subtitle, trailing, dense, the colors as arguments): ListTile is the extra type
// that has them. The font and the spacing of the template are not used.
T.ItemDelegate {
    id: control

    readonly property Item labelItem: (control.contentItem as ListTileContent)?.titleItem ?? null
    readonly property Item iconItem: (control.contentItem as ListTileContent)?.leading ?? null

    // false: the tile takes no tap, long press, focus or key, and shows no state, as the
    // source's tile without onTap and onLongPress, whose InkWell is then inactive
    // (list_tile.dart:989-990). Unlike a disabled one it keeps the colors of an enabled
    // tile, and items in it keep taking their own input. Meant for rows that only show
    // something.
    property bool interactive: true

    // Return and Enter click a tile that is interactive (the source's ActivateIntent,
    // flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348); one that is not takes them
    // and does nothing, as with the keys the template clicks with (blockActivationKey)
    function activate(): void {
        if (control.interactive)
            control.click();
    }

    // Takes the keys with which the template clicks (Space, and Select where the platform
    // has it) away from it while the tile is not interactive, the press and the release
    function blockActivationKey(event: KeyEvent): void {
        event.accepted = !control.interactive && (event.key === Qt.Key_Space || event.key === Qt.Key_Select);
    }

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    // The default height of a tile of one line (list_tile.dart:1499-1507), also for an app's
    // content
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, control.Theme.visualDensity.baseSizeAdjustment.y + 56, implicitContentHeight + topPadding + bottomPadding)

    // EdgeInsetsDirectional.only(start: 16.0, end: 24.0)
    // (generated/list_tile_defaults_m3.g.dart:13)
    leftPadding: control.mirrored ? 24 : 16
    rightPadding: control.mirrored ? 16 : 24
    topPadding: 0
    bottomPadding: 0

    // IconThemeData.fallback (flutter: widgets/icon_theme_data.dart:52)
    icon.width: 24
    icon.height: 24

    // The source's tile takes the focus from the keyboard, not from a tap
    // (list_tile.dart:993); a delegate of the templates takes none by itself. An inactive
    // InkWell takes no focus at all (ink_well.dart:1349-1353, 1397-1398).
    focusPolicy: control.interactive ? Qt.TabFocus : Qt.NoFocus

    Accessible.role: Accessible.ListItem
    Accessible.name: control.text
    Accessible.selectable: true
    Accessible.selected: control.highlighted // list_tile.dart:1003

    // Space comes from the template
    Keys.onReturnPressed: control.activate()
    Keys.onEnterPressed: control.activate()
    Keys.onPressed: event => control.blockActivationKey(event)
    Keys.onReleased: event => control.blockActivationKey(event)
    onCanceled: (control.background as ListTileBackground)?.cancel()

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor

        enabled: control.interactive
    }

    // A delegate that is not interactive takes no press of a mouse or a finger: this area
    // takes every press before the template sees it, and is no part of an interactive
    // delegate. It lies over the delegate and below the content item, also an app's, which
    // Qt Quick Controls makes a child of the delegate after this area, so that the items of
    // the content keep their presses. Neither a handler nor an item with a negative z can
    // do it: the template takes a press after a handler of the delegate has grabbed it, and
    // an item with a negative z gets a press only after the delegate.
    // It takes no hover and sets no cursor, so that what lies around and in the delegate
    // keeps both, and it lets the wheel through to a list around it (a MouseArea accepts
    // the wheel only with a handler of it).
    MouseArea {
        anchors.fill: parent
        visible: !control.interactive
        hoverEnabled: false
        cursorShape: undefined
    }

    // Holds the Icon of icon.name while the content does not show it: the content takes it
    // as its leading item and gives it back to no parent. Invisible, so that the Icon draws
    // nothing here when an app replaced contentItem.
    Item {
        visible: false

        Icon {
            id: glyph

            name: control.icon.name
            size: control.icon.width
        }
    }

    // No ids on the background and the content item: an app that replaces one of them
    // then keeps Qt Quick Controls from creating the style's (deferred execution)
    background: ListTileBackground {
        interactive: control.interactive
        focused: control.interactive && control.visualFocus
        hovered: sensor.hovered
        pressed: control.down
        pressX: control.pressX
        pressY: control.pressY
    }

    contentItem: ListTileContent {
        title: control.text
        leading: control.icon.name !== "" ? glyph : null
        selected: control.highlighted
        mirrored: control.mirrored
    }
}
