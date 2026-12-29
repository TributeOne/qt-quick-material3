// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the row of a MenuItemButton and of a SubmenuButton,
// _MenuItemLabel, and the boxes of CheckboxMenuButton and RadioMenuButton (menu_anchor.dart),
// with the defaults of generated/menu_defaults_m3.g.dart.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The contentItem of a MenuItem of a menu anchor or a menu bar, and of every MenuItem that opens
// a submenu, with Theme.Material3. Nothing an app uses: it may change with MenuItem.qml at any
// time. MA is menu_anchor.dart, MD generated/menu_defaults_m3.g.dart.
//
// - At the start the icon, 24 (MD:119-122), or for a checkable entry a check box or a radio
//   button in the room of 18 (MA: CheckboxMenuButton, RadioMenuButton; checkbox.dart: width);
//   then the text; at the end the trailing icon, the shortcut and the arrow of a submenu, 24
//   (MA: _MenuItemLabel, _kDefaultSubmenuIconSize). MenuPanel.spacing() lies before each but the
//   first.
// - Texts are onSurface, icons onSurfaceVariant, disabled both onSurface at 0.38 (MD:80-115).
// - In a popup menu, whose entries have a text only (popup_menu.dart), the arrow alone is added.
Item {
    id: root

    required property MenuItem control
    readonly property real gap: MenuParts.partSpacing(root.control)
    readonly property bool mirrored: root.control.mirrored
    readonly property bool toggles: root.control.anchored && root.control.checkable
    readonly property colorScheme colors: root.control.Theme.colorScheme
    readonly property color textColor: root.control.enabled ? root.colors.onSurface : Qt.alpha(root.colors.onSurface, 0.38)
    readonly property color iconColor: root.control.enabled ? root.colors.onSurfaceVariant : root.textColor

    readonly property real leading: MenuParts.leadingSize(root.control)
    readonly property real start: root.leading > 0 ? root.leading + root.gap : 0
    // From the end: the arrow, the shortcut, the trailing icon
    readonly property real arrowRoom: arrow.active ? 24 + root.gap : 0
    readonly property real textRoom: trailingText.active ? ((trailingText.item as Item)?.implicitWidth ?? 0) + root.gap : 0
    readonly property real iconRoom: trailingIcon.active ? 24 + root.gap : 0

    readonly property Item labelItem: label
    readonly property Item iconItem: leadingIcon.item as Item
    readonly property Item toggleItem: toggle.item as Item
    readonly property Item trailingLabelItem: trailingText.item as Item
    readonly property Item trailingIconItem: trailingIcon.item as Item
    readonly property Item arrowItem: arrow.item as Item

    function placed(fromStart: real, width: real): real {
        return root.mirrored ? root.width - fromStart - width : fromStart;
    }

    implicitWidth: MenuParts.panelRowWidth(root.control)
    implicitHeight: Math.max(label.height, root.leading, arrow.active || trailingIcon.active ? 24 : 0)

    onIconItemChanged: root.control.iconItem = root.iconItem
    onToggleItemChanged: root.control.toggleItem = root.toggleItem
    onTrailingLabelItemChanged: root.control.trailingLabelItem = root.trailingLabelItem
    onTrailingIconItemChanged: root.control.trailingIconItem = root.trailingIconItem
    onArrowItemChanged: root.control.arrowItem = root.arrowItem

    // the shortcut, beside the name of the entry
    Accessible.role: Accessible.StaticText
    Accessible.name: trailingText.active ? MenuParts.endText(root.control) : ""
    Accessible.ignored: !trailingText.active

    Loader {
        id: leadingIcon

        active: root.control.anchored && !root.toggles && root.control.icon.name !== ""

        sourceComponent: Icon {
            x: root.placed(0, 24)
            y: (root.height - 24) / 2
            name: root.control.icon.name
            color: root.control.icon.color.a > 0 ? root.control.icon.color : root.iconColor
            LayoutMirroring.enabled: root.mirrored
        }
    }

    // The source's Checkbox and Radio take no pointer and no focus here, and are cut to 18
    Loader {
        id: toggle

        active: root.toggles

        sourceComponent: Item {
            x: root.placed(0, 18)
            y: (root.height - 18) / 2
            width: 18
            height: 18

            Loader {
                anchors.centerIn: parent
                sourceComponent: MenuParts.isExclusive(root.control) ? radio : check
            }
        }
    }

    Component {
        id: check

        CheckBoxIndicator {
            checkState: root.control.checked ? Qt.Checked : Qt.Unchecked
            enabled: root.control.enabled
        }
    }

    Component {
        id: radio

        RadioIndicator {
            checked: root.control.checked
            enabled: root.control.enabled
        }
    }

    // The line or the lines of the text and nothing around them (MenuItem.qml)
    Label {
        id: label

        x: root.placed(root.start, label.width)
        y: (root.height - label.height) / 2
        width: Math.min(label.implicitWidth, Math.max(0, root.width - root.start - root.arrowRoom - root.textRoom - root.iconRoom))
        text: MenuParts.shownText(root.control)
        textFormat: Text.PlainText
        font: root.control.font
        color: root.textColor
        lineHeight: root.control.Theme.textTheme.labelLarge.pixelLineHeightFor(root.control.font.pixelSize)
        wrapMode: Text.Wrap
        horizontalAlignment: root.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        Accessible.ignored: true
    }

    Loader {
        id: trailingIcon

        active: root.control.anchored && root.control.trailingIcon !== ""

        sourceComponent: Icon {
            x: root.placed(root.width - root.arrowRoom - root.textRoom - 24, 24)
            y: (root.height - 24) / 2
            name: root.control.trailingIcon
            color: root.iconColor
            LayoutMirroring.enabled: root.mirrored
        }
    }

    Loader {
        id: trailingText

        active: root.control.anchored && MenuParts.endText(root.control) !== ""

        sourceComponent: Label {
            id: shortcut

            x: root.placed(root.width - root.arrowRoom - shortcut.width, shortcut.width)
            y: (root.height - shortcut.height) / 2
            text: MenuParts.endText(root.control)
            textFormat: Text.PlainText
            font: root.control.font
            color: root.textColor
            lineHeight: label.lineHeight
            Accessible.ignored: true
        }
    }

    Loader {
        id: arrow

        active: root.control.subMenu !== null

        sourceComponent: Icon {
            x: root.placed(root.width - 24, 24)
            y: (root.height - 24) / 2
            name: "arrow_right"
            color: root.iconColor
            LayoutMirroring.enabled: root.mirrored
        }
    }
}
