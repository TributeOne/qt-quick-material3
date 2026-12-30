// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its PopupMenuItem (popup_menu.dart) with the
// defaults of generated/popup_menu_defaults_m3.g.dart, and the colors a bare InkWell takes
// from the theme (ink_well.dart, theme_data.dart), and its MenuItemButton, SubmenuButton,
// CheckboxMenuButton and RadioMenuButton (menu_anchor.dart, generated/menu_defaults_m3.g.dart).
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
//   platform). Not while a finger is used: Qt has what lies under a moving finger hovered too,
//   whenever something in the window changes (pointerwatch.h), and the source knows no such hover.
// - In a menu the entry fades in at its place while the menu opens (popup_menu.dart:
//   719-726, 763); outside a menu its opacity is 1.
// - Space, Return and Enter trigger the entry that has the focus, in a menu and outside
//   one: the template does it, as the source's ActivateIntent does (flutter 3.47.9:
//   widgets/app.dart:1265-1267, 1346-1348).
//
// In a menu of a MenuBar or a MenuAnchor, and in the submenus of those (Menu.qml, anchored), it is
// the source's MenuItemButton with Theme.Material3 (menu_anchor.dart, MA; generated/
// menu_defaults_m3.g.dart, MD), and the other buttons made of that:
//
//     MenuItem { text: qsTr("Save"); icon.name: "save"; action: saveAction }
//     MenuItem { text: qsTr("Show the status bar"); checkable: true }
//     MenuItem { text: qsTr("By name"); checkable: true; ButtonGroup.group: order }
//
// - It is 48 high at least and 64 wide, less or more by the visual density, with 12 to the left and
//   to the right, 8 with the density of a desktop (MD:130-132, 154-156, 178-210), and shows
//   onSurface at 0.08 hovered and 0.1 focused and pressed (MenuPanelInk.qml). The current entry is
//   the focused one, as a mouse gives the focus in the source (MA: requestFocusOnHover).
// - It draws icon.name, 24, trailingIcon and trailingText (MenuPanelContent.qml). Where the app
//   sets no trailingText it shows the shortcut of its action (MenuPanel.shortcut()).
// - A checkable one is a CheckboxMenuButton, with a check box in the place of the icon, or, where
//   it is one of several by a ButtonGroup, an ActionGroup or autoExclusive, a RadioMenuButton.
// - In text the "&" of an accelerator is not shown: "&File" is "File". On platforms with
//   accelerators the template takes the key (Qt 6.11.3: qquickmenu.cpp, keyPressEvent(); not on
//   macOS); the line below the letter while Alt is held is not ported.
// - With closeOnActivate: false the menus stay open when it is chosen (MA:1098-1104, 1376-1377), but
//   not where they are shown natively: the system closes those (Qt 6.11.3:
//   qquicknativemenuitem.cpp only passes the choice on).
//
// An entry that opens a submenu, which the menu makes for a Menu within it, has an arrow at its end
// in every menu, 24 (MA: _kDefaultSubmenuIconSize) or 20 with Material 3 Expressive, where
// trailingIcon takes its place. The arrow is arrow_right, turned round in a mirrored layout.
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
// - The menu closes when any entry is chosen, a checkable one too, unless its closeOnActivate is
//   false. In Compose the app closes its menu. So what moves when an entry is checked is seen for
//   as long as the menu fades, or in full where the menu stays or an app writes checked while it is
//   open.
// - A text too long for 280 breaks into lines, and what is at the end keeps its room; in Compose
//   the text takes it.
//
// Known deviations from the source:
// - A change of the theme while the menu is open changes the text's color at once; the
//   source's AnimatedDefaultTextStyle would run it over 200 ms as well.
// - Not ported with Theme.Material3 in a popup menu: an icon (the source's item has none; its
//   child is any widget), the checkable indicator (CheckedPopupMenuItem,
//   popup_menu.dart:562-675), the highlight of the entry that
//   represents initialValue (popup_menu.dart:754-757), the mouse cursor
//   (popup_menu.dart:466). indicator and arrow of the template are left unset.
// - Triggering: the template emits triggered() and closes the menu; the source pops the
//   route first and calls onTap then (popup_menu.dart:409-414).
// - Not ported of the buttons of a menu anchor: tristate, isError, toggleable, submenuIcon,
//   semanticsLabel, the style objects.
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

    // Whether the menus close when the entry is chosen, in every menu that is not shown natively
    // (menu_anchor.dart:1098-1104; the source's popup menu always closes). An entry with a submenu
    // opens that either way.
    property bool closeOnActivate: true
    // Whether the template no longer closes the menu (see takeCloseOnActivate()). Not for apps.
    property bool closesItself: false

    property Item labelItem: null
    // The container within the background, null with Theme.Material3, where background is it
    property Item containerItem: null
    // Written by MenuItemContent.qml
    property Item iconItem: null
    property Item supportingItem: null
    property Item trailingLabelItem: null
    property Item trailingIconItem: null
    // Written by MenuPanelContent.qml: the arrow of a submenu, and the box or the ring of a
    // checkable entry of a menu anchor
    property Item arrowItem: null
    property Item toggleItem: null

    readonly property bool expressive: control.Theme.styleVariant === Theme.Material3Expressive

    // Not for apps: whether the entry is one of a menu bar or a menu anchor, and whether it has the
    // row of MenuPanelContent.qml
    readonly property bool anchored: (control.menu as Menu)?.anchored ?? false
    readonly property bool panelled: !control.expressive && (control.anchored || control.subMenu !== null)

    // A SubmenuButton without children is disabled (menu_anchor.dart:2130)
    function enableBySubMenu(): void {
        if (control.subMenu !== null)
            control.enabled = Qt.binding(() => control.subMenu !== null && control.subMenu.enabled && control.subMenu.count > 0);
    }

    // The submenu is open while the entry is the current one of an open menu (Menu.qml). This is
    // called later (below), and a Loader may have let the menu go by then: a menu that the Loader
    // holds itself has kept its window and is still visible.
    function followMenu(): void {
        const owner = control.menu as Menu;
        const sub = control.subMenu as Menu;
        if (sub === null)
            return;
        if (!control.highlighted)
            sub.close();
        else if (owner !== null && owner.visible && !owner.closing && control.enabled && MenuPanel.isAlive(sub))
            sub.openBeside(control);
    }

    // The entry has been clicked, tapped or pressed by assistive technology, and the template opens
    // the submenu next. It leaves the current entry as it is, by which a menu knows the submenu
    // that goes with it, and does not open a submenu that still fades (Qt 6.11.3: qquickmenu.cpp,
    // onItemTriggered(), prepareExitTransition(), setVisible()).
    function enterSubMenu(): void {
        if (control.menu?.visible)
            control.menu.currentIndex = control.ObjectModel.index;
        const sub = control.subMenu as Menu;
        if (sub === null)
            return;
        sub.beside = false;
        sub.endClosing(control);
    }

    // The template closes the menus by itself when an entry is triggered, by a connection it makes
    // when it takes the entry, after it has told of the menu (Qt 6.11.3: qquickmenu.cpp, insertItem(),
    // onItemTriggered()). An entry that is to leave them open cuts that, and closes them itself
    // should closeOnActivate become true again. That a menu asks for the entry's submenu goes the
    // same way, so an entry with one keeps the connection.
    function takeCloseOnActivate(): void {
        if (control.closeOnActivate || control.menu === null || control.subMenu !== null)
            return;
        MenuPanel.keepOpen(control, control.menu);
        control.closesItself = true;
    }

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
                }) : control.anchored ? control.makeInk() : backgroundComponent.createObject(control)) as Item;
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
            } else if (control.panelled) {
                const row = MenuParts.panelContent.createObject(control, {
                    control: control
                }) as MenuPanelContent;
                control.madeContent = row;
                control.contentItem = row;
                control.labelItem = row.labelItem;
            } else {
                control.madeContent = textComponent.createObject(control) as Item;
                control.contentItem = control.madeContent;
                control.labelItem = control.contentItem.children[0];
            }
        }
    }

    function makeInk(): Item {
        const ink = MenuParts.panelInk.createObject(control, {
            control: control
        }) as MenuPanelInk;
        // the focus goes on into the submenu, and is not here then
        ink.focused = Qt.binding(() => control.highlighted && !(control.subMenu?.visible && control.subMenu.currentIndex >= 0));
        ink.watching = Qt.binding(() => !((control.menu as Menu)?.closing ?? false));
        return ink;
    }

    // The level has changed: what the entry has made goes, and it is made again when it is seen
    function dropLook(): void {
        // the menu is itself again at once (Menu.qml, endClosing())
        if ((control.menu as Menu)?.inTransit())
            return;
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
            control.arrowItem = null;
            control.toggleItem = null;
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
    // PopupMenuButton lie in nothing until it makes its menu, and Qt calls that visible. A menu
    // that is deleted takes its entries out one by one, and each still has the menu while it loses
    // its parent (Qt 6.11.3: qquickmenu.cpp, removeItem()). One that is no child object of the
    // menu, as that of a Repeater, lives on and is told so.
    function makeLookIfSeen(): void {
        if (control.menu === null ? control.visible && control.parent !== null : MenuPanel.isAlive(control.menu) && control.menu.visible)
            control.makeLook();
    }

    // The implicit size with Material 3 Expressive, which is the same before the look is made:
    // then the template has no implicit size of a content yet
    function expressiveWidth(): real {
        const content = control.madeContent !== null ? control.madeContent.implicitWidth : control.contentItem !== null ? implicitContentWidth : MenuParts.rowWidth(control, control.checked ? 1 : 0);
        return content + leftPadding + rightPadding;
    }

    // Not Math.max(): asked while the entry is made where the app's own type of a menu sets the level
    // (MenuParts.larger())
    function expressiveHeight(): real {
        // an app's own content or background has the height it asks for
        if (control.contentItem !== null && control.madeContent === null)
            return MenuParts.larger(48, MenuParts.larger(implicitBackgroundHeight, implicitContentHeight + topPadding + bottomPadding));
        const height = MenuParts.containerHeight(control) + 2 * MenuParts.containerGap(control);
        return control.background !== null && control.madeBackground === null ? MenuParts.larger(height, implicitBackgroundHeight) : height;
    }

    // Not Math.max(): both are asked while the entry is made (MenuParts.larger())
    implicitWidth: control.expressive ? MenuParts.larger(implicitBackgroundWidth + leftInset + rightInset, control.expressiveWidth()) : MenuParts.larger(implicitBackgroundWidth + leftInset + rightInset, MenuParts.larger((control.contentItem ? implicitContentWidth : control.panelled ? MenuParts.panelRowWidth(control) : MenuMotion.textWidth(control.text, control.font)) + leftPadding + rightPadding, control.anchored ? control.Theme.visualDensity.adjustedWidth(64) : 0))
    implicitHeight: control.expressive ? control.expressiveHeight() + topInset + bottomInset : MenuParts.larger((background ? implicitBackgroundHeight : control.anchored ? control.Theme.visualDensity.adjustedHeight(48) : 48) + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)

    // popup_menu_defaults_m3.g.dart:50; with Material 3 Expressive the 4 beside the container
    // and the 12 in it; menu_defaults_m3.g.dart:154-156
    horizontalPadding: control.expressive ? 16 : control.anchored ? MenuPanel.padding(control.Theme.visualDensity.baseSizeAdjustment.x, control.Theme.textTheme.labelLarge.fontSize * control.Theme.textScale / 14) : 12
    // Not Math.max(): the anchor and the bar take their menu while the page is made (MenuParts.larger())
    verticalPadding: control.anchored && !control.expressive ? MenuParts.larger(0, control.Theme.visualDensity.baseSizeAdjustment.y) : 0 // popup_menu_defaults_m3.g.dart:50
    hoverEnabled: !PointerWatch.finger
    // The keyboard gives the focus, a tap or a click does not, as in the source
    // (popup_menu.dart:463-465). So a text field keeps it, and the on-screen
    // keyboard stays. The template takes it on every platform but macOS (Qt 6.11.3:
    // qquickabstractbutton.cpp:101-105).
    focusPolicy: Qt.TabFocus
    font: control.Theme.textTheme.labelLarge.font // popup_menu_defaults_m3.g.dart:22

    // popup_menu.dart:763, the entry's fade while its menu opens and closes
    // (in this form Qt compiles it, see defaults in IconButton.qml; the mask below as well). The
    // index changes when an entry before it goes, also while the list is deleted (makeLookIfSeen()).
    opacity: {
        const list = control.ListView.view as MenuEntries;
        return MenuPanel.isAlive(list) ? list.entryOpacity(control.ObjectModel.index) : 1;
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
    onPanelledChanged: {
        if (control.madeBackground !== null || control.madeContent !== null)
            control.dropLook();
    }
    // With Material 3 Expressive an anchored entry has the look of every other
    onAnchoredChanged: {
        if (!control.expressive && (control.madeBackground !== null || control.madeContent !== null))
            control.dropLook();
    }
    // Later, when the menu has its current entry and that has the keys: a submenu that closes with
    // the keys in it gives them to another menu than its own (Qt 6.11.3: qquickpopup.cpp,
    // finalizeExitTransition()). Once for a mouse that does both.
    onHighlightedChanged: {
        if (control.subMenu !== null)
            Qt.callLater(control.followMenu);
    }
    onHoveredChanged: {
        // before the template makes it the current entry (Qt 6.11.3: qobject.cpp, doActivate())
        const menu = control.menu as Menu;
        if (control.hovered && menu !== null)
            menu.pointedEntry = control;
        const sub = control.subMenu;
        if (!control.hovered || sub === null)
            return;
        // the mouse is back from the submenu, and the keys with it (menu_anchor.dart:2279-2284)
        if (control.highlighted && sub.visible && sub.currentIndex >= 0) {
            sub.currentIndex = -1;
            control.forceActiveFocus();
        }
        Qt.callLater(control.followMenu);
    }
    onTriggered: {
        if (control.subMenu !== null)
            control.enterSubMenu();
        else if (control.closesItself && control.closeOnActivate)
            control.menu?.dismiss();
    }
    // Qt writes enabled from the submenu's enabled alone, before this is told and at every change of
    // that (Qt 6.11.3: qquickmenuitem.cpp, setSubMenu(), updateEnabled()). It does so after the
    // bindings that read it, and before what is connected later (qobject.cpp, doActivate()). An
    // entry gets a submenu once and loses it only with that (qquickmenu.cpp, createItem(),
    // ~QQuickMenu()), but the submenu may live on without the entry (takeMenu()). So the entry is
    // the receiver, with which the connection goes: a function of QML alone has none
    // (qv4qobjectwrapper.cpp, method_connect()).
    onSubMenuChanged: {
        control.enableBySubMenu();
        control.subMenu?.enabledChanged.connect(control, control.enableBySubMenu);
    }
    onCloseOnActivateChanged: {
        control.takeCloseOnActivate();
        // a binding on the menu changes before the connection is there, as below
        if (!control.closeOnActivate)
            Qt.callLater(control.takeCloseOnActivate);
    }
    onMenuChanged: {
        control.closesItself = false;
        if (control.menu !== null)
            control.makeLookIfSeen();
        // the connection comes after this
        if (!control.closeOnActivate)
            Qt.callLater(control.takeCloseOnActivate);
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
