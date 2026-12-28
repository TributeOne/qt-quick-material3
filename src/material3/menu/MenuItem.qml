// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its PopupMenuItem (popup_menu.dart) with the
// defaults of generated/popup_menu_defaults_m3.g.dart, and the colors a bare InkWell takes
// from the theme (ink_well.dart, theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: its sizes, from Material's library for Jetpack Compose, Compose
// Material 3 1.5.0 (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Menu.kt, MenuDefaults.kt). Copyright 2022 The Android
// Open Source Project. Copyright 2025 The Android Open Source Project. Used under the Apache
// License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part
// of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// An entry of a menu: the source's PopupMenuItem with a text as its child.
//
// - At least 48 high (popup_menu.dart:289, 444-445; constants.dart:27), on every platform:
//   the source's item does not follow the visual density. 12 to the left and to the right
//   of the text (popup_menu_defaults_m3.g.dart:50), the text in the middle of the height
//   and at the start (popup_menu.dart:448).
// - The text has the style labelLarge in the color onSurface, a disabled entry's at 0.38
//   of it (popup_menu_defaults_m3.g.dart:22-26). The change between the two takes 200 ms
//   (popup_menu.dart:441-443, constants.dart:39).
// - A text that is too long for the widest menu is broken into lines, and the entry grows
//   with them beyond 48: the source's child is a Text with its default soft wrap, and 48
//   is a minimum (popup_menu.dart:444-445).
// - State feedback is that of a bare InkWell (popup_menu.dart:463-472), which takes its
//   colors from the theme and not from the color scheme: hovered 4 % and focused 12 % of
//   black, in a dark theme of white (ink_well.dart:1429-1432, theme_data.dart:563-564);
//   pressed the theme's highlight color, 0x66BCBCBC and in a dark theme 0x40CCCCCC
//   (ink_well.dart:1427-1428, theme_data.dart:597), with a ripple in the theme's splash
//   color, 0x66C8C8C8 and in a dark theme 0x40CCCCCC (ink_well.dart:1440-1443,
//   theme_data.dart:598), both as they are, at their own alphas.
//   The hover layer follows the hover of a mouse (HoverSensor), never of a finger, and the
//   focus layer visualFocus. An entry that is only the menu's current one (highlighted)
//   shows nothing by that: the menu makes an entry current when the pointer is on it,
//   when the arrow keys reach it, or when popup() is given it, and the first two show
//   already.
// - hoverEnabled is set, so that the menu makes the entry under a mouse its current one on
//   every platform, also where Qt's hint for hover effects is off (iOS, the offscreen
//   platform).
// - In a menu the entry fades in at its place while the menu opens (popup_menu.dart:
//   719-726, 763); outside a menu its opacity is 1.
// - Space, Return and Enter trigger the entry that has the focus, in a menu and outside
//   one: the template does it, as the source's ActivateIntent does (flutter 3.47.9:
//   widgets/app.dart:1265-1267, 1346-1348).
//
// With Theme.Material3Expressive it has the form of Compose's Expressive items (compose
// material3: Menu.kt:1990-2126), its DropdownMenuItem, CheckableDropdownMenuItem and
// SelectableDropdownMenuItem in one:
//
//     MenuItem {
//         text: qsTr("Show hidden files")
//         icon.name: "visibility_off"
//         selectedIcon: "visibility"
//         checkable: true
//     }
//
// - Its container has 12 around the content (MenuDefaults.kt:863, 879-882), is at least 44 high
//   (Menu.kt:2060; tokens/SegmentedMenuTokens.kt:106) and stands 4 from the sides of the group.
//   With a supportingText it has 2 above and below it in the entry (Menu.kt:2042-2046,
//   2381-2383), which is 68 high then. Without one it has only what it lacks of 48, which
//   Compose reserves for what can be pressed (InteractiveComponentSize.kt:101-136): an entry is
//   48 high, and with two lines of text 64, as high as its container. The shape, the color and
//   the ink are in MenuItemContainer.qml.
// - A contentItem or a background of the app's own stays, in the paddings and the insets of the
//   template; the content begins where the texts of the other entries do.
// - icon.name, supportingText, trailingText (a shortcut, say) and trailingIcon are drawn, icons
//   by their names as Icon has them (MenuItemContent.qml), in icon.color where the app sets it.
//   icon.source is not drawn, and a name the icon font lacks leaves the room of the icon empty,
//   with a warning. With Theme.Material3 none of them is drawn. For assistive
//   technology supportingText and trailingText are a text in the entry, beside its name; the
//   entry's Accessible.description is left to the app.
// - checkable and checked, the template's, make an entry that is selected or not: filled, with
//   the corners 12 and with selectedIcon in the place of its icon. selectedIcon is by default
//   the entry's own icon, and "check" for one without an icon (Compose's app gives both; the
//   check is that of its sample). Of a ButtonGroup of Qt Quick Controls one entry is checked at
//   a time.
// - The menu closes when any entry is chosen, a checkable one too: the template's doing. In
//   Compose the app closes its menu. So what moves when an entry is checked is seen for as long
//   as the menu fades, or in full where an app writes checked while the menu is open.
// - A text too long for 280 breaks into lines, and what is at the end keeps its room; in Compose
//   the text takes it.
//
// Known deviations from the source:
// - A change of the theme while the menu is open changes the text's color at once; the
//   source's AnimatedDefaultTextStyle would run it over 200 ms as well.
// - Not ported with Theme.Material3: an icon (the source's item has none; its child is any widget), the
//   checkable indicator (CheckedPopupMenuItem, popup_menu.dart:562-675), the arrow of a
//   submenu (the source's popup menu has no submenus), the highlight of the entry that
//   represents initialValue (popup_menu.dart:754-757), the mouse cursor
//   (popup_menu.dart:466). indicator and arrow of the template are left unset.
// - Triggering: the template emits triggered() and closes the menu; the source pops the
//   route first and calls onTap then (popup_menu.dart:409-414).
//
// What is seen of an entry, its text and its state layers, is made when its menu opens for the
// first time: most menus of a page are never opened. The entry itself is there from the start,
// with its text, its action, its name for assistive technology and its implicit size, so a menu
// has its width before it has been open. A background or a contentItem of the app's stays; null
// cannot be told from not made yet, so an app that wants none assigns an empty Item.
//
// For measuring and tests: labelItem is the text, exactly the box of its lines (one line
// of labelLarge is 20 high), null until it is made. The entry itself is the part the reference
// calls item_N. With Theme.Material3Expressive containerItem is the container, and iconItem,
// supportingItem, trailingLabelItem and trailingIconItem are what is there beside the text.
T.MenuItem {
    id: control

    // What an entry shows beside its text with Material 3 Expressive (see above)
    property string selectedIcon
    property string supportingText
    property string trailingText
    property string trailingIcon

    property Item labelItem: null
    // The container within the background, null with Theme.Material3, where background is it
    property Item containerItem: null
    // Written by MenuItemContent.qml
    property Item iconItem: null
    property Item supportingItem: null
    property Item trailingLabelItem: null
    property Item trailingIconItem: null

    readonly property bool expressive: control.Theme.styleVariant === Theme.Material3Expressive

    // The place among the entries of its group, a MenuEntryTracker.Place that the menu writes
    // with Material 3 Expressive. Not for apps.
    property int placeInGroup: MenuEntryTracker.Middle
    // Whether the app's values are there. Not for apps.
    property bool completed: false
    // The background and the contentItem that the entry has made itself. Not for apps.
    property Item madeBackground: null
    property Item madeContent: null

    // Makes what is seen, unless the app has its own. The menu asks for it before it opens.
    function makeLook(): void {
        if (control.background === null) {
            control.madeBackground = (control.expressive ? MenuParts.container.createObject(control, {
                    control: control
                }) : backgroundComponent.createObject(control)) as Item;
            control.background = control.madeBackground;
            control.containerItem = (control.madeBackground as MenuItemContainer)?.containerItem ?? null;
        }
        if (control.contentItem === null) {
            if (control.expressive) {
                const content = MenuParts.content.createObject(control, {
                    control: control
                }) as MenuItemContent;
                control.madeContent = content;
                control.contentItem = content;
                control.labelItem = content.labelItem;
            } else {
                control.madeContent = textComponent.createObject(control) as Item;
                control.contentItem = control.madeContent;
                control.labelItem = control.contentItem.children[0];
            }
        }
    }

    // The level has changed: what the entry has made goes, and it is made again when it is seen
    function dropLook(): void {
        const background = control.madeBackground;
        const content = control.madeContent;
        control.madeBackground = null;
        control.madeContent = null;
        if (content !== null) {
            control.labelItem = null;
            control.iconItem = null;
            control.supportingItem = null;
            control.trailingLabelItem = null;
            control.trailingIconItem = null;
            if (control.contentItem === content)
                control.contentItem = null;
            content.destroy();
        }
        if (background !== null) {
            control.containerItem = null;
            if (control.background === background)
                control.background = null;
            background.destroy();
        }
        control.makeLookIfSeen();
    }

    // Without a menu it is seen where it lies in something visible. The entries of a
    // PopupMenuButton lie in nothing until it makes its menu, and Qt calls that visible.
    function makeLookIfSeen(): void {
        if (control.menu === null ? control.visible && control.parent !== null : control.menu.visible)
            control.makeLook();
    }

    // The icon of the selected entry: the app's, else the one it has, else a check
    function iconWhenSelected(): string {
        if (control.selectedIcon !== "")
            return control.selectedIcon;
        return !control.checkable ? "" : control.icon.name !== "" ? control.icon.name : "check";
    }

    // The width of what is in the row of an entry with Material 3 Expressive (MenuItemContent.qml),
    // with iconShare of the width of an icon that only a selected entry has
    function rowWidth(iconShare: real): real {
        let width = Math.max(MenuMotion.textWidth(control.text, control.font), control.supportingText !== "" ? MenuMotion.textWidth(control.supportingText, control.Theme.textTheme.bodyMedium.font) : 0);
        if (control.icon.name !== "")
            width += 28;
        else if (control.iconWhenSelected() !== "")
            width += 20 * iconShare + 8;
        const text = control.trailingText !== "" ? MenuMotion.textWidth(control.trailingText, control.Theme.textTheme.labelLarge.font) : 0;
        const trailing = text + (text > 0 && control.trailingIcon !== "" ? 8 : 0) + (control.trailingIcon !== "" ? 20 : 0);
        return width + (trailing > 0 ? 8 + Math.max(20, trailing) : 0);
    }

    // The implicit size with Material 3 Expressive, which is the same before the look is made:
    // then the template has no implicit size of a content yet
    function expressiveWidth(): real {
        const content = control.madeContent !== null ? control.madeContent.implicitWidth : control.contentItem !== null ? implicitContentWidth : control.rowWidth(control.checked ? 1 : 0);
        return content + leftPadding + rightPadding;
    }

    // The height of the container: 12 above and below the content, and at least 44
    function containerHeight(): real {
        const content = control.contentItem === null ? (control.supportingText !== "" ? 40 : 20) : implicitContentHeight;
        return Math.max(44, content + 2 * 12 + topPadding + bottomPadding);
    }

    // What is above and below the container in the entry: 2 with a second line, and without one
    // what the container lacks of the 48 that can be pressed
    function containerGap(): real {
        return control.supportingText !== "" ? 2 : Math.max(0, (48 - control.containerHeight()) / 2);
    }

    function expressiveHeight(): real {
        // an app's own content or background has the height it asks for
        if (control.contentItem !== null && control.madeContent === null)
            return Math.max(48, implicitBackgroundHeight, implicitContentHeight + topPadding + bottomPadding);
        const height = control.containerHeight() + 2 * control.containerGap();
        return control.background !== null && control.madeBackground === null ? Math.max(height, implicitBackgroundHeight) : height;
    }

    implicitWidth: control.expressive ? Math.max(implicitBackgroundWidth + leftInset + rightInset, control.expressiveWidth()) : Math.max(implicitBackgroundWidth + leftInset + rightInset, (control.contentItem ? implicitContentWidth : MenuMotion.textWidth(control.text, control.font)) + leftPadding + rightPadding)
    implicitHeight: control.expressive ? control.expressiveHeight() + topInset + bottomInset : Math.max((background ? implicitBackgroundHeight : 48) + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)

    // popup_menu_defaults_m3.g.dart:50; with Material 3 Expressive the 4 beside the container
    // and the 12 in it
    horizontalPadding: control.expressive ? 16 : 12
    verticalPadding: 0 // popup_menu_defaults_m3.g.dart:50
    hoverEnabled: true
    // The keyboard gives the focus, a tap or a click does not, as in the source
    // (popup_menu.dart:463-465). So a text field keeps it, and the on-screen
    // keyboard stays. The template takes it on every platform but macOS (Qt 6.11.3:
    // qquickabstractbutton.cpp:101-105).
    focusPolicy: Qt.TabFocus
    font: control.Theme.textTheme.labelLarge.font // popup_menu_defaults_m3.g.dart:22

    // popup_menu.dart:763, the entry's fade while its menu opens and closes
    // (in this form Qt compiles it, see defaults in IconButton.qml; the mask below as well)
    opacity: {
        const list = control.ListView.view as MenuEntries;
        return list === null ? 1 : list.entryOpacity(control.ObjectModel.index);
    }
    // While its menu closes the entry is not found under the pointer: neither pressed nor
    // hovered, and what the pointer does reaches what is below the menu (MenuEntries.qml)
    containmentMask: {
        const list = control.ListView.view as MenuEntries;
        return list === null ? null : list.pointerMask;
    }

    // A word still being composed is in a text field's text before clicked()
    // (textfield/composedtext.h)
    onReleased: ComposedText.commit()

    onExpressiveChanged: {
        if (control.madeBackground !== null || control.madeContent !== null)
            control.dropLook();
    }
    onMenuChanged: {
        if (control.menu !== null)
            control.makeLookIfSeen();
    }
    onParentChanged: {
        if (control.completed)
            control.makeLookIfSeen();
    }
    onVisibleChanged: {
        if (control.completed)
            control.makeLookIfSeen();
    }
    Component.onCompleted: {
        control.completed = true;
        control.makeLookIfSeen();
    }

    Component {
        id: textComponent

        Item {
            implicitWidth: label.implicitWidth
            implicitHeight: label.implicitHeight

            // The line or the lines of the text and nothing around them: not the contentItem,
            // which the control stretches over all that is inside its paddings
            Label {
                id: label

                // AlignmentDirectional.centerStart (popup_menu.dart:448)
                x: control.mirrored ? parent.width - label.width : 0
                y: (parent.height - label.height) / 2
                width: Math.min(label.implicitWidth, parent.width)
                text: control.text
                textFormat: Text.PlainText
                font: control.font
                // popup_menu_defaults_m3.g.dart:23-26: onSurface, a disabled entry's at 0.38
                color: Qt.alpha(control.Theme.colorScheme.onSurface, 1 - 0.62 * label.disabledShare)
                // The height of the style's lines, also with a font size of the app's
                // (Label.qml)
                lineHeight: control.Theme.textTheme.labelLarge.pixelLineHeightFor(control.font.pixelSize)
                wrapMode: Text.Wrap
                // TextAlign.start, by the layout and not by the letters. Qt turns the side round
                // itself where the text inherits the mirroring.
                horizontalAlignment: control.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
                Accessible.ignored: true

                // How far the text is on its way to the disabled color. What runs is the change
                // of enabled, AnimatedDefaultTextStyle over kThemeChangeDuration
                // (popup_menu.dart:441-443, constants.dart:39); the theme itself is taken at
                // once. An entry gets the theme of the window only when its menu opens, and
                // the source's entry has its theme from its first frame: a Behavior on the
                // color would run from the old theme to the new one while the entry fades in.
                property real disabledShare: control.enabled ? 0 : 1

                Behavior on disabledShare {
                    NumberAnimation {
                        duration: 200 // constants.dart:39
                    }
                }
            }
        }
    }

    Component {
        id: backgroundComponent

        Item {
            implicitHeight: 48 // kMinInteractiveDimension, popup_menu.dart:289, constants.dart:27

            // The hover that is shown (see HoverSensor.qml). None while the menu closes; a
            // disabled sensor keeps no hover from what lies below it.
            HoverSensor {
                id: sensor

                target: control
                enabled: !((control.ListView.view as MenuEntries)?.closing ?? false)
            }

            // Two layers, because a StateLayer has one color for its highlights, and the
            // pressed highlight has another one than the hovered and the focused one here
            StateLayer {
                anchors.fill: parent
                // theme_data.dart:563-564
                color: control.Theme.dark ? "#ffffff" : "#000000"
                hoverOpacity: 0.04 // theme_data.dart:564
                focusOpacity: 0.12 // theme_data.dart:563
                enabled: control.enabled
                hovered: sensor.hovered
                focused: control.visualFocus
            }

            StateLayer {
                id: pressLayer

                anchors.fill: parent
                // highlightColor and splashColor (theme_data.dart:597-598). The opacity 1
                // shows each at its own alpha, as the source paints them
                // (ink_well.dart:1427-1428, 1440-1443).
                color: control.Theme.dark ? "#40cccccc" : "#66bcbcbc"
                rippleColor: control.Theme.dark ? "#40cccccc" : "#66c8c8c8"
                pressedOpacity: 1
                enabled: control.enabled
                pressed: control.down
                pressX: control.pressX
                pressY: control.pressY
            }

            Connections {
                // only a release is a tap (StateLayer.confirm)
                function onDownChanged() {
                    if (!control.down)
                        pressLayer.cancel();
                }

                function onReleased() {
                    pressLayer.confirm();
                }

                target: control
            }
        }
    }
}
