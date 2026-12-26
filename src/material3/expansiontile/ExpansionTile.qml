// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its ExpansionTile (expansion_tile.dart) with the
// defaults of Material 3 (generated/expansion_tile_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A list tile with an arrow at its end that shows more below it, and hides it again: the
// source's ExpansionTile (expansion_tile.dart:138), an extra type of this style
// (docs/decisions/0015), with its names:
//
//     ExpansionTile {
//         width: parent.width
//         title: qsTr("Tracks")
//         subtitle: qsTr("12 tracks")
//         content: Column {
//             Repeater {
//                 model: 12
//
//                 ListTile { required property int index; width: parent.width; title: index }
//             }
//         }
//     }
//
// Short references in this file: ET expansion_tile.dart, ETD
// generated/expansion_tile_defaults_m3.g.dart, ML material_localizations.dart.
//
// The tile takes the width it is given. It is as high as its header, the content while it is
// open, and one above and one below for two lines, which keep their room while they are not
// seen (ET:750): a closed tile is 2 higher than its ListTile.
//
// content is the source's children: one item with everything in it, a Column for several rows.
// It is a Component, into which QML makes an item written after "content:" by itself; the ids
// in it are not seen from outside. It is made when the tile opens and goes when it has closed,
// with everything that was typed into it. The tile makes it as wide as itself, whatever width
// it has, and as high as it wants to be; what is to stand at the start or in the middle is laid
// out in it. It is no default property: an item or a Binding written into the tile without a
// name would become the content.
//
// expanded: whether the tile is open. There are two ways, as with a RadioListTile. By default
// a tap turns expanded, and toggled() tells it. Or the app's model has it: with
// expandable: false a tap gives clicked() and nothing else, and the tile opens when the expanded
// the app has bound changes, so that a row of a list finds its state again when it was scrolled
// out and made anew:
//
//     delegate: ExpansionTile {
//         required property int index
//         required property bool open
//
//         width: ListView.view.width
//         title: qsTr("Group %1").arg(index)
//         expandable: false
//         expanded: open
//         onClicked: groups.setProperty(index, "open", !open)
//         content: ...
//     }
//
// A tile that is open when it is made shows its content in its first picture. Otherwise the
// way takes 200 ms (ET:29); a tap on the way turns it around. While nobody sees the tile, or
// where a view with reuseItems gives it to another row, the new state is shown at once
// (expansionframe.h).
//
// leading and dense are those of ListTile. The header is one (ET:673-695), with the differences
// the source makes: the subtitle has the color of the title, onSurface (ETD:18, 24), and the
// icons, the arrow and an Icon in leading, go from onSurfaceVariant to primary while the tile
// opens (ETD:27, 21). A disabled tile has a disabled header; that it can still be opened by the
// app is as in the source, but its content is disabled with it, which is how Qt Quick's
// enabled works.
//
// Nothing has a fill: the tile shows what it lies on, a Card for example, whose shadow and
// height then follow it. The two lines are in the color scheme's outline when it is open
// (ET:854-855, theme_data.dart:551).
//
// Keyboard: the header is reached with the Tab key and opens and closes with Space, Return and
// Enter, as every ListTile is clicked. The focus of an item in the content goes to the header
// when the content goes.
//
// For assistive technology the header is the element, headerItem, and not the whole tile: a
// button with the title as its name, whose description is the subtitle and whether the tile is
// expanded or collapsed (ML:1298, 1301), on iOS and macOS with what a tap does (ET:664-670,
// ML:1286, 1289); on iOS the name has the subtitle as well (toldName in listtiletexts.h). A
// change is announced too (ET:575-621). The texts are English, for the app to translate
// (docs/decisions/0018). A name and a press action of the app's own belong on the header:
//
//     Binding {
//         target: tile.headerItem.Accessible
//         property: "name"
//         value: qsTr("Tracks of this album")
//     }
//     Connections {
//         target: tile.headerItem.Accessible
//         function onPressAction() { ... }
//     }
//
// For measuring and tests, read-only: headerItem is the ListTile, with its parts (titleItem,
// subtitleItem, leadingItem, and trailingItem, the arrow); bodyItem is the box in which the
// content is seen, null while the tile is closed. A test that taps the tile taps its header:
// the middle of an open tile is in the content.
//
// Known deviations from the source: on the way the lower line lies on whole pixels of the
// screen, where the source's is half in each of two. Qt Quick has no expanded state for
// assistive technology (Accessible), so it is text. The source's hints for the tap on Android,
// "Expand for more details" and "Collapse" (ML:1292, 1295), have no counterpart in Qt.
//
// Not ported: controller, trailing, showTrailingIcon, controlAffinity, initiallyExpanded (it is
// expanded), maintainState, tilePadding, childrenPadding, expandedAlignment,
// expandedCrossAxisAlignment, the background colors, the text and icon colors, shape,
// collapsedShape, clipBehavior, splashColor, visualDensity, minTileHeight, enableFeedback,
// expansionAnimationStyle, statesController, ExpansionTileTheme.
ExpansionFrame {
    id: root

    property string title
    property string subtitle
    // The item before the texts
    property Item leading: null
    property bool dense: false

    readonly property ListTile headerItem: tile

    // collapsedHint and expandedHint of the source, which are the other way round than their
    // names say (ML:1298, 1301)
    readonly property string stateText: root.expanded ? qsTr("Expanded") : qsTr("Collapsed")

    colorScheme: root.Theme.colorScheme

    onAnnounced: tile.Accessible.announce(root.stateText)

    header: ListTile {
        id: tile

        readonly property string toldSubtitle: (tile.contentItem as ListTileContent)?.toldDescription ?? ""
        // expansionTileExpandedHint and expansionTileCollapsedHint (ML:1286, 1289; ET:664-670)
        readonly property bool tellsTap: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS
        readonly property string tapText: !tile.tellsTap ? "" : root.expanded ? qsTr("double tap to collapse") : qsTr("double tap to expand")

        title: root.title
        subtitle: root.subtitle
        leading: root.leading
        dense: root.dense
        textColor: root.colorScheme.onSurface // ETD:18, 24
        iconColor: root.iconColor

        Accessible.role: Accessible.Button
        Accessible.description: (tile.toldSubtitle !== "" ? tile.toldSubtitle + "\n" : "") + root.stateText + (tile.tapText !== "" ? "\n " + tile.tapText : "")

        onClicked: root.tap()

        trailing: Icon {
            name: "expand_more" // ET:640
            rotation: 360 * root.iconTurns
        }
    }
}
