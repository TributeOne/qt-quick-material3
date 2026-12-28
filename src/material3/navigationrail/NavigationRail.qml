// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its NavigationRail (navigation_rail.dart:77) with the
// defaults of Material 3 (generated/navigation_rail_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The rail at the side of an app with which one goes between its main destinations where there is
// more width than height: the source's NavigationRail, an extra type of this style
// (docs/decisions/0015):
//
//     RowLayout {
//         anchors.fill: parent
//         spacing: 0
//
//         NavigationRail {
//             id: rail
//
//             Layout.fillHeight: true
//             labelType: NavigationRail.All
//
//             NavigationRailDestination { text: qsTr("Songs"); icon.name: "library_music" }
//             NavigationRailDestination { text: qsTr("Search"); icon.name: "search" }
//         }
//
//         StackLayout {
//             currentIndex: rail.currentIndex
//             ...
//         }
//     }
//
// The references NR and DEF below are navigation_rail.dart and
// generated/navigation_rail_defaults_m3.g.dart.
//
// The template is Pane, the box of Qt's that has a background and paddings and takes the
// presses that nothing in it takes. It is not TabBar, which NavigationBar is on: TabBar gives
// every tab a share of its width and the height of the highest, and puts one with a height of
// its own into the middle of that (Qt 6.11.3: qquicktabbar.cpp, updateLayout()), whatever its
// contentItem does, while a rail's destinations have heights of their own that move. Nor is it
// Container, below TabBar: it makes the first item that joins the current one where there is
// none (qquickcontainer.cpp, insertItem()), where the source's selectedIndex may be null, and
// has all its items in one parent, without a place for leading and trailing in the group that
// scrolls. So count, currentIndex and itemAt() here are the rail's own
// (navigationraildestinations.h), and the destinations are its children or those of a Repeater.
//
// currentIndex is the chosen destination, the source's selectedIndex (NR:185), the first one by
// default; -1 is its null, no destination is chosen. A tap on a destination chooses it, the
// source's onDestinationSelected with the app's new selectedIndex.
//
// The layout (NR:574-603): 8 at the top, leading and 8 below it, the group of the destinations
// and at last trailing. The group is the column of the destinations with trailing below it; with
// leadingAtTop false (NR:343, true) leading and 8 are above them in it, and with
// trailingAtBottom true (NR:353, false) trailing is at the rail's lower end. The group is at its
// height in the room between, at the top for a groupAlignment of -1, the default (DEF:14), in
// the middle for 0, at the bottom for 1 (NR:203-223, 594). Everything is in the middle of the
// rail's width, and the rail asks for the width of the widest.
//
// mainAxisAlignment (NR:364-380), when it is not NavigationRail.Unset, the default and the
// source's null: the group is as high as the room, and what is left of it is distributed among
// leading, the 8 below it, the destinations and trailing, as far as they are in the group. The
// destinations are one block in that (NR:523-565: a Column of their own), and stay together,
// whatever the source's documentation says of them. In a group that scrolls it has no effect,
// because that has the height of what is in it.
//
// scrollable (NR:355-362, 570-572): a group that is higher than its room scrolls, by a finger, the
// wheel or a touch pad, not by the drag of a mouse; the source shows what gets the focus by a
// key. flickable is what scrolls, a plain Flickable, for an app's ScrollBar
// (flickable.ScrollBar.vertical) or a scroller of its own.
//
// labelType (NR:225-238): NavigationRail.None, the default (DEF:15), shows the icons only,
// NavigationRail.Selected the chosen destination's label below its icon, NavigationRail.All
// every label. extended (NR:152) shows the labels beside the icons, in a rail that is
// minExtendedWidth wide, 256 (DEF:18), instead of minWidth, 80 (DEF:17); it is for
// NavigationRail.None and has no effect with the others, where the source asserts (NR:130). The
// rail goes between the two in 200 ms; extendedProgress is where it is, from 0 to 1, the source's
// NavigationRail.extendedAnimation (NR:382-407), for what in leading or trailing goes with it.
// Inside a destination: NavigationRailDestination.qml.
//
// The colors: backgroundColor surface (DEF:26), indicatorColor secondaryContainer (DEF:49). With
// useIndicator false (NR:319; DEF:16) there is no indicator. elevation, 0 (DEF:13), draws a
// shadow in the color scheme's shadow and no tint (material.dart:456-457, 506-513: the rail
// gives no surfaceTintColor); it changes at once.
//
// primary: the rail reaches under the window's insets at the top, the bottom and the side it is
// at, the left one, in a mirrored layout the right one, and keeps its contents out of them
// (SafeArea, NR:583-585). The insets are the window's, for the reason BottomAppBar.qml gives. A
// rail below an app bar sets topPadding: 0, one above a bar at the lower edge bottomPadding: 0, as
// the source's Scaffold takes those insets away from its body.
//
// Nothing moves when the number of destinations changes: a choice and an extension under way are
// at their end at once (NR:443-447). A change of their order ends a choice under way too, where
// the source's controllers stay with their index and run on; the extension goes on, as there. A
// model that only moves rows calls forceLayout() afterwards.
//
// Keyboard: every destination is a focus stop. Space, Return and Enter choose it; the up and
// down arrow keys give the focus to the destination above or below it, also over a disabled
// one, and choose nothing, as in the source (flutter 3.47.9: widgets/app.dart:1277-1282). Beyond
// the last one the source's go on to what lies there; here the key stays unused.
//
// For assistive technology the column of the destinations is a tab list (SemanticsRole.tabBar,
// NR:523-526) and the destinations its tabs; leading and trailing are beside it.
//
// Parts, for measuring and tests: background is the fill, tabListItem the column of the
// destinations; and the parts of the destinations (NavigationRailDestination.qml).
//
// Known deviations from the source: the rail takes every press that nothing in it takes, as Qt's
// Pane does. A rail that is narrower than its destinations makes them narrower, and their labels
// wrap. The change of the elevation is not animated (material.dart:512-513). The source's desktop
// platforms put a scrollbar on a group that scrolls (app.dart:800-812); here the app does
// (flickable). On Android the source stretches what is dragged beyond its end (app.dart:813-824);
// here it stops there.
//
// Not ported: unselectedLabelTextStyle, selectedLabelTextStyle, unselectedIconTheme and
// selectedIconTheme (and with them the places of an icon that is higher than the indicator),
// indicatorShape (the stadium, DEF:52), NavigationRailTheme, and the look of Material 2.
T.Pane {
    id: control

    // The source's NavigationRailLabelType (NR:1112-1124), in its order
    enum LabelType {
        None,
        Selected,
        All
    }

    // The framework's MainAxisAlignment (flutter 3.47.9: rendering/flex.dart) and the source's
    // null before it. Center is 4 because Item has a Center too, of its TransformOrigin: outside
    // of this file NavigationRail.Center is that one.
    enum MainAxisAlignment {
        Unset = 0,
        Start = 1,
        End = 2,
        Center = 4,
        SpaceBetween = 5,
        SpaceAround = 6,
        SpaceEvenly = 7
    }

    default property alias destinations: tabs.data
    property alias currentIndex: tabs.currentIndex
    readonly property int count: tabs.count
    readonly property NavigationRailDestination currentItem: tabs.currentItem as NavigationRailDestination

    property Item leading: null
    property Item trailing: null
    property bool leadingAtTop: true // NR:121
    property bool trailingAtBottom: false // NR:122
    property real groupAlignment: -1 // DEF:14
    property int mainAxisAlignment: NavigationRail.Unset
    property bool scrollable: false // NR:123

    property int labelType: NavigationRail.None // DEF:15
    property alias extended: tabs.extended
    readonly property real extendedProgress: tabs.extendedProgress
    property real minWidth: 80 // DEF:17
    property real minExtendedWidth: 256 // DEF:18

    property color backgroundColor: control.Theme.colorScheme.surface // DEF:26
    property color indicatorColor: control.Theme.colorScheme.secondaryContainer // DEF:49
    property bool useIndicator: true // DEF:16
    property real elevation: 0 // DEF:13
    property bool primary: true

    // Whether the group is higher than its room and scrolls now
    readonly property bool scrollsNow: frame.overflows

    // What scrolls the group
    readonly property Flickable flickable: view

    // The part, for measuring and tests
    readonly property Item tabListItem: tabs

    // The destination at an index, null where there is none
    function itemAt(index: int): NavigationRailDestination {
        return tabs.itemAt(index) as NavigationRailDestination;
    }

    // Places the destinations now: for a model that moved one, which Qt does not tell
    // (childlayout.h)
    function forceLayout(): void {
        tabs.forceLayout();
    }

    implicitWidth: Math.max(topLeading.width, group.implicitWidth, bottomTrailing.width) + control.leftPadding + control.rightPadding
    implicitHeight: frame.above + group.contentHeight + bottomTrailing.height + control.topPadding + control.bottomPadding

    // SafeArea (NR:583-585)
    padding: 0
    topPadding: control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.top : 0
    leftPadding: control.primary && !control.mirrored && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.left : 0
    rightPadding: control.primary && control.mirrored && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.right : 0
    bottomPadding: control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.bottom : 0

    Component.onCompleted: tabs.completed()

    // The place of leading or trailing, as large as the item in it, in the middle of the width
    component Slot: Item {
        id: slot

        property Item content: null
        property Item adopted: null

        function adopt(): void {
            const gone = slot.adopted;
            slot.adopted = slot.content;
            if (gone !== null && gone !== slot.content && gone.parent === slot)
                gone.parent = null;
            if (slot.content !== null)
                slot.content.parent = slot;
        }

        x: ((slot.parent?.width ?? 0) - slot.width) / 2
        width: slot.content?.width ?? 0
        height: slot.content?.height ?? 0
        onContentChanged: slot.adopt()
        Component.onCompleted: slot.adopt()
    }

    contentData: Item {
        id: frame

        // The 8 at the top, with leading and the 8 below it (NR:588-592)
        readonly property real above: 8 + (topLeading.content !== null ? topLeading.height + 8 : 0)
        readonly property real room: Math.max(0, frame.height - frame.above - bottomTrailing.height)
        readonly property bool overflows: control.scrollable && group.contentHeight > frame.room

        anchors.fill: parent

        Slot {
            id: topLeading

            y: 8
            content: control.leadingAtTop ? control.leading : null
        }

        // Align(Alignment(0, groupAlignment)) around the group (NR:593-595)
        Flickable {
            id: view

            // Without scrollable the source has no scroll view (NR:570-572)
            Connections {
                function onScrollableChanged() {
                    if (control.scrollable)
                        return;
                    view.cancelFlick();
                    view.contentY = 0;
                }

                target: control
            }

            // What has the focus in the group
            readonly property T.Control focusedControl: {
                const focused = view.Window.activeFocusItem as T.Control;
                for (let i = focused as Item; i !== null; i = i.parent) {
                    if (i === group)
                        return focused;
                }
                return null;
            }

            y: frame.above + (frame.room - view.height) * (1 + control.groupAlignment) / 2
            width: frame.width
            height: group.distributes ? frame.room : Math.min(group.contentHeight, frame.room)
            contentWidth: view.width
            // without scrollable nothing is beyond it, for an app's ScrollBar either (NR:570-572)
            contentHeight: control.scrollable ? group.height : view.height
            interactive: frame.overflows
            // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
            acceptedButtons: Qt.NoButton
            clip: frame.overflows
            flickableDirection: Flickable.VerticalFlick
            // BouncingScrollPhysics on iOS and macOS, ClampingScrollPhysics elsewhere (flutter
            // 3.47.9: widgets/scroll_configuration.dart:243-257)
            boundsBehavior: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds

            // The source shows what gets the focus by a key (flutter 3.47.9:
            // widgets/focus_traversal.dart, requestFocusCallback)
            onFocusedControlChanged: {
                const focused = view.focusedControl;
                if (focused === null || !focused.visualFocus || !frame.overflows)
                    return;
                const top = focused.mapToItem(view.contentItem, 0, 0).y;
                view.contentY = Reveal.offset(view, top, top + focused.height);
            }

            // The main group (NR:515-568)
            Item {
                id: group

                readonly property bool distributes: control.mainAxisAlignment !== NavigationRail.Unset && !control.scrollable
                readonly property real above: groupLeading.content !== null ? groupLeading.height + 8 : 0
                readonly property real contentHeight: group.above + tabs.implicitHeight + groupTrailing.height
                // How many children the source's Column has: leading comes with its space
                readonly property int childCount: 1 + (groupLeading.content !== null ? 2 : 0) + (groupTrailing.content !== null ? 1 : 0)
                readonly property real rest: group.distributes ? Math.max(0, group.height - group.contentHeight) : 0
                // _distributeSpace (flutter 3.47.9: rendering/flex.dart): before the first child
                // and between two
                readonly property real between: {
                    switch (control.mainAxisAlignment) {
                    case NavigationRail.SpaceBetween:
                        return group.childCount > 1 ? group.rest / (group.childCount - 1) : 0;
                    case NavigationRail.SpaceAround:
                        return group.rest / group.childCount;
                    case NavigationRail.SpaceEvenly:
                        return group.rest / (group.childCount + 1);
                    default:
                        return 0;
                    }
                }
                readonly property real first: {
                    switch (control.mainAxisAlignment) {
                    case NavigationRail.End:
                        return group.rest;
                    case NavigationRail.Center:
                        return group.rest / 2;
                    case NavigationRail.SpaceAround:
                        return group.between / 2;
                    case NavigationRail.SpaceEvenly:
                        return group.between;
                    default:
                        return 0;
                    }
                }

                implicitWidth: Math.max(groupLeading.width, tabs.implicitWidth, groupTrailing.width)
                width: view.width
                height: group.distributes ? frame.room : group.contentHeight

                Slot {
                    id: groupLeading

                    y: group.first
                    content: control.leadingAtTop ? null : control.leading
                }

                NavigationRailDestinations {
                    id: tabs

                    y: group.first + group.above + (groupLeading.content !== null ? 2 * group.between : 0)
                    width: group.width
                    height: tabs.implicitHeight
                    rail: control

                    Accessible.role: Accessible.PageTabList
                }

                Slot {
                    id: groupTrailing

                    y: tabs.y + tabs.height + group.between
                    content: control.trailingAtBottom ? null : control.trailing
                }
            }
        }

        Slot {
            id: bottomTrailing

            y: frame.height - bottomTrailing.height
            content: control.trailingAtBottom ? control.trailing : null
        }
    }

    // The Material (NR:580-582)
    background: Rectangle {
        color: control.backgroundColor

        Loader {
            z: -1
            anchors.fill: parent
            active: control.elevation > 0

            sourceComponent: ElevationShadow {
                elevation: control.elevation
                color: control.Theme.colorScheme.shadow // material.dart:457
            }
        }
    }
}
