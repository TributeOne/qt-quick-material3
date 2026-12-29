// SPDX-License-Identifier: BSD-3-Clause

// A MenuAnchor of 80 by 40 at the top left of the scene, 16 from both edges, with its menu open:
// an entry with an icon and a shortcut, one with a check box, one with a radio button, one with a
// submenu and a disabled one with an icon at its end.
//
// container is the background of the menu, item_<name> the entries, label_<name> their lines,
// icon, arrow and trailing the icons and shortcut the shortcut. In the state submenu,
// sub_container is the background of the submenu, sub_item its entry and sub_label the line of that.
//
// States: open is the settled menu; item_hovered has the mouse pointer on the second entry, submenu
// on the fourth, whose submenu opens. The program moves the pointer there.

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property MenuItem submenuItem: submenu.parent as MenuItem
    readonly property var menuParts: ({
            container: surface(menu.background),
            item_icon: surface(iconItem),
            label_icon: text(iconItem.labelItem),
            icon: icon(iconItem.iconItem),
            shortcut: text(iconItem.trailingLabelItem),
            item_check: surface(checkItem),
            label_check: text(checkItem.labelItem),
            item_radio: surface(radioItem),
            label_radio: text(radioItem.labelItem),
            item_submenu: surface(scene.submenuItem),
            label_submenu: text(scene.submenuItem?.labelItem ?? null),
            arrow: icon(scene.submenuItem?.arrowItem ?? null),
            item_disabled: surface(disabledItem),
            label_disabled: text(disabledItem.labelItem),
            trailing: icon(disabledItem.trailingIconItem)
        })

    parts: scene.sceneState !== "submenu" ? scene.menuParts : Object.assign({
        sub_container: surface(submenu.background),
        sub_item: surface(subItem),
        sub_label: text(subItem.labelItem)
    }, scene.menuParts)
    pointerTarget: scene.sceneState === "item_hovered" ? checkItem : scene.sceneState === "submenu" ? scene.submenuItem : null

    Component.onCompleted: anchor.open()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    MenuAnchor {
        id: anchor

        x: 16
        y: 16

        menu: Menu {
            id: menu

            MenuItem {
                id: iconItem

                icon.name: "edit"
                action: Action {
                    text: "Reload"
                    shortcut: "F5"
                }
            }

            MenuItem {
                id: checkItem

                text: "Hidden"
                checkable: true
                checked: true
            }

            MenuItem {
                id: radioItem

                text: "By name"
                checkable: true
                checked: true
                autoExclusive: true
            }

            Menu {
                id: submenu

                title: "Move to"

                MenuItem {
                    id: subItem

                    text: "Archive"
                }
            }

            MenuItem {
                id: disabledItem

                text: "Delete"
                trailingIcon: "delete"
                enabled: false
            }
        }

        Item {
            width: 80
            height: 40
        }
    }
}
