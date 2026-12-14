// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its PopupMenuItem (popup_menu.dart) with the
// defaults of generated/popup_menu_defaults_m3.g.dart, and the colors a bare InkWell takes
// from the theme (ink_well.dart, theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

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
//   black, in a dark theme of white (ink_well.dart:1429-1432, theme_data.dart:561-562);
//   pressed the theme's highlight color, 0x66BCBCBC and in a dark theme 0x40CCCCCC
//   (ink_well.dart:1427-1428, theme_data.dart:595), with a ripple in the theme's splash
//   color, 0x66C8C8C8 and in a dark theme 0x40CCCCCC (ink_well.dart:1440-1443,
//   theme_data.dart:596), both as they are, at their own alphas.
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
// Known deviations from the source:
// - A change of the theme while the menu is open changes the text's color at once; the
//   source's AnimatedDefaultTextStyle would run it over 200 ms as well.
// - Not ported: an icon (the source's item has none; its child is any widget), the
//   checkable indicator (CheckedPopupMenuItem, popup_menu.dart:562-675), the arrow of a
//   submenu (the source's popup menu has no submenus), the highlight of the entry that
//   represents initialValue (popup_menu.dart:754-757), the mouse cursor
//   (popup_menu.dart:466). icon, indicator and arrow of the template are left unset.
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
// of labelLarge is 20 high), null until it is made. The entry itself is the part the reference calls item_N.
T.MenuItem {
    id: control

    property Item labelItem: null

    // Whether the app's values are there. Not for apps.
    property bool completed: false

    // Makes what is seen, unless the app has its own. The menu asks for it before it opens.
    function makeLook(): void {
        if (control.background === null)
            control.background = backgroundComponent.createObject(control) as Item;
        if (control.contentItem === null) {
            control.contentItem = textComponent.createObject(control) as Item;
            control.labelItem = control.contentItem.children[0];
        }
    }

    // Without a menu it is seen where it lies in something visible. The entries of a
    // PopupMenuButton lie in nothing until it makes its menu, and Qt calls that visible.
    function makeLookIfSeen(): void {
        if (control.menu === null ? control.visible && control.parent !== null : control.menu.visible)
            control.makeLook();
    }

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, (control.contentItem ? implicitContentWidth : MenuMotion.textWidth(control.text, control.font)) + leftPadding + rightPadding)
    implicitHeight: Math.max((background ? implicitBackgroundHeight : 48) + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)

    horizontalPadding: 12 // popup_menu_defaults_m3.g.dart:50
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
                lineHeight: TextLeading.pixelLineHeight(control.font.pixelSize, control.Theme.textTheme.labelLarge.lineHeight)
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
                // theme_data.dart:561-562
                color: control.Theme.dark ? "#ffffff" : "#000000"
                hoverOpacity: 0.04 // theme_data.dart:562
                focusOpacity: 0.12 // theme_data.dart:561
                enabled: control.enabled
                hovered: sensor.hovered
                focused: control.visualFocus
            }

            StateLayer {
                id: pressLayer

                anchors.fill: parent
                // highlightColor and splashColor (theme_data.dart:595-596). The opacity 1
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
