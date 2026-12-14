// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its ListTile (list_tile.dart) with the defaults of
// Material 3 (generated/list_tile_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A row of a list: a title, below it an optional subtitle, and an optional item before and
// after them. The source's ListTile (list_tile.dart:391), with its names:
//
//     ListTile {
//         width: parent.width
//         title: "Title"
//         subtitle: "Supporting text"
//         leading: Icon {
//             name: "bookmark_border"
//         }
//         trailing: Icon {
//             name: "more_vert"
//         }
//         onClicked: console.log("tapped")
//     }
//
// From Qt (QtQuick.Templates.ItemDelegate): enabled, clicked() (the source's onTap),
// pressAndHold() (onLongPress), and the paddings, which are the source's contentPadding:
// 16 at the start and 24 at the end, the other way round in a mirrored layout
// (LayoutMirroring). text, icon and highlighted of the template are not used.
//
// The tile takes the width it is given. Its height follows its content: 56, 72 and 88 for
// one, two and three lines, 48, 64 and 76 when dense, plus four pixels per step of
// Theme.visualDensity (so 48, 64 and 80 on the desktop), and more where the texts need it.
// The texts wrap; the title is meant to be one line, the subtitle one line, or two with
// isThreeLine (list_tile.dart:440-441, 451-453), and titleElide, subtitleElide and
// subtitleMaximumLineCount keep them to that.
//
// leading and trailing are items of any kind. The tile makes them its children and places
// them; they keep their size. An Icon among them is drawn in the tile's icon color
// (iconColor, selectedColor in a selected tile, the theme's disabled color in a disabled
// one), as the source's icon theme does it, and that holds also when the app sets the
// Icon's color: the tile's binding is the stronger one. An icon that is to keep a color of
// its own is put inside an Item, or the color is given to the tile as iconColor.
// An IconButton has that color too, as below the source's icon button theme (list_tile.dart:
// 898-904), whatever its variant and whether it is selected; here its own color wins, if it has one.
//
// A Label as leading or trailing has leadingAndTrailingTextStyle, labelSmall by default, in the
// color of the subtitle: onSurfaceVariant, or textColor, selectedColor or the disabled color.
// As in the source a look of the Label's own wins, the font and the color each by itself, also
// one that comes later. The tile tells it by comparing (listtilelabel_p.h): what is as a Label
// has it without more gets the tile's, everything else is the app's. The gap in it: a Label to
// which the app gives exactly that look on purpose gets the tile's all the same. Such a Label
// goes into an Item; only the item itself is asked, not what is in it. A plain Text keeps its
// look in any case.
//
// titleContent and subtitleContent are items in place of the texts: the source's title
// and subtitle are widgets (list_tile.dart:443, 464), a row of buttons for example. Each
// wins over its string where it is set. The tile makes the item its child, as leading and
// trailing, and places it in the line's spot: as wide as the room between leading and
// trailing (the tile sets its width), as high as it is; the tile grows where it is higher.
// The height of the tile follows whether there is a subtitle (subtitle or
// subtitleContent) and isThreeLine, as in the source, not the kind of item
// (list_tile.dart:486-500, 1499-1509). The layout places an item by its baseline as it
// places a text (list_tile.dart:1630-1640): that is the item's baselineOffset. Text,
// Label and TextField set it; for a Row, a Column, a layout or a button of this style the
// app sets it, to the baseline of its first label for example (label.y +
// label.baselineOffset in the item's coordinates). Left at 0 it is an item without a
// baseline, and its bottom is taken, as the source takes the height of a widget without
// one (list_tile.dart:1630-1633). The item keeps its own colors: the source's text style
// reaches only Text widgets. An Icon as the item has the tile's icon color, as in leading
// and trailing (the source's IconTheme.merge is around the whole tile,
// list_tile.dart:1014-1015). The strings stay what assistive technology reads: an app
// that uses content sets the tile's Accessible.name and description itself where the
// strings are empty.
//
// States: hovered, focused (by the keyboard) and pressed are shown over the whole tile in
// the colors of ListTileBackground. A selected tile has no fill in Material 3; its texts
// and icons have selectedColor. A disabled tile has the theme's disabled color (black or
// white at 38 %) for texts and icons, takes no input and shows no state. A tile with
// interactive false is the source's tile without onTap and onLongPress
// (list_tile.dart:989-990): it keeps the colors of an enabled tile, but takes no tap, long
// press, focus or key and shows no state; the items in it keep their own input. A press
// beside them goes to what lies behind the tile, the list for example (pressblocker.h); the
// source's tile keeps it from what lies behind and gives it to what is around it only.
//
// dimmed is the source's enabled: false (list_tile.dart:628): the tile looks disabled and takes
// no tap, as with interactive false, but what is in it goes on working, the button at the end
// of a row for example. Qt's enabled takes everything in the tile along.
//
// Keyboard: reached with the Tab key; Space, Return and Enter click it (the source's
// ActivateIntent, flutter: widgets/app.dart:1346-1348). For assistive technology it is a
// list item with the title as its name, the subtitle as its description and the selected
// state. On iOS it is a button, or a text where it takes no tap, named by both texts (toldName in
// listtiletexts.h). While the tile is dimmed, its container is that element in its place, told as
// not enabled, which Accessible cannot say of a tile that is; what is in the tile stays beside it.
//
// For measuring and tests, read-only: background is the container, titleItem and
// subtitleItem are what stands in the place of the two texts: the content item where there
// is one, otherwise the box of the text (as wide as the room between leading and trailing,
// as high as its lines); null without either. leadingItem and trailingItem are the items
// given as leading and trailing.
//
// Not ported: the source's style and shape, titleAlignment (it is
// ListTileTitleAlignment.threeLine, the default of Material 3), and the limit of the height of leading and trailing
// (list_tile.dart:1533-1540): an item higher than the tile reaches out of it.
T.ItemDelegate {
    id: control

    // The item before the title and the subtitle
    property Item leading: null
    property string title
    property string subtitle
    // Items in place of the title and the subtitle, the source's widgets as title and
    // subtitle (list_tile.dart:443, 464); each wins over its string where it is set, and
    // is placed by its baselineOffset (see above)
    property Item titleContent: null
    property Item subtitleContent: null
    // The item after the title and the subtitle
    property Item trailing: null

    // The subtitle has two lines: a tile of three lines, which is higher and has leading
    // and trailing at its top (list_tile.dart:1503, 140-148)
    property bool isThreeLine: false
    // A lower tile with smaller texts (list_tile.dart:931, 947, 1503-1505)
    property bool dense: false
    property bool selected: false

    // The gap between the texts and leading or trailing, before the horizontal density
    // changes it by two pixels a step (list_tile.dart:1035, 1413)
    property real horizontalTitleGap: 16
    // The least distance of the texts from the top and the bottom
    // (generated/list_tile_defaults_m3.g.dart:15)
    property real minVerticalPadding: 8
    // The least width kept for leading (generated/list_tile_defaults_m3.g.dart:14)
    property real minLeadingWidth: 24
    // The least height of the tile inside its vertical padding. Bound to the source's
    // default for the number of lines, dense and the visual density
    // (list_tile.dart:1499-1509).
    property real minTileHeight: content.defaultTileHeight

    // How the title and the subtitle are cut where they do not fit: the source's
    // TextOverflow of the app's Text (list_tile.dart:440-441, 451-453). Text.ElideNone,
    // the default, wraps them and the tile grows; Text.ElideRight is the source's
    // TextOverflow.ellipsis: without a limit of the lines the text is one line, the first,
    // ending in an ellipsis (flutter 3.47.9: painting/text_painter.dart:928-943). The
    // other values of Text.elide cut one line as Qt does.
    property int titleElide: Text.ElideNone
    property int subtitleElide: Text.ElideNone
    // The most lines of the subtitle, the source's Text.maxLines. The default is the
    // largest int, which is no limit, as Text.maximumLineCount has it. With
    // subtitleElide Text.ElideRight the last of these lines ends in an ellipsis, without
    // it the lines after them are left out. The tile's height follows the lines shown.
    property int subtitleMaximumLineCount: 2147483647

    // generated/list_tile_defaults_m3.g.dart:42
    property color iconColor: control.Theme.colorScheme.onSurfaceVariant
    // The color of both texts. Not set, which is the default, the title is onSurface and
    // the subtitle onSurfaceVariant, the colors of their styles
    // (generated/list_tile_defaults_m3.g.dart:28, 32).
    property color textColor
    // The styles of the title and the subtitle: they give the font and the height of the
    // lines. The color is the tile's in any case (textColor, selectedColor, the disabled
    // color), and a dense tile sets the sizes 13 and 12 (list_tile.dart:927-955). Bound to
    // the defaults bodyLarge and bodyMedium (generated/list_tile_defaults_m3.g.dart:28, 32);
    // an app assigns a style of the text theme, Theme.textTheme.titleMedium for example.
    property textStyle titleTextStyle: control.Theme.textTheme.bodyLarge
    property textStyle subtitleTextStyle: control.Theme.textTheme.bodyMedium
    // The style of a Label as leading or trailing (generated/list_tile_defaults_m3.g.dart:35-36)
    property textStyle leadingAndTrailingTextStyle: control.Theme.textTheme.labelSmall
    // The color of texts and icons in a selected tile
    // (generated/list_tile_defaults_m3.g.dart:39)
    property color selectedColor: control.Theme.colorScheme.primary
    // The fill (generated/list_tile_defaults_m3.g.dart:25)
    property color tileColor: "#00000000"
    // The fill of a selected tile. Without it the source takes the default, not tileColor
    // (list_tile.dart:831-835).
    property color selectedTileColor: "#00000000"

    readonly property Item titleItem: content.titleItem
    readonly property Item subtitleItem: content.subtitleItem
    readonly property Item leadingItem: control.leading
    readonly property Item trailingItem: control.trailing

    // false: the tile takes no tap, long press, focus or key, and shows no state, as the
    // source's tile without onTap and onLongPress, whose InkWell is then inactive
    // (list_tile.dart:989-990). Unlike a disabled one it keeps the colors of an enabled
    // tile, and items in it keep taking their own input. Meant for rows that only show
    // something.
    property bool interactive: true

    // true: the tile looks disabled and takes nothing, and the items in it work as before: the
    // source's enabled false (list_tile.dart:628)
    property bool dimmed: false

    // Whether the tile takes a tap, a long press, the focus or a key, and shows a state
    readonly property bool takesInput: control.interactive && !control.dimmed

    // Return and Enter click a tile that is interactive (the source's ActivateIntent,
    // flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348); one that is not takes them
    // and does nothing, as with the keys the template clicks with (blockActivationKey)
    function activate(): void {
        if (control.takesInput)
            control.click();
    }

    // The container as the element for assistive technology while the tile is dimmed: only a
    // disabled item is told as one, and the tile itself would disable what is in it. Set once,
    // at the first time, so that a tile that is never dimmed has nothing of it.
    function tellDimmed(): void {
        const surface = control.background;
        if (surface === null)
            return;
        surface.enabled = Qt.binding(() => !control.dimmed);
        surface.Accessible.ignored = Qt.binding(() => !control.dimmed);
        surface.Accessible.role = Qt.binding(() => control.Accessible.role);
        surface.Accessible.name = Qt.binding(() => control.Accessible.name);
        surface.Accessible.description = Qt.binding(() => control.Accessible.description);
        surface.Accessible.selectable = true;
        surface.Accessible.selected = Qt.binding(() => control.selected);
        // read in the order of the children: the row and then what is in it
        DialogOrder.stackLast(control.contentItem);
    }

    // Takes the keys with which the template clicks (Space, and Select where the platform
    // has it) away from it while the tile is not interactive, the press and the release
    function blockActivationKey(event: KeyEvent): void {
        event.accepted = !control.takesInput && (event.key === Qt.Key_Space || event.key === Qt.Key_Select);
    }

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)

    // EdgeInsetsDirectional.only(start: 16.0, end: 24.0)
    // (generated/list_tile_defaults_m3.g.dart:13)
    leftPadding: control.mirrored ? 24 : 16
    rightPadding: control.mirrored ? 16 : 24
    topPadding: 0
    bottomPadding: 0

    // The source's tile takes the focus from the keyboard, not from a tap
    // (list_tile.dart:993); a delegate of the templates takes none by itself. An inactive
    // InkWell takes no focus at all (ink_well.dart:1349-1353, 1397-1398).
    focusPolicy: control.takesInput ? Qt.TabFocus : Qt.NoFocus

    // on iOS a button, or a text without a tap, as the source's (list_tile.dart:1002)
    Accessible.role: !content.toldAsOnIos ? Accessible.ListItem : control.interactive ? Accessible.Button : Accessible.StaticText
    Accessible.name: content.toldName
    Accessible.description: content.toldDescription
    Accessible.ignored: control.dimmed
    Accessible.selectable: true
    Accessible.selected: control.selected // list_tile.dart:1003

    // Space comes from the template
    Keys.onReturnPressed: control.activate()
    Keys.onEnterPressed: control.activate()
    Keys.onPressed: event => control.blockActivationKey(event)
    Keys.onReleased: event => control.blockActivationKey(event)
    onDimmedChanged: {
        if (control.dimmed)
            control.tellDimmed();
    }
    // only a release is a tap (StateLayer.confirm)
    onDownChanged: {
        if (!control.down)
            container.cancel();
    }
    // A word still being composed is in a text field's text before clicked()
    // (textfield/composedtext.h)
    onReleased: {
        ComposedText.commit();
        container.confirm();
    }

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor

        enabled: control.takesInput
    }

    // A tile that is not interactive takes no press of a mouse or a finger, nor does it look
    // as if it did (pressblocker.h): what is in it keeps its presses, and the others go to
    // what lies behind it, the list for example
    PressBlocker {
        target: control
        active: !control.takesInput
    }

    background: ListTileBackground {
        id: container

        // list_tile.dart:836
        color: control.selected ? control.selectedTileColor : control.tileColor
        interactive: control.takesInput
        focused: control.takesInput && control.visualFocus
        hovered: sensor.hovered
        pressed: control.down
        pressX: control.pressX
        pressY: control.pressY
    }

    contentItem: ListTileContent {
        id: content

        title: control.title
        subtitle: control.subtitle
        leading: control.leading
        trailing: control.trailing
        titleContent: control.titleContent
        subtitleContent: control.subtitleContent
        isThreeLine: control.isThreeLine
        dense: control.dense
        selected: control.selected
        dimmed: control.dimmed
        mirrored: control.mirrored
        horizontalTitleGap: control.horizontalTitleGap
        minVerticalPadding: control.minVerticalPadding
        minLeadingWidth: control.minLeadingWidth
        minTileHeight: control.minTileHeight
        titleElide: control.titleElide
        subtitleElide: control.subtitleElide
        subtitleMaximumLineCount: control.subtitleMaximumLineCount
        titleStyle: control.titleTextStyle
        subtitleStyle: control.subtitleTextStyle
        leadingAndTrailingStyle: control.leadingAndTrailingTextStyle
        textColor: control.textColor
        iconColor: control.iconColor
        selectedColor: control.selectedColor
    }
}
