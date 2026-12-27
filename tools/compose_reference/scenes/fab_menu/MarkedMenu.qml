// SPDX-License-Identifier: BSD-3-Clause

// A menu of the series fab_menu/menu_*: the style's FloatingActionButtonMenu in a room of
// 120 by the scene's height, as on the original's side (FabMenuScenes.kt, MarkedMenu). The
// menu fills its room, in which it stands at the bottom and at the side its items are
// aligned to.
//
// - colors: the color of each item's container, from the top. An item has an icon and no
//   label, so it is 72 wide and 56 high, as the original's side's item with a box of 24 in
//   the place of its icon. The icon has the item's color, so it is not seen on an item
//   that fades as one picture, as the original's does (FloatingActionButtonMenu.kt:374)
//   and the style's (FloatingActionButtonMenuItem.qml, layer.enabled). On an item whose
//   container and content faded each by itself it would show, darker than the container,
//   and the mixes at its edge would come close to other markers.
// - contentColor: with a color that is not transparent, the icon of the item contentAt, or
//   of the item at the bottom, has that color and is backed by a block of it that fills
//   iconItem: where the content of an item stands while the item is narrower than it, and
//   whether it fades with its item (MenuOfThree.qml). The block is antialiased, since the
//   style rounds no place to whole device pixels.
// - The button is a block of 56 by buttonHeight in a color that is no marker, as on the
//   original's side: the menu takes any item as its button, and the toggle button, which has
//   scenes of its own, would bring a shadow that the tinted strips take for a part. The
//   block is no part: where the menu puts its button is compared by no scene.
// - tinted: behind every item lies a strip in the tint of its color, the marker with 128 in
//   the place of each 0, as high as the item and 2 more above and below. Over it an item
//   that fades is found from a low opacity on, once the channel of 128 is 127
//   (m3series/measure.py, steps 1 and 3): from 1/256 where the renderer rounds; over white
//   from one half on.
// - rtl: the menu is laid out from right to left.

pragma ComponentBehavior: Bound
import QtQuick
import Material3

Item {
    id: room

    property int alignment: Qt.AlignRight
    property real buttonHeight: 56
    property list<color> colors
    // The index of the item with contentColor; -1: the item at the bottom
    property int contentAt: -1
    property color contentColor: "#00000000"
    property bool expanded: false
    property bool rtl: false
    property bool tinted: false

    function tint(marker: color): color {
        return Qt.rgba(Math.max(marker.r, 128 / 255), Math.max(marker.g, 128 / 255), Math.max(marker.b, 128 / 255), 1);
    }

    width: 120

    Repeater {
        model: room.tinted ? room.colors.length : 0

        Rectangle {
            required property int index

            color: room.tint(room.colors[index])
            height: 60
            width: room.width
            // the item's bottom is 16, the button, 8 and the items below it above the room's
            y: room.height - 16 - room.buttonHeight - 8 - (room.colors.length - 1 - index) * 60 + 2 - height
        }
    }

    FloatingActionButtonMenu {
        LayoutMirroring.childrenInherit: true
        LayoutMirroring.enabled: room.rtl
        anchors.fill: parent
        expanded: room.expanded
        horizontalAlignment: room.alignment

        button: Rectangle {
            color: "#00FF00"
            height: room.buttonHeight
            width: 56
        }

        Repeater {
            model: room.colors.length

            FloatingActionButtonMenuItem {
                id: item

                required property int index
                readonly property bool marked: room.contentColor.a > 0 && item.index === (room.contentAt < 0 ? room.colors.length - 1 : room.contentAt)

                backgroundColor: room.colors[index]
                foregroundColor: item.marked ? room.contentColor : room.colors[index]
                icon.name: "add"

                Rectangle {
                    anchors.fill: parent
                    antialiasing: true
                    color: room.contentColor
                    parent: item.iconItem
                    visible: item.marked
                }
            }
        }
    }
}
