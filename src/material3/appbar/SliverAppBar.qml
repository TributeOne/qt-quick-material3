// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its SliverAppBar
// with SliverAppBar.medium and SliverAppBar.large (app_bar.dart), the space under their
// toolbar (_ScrollUnderFlexibleSpace, _RenderExpandedTitleBox) and their Material 3 defaults
// (generated/app_bar_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// An AppBar that belongs to a list: it gets lower, goes away and comes back as the list
// scrolls. The source's SliverAppBar, an extra type of this style (docs/decisions/0015); its
// constructors .medium and .large are the variant.
//
//     ListView {
//         id: list
//
//         anchors.fill: parent
//         model: songs
//     }
//
//     SliverAppBar {
//         variant: SliverAppBar.Large
//         title: qsTr("Songs")
//         scrollTarget: list
//
//         IconButton { icon.name: "search"; text: qsTr("Search") }
//     }
//
// Everything of an AppBar holds here too (AppBar.qml). Short references: AB app_bar.dart, ABD
// generated/app_bar_defaults_m3.g.dart.
//
// How it follows the list. QML has no slivers. The bar takes the top margin of its
// scrollTarget, a Flickable, lies over it and goes into it: scrolling moves the content by
// as much as it makes the bar lower, as in the source's scroll view, and a drag that begins on
// the bar scrolls the list (sliverpersistentheader.h has the reasons). So
// - the Flickable is as high as the page: the bar lies in it and not above it, and is not the
//   header of a Page or a window.
// - the topMargin of the Flickable is the bar's. An app does not set it; room between the bar
//   and the first row is the content's own (ListView.header).
// - what goes out over the edge of the list is cut there and takes no presses, also without a
//   clip of the list. For that the bar's parent is an item over the list, which takes nothing
//   itself, and neither the list nor its content.
// - the bar places itself. An app gives it neither anchors nor a place or a height.
// Without a scrollTarget it is an expanded bar where the app puts it. When the target changes or
// goes, the list has its margin back. A scroller that moves the content by itself, by writing
// contentY, tells through scrolling whether the user scrolls: only floating and snap need it.
// While it is told, the bar touches nothing of how the list moves.
//
// - variant: Small (the default), a toolbar 56 high that scrolls away with the list. Medium and
//   Large, a toolbar 64 high that stays, with the title in a line of its own under it: 112 and
//   152 high in all when expanded (ABD:64-65, 85-86), in headlineSmall and headlineMedium
//   (ABD:71, 92). The title under the toolbar is scrolled below it, and the smaller one in the
//   toolbar fades in, in 500 ms, once the bar is collapsed and content goes under it
//   (AB:1401-1409).
// - expandedHeight, collapsedHeight: other heights. The window's top inset is added to them
//   while the bar is primary (AB:2127-2130, 1367-1371), but not to the collapsedHeight of Medium
//   and Large, which the source takes as it is (AB:2142-2144, 2157-2159): theirs is 64 and the
//   inset by default. That of Small is toolbarHeight.
// - pinned: the collapsed bar stays (true for Medium and Large; AB:1619, 1696, 1773). floating:
//   the bar comes back as soon as the user scrolls back. snap, with floating: it comes and goes
//   whole (AB:1976-2006). A finger that rested for more than 40 ms before its lift has stopped, and
//   the bar goes from there: with snap the Flickable does not go on with its last speed, as it
//   would by itself after a rest of less than 100 ms, which it counts from the last event also
//   where that told the same place once more (Qt 6.11.3: qquickflickable.cpp:1427, 1480). stretch:
//   it is higher while the list is pulled over its start; stretchTriggered() comes at
//   stretchTriggerOffset, 100 (AB:2008-2021).
// - forceElevated: the bar has the look of one that content is under, always (AB:1395).
// - flexibleSpace: an item behind the toolbar, as large as the whole bar, in the place of the
//   title under it: a FlexibleSpaceBar, which is given the bar's settings.
//
// What Reveal brings into view, the caret of a text field too, stands below the part of the bar
// that stays, its collapsedHeight while it is pinned (flutter: rendering/viewport.dart:1193-1216).
// Under what a floating bar shows of itself beyond that it can stop, pinned or not, as in the
// source, which counts nothing of it (flutter: rendering/sliver_persistent_header.dart:588-595,
// 825-833).
//
// scrolledUnder follows the list (AB:1394-1395): content is under a bar that is pinned once it
// is scrolled further than the bar can get lower, and under one that floats once it is back over
// the content; never under one that is neither.
//
// A bar that is not pinned fades its title and its icons as it goes away (AB:1396-1400,
// 1012-1034).
//
// The title under the toolbar (AB:2293-2505): 16 from both sides, 20 (Medium) or 28 (Large)
// from the lower edge, less where it would not fit (AB:2469-2473); it wraps, and what does not
// fit is cut at the toolbar. It is not centered. Its text scale is at most 1.34. For assistive
// technology it is a text and the one in the toolbar is the heading, there while it is seen.
// titleContent is in the toolbar only: an item cannot be in two places, as the source's title
// widget is; the app gives the other one as flexibleSpace.
//
// With Material 3 Expressive the bar that is Small changes its fill as an AppBar does, by the
// default effects spring, and a snap is that spring's (sliverpersistentheader.h). The fill of
// Medium and Large changes at once at both levels, and their title keeps its 500 ms: Compose
// Material 3 moves both with the collapse and not by its motion scheme (compose material3:
// AppBar.kt:2818-2831).
//
// Parts, read-only, for measuring and tests: those of AppBar, and expandedTitleItem, the title
// under the toolbar, null where there is none.
//
// Known deviations from the source: an icon button that lies deeper than directly in leading or
// actions, and a text there, does not fade with a bar that goes away. The bar fades its title
// and icons also while assistive technology is on (AB:1398). For the Tab key and for assistive
// technology the bar comes after the rows, not before them (sliverpersistentheader.cpp, attach()).
// How fast the list goes on after a lift is the Flickable's: Qt 6.11.3 takes the mean of its last
// three events (qquickflickable.cpp:310-321), the source fits a parabola to the last 100 ms
// (gestures/velocity_tracker.dart:179-245). A change of the bar's height ends a fling. What the
// source asserts is not checked (AB:1634-1639): snap does nothing without floating, a
// collapsedHeight below toolbarHeight makes the toolbar lower, and stretchTriggerOffset has to be
// above 0.
//
// Not ported: bottom and with it bottomOpacity, the scrolling that brings the bar in view when
// something in it gets the focus (PersistentHeaderShowOnScreenConfiguration), lists that scroll
// sideways or upwards, a second sliver before the bar, and what AppBar.qml names.
AppBar {
    id: control

    enum Variant {
        Small,
        Medium,
        Large
    }

    property int variant: SliverAppBar.Small
    // AB:2136, 2141, 2156; ABD:65, 86
    property real expandedHeight: {
        switch (control.variant) {
        case SliverAppBar.Medium:
            return 112;
        case SliverAppBar.Large:
            return 152;
        default:
            return control.toolbarHeight;
        }
    }
    // AB:2130, 2144, 2159; ABD:64, 85
    property real collapsedHeight: control.variant === SliverAppBar.Small ? control.toolbarHeight : control.topPadding + 64
    property bool pinned: control.variant !== SliverAppBar.Small
    property bool floating: false
    property bool snap: false
    property bool stretch: false
    property real stretchTriggerOffset: 100
    property bool forceElevated: false
    property Item flexibleSpace: null
    // Whether the user scrolls the list: the Flickable's own unless an app sets it
    property alias scrolling: extents.scrolling

    readonly property FlexibleSpaceBarSettings settings: FlexibleSpaceBarSettings {
        // AB:1387-1400
        toolbarOpacity: {
            if (control.pinned)
                return 1;
            const share = (extents.maxExtent - extents.shrinkOffset - control.topPadding - Math.max(extents.minExtent - control.topPadding - control.toolbarHeight, 0)) / control.toolbarHeight;
            // a toolbar without a height: clampDouble() of no number is the upper limit (dart:ui
            // of flutter 3.47.9: math.dart:21-23)
            return isNaN(share) ? 1 : Math.max(0, Math.min(share, 1));
        }
        ofABar: true
        minExtent: extents.minExtent
        maxExtent: extents.maxExtent
        currentExtent: extents.currentExtent
        // AB:1394-1395
        isScrolledUnder: extents.overlapsContent || control.forceElevated || (control.pinned && extents.shrinkOffset > extents.maxExtent - extents.minExtent)
        // AB:1417
        hasLeading: control.leading !== null || control.automaticallyImplyLeading
    }

    // The part, for measuring and tests
    readonly property Item expandedTitleItem: expandedTitle.visible ? expandedTitle : null

    // The list was pulled over its start by stretchTriggerOffset (onStretchTrigger)
    signal stretchTriggered

    // AB:1625, 1702, 1779: kToolbarHeight, and the collapsedHeight of the other two
    toolbarHeight: control.variant === SliverAppBar.Small ? 56 : 64
    implicitHeight: extents.currentExtent + extents.stretchOffset
    // the toolbar stays at the top with its height
    bottomPadding: Math.max(0, extents.currentExtent + extents.stretchOffset - control.topPadding - Math.max(0, control.toolbarHeight))
    scrolledUnder: control.forceElevated

    sliver: AppBarSliver {
        isScrolledUnder: control.settings.isScrolledUnder
        contentOpacity: extents.contentOpacity(control.settings.toolbarOpacity)
        titleOpacity: titleFade.value
        springsFill: control.variant === SliverAppBar.Small
    }

    onFlexibleSpaceChanged: flexiblePlace.adopt()
    Component.onCompleted: flexiblePlace.adopt()

    data: [
        SliverPersistentHeader {
            id: extents

            header: control
            scrollTarget: control.scrollTarget
            // AB:1364-1371, 2128-2130
            minExtent: (control.variant === SliverAppBar.Small ? control.topPadding : 0) + Math.max(0, control.collapsedHeight)
            maxExtent: Math.max(control.topPadding + control.expandedHeight, extents.minExtent)
            pinned: control.pinned
            floating: control.floating
            snap: control.snap
            stretch: control.stretch
            stretchTriggerOffset: control.stretchTriggerOffset
            onStretchTriggered: control.stretchTriggered()
        },
        Binding {
            target: control
            property: "width"
            value: control.scrollTarget?.width ?? 0
            when: control.scrollTarget !== null
        },
        Binding {
            target: control
            property: "x"
            value: 0
            when: control.scrollTarget !== null
        },
        Binding {
            target: control
            property: "y"
            value: extents.position
            when: control.scrollTarget !== null
        },
        // AnimatedOpacity around the title in the toolbar (AB:1401-1409): Cubic(0.2, 0.0, 0.0,
        // 1.0) is Easings.standard
        QtObject {
            id: titleFade

            property real value: control.variant === SliverAppBar.Small || control.settings.isScrolledUnder ? 1 : 0

            Behavior on value {
                enabled: flexiblePlace.completed && control.variant !== SliverAppBar.Small

                NumberAnimation {
                    duration: 500
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: Easings.standard
                }
            }
        },
        // The flexible space: over the fill and under the toolbar (AB:1222-1246)
        Item {
            id: flexiblePlace

            property Item adopted: null
            // Set while an app takes the flexible space away, which then has its own size back, with
            // its binding. One that is destroyed gets nothing back: bindings within it would run once
            // more, without it
            property bool handsBack: false
            property bool completed: false

            function adopt(): void {
                const before = flexiblePlace.adopted;
                if (before !== null && before !== control.flexibleSpace) {
                    // one that lies in another bar by now has that one's size
                    flexiblePlace.handsBack = before.parent === flexiblePlace;
                    flexiblePlace.adopted = null;
                    if (flexiblePlace.handsBack) {
                        before.parent = null;
                        const old = before as FlexibleSpaceBar;
                        if (old !== null && old.settings === control.settings)
                            old.settings = null;
                    }
                    flexiblePlace.handsBack = false;
                }
                flexiblePlace.adopted = control.flexibleSpace;
                if (control.flexibleSpace !== null) {
                    control.flexibleSpace.parent = flexiblePlace;
                    const space = control.flexibleSpace as FlexibleSpaceBar;
                    // one that comes from another bar has that one's
                    if (space !== null && (space.settings?.ofABar ?? true))
                        space.settings = control.settings;
                }
            }

            z: -0.5
            width: control.width
            height: control.height

            LayoutMirroring.enabled: control.mirrored
            LayoutMirroring.childrenInherit: true
            Component.onCompleted: flexiblePlace.completed = true

            Binding {
                target: flexiblePlace.adopted
                property: "width"
                value: flexiblePlace.width
                when: flexiblePlace.adopted !== null
                restoreMode: flexiblePlace.handsBack ? Binding.RestoreBindingOrValue : Binding.RestoreNone
            }

            Binding {
                target: flexiblePlace.adopted
                property: "height"
                value: flexiblePlace.height
                when: flexiblePlace.adopted !== null
                restoreMode: flexiblePlace.handsBack ? Binding.RestoreBindingOrValue : Binding.RestoreNone
            }

            // _ScrollUnderFlexibleSpace (AB:2338-2354): below the collapsed bar, cut there
            Item {
                id: under

                y: extents.minExtent
                width: flexiblePlace.width
                height: Math.max(0, flexiblePlace.height - extents.minExtent)
                clip: true

                Label {
                    id: expandedTitle

                    readonly property bool large: control.variant === SliverAppBar.Large
                    // expandedTitlePadding (ABD:74, 95)
                    readonly property real lowerPadding: expandedTitle.large ? 28 : 20
                    // yAdjustment (AB:2469-2473)
                    readonly property real adjustment: Math.max(0, Math.min(expandedTitle.height + expandedTitle.lowerPadding - (extents.maxExtent - extents.minExtent), expandedTitle.lowerPadding))

                    // AlignmentDirectional.bottomStart (AB:2377, 2474-2477)
                    x: control.mirrored ? under.width - 16 - expandedTitle.width : 16
                    y: under.height - expandedTitle.height - expandedTitle.lowerPadding + expandedTitle.adjustment
                    width: Math.min(expandedTitle.implicitWidth, Math.max(0, under.width - 32))
                    visible: control.variant !== SliverAppBar.Small && control.flexibleSpace === null && control.title !== "" && under.height > 0
                    text: control.title
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignLeft
                    // expandedTextStyle in the foreground color (ABD:71, 92, AB:2310-2312), its
                    // text scale at most 1.34 (AB:2335-2336)
                    color: control.foregroundColor
                    font: (expandedTitle.large ? control.Theme.textTheme.headlineMedium : control.Theme.textTheme.headlineSmall).clampTextScale(1.34).font
                    lineHeight: (expandedTitle.large ? control.Theme.textTheme.headlineMedium : control.Theme.textTheme.headlineSmall).clampTextScale(1.34).pixelLineHeight
                }
            }
        }
    ]
}
