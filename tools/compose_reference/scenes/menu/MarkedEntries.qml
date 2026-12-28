// SPDX-License-Identifier: BSD-3-Clause

// The series menu/item_select and menu/item_deselect: the style's Menu, open, with three
// entries that are selected, or no longer, with the trigger, as on the original's side
// (MenuScenes.kt, itemScene).
//
// - The containers of the first two entries have a marker color in every state and are covered
//   but for a slit at their right end: its height says how round their corners are. The marker
//   is set on containerItem, whose own color is none while an entry is not selected.
// - The container of the last one goes between the two colors of the original's side, of which
//   the selected one alone is closer than a half to the marker: the part is there from one
//   moment of the way on. The color is mixed by the container's own function from its own
//   share, with these two colors in the place of the theme's. Its icon is not shown: a selected
//   entry without an icon of its own has a check here (MenuItem.qml), and the original's shows
//   the icon the app gives, here none (Menu.kt:560, checkedLeadingIcon is null). Shown, the
//   check's dark pixels on the yellow container are closer to the marker than the container is,
//   and the part `fill` is found in them while the container itself is not.
// - The surface of the group is white and has no shadow, as the page.
//
// Not covered: the corners of the last entry of a group and of an only one, the colors of the
// texts and the icons, and an entry selected by a press, which shows its ink and closes the
// menu.

import QtQuick
import Material3
import Material3Compare
import "../shared"

Scene {
    id: scene

    readonly property MenuItemContainer filled: last.background as MenuItemContainer
    readonly property MenuGroupSurface group: (menu.groupCount > 0 ? menu.groupItemAt(0) : null) as MenuGroupSurface
    // Whether the entries are selected at the start
    property bool selected: false

    markers: ({
            first: "#FF00FF",
            middle: "#00FFFF",
            fill: "#FFFF00"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Item {
        x: 16
        y: 48

        Menu {
            id: menu

            visible: true
            x: 0
            y: 0

            MenuGroup {
                MenuItem {
                    id: first

                    checkable: true
                    checked: scene.selected !== scene.triggered

                    ColumnSlit {
                        at: 115
                    }
                }

                MenuItem {
                    id: middle

                    checkable: true
                    checked: scene.selected !== scene.triggered

                    ColumnSlit {
                        at: 115
                    }
                }

                MenuItem {
                    id: last

                    checkable: true
                    checked: scene.selected !== scene.triggered
                }
            }
        }
    }

    Binding {
        property: "color"
        target: first.containerItem
        value: scene.markers.first
        when: first.containerItem !== null
    }

    Binding {
        property: "color"
        target: middle.containerItem
        value: scene.markers.middle
        when: middle.containerItem !== null
    }

    Binding {
        property: "color"
        target: last.containerItem
        value: scene.filled?.mixed("#FFFF90", "#FFFF70", scene.filled.motion.fill) ?? "#ffffff"
        when: last.containerItem !== null
    }

    Binding {
        property: "color"
        target: last.iconItem
        value: "#00000000"
        when: last.iconItem !== null
    }

    Binding {
        property: "visible"
        target: scene.group?.shadowItem ?? null
        value: false
        when: scene.group !== null
    }

    Binding {
        property: "color"
        target: scene.group
        value: "#ffffff"
        when: scene.group !== null
    }
}
