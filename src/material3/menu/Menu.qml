// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its popup menu, the _PopupMenu, the
// _PopupMenuRoute and the _PopupMenuRouteLayout (popup_menu.dart), with the defaults of
// generated/popup_menu_defaults_m3.g.dart. Lines of the Flutter framework
// (https://github.com/flutter/flutter) were read at 3.41.7, not at the pinned 3.47.9.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: the form of the menu and how it opens and closes, from
// Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Menu.kt, MenuDefaults.kt). Copyright 2022 The Android
// Open Source Project. Copyright 2025 The Android Open Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A popup menu: what the source shows for a PopupMenuButton or for showMenu().
//
//     Menu {
//         id: menu
//
//         MenuItem { text: qsTr("Rename"); onTriggered: ... }
//         MenuSeparator {}
//         MenuItem { text: qsTr("Delete"); enabled: false }
//     }
//
//     menu.popup(button, 0, 0)
//
// The surface (background, the part the reference calls container):
// - the color surfaceContainer without a tint, the corner radius 4, the elevation 3 with
//   the shadow color of the scheme (popup_menu_defaults_m3.g.dart:11, 31-41)
// - 8 above and below the entries (popup_menu_defaults_m3.g.dart:46), inside what scrolls:
//   the source's SingleChildScrollView takes the padding into its scrolled content
//   (popup_menu.dart:784-787; flutter 3.47.9: widgets/single_child_scroll_view.dart:
//   250-252). The list is the whole surface and clips at its edges; the padding is its
//   topMargin and bottomMargin (MenuEntries.qml), so a menu that scrolls shows entries up
//   to the surface's edges while it is scrolled, and the last entry ends 8 above the
//   bottom when it is scrolled to the end.
// - as wide as its widest entry asks, rounded up to steps of 56, at least 112 and at most
//   280 (popup_menu.dart:47-49, 772-777)
// - as high as its entries; where the window is too low for that, the menu is as high as
//   fits and its entries scroll (popup_menu.dart:784-787, 859-864)
// - kept 8 away from the edges of the window, by being moved (popup_menu.dart:50, 908-925),
//   and from the window's safe area: 8 further in than its insets, the SafeArea.margins of
//   the window's overlay (popup_menu.dart:859-864, 907-922). An app's margins take the place
//   of the 8, and the insets are added to them; with margins below 0 the menu goes to the
//   window's edges (Qt keeps it inside of them, Qt 6.11.3, found by test), and topMargin
//   and the like, set by the app, are the whole distance of their edge.
//
// The barrier. The source's menu is a route with a barrier that has no color: a press
// beside the open menu dismisses it when it is released and reaches nothing below, and
// what is below does not react to the pointer (popup_menu.dart:1018, 1021; flutter:
// widgets/modal_barrier.dart). Here the menu is modal while it is open and closes on a
// release outside or on Escape. dim is left to follow modal on purpose, and the menu's own
// Overlay.modal is an empty item: Qt puts that item below the menu, and only while it
// exists what lies below is not hovered (found by test with Qt 6.11.3; with dim: false
// presses are swallowed all the same, but controls below show their hover). The item
// draws nothing. It is the menu's own, so the dimming an app sets for its modal popups,
// on its window's overlay or on a dialog, does not dim a menu.
//
// While the menu closes it takes no pointer: the source's route ignores pointers on its
// barrier and on its content while it runs backwards (flutter: widgets/routes.dart:
// 1223-1225, 2281-2284). The menu is not modal then, and neither the popup's own item
// nor the list nor the entries are found under the pointer (Item.containmentMask). A
// press, a release, the wheel and the hover reach what lies below the menu, also where
// its surface still is: an entry picked and a click on something else right after it
// both arrive. The entries are neither pressed nor hovered then; they stay enabled and
// keep their colors while they fade.
//
// Opening and closing (MenuMotion): the surface grows from one of its upper corners
// within 300 ms while it fades in, and the entries fade in one after the other. Closing
// is 100 ms of nothing and then the opening backwards within 200 ms. A menu closed before
// it has opened fully runs its opening backwards from where it is, in the time it took to
// get there: the source's curve keeps the direction its animation began with until the
// animation ends (flutter 3.47.9: animation/animations.dart:429-435). growsFromRight says
// which upper corner stays where it is: the left one, or the right one in a mirrored
// layout. The source decides it by the place of the button (popup_menu.dart:875-887):
// something that opens the menu aligned with its own right edge sets growsFromRight.
//
// Material 3 Expressive (docs/decisions/0032). The source's menu has no form of that level;
// Compose has one, its DropdownMenuPopup with the DropdownMenuGroup and the items made for it
// (compose material3: Menu.kt:208-307, 386-828), beside its DropdownMenu, which looks the same
// with every theme. Here the level alone gives every menu that form (a choice of the port's):
// - The entries lie on the surfaces of their groups, 2 apart (MenuGroupSurface.qml,
//   MenuGroupEdge.qml). A menu without a MenuGroup is one group; entries without a group beside
//   groups are a group of their own (choices of the port's: Compose's items lie in a group). The
//   title of the group the menu begins with lies above the first entry (MenuGroupTitle.qml) and
//   is no entry; between two groups there is a separator of the menu's own (menugroups.h).
// - Where the app gives the menu a contentItem of its own, the menu does not know where that has
//   the entries: one surface with the corners 16 lies behind all of it, entries have their
//   colors, a selected one its fill and its corners, and every other one the corners of one in
//   the middle. Between two groups lies a line then, and the first title is not shown.
// - A menu without an entry that is shown has a surface 16 high, as with Theme.Material3.
// - The menu is as wide as its widest entry, 120 to 288, without the steps of 56
//   (MenuMotion.expressiveWidth()). It has 2 above and below the entries of a group in the place
//   of the 8 of the source's menu, and scrolls as that does, where Compose's popup does not.
// - colors: Menu.Standard, the default, or Menu.Vibrant, for more emphasis (compose material3:
//   MenuDefaults.kt:88-102), for all groups and entries of the menu. Nothing with
//   Theme.Material3.
// - The entries are those of MenuItem.qml.
// - The place of the menu is the source's, as with Theme.Material3.
// The surfaces are made when the menu first opens with that level; a menu of Material 3 has none.
//
// Its motion is taken at the moment the menu is opened or closed, with the numbers of Springs for
// Theme.motionScheme:
// - The whole menu is scaled from 0.8 to 1 and back by the fast spatial spring, beyond 1 too, and
//   fades by the fast effects spring (compose material3: Menu.kt:1884-1908, 2402-2405). Nothing
//   grows, no entry comes after another, and growsFromRight does nothing.
// - What stays where it is while the menu is scaled follows from the box of parent, the item the
//   menu belongs to: the middle of what the two have in common, or the edge that is nearer to
//   it (MenuMotion.pivot()). A menu opened at a point of a large item is so scaled from the
//   middle of itself, as in Compose.
// - a menu closed while it opens goes on from what is shown: both springs turn round with
//   the velocity they have. (Qt takes no opening of a menu while it closes, 6.11.3, with
//   either level.)
// - the time of a transition, which Qt wants when it begins, is the springs': opened() comes
//   when both rest, closed() when the menu has no opacity any more: what the scale does after
//   that nobody sees.
// While the menu fades its surfaces are one picture and its entries another, each with the
// opacity of the menu: a selected entry then shows a little of what is below the menu through
// both, at most a quarter of the difference between the surface and the page, for the tenth of a
// second of the fade, where Compose fades one picture.
// The springs are made when the menu first moves with that level (SpringParts); a menu of
// Material 3 has none.
//
// The height of the menu is the height of the surface at the moment, and the popup is
// placed with it in every frame: the source lays its menu out at its size of the moment
// (Align with heightFactor, popup_menu.dart:809-813, inside a CustomSingleChildLayout,
// flutter 3.47.9: rendering/shifted_box.dart:1513-1524) and keeps that size 8 away from
// the edges (popup_menu.dart:908-925), which is what the margins make Qt do with the
// popup. A menu higher than the room below the place it is opened at therefore begins
// there, grows downwards and is pushed up only once its growing height no longer fits
// below; while it closes it goes back down. The full height is the height of the entries,
// at most the window's less the margins (popup_menu.dart:859-864). The list of the
// entries keeps the full height and the bottom padding of the popup reaches below it by
// the part the surface has not reached yet: the source lays its list out at the full size and
// only the Align around it is smaller (flutter 3.47.9: rendering/shifted_box.dart:
// 478-489). The source's menu does not clip (clipBehavior Clip.none, popup_menu.dart:1195,
// 1394), so entries that have begun to fade in show below the surface while it grows, in
// both; in a menu that scrolls those are several, as its surface grows by the share of
// the window's height while the entries fade in by the share of their number. The width
// is the full width from the beginning and the surface is narrowed by the insets.
//
// An entry with visible: false is none of the menu's entries: it is not counted for the
// animation and does not make the menu wider. It still takes its height in the list, as
// in Qt's styles; an app gives it the height 0 as well. Which entries are hidden is found
// when the menu is shown, so a menu's width may change the moment it first opens.
//
// Keys are the template's: Down and Up make the next and the previous entry that is
// enabled the current one and stop at the ends; Return, Enter and Space trigger the
// current entry; Escape closes. Tab and Backtab go through the enabled entries, around
// the ends, where the platform lets the tab key reach every control, and do nothing where
// it reaches text fields and lists only (the default of macOS). After popup() without an
// item no entry is current. An entry with visible: false can still become the current
// one by the arrow keys: an app that hides an entry disables it as well.
//
// Known deviations from the source:
// - While the surface grows, the source keeps the entries at its end side, so that they
//   move with the growing edge; here they are at their final places. They are
//   transparent during that time in both.
// - The full width of the menu belongs to the menu from the first frame, also where the
//   growing surface has not arrived yet, and the menu is kept inside the window by that
//   width: the source places it by its width of the moment (popup_menu.dart:913-916),
//   which reaches the full width after 1 / (entries + 1.5) of the time.
// - popup() while the menu closes does nothing: the menu goes on closing (the template's
//   doing, Qt 6.11.3, found by test). The source's showMenu() pushes a new route, which
//   opens. PopupMenuButton opens its menu again; an app that calls popup() itself sets
//   parent to null before, when closing is true.
// - popup(parent, x, y, item) moves the menu so that the item lies at the point, which is
//   the template's doing; the source's menu stays at its position whatever entry is
//   initialValue (popup_menu.dart:868). PopupMenuButton passes no item.
// - The template's currentIndex keeps its value when entries are inserted in front of the
//   current one, which stays highlighted (Qt 6.11.3, found by test).
// - The arrow keys do not go around the ends, and Tab moves on some platforms only (see
//   above); the source's menu cycles its focus (popup_menu.dart:969-971).
// - The texts the source has for assistive technology, "Popup menu" for the menu and
//   "Dismiss menu" for the barrier (popup_menu.dart:1207-1216, 1231), are not added
//   yet (docs/decisions/0018). The menu has the template's role, a popup menu, and no
//   name.
// - Not ported from Compose: its rules for the place of a menu beside its anchor and the 48 it
//   keeps from the upper and the lower edge of the window, the sizes for a precise pointer
//   (compose material3: PrecisionPointer.kt:33), the ring of a focus, which is not its default
//   either (Ripple.kt:360), colors, shapes and paddings as arguments, colors for one group.
// - Not ported: initialValue (popup_menu.dart:754-757, 1006-1012), constraints,
//   clipBehavior, the display features of the position (popup_menu.dart:889-895), the
//   scroll bar a desktop platform shows in a
//   menu that scrolls. Submenus have nothing in the source: cascade, overlap and the
//   arrow are the template's defaults and are not styled.
//
// For measuring and tests: background is the surface as it is at the moment (84 x 40
// after 50 ms for three entries); the entries are itemAt(i), with their labelItem. With Material
// 3 Expressive groupCount and groupItemAt(i) are the groups that are shown and their surfaces.
T.Menu {
    id: control

    // The colors of a menu with Material 3 Expressive (compose material3: MenuDefaults.kt:88-102)
    enum Colors {
        Standard,
        Vibrant
    }

    property int colors: Menu.Standard

    // Whether the MenuGroups of the menu are set apart, with either level and in a menu that is
    // shown natively. While it is false their entries stand in the menu as if they had no group:
    // no divider and no room between two groups, no title, one surface. The menu has no
    // separators of its own then, so count and itemAt() are those of its entries alone. It may
    // change while the menu is open; the current entry stays the current one.
    property bool grouped: true

    // The upper right corner of the surface stays where it is while the menu opens, and
    // the surface grows to the left
    property bool growsFromRight: control.mirrored

    // Where the animation is: from 0 to 1 while the menu opens, back to 0 while it
    // closes, and whether the closing takes the curve of the closing, which it does only
    // when it began at a menu that had opened fully. Written by the transitions only.
    property real openProgress: 0
    property bool reverseCurve: false

    // Whether the menu is closing: from aboutToHide() until it is hidden or shown again.
    // Written by the popup's signals, not by the transitions, so that a menu with an
    // app's own transitions, or none, does not stay closing.
    property bool closing: false

    // A part, for measuring and tests: the rectangle that is drawn in the surface color,
    // without its shadow. It has the place and the size of background.
    readonly property Item surfaceItem: surface

    // Material 3 Expressive (see above), not for apps: the springs of the time and of the
    // opacity, null until the menu first moves with that level; whether they have the menu
    // at the moment; and the milliseconds of the transition that began last.
    property SpringMotion timeSpring: null
    property SpringMotion opacitySpring: null
    property bool sprung: false
    property int springTime: 0

    // Material 3 Expressive, the look: whether the menu's theme has that level, the surfaces of
    // its groups (MenuSurfaces.qml) and the scale by which it opens and closes, null until the
    // menu first opens with that level
    readonly property bool expressive: control.Theme.styleVariant === Theme.Material3Expressive
    property MenuSurfaces surfaces: null
    property Scale scaling: null
    // Whether the menu is complete and has told its entries of the level
    property bool completed: false

    // Not for apps: the list the entries ask about the menu, also where the app has a contentItem
    // of its own
    readonly property alias entryList: entries

    // For measuring and tests: the groups that are shown; their surfaces are groupItemAt(i)
    property int groupCount: 0

    // What is drawn follows from this (MenuMotion.time())
    readonly property real motionTime: control.sprung ? Math.max(0, Math.min(1, control.timeSpring.value)) : MenuMotion.time(control.openProgress, control.reverseCurve)
    readonly property real widthFactor: control.sprung ? 1 : MenuMotion.widthFactor(control.motionTime, entries.entryCount)
    readonly property real heightFactor: control.sprung ? 1 : MenuMotion.heightFactor(control.motionTime, entries.entryCount)

    // The height of the menu once it has opened: that of its entries, at most that of the
    // window less the margins, which the source takes as the largest size of its menu
    // (popup_menu.dart:859-864). A margin below 0 keeps nothing free, as for Qt's popups.
    readonly property real fullHeight: {
        const overlay = control.T.Overlay.overlay;
        if (!overlay)
            return control.implicitHeight;
        const room = overlay.height - Math.max(0, control.topMargin) - Math.max(0, control.bottomMargin);
        return Math.min(control.implicitHeight, Math.max(0, room));
    }

    // The surface of a group, a part for measuring and tests; null with Theme.Material3
    function groupItemAt(index: int): Item {
        return control.surfaces?.visible ? control.surfaces.itemAt(index) : null;
    }

    // The menu is opened (to 1) or closed (to 0). With Material 3 Expressive the springs take
    // it from what is shown and the transition gets their time; with Material 3 the progress
    // has it again, from what a spring shows.
    function aim(target: int) {
        // a way that began with springs ends with them: Material 3 takes the menu at rest
        const onTheWay = control.sprung && (control.timeSpring.running || control.opacitySpring.running);
        if (control.Theme.styleVariant !== Theme.Material3Expressive && !onTheWay) {
            if (control.sprung) {
                control.reverseCurve = false;
                control.openProgress = control.motionTime;
                control.sprung = false;
                control.timeSpring.stop();
                control.opacitySpring.stop();
            }
            return;
        }
        if (control.timeSpring === null) {
            control.timeSpring = SpringParts.motion.createObject(control) as SpringMotion;
            control.opacitySpring = SpringParts.motion.createObject(control) as SpringMotion;
            control.makeScaling();
        }
        const time = control.timeSpring;
        const fade = control.opacitySpring;
        if (!control.sprung) {
            // not the popup's opacity: Qt gives a popup that has closed the opacity 1 until
            // the next step (Qt 6.11.3: qquickpopup.cpp, finalizeExitTransition())
            const shown = MenuMotion.surfaceOpacity(control.motionTime);
            time.value = control.motionTime;
            fade.value = shown;
            control.sprung = true;
        }
        // compose material3: Menu.kt:1830-1831
        time.spring = Springs.spring(control.Theme.motionScheme, Springs.FastSpatial);
        fade.spring = Springs.spring(control.Theme.motionScheme, Springs.FastEffects);
        const faded = fade.restTime(fade.value, target, fade.velocity);
        let rest = Math.max(time.restTime(time.value, target, time.velocity), faded);
        // closed: over when nothing is seen any more (see above)
        if (target === 0)
            rest = faded;
        control.springTime = Math.max(1, rest);
        time.animateTo(target);
        fade.animateTo(target);
    }

    // The level is asked here, and not by a binding of each thing that differs: a menu of
    // Material 3 has none of them
    function takeLevel(): void {
        if (entries.expressive === control.expressive)
            return;
        entries.vibrant = Qt.binding(() => control.colors === Menu.Vibrant);
        entries.plain = control.contentItem !== entries;
        entries.expressive = control.expressive;
        if (control.visible)
            control.makeSurfaces();
    }

    // What of the menu stays where it is while it is scaled, in shares of its size: by the box of
    // the item it belongs to (compose material3: Menu.kt:2216-2242)
    function pivot(): point {
        const owner = control.parent as Item;
        return MenuMotion.pivot(Qt.rect(0, 0, owner?.width ?? 0, owner?.height ?? 0), Qt.rect(control.x, control.y, control.width, control.height));
    }

    // Puts the scale of the time spring on the popup's own item, which holds the surfaces and the
    // entries (compose material3: Menu.kt:1897-1908, 2402-2403)
    function makeScaling(): void {
        const item = control.contentItem.parent;
        const scaling = MenuParts.scaling.createObject(control) as Scale;
        const factor = () => control.sprung ? 0.8 + 0.2 * control.timeSpring.value : 1;
        scaling.xScale = Qt.binding(factor);
        scaling.yScale = Qt.binding(factor);
        scaling.origin.x = Qt.binding(() => control.pivot().x * control.width);
        scaling.origin.y = Qt.binding(() => control.pivot().y * control.height);
        control.scaling = scaling;
        item.transform = [scaling];
    }

    // The surfaces of the groups, behind the entries, unless the app has a background of its own
    function makeSurfaces(): void {
        if (control.surfaces !== null || !control.expressive || control.background !== ground)
            return;
        control.surfaces = MenuParts.surfaces.createObject(ground, {
            entries: entries,
            list: control.contentItem
        }) as MenuSurfaces;
        control.surfaces.anchors.fill = ground;
        control.surfaces.visible = Qt.binding(() => control.expressive);
        control.surfaces.vibrant = Qt.binding(() => control.colors === Menu.Vibrant);
        control.groupCount = Qt.binding(() => control.surfaces.visible ? control.surfaces.count : 0);
        control.surfaces.fading = Qt.binding(() => control.opacity < 1);
    }

    // The margin of an edge with an inset of the safe area; with margins below 0 the menu
    // goes to the window's edges, and the insets are not asked
    function withInset(inset: real): real {
        return control.margins < 0 ? control.margins : control.margins + inset;
    }

    // The insets are not part of the implicit size, unlike in Qt's styles: they are the
    // part of the menu the surface has not reached yet. The implicit height is the full
    // one, the list's with its margins; it does not read the paddings: the popup tells
    // verticalPadding changed whenever bottomPadding changes, which made a binding loop
    // of it (Qt 6.11.3, found by test).
    implicitWidth: (control.expressive ? MenuMotion.expressiveWidth(entries.entryImplicitWidth) : MenuMotion.width(entries.entryImplicitWidth)) + leftPadding + rightPadding
    implicitHeight: implicitContentHeight
    // The surface of the moment (popup_menu.dart:770, 812), placed by Qt in every frame
    height: control.fullHeight * control.heightFactor

    popupType: T.Popup.Item // docs/decisions/0010; a tool may set another type, 0022
    // The barrier takes no pointer while the menu closes (see above)
    modal: !control.closing
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnReleaseOutside
    margins: 8 // _kMenuScreenPadding, popup_menu.dart:50
    // and the padding of the window's MediaQuery (popup_menu.dart:859-864, 907-922), whose
    // bottom the on-screen keyboard takes away
    topMargin: control.withInset(T.Overlay.overlay ? T.Overlay.overlay.SafeArea.margins.top : 0)
    leftMargin: control.withInset(T.Overlay.overlay ? T.Overlay.overlay.SafeArea.margins.left : 0)
    rightMargin: control.withInset(T.Overlay.overlay ? T.Overlay.overlay.SafeArea.margins.right : 0)
    bottomMargin: control.withInset(T.Overlay.overlay ? Math.max(0, T.Overlay.overlay.SafeArea.margins.bottom - ViewInsets.bottom) : 0)
    // The padding of popup_menu_defaults_m3.g.dart:46 is the list's (see above)
    verticalPadding: 0
    // The list keeps the full height: the bottom padding reaches below the popup by what
    // the surface has not reached yet (see above)
    bottomPadding: control.height - control.fullHeight
    horizontalPadding: 0 // popup_menu_defaults_m3.g.dart:46

    // popup_menu.dart:768, 795-797: the surface fades with its shadow and its entries
    opacity: control.sprung ? Math.max(0, Math.min(1, control.opacitySpring.value)) : MenuMotion.surfaceOpacity(control.motionTime)
    // popup_menu.dart:769, 809-814
    leftInset: control.growsFromRight ? control.width * (1 - control.widthFactor) : 0
    rightInset: control.growsFromRight ? 0 : control.width * (1 - control.widthFactor)

    delegate: MenuItem {}

    // The barrier (see above): nothing to see, barrierColor is null (popup_menu.dart:1021)
    T.Overlay.modal: Item {}

    // The popup's own item, the parent of the surface, takes presses and the wheel on the
    // whole rectangle of the menu, also where a menu is not modal; while the menu closes
    // it is not found under the pointer (see above, and MenuEntries.qml for the entries)
    Binding {
        target: control.background ? control.background.parent : null
        property: "containmentMask"
        value: entries.pointerMask
        when: control.closing
        restoreMode: Binding.RestoreBindingOrValue
    }

    contentItem: MenuEntries {
        id: entries

        model: control.contentModel
        time: control.sprung ? 1 : control.motionTime
        closing: control.closing
    }

    background: Item {
        id: ground

        // Not before the first step of the opening: Qt gives a popup that has closed the opacity
        // 1 (Qt 6.11.3: qquickpopup.cpp, finalizeExitTransition()), and a shadow without a size
        // is a faint dot. A menu that springs move is there as long as it has an opacity: the
        // scale goes on beyond its end while the fade still runs (compose material3:
        // Menu.kt:1884-1908).
        visible: control.sprung ? control.opacitySpring.value > 0 : control.motionTime > 0

        // While the menu fades, the surface and its shadow fade as one picture, as below
        // the source's FadeTransition (popup_menu.dart:795-797): the shadow is also drawn
        // under the surface and would show through it otherwise. The picture is a layer
        // of an item that is larger than the surface by room for the shadow
        // (ElevationShadow.qml: at most 7/3 of the elevation): a layer is drawn into the
        // bounds of its own item, so a sourceRect larger than the item would squeeze the
        // picture into the surface instead.
        Item {
            anchors.fill: parent
            anchors.margins: -8
            layer.enabled: control.opacity < 1
            visible: !control.expressive

            ElevationShadow {
                anchors.fill: parent
                anchors.margins: 8
                radius: 4 // popup_menu_defaults_m3.g.dart:40-41
                elevation: 3 // popup_menu_defaults_m3.g.dart:11
                color: control.Theme.colorScheme.shadow // popup_menu_defaults_m3.g.dart:34
            }

            Rectangle {
                id: surface

                anchors.fill: parent
                anchors.margins: 8
                radius: 4 // popup_menu_defaults_m3.g.dart:40-41
                color: control.Theme.colorScheme.surfaceContainer // popup_menu_defaults_m3.g.dart:31
            }
        }
    }

    // popup_menu.dart:44, 996-998: 300 ms, linear; with Material 3 Expressive the time of the
    // springs, which have the menu then
    enter: Transition {
        SequentialAnimation {
            PropertyAction {
                target: control
                property: "reverseCurve"
                value: false
            }
            NumberAnimation {
                target: control
                property: "openProgress"
                from: 0
                to: 1
                duration: control.sprung ? control.springTime : MenuMotion.duration
            }
        }
    }

    // The progress runs back in the time it took to get where it is (the reverse of the
    // route's controller; flutter: widgets/routes.dart:148). MenuMotion.time() bends it
    // (popup_menu.dart:999-1000) when the menu had opened fully: the source's
    // CurvedAnimation takes the reverse curve only when its parent turns back at its end
    // and keeps the curve of the opening when it turns back while it runs (flutter
    // 3.47.9: animation/animations.dart:429-435).
    exit: Transition {
        SequentialAnimation {
            ScriptAction {
                script: control.reverseCurve = control.openProgress >= 1
            }
            NumberAnimation {
                target: control
                property: "openProgress"
                to: 0
                duration: control.sprung ? control.springTime : MenuMotion.duration * control.openProgress
            }
        }
    }

    onAboutToShow: {
        control.closing = false;
        entries.takeGroups(control);
        entries.look();
        control.makeSurfaces();
        control.surfaces?.forgetHover();
        control.aim(1);
        // before the first picture, so that the menu has its width in it
        for (let i = 0; i < control.count; ++i)
            (control.itemAt(i) as MenuItem)?.makeLook();
    }
    onAboutToHide: {
        control.closing = true;
        control.aim(0);
    }
    onGroupedChanged: {
        if (control.completed)
            entries.apart = control.grouped;
    }
    onExpressiveChanged: {
        if (control.completed)
            control.takeLevel();
    }
    onOpened: {
        control.closing = false;
        // the transition may end a moment before the last step of the springs: an open menu has
        // its size and its place to the last digit
        if (control.sprung) {
            control.timeSpring.value = 1;
            control.opacitySpring.value = 1;
        }
        // VoiceOver may have asked while the last entries were still invisible
        FadedIn.tell(control.contentItem);
    }
    onClosed: {
        control.closing = false;
        // the next opening begins at nothing
        if (control.sprung) {
            control.timeSpring.value = 0;
            control.opacitySpring.value = 0;
            control.openProgress = 0;
            control.sprung = false;
        }
    }

    Component.onCompleted: {
        control.completed = true;
        if (!control.grouped)
            entries.apart = false;
        if (control.expressive)
            control.takeLevel();
        entries.takeGroups(control);
    }

    // The current entry of a menu that scrolls is brought into view here; see
    // MenuEntries.qml for why the list does not follow currentIndex by a binding.
    onCurrentIndexChanged: {
        if (control.currentIndex >= 0)
            entries.showEntry(control.currentIndex);
    }
}
