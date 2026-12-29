// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the content of
// its Expressive menu item, DropdownMenuItemContent
// (commonMain/androidx/compose/material3/Menu.kt, MenuDefaults.kt) with the numbers of its
// tokens (commonMain/androidx/compose/material3/tokens/SegmentedMenuTokens.kt,
// StandardMenuTokens.kt, VibrantMenuTokens.kt). Copyright 2022 The Android Open Source Project.
// Copyright 2025 The Android Open Source Project. Used under the Apache License, Version 2.0,
// see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The contentItem of a MenuItem with Theme.Material3Expressive, and nothing an app uses: it may
// change with MenuItem.qml at any time. M is Menu.kt, D MenuDefaults.kt.
//
// - A row, in the middle of the height: the icon, the text with the supporting text under it,
//   and the trailing text and icon at the end, 8 between them (D:851-857; M:2343-2369). The
//   icons are 20 (tokens/SegmentedMenuTokens.kt:132-133, 150-151).
// - The text and the trailing text have the style labelLarge, the supporting text bodyMedium
//   (M:2259-2260; D:356-364).
// - Text and supporting text are onSurface, the icons and the trailing text onSurfaceVariant,
//   and onTertiaryContainer all of them where the entry is selected
//   (tokens/StandardMenuTokens.kt:84-88, 151-155, 175-176, 184-185); in a menu with the vibrant
//   colors onTertiaryContainer, and onTertiary where it is selected
//   (tokens/VibrantMenuTokens.kt:96-100, 131-135, 143-144, 152-153). Disabled, selected or not,
//   it is what an entry that is not selected has for its text, at 0.38 (D:753-761, 796-804,
//   826-834; M:1299-1349). All of it is there at once (M:1979-1981).
// - An entry with an icon shows selectedIcon in its place while it is selected, at once
//   (M:2084-2088). One without has it beside the text only while it is selected: it comes and
//   goes by springs (menushapemotion.h), from its end, and the gap of 8 is there always
//   (M:2071-2083, 2356; compose animation 1.12.0: EnterExitTransition.kt:621, 697).
Item {
    id: root

    required property MenuItem control
    readonly property MenuItemContainer container: root.control.background as MenuItemContainer
    readonly property bool vibrant: (root.control.menu as Menu)?.entryList.vibrant ?? false
    readonly property bool selected: root.control.checkable && root.control.checked
    readonly property bool hasIcon: root.control.icon.name !== ""
    readonly property string iconName: root.hasIcon && !root.selected ? root.control.icon.name : MenuParts.iconWhenSelected(root.control)
    readonly property bool hasSlot: root.hasIcon || root.iconName !== ""
    // How much of an icon that only a selected entry has is there. An app's own background has
    // no motion.
    readonly property real iconShare: root.hasIcon ? 1 : root.container !== null ? root.container.motion.iconShare : root.selected ? 1 : 0
    readonly property real iconOpacity: root.hasIcon ? 1 : root.container !== null ? root.container.motion.iconOpacity : root.selected ? 1 : 0

    readonly property colorScheme colors: root.control.Theme.colorScheme
    readonly property color restColor: root.vibrant ? root.colors.onTertiaryContainer : root.colors.onSurface
    readonly property color selectedColor: root.vibrant ? root.colors.onTertiary : root.colors.onTertiaryContainer
    readonly property color textColor: !root.control.enabled ? Qt.alpha(root.restColor, 0.38) : root.selected ? root.selectedColor : root.restColor
    readonly property color iconColor: !root.control.enabled || root.selected || root.vibrant ? root.textColor : root.colors.onSurfaceVariant

    readonly property bool mirrored: root.control.mirrored
    readonly property real start: root.hasSlot ? 20 * root.iconShare + 8 : 0
    // What is at the end is at least 20 wide and in the middle of that (M:2112-2118)
    readonly property real trailingContent: ((trailingText.item as Item)?.implicitWidth ?? 0) + (trailingText.active && trailingIcon.active ? 8 : 0) + (trailingIcon.active ? 20 : 0)
    readonly property real trailingWidth: root.trailingContent > 0 ? Math.max(20, root.trailingContent) : 0
    readonly property real end: root.trailingWidth > 0 ? root.trailingWidth + 8 : 0
    // The width in which the texts break into lines: that of the widest entry (Menu.kt:2390-2391)
    // until the entry has its own. While the menu opens, when this is made, the entries get
    // their width one after the other and more than once, and a text broken for one of those on
    // the way would change the height of the menu, and with it the widths again. So the width is
    // taken once that is over, before the next picture.
    property real breakWidth: 280 - 2 * 12
    readonly property real textRoom: Math.max(0, root.breakWidth - root.start - root.end)
    // One line of the second text until it is made
    readonly property real textHeight: label.height + (root.control.supportingText !== "" ? (supporting.item as Item)?.height ?? 20 : 0)

    readonly property Item labelItem: label
    readonly property Item iconItem: (iconSlot.item as IconSlot)?.iconItem ?? null
    readonly property Item supportingItem: supporting.item as Item
    readonly property Item trailingLabelItem: trailingText.item as Item
    readonly property Item trailingIconItem: trailingIcon.item as Item

    // The icon before the text, in the width that is there of it
    component IconSlot: Item {
        id: slot

        readonly property Item iconItem: leading

        x: root.placed(0, slot.width)
        y: (root.height - 20) / 2
        width: 20 * root.iconShare
        height: 20
        opacity: root.iconOpacity
        clip: !root.hasIcon && root.iconShare < 1

        Icon {
            id: leading

            // its end stays at the end of the slot while that is narrower
            x: root.mirrored ? 0 : slot.width - 20
            size: 20
            name: root.iconName
            // the app's own goes before that of the level, as an icon of the template has it
            color: root.control.icon.color.a > 0 ? root.control.icon.color : root.iconColor
        }
    }

    // The width of a text: its own, or the room where that is less. The room of the widest entry
    // is its own width again, less the last digits of the sums on the way.
    function textWidthIn(own: real, room: real): real {
        return own <= room + 0.01 ? own : room;
    }

    // The place of a part of a width at a distance from the start
    function placed(fromStart: real, width: real): real {
        return root.mirrored ? root.width - fromStart - width : fromStart;
    }

    function takeWidth(): void {
        if (root.width > 0)
            root.breakWidth = root.width;
    }

    // What the entry shows beside its text, which is its name, is a text of its own in it, there
    // as long as it is shown. The entry's description is the app's: whether the app has bound it
    // to something that is empty at the moment cannot be told, so nothing is written there.
    readonly property string told: [root.control.supportingText, MenuParts.endText(root.control)].filter(text => text !== "").join(", ")

    Accessible.role: Accessible.StaticText
    Accessible.name: root.told
    Accessible.ignored: root.told === ""

    // the entry says it before this is made too
    implicitWidth: MenuParts.rowWidth(root.control, root.iconShare)
    implicitHeight: Math.max(root.textHeight, root.hasSlot || trailingIcon.active ? 20 : 0)
    onWidthChanged: Qt.callLater(root.takeWidth)
    onIconItemChanged: root.control.iconItem = root.iconItem
    onSupportingItemChanged: root.control.supportingItem = root.supportingItem
    onTrailingLabelItemChanged: root.control.trailingLabelItem = root.trailingLabelItem
    onTrailingIconItemChanged: root.control.trailingIconItem = root.trailingIconItem

    Loader {
        id: iconSlot

        active: root.hasIcon || (root.iconName !== "" && (root.selected || root.iconShare > 0))

        sourceComponent: IconSlot {}
    }

    // The line or the lines of the text and nothing around them (MenuItem.qml)
    Label {
        id: label

        x: root.placed(root.start, label.width)
        y: (root.height - root.textHeight) / 2
        width: root.textWidthIn(label.implicitWidth, root.textRoom)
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
        id: supporting

        active: root.control.supportingText !== ""

        sourceComponent: Label {
            id: second

            x: root.placed(root.start, second.width)
            y: label.y + label.height
            width: root.textWidthIn(second.implicitWidth, root.textRoom)
            text: root.control.supportingText
            textFormat: Text.PlainText
            font: root.control.Theme.textTheme.bodyMedium.font
            color: root.textColor
            wrapMode: Text.Wrap
            horizontalAlignment: root.mirrored && !second.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
            Accessible.ignored: true
        }
    }

    Loader {
        id: trailingText

        active: MenuParts.endText(root.control) !== ""

        sourceComponent: Label {
            id: shortcut

            x: root.placed(root.width - (root.trailingWidth + root.trailingContent) / 2, shortcut.width)
            y: (root.height - shortcut.height) / 2
            text: MenuParts.endText(root.control)
            textFormat: Text.PlainText
            font: root.control.Theme.textTheme.labelLarge.font
            color: root.iconColor
            lineHeight: root.control.Theme.textTheme.labelLarge.pixelLineHeight
            Accessible.ignored: true
        }
    }

    Loader {
        id: trailingIcon

        active: MenuParts.endIcon(root.control) !== ""

        sourceComponent: Icon {
            x: root.placed(root.width - 20, 20)
            y: (root.height - 20) / 2
            size: 20
            name: MenuParts.endIcon(root.control)
            color: root.iconColor
            // the arrow of a submenu points to where that opens
            LayoutMirroring.enabled: root.mirrored
        }
    }
}
