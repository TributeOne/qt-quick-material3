// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): what its ListTile builds inside its content
// padding (list_tile.dart), with the defaults of Material 3
// (generated/list_tile_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The content of a list tile: the title, the subtitle and the items before and after them,
// placed by the source's layout (ListTileLayout). The contentItem of ListTile,
// SwitchListTile and the style's ItemDelegate, not an interface for apps; what its properties mean is written in
// ListTile.qml.
//
// The item is the source's _ListTile: the box inside the content padding. It takes the
// width it is given, and its implicit height is the height of the tile. The strings of the
// texts, whether it is selected and the colors of the texts are in ListTileTexts
// (listtiletexts.h), where these colors go over to new ones.
ListTileTexts {
    id: root

    property Item leading: null
    property Item trailing: null
    // Items in place of the texts; each wins over its string
    property Item titleContent: null
    property Item subtitleContent: null
    property bool isThreeLine: false
    property bool dense: false
    property bool mirrored: false
    property real horizontalTitleGap: 16
    property real minVerticalPadding: 8
    property real minLeadingWidth: 24
    property real minTileHeight: root.defaultTileHeight
    property int titleElide: Text.ElideNone
    property int subtitleElide: Text.ElideNone
    property int subtitleMaximumLineCount: 2147483647

    property color iconColor: root.Theme.colorScheme.onSurfaceVariant

    // _RenderListTile._defaultTileHeight (list_tile.dart:1499-1507)
    readonly property real defaultTileHeight: layout.defaultTileHeight

    // What stands in the place of each text, for measuring and tests: the content item
    // where there is one, otherwise the lines of the text; null where there is neither
    readonly property Item titleItem: root.titleContent ?? (root.title !== "" ? titleText : null)
    readonly property Item subtitleItem: root.subtitleContent ?? (root.subtitle !== "" ? subtitleText : null)
    // The texts are drawn where no content item stands in their place
    readonly property bool showsTitleText: root.titleContent === null && root.title !== ""
    readonly property bool showsSubtitleText: root.subtitleContent === null && root.subtitle !== ""

    // The color of icons in the tile (list_tile.dart:856-880): as that of the texts, with
    // iconColor in place of textColor, and always at once
    readonly property color effectiveIconColor: !root.enabled || root.dimmed ? root.disabledColor : root.selected ? root.selectedColor : root.iconColor

    // The styles of the texts, the tile's titleTextStyle and subtitleTextStyle: their font
    // and the height of their lines; never their color (list_tile.dart:927-955). Bound to
    // the defaults (generated/list_tile_defaults_m3.g.dart:28, 32). A dense tile has them
    // at the sizes 13 and 12 (list_tile.dart:931, 947) with the styles' own multiples for
    // the height of a line.
    property textStyle titleStyle: root.Theme.textTheme.bodyLarge
    property textStyle subtitleStyle: root.Theme.textTheme.bodyMedium
    readonly property real titleLineHeight: root.dense ? TextLeading.pixelLineHeight(13, root.titleStyle.lineHeight) : root.titleStyle.pixelLineHeight
    readonly property real subtitleLineHeight: root.dense ? TextLeading.pixelLineHeight(12, root.subtitleStyle.lineHeight) : root.subtitleStyle.pixelLineHeight

    // An ellipsis without a limit of the lines makes the subtitle one line, as the title
    readonly property bool subtitleOneLine: root.subtitleElide !== Text.ElideNone && root.subtitleMaximumLineCount === 2147483647

    // The items the content has made its children, to let go of them when they are replaced
    property Item adoptedLeading: null
    property Item adoptedTrailing: null
    property Item adoptedTitleContent: null
    property Item adoptedSubtitleContent: null

    function sized(base: font, pixelSize: real): font {
        base.pixelSize = pixelSize;
        return base;
    }

    // The baseline of an item in place of a text: its baselineOffset, and its height where
    // that is 0, which is an item without a baseline; the source takes the height of a
    // widget without one (list_tile.dart:1630-1633)
    function baselineOf(item: Item): real {
        return item.baselineOffset > 0 ? item.baselineOffset : item.height;
    }

    // Whether the item is in one of the slots now
    function holds(item: Item): bool {
        return item === root.leading || item === root.trailing || item === root.titleContent || item === root.subtitleContent;
    }

    // An item that only moved to another slot (the check box of CheckboxListTile from the
    // end to the start) stays
    function adopt(item: Item, adopted: Item): Item {
        if (adopted !== item && adopted !== null && adopted.parent === root && !root.holds(adopted)) {
            adopted.parent = null;
            const gone = adopted as IconButton;
            if (gone !== null)
                gone.themeColor = "transparent";
        }
        if (item !== null)
            item.parent = root;
        // The IconButtonTheme around the tile (list_tile.dart:898-904). Bound here and not by a
        // Binding, which every tile would have.
        const button = item as IconButton;
        if (button !== null && item !== adopted)
            root.colorButton(button);
        return item;
    }

    // By itself, since Qt compiles no function with another one in it, and adopt() names a type
    // (see defaults in IconButton.qml)
    function colorButton(button: IconButton): void {
        button.themeColor = Qt.binding(() => root.effectiveIconColor);
    }

    function adoptItems(): void {
        root.adoptedLeading = root.adopt(root.leading, root.adoptedLeading);
        root.adoptedTrailing = root.adopt(root.trailing, root.adoptedTrailing);
        root.adoptedTitleContent = root.adopt(root.titleContent, root.adoptedTitleContent);
        root.adoptedSubtitleContent = root.adopt(root.subtitleContent, root.adoptedSubtitleContent);
        layout.arrange(root, root.leading, root.titleContent, root.subtitleContent, root.trailing);
        root.styleLabels(root.leading, root.trailing);
    }

    // _RenderListTile.computeMaxIntrinsicWidth (list_tile.dart:1487-1496)
    implicitWidth: layout.titleStart + Math.max(root.titleItem?.implicitWidth ?? 0, root.subtitleItem?.implicitWidth ?? 0) + layout.adjustedTrailingWidth
    implicitHeight: layout.tileHeight

    selectedColor: root.Theme.colorScheme.primary
    disabledColor: root.Theme.disabledColor
    leadingAndTrailingStyle: root.Theme.textTheme.labelSmall // generated/list_tile_defaults_m3.g.dart:35
    titleStyleColor: root.Theme.colorScheme.onSurface // generated/list_tile_defaults_m3.g.dart:28
    subtitleStyleColor: root.Theme.colorScheme.onSurfaceVariant // generated/list_tile_defaults_m3.g.dart:32

    onLeadingChanged: root.adoptItems()
    onTrailingChanged: root.adoptItems()
    onTitleContentChanged: root.adoptItems()
    onSubtitleContentChanged: root.adoptItems()
    Component.onCompleted: root.adoptItems()

    ListTileLayout {
        id: layout

        tileWidth: root.width
        hasLeading: root.leading !== null
        leadingWidth: root.leading?.width ?? 0
        leadingHeight: root.leading?.height ?? 0
        hasTrailing: root.trailing !== null
        trailingWidth: root.trailing?.width ?? 0
        trailingHeight: root.trailing?.height ?? 0
        // without a title the source has an empty box in its place (list_tile.dart:937). A
        // content item is measured as it is, with the baseline of baselineOf()
        // (list_tile.dart:1630-1633).
        titleHeight: root.titleContent?.height ?? (root.title !== "" ? titleText.implicitHeight : 0)
        titleBaseline: root.titleContent !== null ? root.baselineOf(root.titleContent) : root.title !== "" ? titleText.baselineOffset : 0
        hasSubtitle: root.subtitleItem !== null
        subtitleHeight: root.subtitleContent?.height ?? (root.subtitle !== "" ? subtitleText.implicitHeight : 0)
        subtitleBaseline: root.subtitleContent !== null ? root.baselineOf(root.subtitleContent) : root.subtitle !== "" ? subtitleText.baselineOffset : 0
        isThreeLine: root.isThreeLine
        dense: root.dense
        visualDensity: root.Theme.visualDensity
        horizontalTitleGap: root.horizontalTitleGap
        minVerticalPadding: root.minVerticalPadding
        minLeadingWidth: root.minLeadingWidth
        minTileHeight: root.minTileHeight
        mirrored: root.mirrored
    }

    // The place of the leading and the trailing item. They keep their size. An item that
    // moves from one side to the other (the check box of CheckboxListTile) keeps the place
    // the binding of its new side gives it: the binding of its old side lets go of it
    // without putting back the value the item had before.
    Binding {
        target: root.leading
        property: "x"
        value: layout.leadingX
        when: root.leading !== null
        restoreMode: Binding.RestoreNone
    }

    Binding {
        target: root.leading
        property: "y"
        value: layout.leadingY
        when: root.leading !== null
        restoreMode: Binding.RestoreNone
    }

    Binding {
        target: root.trailing
        property: "x"
        value: layout.trailingX
        when: root.trailing !== null
        restoreMode: Binding.RestoreNone
    }

    Binding {
        target: root.trailing
        property: "y"
        value: layout.trailingY
        when: root.trailing !== null
        restoreMode: Binding.RestoreNone
    }

    // The place of the content items: as wide as the room of the texts, at the place of
    // the text; they keep their height. Nothing is put back: when a row of a list goes, the
    // content's own bindings have lost their ids already and would warn of the change.
    Binding {
        target: root.titleContent
        property: "x"
        value: layout.textX
        when: root.titleContent !== null
        restoreMode: Binding.RestoreNone
    }

    Binding {
        target: root.titleContent
        property: "y"
        value: layout.titleY
        when: root.titleContent !== null
        restoreMode: Binding.RestoreNone
    }

    Binding {
        target: root.titleContent
        property: "width"
        value: layout.textWidth
        when: root.titleContent !== null
        restoreMode: Binding.RestoreNone
    }

    Binding {
        target: root.subtitleContent
        property: "x"
        value: layout.textX
        when: root.subtitleContent !== null
        restoreMode: Binding.RestoreNone
    }

    Binding {
        target: root.subtitleContent
        property: "y"
        value: layout.subtitleY
        when: root.subtitleContent !== null
        restoreMode: Binding.RestoreNone
    }

    Binding {
        target: root.subtitleContent
        property: "width"
        value: layout.textWidth
        when: root.subtitleContent !== null
        restoreMode: Binding.RestoreNone
    }

    // IconTheme.merge (list_tile.dart:1014-1015): an Icon before or after the texts has
    // the tile's icon color
    Binding {
        target: root.leading as Icon
        property: "color"
        value: root.effectiveIconColor
        when: (root.leading as Icon) !== null
    }

    Binding {
        target: root.trailing as Icon
        property: "color"
        value: root.effectiveIconColor
        when: (root.trailing as Icon) !== null
    }

    // The icon theme is around the whole tile, so an Icon as a content item has the color
    // too
    Binding {
        target: root.titleContent as Icon
        property: "color"
        value: root.effectiveIconColor
        when: (root.titleContent as Icon) !== null
    }

    Binding {
        target: root.subtitleContent as Icon
        property: "color"
        value: root.effectiveIconColor
        when: (root.subtitleContent as Icon) !== null
    }

    Text {
        id: titleText

        x: layout.textX
        y: layout.titleY
        width: layout.textWidth
        // the tile carries the name
        Accessible.ignored: true
        visible: root.showsTitleText
        text: root.title
        textFormat: Text.PlainText
        // a Text of the source wraps unless it is told otherwise (flutter:
        // widgets/text.dart:67); with an ellipsis and no maxLines it is the first line,
        // cut (flutter 3.47.9: painting/text_painter.dart:928-943)
        wrapMode: root.titleElide === Text.ElideNone ? Text.Wrap : Text.NoWrap
        elide: root.titleElide
        maximumLineCount: root.titleElide === Text.ElideNone ? 2147483647 : 1
        horizontalAlignment: root.mirrored ? Text.AlignRight : Text.AlignLeft
        color: root.titleColor
        font: root.dense ? root.sized(root.titleStyle.font, 13) : root.titleStyle.font
        lineHeightMode: Text.FixedHeight
        lineHeight: root.titleLineHeight
        topPadding: TextLeading.topPadding(titleText.font, titleText.lineHeight, titleText.verticalAlignment)
        bottomPadding: TextLeading.bottomPadding(titleText.font, titleText.lineHeight, titleText.verticalAlignment)
    }

    Text {
        id: subtitleText

        x: layout.textX
        y: layout.subtitleY
        width: layout.textWidth
        Accessible.ignored: true
        visible: root.showsSubtitleText
        text: root.subtitle
        textFormat: Text.PlainText
        // as the title, and with maxLines the last line allowed is the one that is cut
        // (painting/text_painter.dart:928-943); Text.elide cuts a line of a wrapped text
        // only with Text.ElideRight
        wrapMode: root.subtitleOneLine ? Text.NoWrap : Text.Wrap
        elide: root.subtitleElide
        maximumLineCount: root.subtitleOneLine ? 1 : root.subtitleMaximumLineCount
        horizontalAlignment: root.mirrored ? Text.AlignRight : Text.AlignLeft
        color: root.subtitleColor
        font: root.dense ? root.sized(root.subtitleStyle.font, 12) : root.subtitleStyle.font
        lineHeightMode: Text.FixedHeight
        lineHeight: root.subtitleLineHeight
        topPadding: TextLeading.topPadding(subtitleText.font, subtitleText.lineHeight, subtitleText.verticalAlignment)
        bottomPadding: TextLeading.bottomPadding(subtitleText.font, subtitleText.lineHeight, subtitleText.verticalAlignment)
    }
}
