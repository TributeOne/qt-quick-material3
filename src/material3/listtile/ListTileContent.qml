// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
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
// texts, whether it is selected, and the colors of the texts and of the icons are in
// ListTileTexts (listtiletexts.h), where the colors of the texts go over to new ones.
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
    property int titleMaximumLineCount: 2147483647
    property int subtitleMaximumLineCount: 2147483647

    // _RenderListTile._defaultTileHeight (list_tile.dart:1499-1507)
    readonly property real defaultTileHeight: layout.defaultTileHeight

    // What stands in the place of each text, for measuring and tests: the content item
    // where there is one, otherwise the lines of the text; null where there is neither
    readonly property Item titleItem: root.titleContent ?? (root.title !== "" ? titleText : null)
    readonly property Item subtitleItem: root.subtitleContent ?? (root.subtitle !== "" ? subtitleText : null)
    // The texts are drawn where no content item stands in their place
    readonly property bool showsTitleText: root.titleContent === null && root.title !== ""
    readonly property bool showsSubtitleText: root.subtitleContent === null && root.subtitle !== ""

    // The styles of the texts, the tile's titleTextStyle and subtitleTextStyle: their font
    // and the height of their lines; never their color (list_tile.dart:927-955). Bound to
    // the defaults (generated/list_tile_defaults_m3.g.dart:28, 32). A dense tile has them
    // at the sizes 13 and 12, the styles' copyWith(fontSize: ...) (list_tile.dart:927-947),
    // which keeps the style's multiple and its text scale (decision 0026).
    property textStyle titleStyle: root.Theme.textTheme.bodyLarge
    property textStyle subtitleStyle: root.Theme.textTheme.bodyMedium
    readonly property textStyle drawnTitleStyle: root.dense ? root.titleStyle.copyWith(13) : root.titleStyle
    readonly property textStyle drawnSubtitleStyle: root.dense ? root.subtitleStyle.copyWith(12) : root.subtitleStyle
    readonly property real titleLineHeight: root.drawnTitleStyle.pixelLineHeight
    readonly property real subtitleLineHeight: root.drawnSubtitleStyle.pixelLineHeight

    // An ellipsis without a limit of the lines makes a text one line
    readonly property bool titleOneLine: root.titleElide !== Text.ElideNone && root.titleMaximumLineCount === 2147483647
    readonly property bool subtitleOneLine: root.subtitleElide !== Text.ElideNone && root.subtitleMaximumLineCount === 2147483647

    // The items the content has made its children, to let go of them when they are replaced
    property Item adoptedLeading: null
    property Item adoptedTrailing: null
    property Item adoptedTitleContent: null
    property Item adoptedSubtitleContent: null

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
        root.tintIcons(root.leading as Icon, root.trailing as Icon, root.titleContent as Icon, root.subtitleContent as Icon);
    }

    // _RenderListTile.computeMaxIntrinsicWidth (list_tile.dart:1487-1496)
    implicitWidth: layout.titleStart + Math.max(root.titleItem?.implicitWidth ?? 0, root.subtitleItem?.implicitWidth ?? 0) + layout.adjustedTrailingWidth
    implicitHeight: layout.tileHeight

    selectedColor: root.Theme.colorScheme.primary
    disabledColor: root.Theme.disabledColor
    leadingAndTrailingStyle: root.Theme.textTheme.labelSmall // generated/list_tile_defaults_m3.g.dart:35
    titleStyleColor: root.Theme.colorScheme.onSurface // generated/list_tile_defaults_m3.g.dart:28
    subtitleStyleColor: root.Theme.colorScheme.onSurfaceVariant // generated/list_tile_defaults_m3.g.dart:32
    iconColor: root.Theme.colorScheme.onSurfaceVariant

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
        // a deviation from the source: with native lines the texts of two lines keep their
        // place against the tile's middle at every density (listtilelayout.h, decision 0030)
        targetsFollowDensity: root.drawnTitleStyle.nativeLineHeight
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
        // cut, and with maxLines the last line allowed is the one that is cut (flutter
        // 3.47.9: painting/text_painter.dart:928-943); Text.elide cuts a line of a wrapped
        // text only with Text.ElideRight
        wrapMode: root.titleOneLine ? Text.NoWrap : Text.Wrap
        elide: root.titleElide
        maximumLineCount: root.titleOneLine ? 1 : root.titleMaximumLineCount
        // TextAlign.start, by the layout and not by the letters. Qt turns the side round
        // itself where the text inherits the mirroring.
        horizontalAlignment: root.mirrored && !titleText.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        color: root.titleColor
        font: root.drawnTitleStyle.font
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
        // as the title
        wrapMode: root.subtitleOneLine ? Text.NoWrap : Text.Wrap
        elide: root.subtitleElide
        maximumLineCount: root.subtitleOneLine ? 1 : root.subtitleMaximumLineCount
        // as the title
        horizontalAlignment: root.mirrored && !subtitleText.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        color: root.subtitleColor
        font: root.drawnSubtitleStyle.font
        lineHeightMode: Text.FixedHeight
        lineHeight: root.subtitleLineHeight
        topPadding: TextLeading.topPadding(subtitleText.font, subtitleText.lineHeight, subtitleText.verticalAlignment)
        bottomPadding: TextLeading.bottomPadding(subtitleText.font, subtitleText.lineHeight, subtitleText.verticalAlignment)
    }
}
