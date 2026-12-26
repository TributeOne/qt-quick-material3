// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Android views, material-components-android 1.14.0
// (https://github.com/material-components/material-components-android): its swipeable list
// item, ListItemLayout with a SwipeableListItem and its RevealableListItems
// (lib/java/com/google/android/material/listitem/), and the slide of AndroidX customview
// 1.2.0 (ViewDragHelper) that it settles with, with the rounding of the Android framework's
// OverScroller that the slide moves by.
// The copyright lines of the files it is derived from:
// Copyright 2025 The Android Open Source Project (mdc-android: listitem/ListItemLayout.java,
//     ListItemCardView.java, SwipeableListItem.java,
//     res/color/m3_list_item_background_color_selector.xml)
// Copyright (C) 2026 The Android Open Source Project (mdc-android: listitem/res/values/tokens.xml)
// Copyright 2018 The Android Open Source Project (androidx customview: ViewDragHelper.java)
// Copyright (C) 2010 The Android Open Source Project (android frameworks/base: OverScroller.java)
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: LIL is mdc-android: lib/java/com/google/android/material/listitem/
// ListItemLayout.java, CV the ListItemCardView.java beside it.

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A row of a list whose content can be swiped sideways to reveal buttons: the original's
// ListItemLayout with its swipeable content and up to two reveal layouts, one per side
// (docs/components/List.md:198-206 of the original).
//
//     SwipeableListItem {
//         id: row
//
//         width: ListView.view.width
//         swipeableItem: ListTile {
//             title: qsTr("Track")
//             onClicked: play()
//         }
//         startRevealLayout: ListItemRevealLayout {
//             primaryActionSwipeMode: ListItemRevealLayout.Indirect
//
//             IconButton { ... }
//         }
//         onSwipeStateChanged: {
//             if (row.swipeState === SwipeableListItem.SwipePrimaryAction)
//                 playNext()
//         }
//     }
//
// The type is the template Control: the row is no button of its own. A tap is the content's
// (a ListTile, say) or a button's; the row only moves the content and lays out the buttons.
//
// - swipeableItem: the content that is swiped, any item. The row makes it as large as itself
//   and moves it sideways. Its implicit size is the row's.
// - startRevealLayout, endRevealLayout: the buttons of each side, revealed when the content is
//   swiped away from that side: the start side's by a swipe toward the end, to the right
//   without LayoutMirroring (LIL:454-455, 671-673, 709-718). Either may be null.
// - swipeEnabled: whether the content can be swiped (CV:100, default true, LIL:356-359).
//
// The state, read-only, with the original's names and numbers (SwipeableListItem.java:33-53
// of the original): swipeState is SwipeableListItem.Closed at first, Dragging while a pointer
// moves the content, Settling while it slides by itself, Open when one side is revealed to its
// intrinsic width, SwipePrimaryAction when the content is swiped all the way and the primary
// action of that side is done. swipeStateChanged() comes with every change, so an app does the
// primary action there; it then closes the row with setSwipeState() or removes it, and does
// not leave it fully swiped (List.md:318-333 of the original). activeRevealLayout is the layout
// that is revealed, null while none is; swipeOffset the content's place, positive to the
// right (the original's onSwipe(), LIL:755).
//
// setSwipeState(state, layout, animate) goes to a state of the layout's side, with the slide
// of a release or at once (LIL:929-939). The layout is null for Closed.
// It is also how a side is revealed from the keyboard or for an assistive tool: an action of
// the app calls it. The row has no keys of its own, as the original has none.
//
// A handler of swipeStateChanged() may call setSwipeState(), to close the row after its action
// say: the call waits until every handler has been told of the change and runs right after it
// (of several such calls in one round, the last one).
// A row that goes from Open on one side to Open on the other tells no change of the state, only
// of activeRevealLayout.
//
// A side that is not revealed is invisible: its buttons are not drawn, take no press, are not in
// the Tab chain, and their elements are invisible for assistive technology
// (ListItemRevealLayout.qml). A side that closes while one of its buttons has the focus gives
// the focus to the content; opening a side moves no focus. At SwipePrimaryAction the content,
// faded out, is disabled. A side that is gone while it is open (its layout removed, its last
// button hidden, the other side's after a change of LayoutMirroring) closes the row at once.
//
// What it does:
// - A press becomes a swipe after 18 pixels sideways, a mouse's after 8 and only more sideways
//   than up or down (SwipeArea). It keeps the
//   touch from then on (keepTouchGrab), so that a Flickable or a scroller around it leaves it
//   alone; a finger that goes more up or down first is the list's.
// - While dragged, the content follows the pointer and stops 16 past the open position, with
//   Disabled, or past the full width otherwise (LIL:367-409, SwipeMotion).
// - At the release the velocity and the place decide the state (LIL:447-544,
//   SwipeMotion.releaseState()). The slide to Open takes 350 ms along a curve that goes beyond
//   it (LIL:90, 130-132); the slide to Closed and to SwipePrimaryAction is ViewDragHelper's,
//   (way / drag range + 1) * 256 ms, at most 600, decelerating along a quintic curve
//   (SwipeMotion.settleDuration()). Both slides move the content by whole device pixels. The
//   slides to Closed and to SwipePrimaryAction end, and the state is stable, in the frame the
//   content arrives on its last pixel; the slide to Open keeps its full 350 ms. With
//   openOvershoot false the slide to Open takes the same 350 ms along Easings.legacyDecelerate,
//   never passes the open place, and ends in the frame the content arrives as the others do.
// - The buttons take their share of the revealed width, and the primary one the full width
//   beyond the open position (SwipeMotion.childPlaces()); the content fades out toward the
//   full swipe (LIL:757-782).
// - The content's container is the color scheme's surface while it is not closed, transparent
//   when closed (mdc-android: lib/java/com/google/android/material/listitem/res/values/
//   tokens.xml:24, res/color/m3_list_item_background_color_selector.xml:20-21), and square.
//   The original card's shapes by its place in a group (single, first, middle, last; 16 when
//   pressed, focused or checked) are not ported yet. They are those of the plain Material 3
//   theme, not of Material 3 Expressive: mdc-android: lib/java/com/google/android/material/
//   theme/res/values/themes_base.xml:461-468 (Base.V14.Theme.Material3.Light) and :791-798
//   (Base.V14.Theme.Material3.Dark) set listItemShapeAppearance*, to
//   ShapeAppearance.Material3.ListItem.* (listitem/res/values/styles.xml:118-147) and the
//   token shapes of listitem/res/values/tokens.xml:106-109; the card takes them by
//   listitem/res/xml/m3_list_item_shape_state_list.xml (listitem/res/values/styles.xml:28).
//   Large is 16 (shape/res/values/tokens.xml:100).
//
// For measuring and tests, read-only: containerItem is the content's container where it is at
// the moment. It is not the control's background, which lies below the reveal layouts: the
// container lies above them, as the original's card does. The row has no background of its own.
//
// Known deviations from the original (docs/components.md, "Swipeable list item"): the slops are the
// style's; the release velocity is Qt's estimate; the content and the layouts have no margins;
// the buttons are not custom actions of the content for assistive technology.
T.Control {
    id: control

    // SwipeableListItem.java:33-53
    enum SwipeState {
        Dragging = 1,
        Settling = 2,
        Closed = 3,
        Open = 4,
        SwipePrimaryAction = 5
    }

    property Item swipeableItem: null
    property ListItemRevealLayout startRevealLayout: null
    property ListItemRevealLayout endRevealLayout: null
    property bool swipeEnabled: true // CV:100
    // How long a finger's press waits before the content has it, in milliseconds: the
    // original's tap timeout of 100 ms by default (SwipeArea)
    property alias tapTimeout: area.tapTimeout
    // The slide to Open goes beyond the open place and back, along the original's curve
    // (LIL:130-132). False: it takes the same 350 ms along Material 3's legacy decelerate curve,
    // Android's LinearOutSlowIn, never passes the open place, and ends in the frame the content
    // arrives there, as the slides to Closed and to SwipePrimaryAction do
    property bool openOvershoot: true

    // An alias and not a binding: a handler of swipeStateChanged() may call setSwipeState(),
    // which changes the state again, and a binding would take that for a loop
    readonly property alias swipeState: motion.state
    readonly property ListItemRevealLayout activeRevealLayout: motion.offset > 0 ? sides.left : motion.offset < 0 ? sides.right : null
    readonly property real swipeOffset: motion.offset
    readonly property Item containerItem: container

    // LIL:929-939
    function setSwipeState(state: int, layout: ListItemRevealLayout, animate: bool) {
        if (state === SwipeableListItem.Closed) {
            motion.ask(state, motion.side, animate);
            return;
        }
        if (state !== SwipeableListItem.Open && state !== SwipeableListItem.SwipePrimaryAction)
            return;
        const side = layout && layout === sides.left ? 1 : layout && layout === sides.right ? -1 : 0;
        if (side !== 0)
            motion.ask(state, side, animate);
    }

    // The two sides as they lie: left and right
    QtObject {
        id: sides

        readonly property ListItemRevealLayout left: control.mirrored ? control.endRevealLayout : control.startRevealLayout
        readonly property ListItemRevealLayout right: control.mirrored ? control.startRevealLayout : control.endRevealLayout
        // The open offsets: the intrinsic widths (LIL:628-653)
        readonly property real leftOpen: sides.left ? sides.left.intrinsicWidth : 0
        readonly property real rightOpen: sides.right ? sides.right.intrinsicWidth : 0
        // The primary offset: the content's width (LIL:628-653)
        readonly property real full: control.width
        // How far the content goes (LIL:367-409)
        readonly property real leftMax: sides.left ? sides.reach(sides.left, sides.leftOpen) + SwipeMotion.maxSwipeOvershoot : 0
        readonly property real rightMax: sides.right ? sides.reach(sides.right, sides.rightOpen) + SwipeMotion.maxSwipeOvershoot : 0
        // The horizontal drag range of the default slide (LIL:412-428)
        readonly property real dragRange: (sides.left ? sides.leftOpen + SwipeMotion.maxSwipeOvershoot : 0) + (sides.right ? sides.rightOpen + SwipeMotion.maxSwipeOvershoot : 0)

        function reach(layout: ListItemRevealLayout, open: real): real {
            return layout.primaryActionSwipeMode === ListItemRevealLayout.Disabled ? open : sides.full;
        }
        function layoutOf(side: int): ListItemRevealLayout {
            return side > 0 ? sides.left : side < 0 ? sides.right : null;
        }
        function openOf(side: int): real {
            return side > 0 ? sides.leftOpen : side < 0 ? sides.rightOpen : 0;
        }
        // The offset of a stable state on the side, with its sign
        function offsetOf(state: int, side: int): real {
            if (state === SwipeableListItem.Open)
                return side * sides.openOf(side);
            if (state === SwipeableListItem.SwipePrimaryAction)
                return side * sides.full;
            return 0;
        }

        onLeftChanged: motion.follow()
        onRightChanged: motion.follow()
        onLeftOpenChanged: motion.follow()
        onRightOpenChanged: motion.follow()
        onFullChanged: motion.follow()
    }

    QtObject {
        id: motion

        // The content's place, positive to the right
        property real offset: 0
        // Where a slide is on its curve, exactly. The content follows it by whole device
        // pixels: ViewDragHelper's settle, which both of the original's slides are
        // (smoothSlideViewTo, LIL:792-800), moves the view by the int difference to the
        // scroller's position (androidx customview 1.2.0: androidx/customview/widget/
        // ViewDragHelper.java:848-857), which the scroller rounds (android frameworks/base
        // 1cdfff555f4a: core/java/android/widget/OverScroller.java:172-174, 293-305, 647-649,
        // mCurrentPosition = mStart + Math.round(q * distance)). So the side is 0 wide, and
        // invisible, in the frame the content arrives, and not for the quintic tail that stays
        // below a pixel. A drag moves the content as the pointer does, unrounded: the slide
        // that follows it rounds from its first frame on.
        property real slid: 0
        readonly property real pixelRatio: control.Screen.devicePixelRatio > 0 ? control.Screen.devicePixelRatio : 1

        onSlidChanged: {
            motion.offset = motion.onPixel(motion.slid);
            // "Close enough": ViewDragHelper ends its settle in the frame the scroller's rounded
            // position is the final one, though the curve has time left (androidx customview
            // 1.2.0: androidx/customview/widget/ViewDragHelper.java:867-872, the condition
            // x == mScroller.getFinalX(), then abortAnimation() and the idle state), and the
            // state is stable in that run (LIL:139-146). Ported for the slides to Closed and to
            // SwipePrimaryAction, whose quintic curve only approaches its end. Not for the slide
            // to Open with the overshoot: its curve goes beyond the open position and passes
            // through it before it rests there, so it would end on its way out in some frames
            // and not in others; it keeps its nominal 350 ms. The slide to Open without the
            // overshoot only approaches its end, and ends as the others do
            if (slide.running && motion.endsOnArrival && motion.offset === motion.onPixel(slide.to)) {
                slide.stop();
                motion.arrive();
            }
        }

        function onPixel(value: real): real {
            return Math.round(value * motion.pixelRatio) / motion.pixelRatio;
        }

        // The slide is where it goes: exactly, also when that is between pixels
        function arrive() {
            motion.offset = slide.to;
            motion.setState(motion.target);
            motion.follow();
        }
        property int state: SwipeableListItem.Closed
        // LIL:126-127
        property int lastStable: SwipeableListItem.Closed
        // The side of the last open or primary state: 1 left, -1 right
        property int side: 0
        // Where the slide goes
        property int target: SwipeableListItem.Closed
        // Whether the slide ends in the frame the content arrives on its last pixel: all but
        // the slide to Open along the original's curve
        property bool endsOnArrival: true
        // The layout the open or primary state is of, to see that it is still the one there
        property ListItemRevealLayout sideLayout: null
        // Counts the calls of settleTo()
        property int runs: 0

        readonly property real opacity: SwipeMotion.contentOpacity(Math.abs(motion.offset), sides.openOf(motion.offset > 0 ? 1 : -1), sides.full)

        // While swipeStateChanged() is being told, a setSwipeState() of a handler waits, and it
        // runs right after, when every handler has seen the state it was told of
        property bool telling: false
        property int askedState: 0
        property int askedSide: 0
        property bool askedAnimate: false

        function setState(state: int) {
            if (state === SwipeableListItem.Closed || state === SwipeableListItem.Open || state === SwipeableListItem.SwipePrimaryAction)
                motion.lastStable = state;
            if (state === motion.state)
                return;
            const telling = motion.telling;
            motion.telling = true;
            motion.state = state;
            motion.telling = telling;
            if (telling || motion.askedState === 0)
                return;
            const asked = motion.askedState;
            motion.askedState = 0;
            motion.settleTo(asked, motion.askedSide, motion.askedAnimate);
        }

        // setSwipeState(): now, or after the change that is being told
        function ask(state: int, side: int, animate: bool) {
            if (!motion.telling) {
                motion.settleTo(state, side, animate);
                return;
            }
            motion.askedState = state;
            motion.askedSide = side;
            motion.askedAnimate = animate;
        }

        function settleTo(state: int, side: int, animate: bool) {
            // A setSwipeState() held while Settling is told runs inside this call; what it
            // asked for is where the row goes then
            const run = ++motion.runs;
            const to = sides.offsetOf(state, side);
            slide.stop();
            if (state !== SwipeableListItem.Closed) {
                motion.side = side;
                motion.sideLayout = sides.layoutOf(side);
            }
            if (!animate || to === motion.offset) {
                motion.offset = to;
                motion.setState(state);
                return;
            }
            motion.target = state;
            motion.endsOnArrival = state !== SwipeableListItem.Open || !control.openOvershoot;
            if (state === SwipeableListItem.Open) {
                // LIL:90, 130-132; without the overshoot M3's legacy decelerate curve, whose
                // start speed is the closest to the original's
                slide.duration = SwipeMotion.settlingDuration;
                slide.easing.type = Easing.BezierSpline;
                slide.easing.bezierCurve = control.openOvershoot ? SwipeMotion.settlingCurve : Easings.legacyDecelerate;
            } else {
                // smoothSlideViewTo (LIL:800)
                slide.duration = SwipeMotion.settleDuration(to - motion.offset, sides.dragRange);
                slide.easing.type = Easing.OutQuint;
            }
            slide.from = motion.offset;
            slide.to = to;
            motion.setState(SwipeableListItem.Settling);
            if (run === motion.runs)
                slide.start();
        }

        // LIL:447-544
        function release(velocity: real) {
            if (motion.offset === 0) {
                motion.setState(SwipeableListItem.Closed); // LIL:451-453
                return;
            }
            const side = motion.offset > 0 ? 1 : -1;
            const layout = sides.layoutOf(side);
            const state = SwipeMotion.releaseState(Math.abs(motion.offset), side * velocity, sides.openOf(side), sides.full, layout ? layout.primaryActionSwipeMode : ListItemRevealLayout.Disabled, motion.lastStable);
            motion.settleTo(state, side, true);
        }

        // A stable state keeps its place when the sizes change
        // A stable state keeps its place when the sizes change, and after a slide it rests at the
        // side's width as it is then, which may have changed when the side became visible
        // (ListItemRevealLayout.qml) or the row was resized. A side that is gone (its layout
        // removed, without a visible button, or the other one after a change of LayoutMirroring)
        // closes the row at once: nothing would show what it is open to.
        function follow() {
            if (slide.running)
                return;
            if (motion.state !== SwipeableListItem.Open && motion.state !== SwipeableListItem.SwipePrimaryAction)
                return;
            const layout = sides.layoutOf(motion.side);
            if (!layout || layout !== motion.sideLayout) {
                motion.close();
                return;
            }
            if (layout.intrinsicWidth <= 0) {
                // Its last button was hidden. Closing hides the layout, which changes the visible
                // of its buttons again, in the middle of telling the change: the row closes
                // right after it instead
                Qt.callLater(motion.closeEmptied);
                return;
            }
            motion.offset = sides.offsetOf(motion.state, motion.side);
        }

        function close() {
            motion.offset = 0;
            motion.setState(SwipeableListItem.Closed);
        }

        function closeEmptied() {
            const layout = sides.layoutOf(motion.side);
            if ((motion.state === SwipeableListItem.Open || motion.state === SwipeableListItem.SwipePrimaryAction) && !slide.running && layout && layout.intrinsicWidth <= 0)
                motion.close();
        }
    }

    NumberAnimation {
        id: slide

        target: motion
        property: "slid"
        onFinished: motion.arrive()
    }

    implicitWidth: control.swipeableItem ? control.swipeableItem.implicitWidth : 0
    implicitHeight: control.swipeableItem ? control.swipeableItem.implicitHeight : 0
    padding: 0
    // The content moved out of the row is neither drawn nor pressed there: Android's ViewGroup
    // clips its children to its bounds by default (the platform's default, no line of the
    // values this part is ported from)
    clip: true

    contentItem: SwipeArea {
        id: area

        interactive: control.swipeEnabled && control.enabled && control.swipeableItem !== null

        // The content's container (CV), the card that is swiped: it moves and fades with the
        // content, above the reveal layouts and below the content. The original gives each
        // reveal layout an elevation below the card's ("Make sure reveal view has lower
        // elevation", LIL:256-258), so that the part of a layout wider than the gap the card
        // leaves, its children at their minimum width of 6 (mdc-android: lib/java/com/google/
        // android/material/listitem/ListItemRevealLayout.java:338, 354-356), lies under the
        // opaque card. The control's background would lie below the layouts, which are in
        // this area.
        Rectangle {
            id: container

            x: motion.offset
            y: 0
            z: 0.5
            width: control.width
            height: control.height
            color: motion.state === SwipeableListItem.Closed ? "transparent" : control.Theme.colorScheme.surface
            opacity: motion.opacity
        }

        onDragStarted: {
            slide.stop();
            motion.setState(SwipeableListItem.Dragging);
        }
        // LIL:367-390: a hard clamp
        onDragMoved: delta => {
            motion.offset = Math.max(-sides.rightMax, Math.min(sides.leftMax, motion.offset + delta));
        }
        onDragEnded: velocity => motion.release(velocity)
    }

    // The content, above the layouts and the container
    Binding {
        target: control.swipeableItem
        property: "parent"
        value: area
        when: control.swipeableItem !== null
    }
    Binding {
        target: control.swipeableItem
        property: "z"
        value: 1
        when: control.swipeableItem !== null
    }
    Binding {
        target: control.swipeableItem
        property: "x"
        value: motion.offset
        when: control.swipeableItem !== null
    }
    Binding {
        target: control.swipeableItem
        property: "y"
        value: 0
        when: control.swipeableItem !== null
    }
    Binding {
        target: control.swipeableItem
        property: "width"
        value: control.width
        when: control.swipeableItem !== null
    }
    Binding {
        target: control.swipeableItem
        property: "height"
        value: control.height
        when: control.swipeableItem !== null
    }
    Binding {
        target: control.swipeableItem
        property: "opacity"
        value: motion.opacity
        when: control.swipeableItem !== null
    }
    // At the primary action the content has faded out: it takes no press, no focus and no Tab,
    // and its opacity 0 takes it out of what assistive technology finds
    Binding {
        target: control.swipeableItem
        property: "enabled"
        value: false
        when: control.swipeableItem !== null && motion.state === SwipeableListItem.SwipePrimaryAction
    }

    RevealPlacement {
        layout: control.startRevealLayout
        area: area
        content: control.swipeableItem
        atLeft: control.startRevealLayout !== null && control.startRevealLayout === sides.left
        offset: motion.offset
        rowWidth: control.width
        rowHeight: control.height
        primaryFirst: true
        mirrored: control.mirrored
    }
    RevealPlacement {
        layout: control.endRevealLayout
        area: area
        content: control.swipeableItem
        atLeft: control.endRevealLayout !== null && control.endRevealLayout === sides.left
        offset: motion.offset
        rowWidth: control.width
        rowHeight: control.height
        primaryFirst: false
        mirrored: control.mirrored
    }

    // Where a layout lies: at its side, as wide as the content has moved away from it
    // (LIL:720-753)
    component RevealPlacement: QtObject {
        id: placement

        required property ListItemRevealLayout layout
        required property Item area
        required property Item content
        required property bool atLeft
        required property real offset
        required property real rowWidth
        required property real rowHeight
        required property bool primaryFirst
        required property bool mirrored
        readonly property real revealed: Math.max(0, placement.atLeft ? placement.offset : -placement.offset)

        // A side that closes while one of its buttons has the focus gives the focus to the
        // content: an invisible item keeps it otherwise, and its key presses with it. Opening a
        // side moves no focus.
        function handFocus() {
            const layout = placement.layout;
            if (!layout || !placement.content)
                return;
            let item = layout.Window.activeFocusItem;
            while (item && item !== layout)
                item = item.parent;
            if (item)
                placement.content.forceActiveFocus(Qt.OtherFocusReason);
        }

        onRevealedChanged: {
            if (placement.revealed === 0)
                placement.handFocus();
        }

        property list<Binding> bindings: [
            Binding {
                target: placement.layout
                property: "parent"
                value: placement.area
                when: placement.layout !== null
            },
            Binding {
                target: placement.layout
                property: "x"
                value: placement.atLeft ? 0 : placement.rowWidth - placement.revealed
                when: placement.layout !== null
            },
            Binding {
                target: placement.layout
                property: "y"
                value: 0
                when: placement.layout !== null
            },
            Binding {
                target: placement.layout
                property: "width"
                value: placement.revealed
                when: placement.layout !== null
            },
            Binding {
                target: placement.layout
                property: "height"
                value: placement.rowHeight
                when: placement.layout !== null
            },
            // A closed side is not drawn and takes no press, and it and its buttons are out of
            // the accessibility tree and the Tab chain (ListItemRevealLayout.qml)
            Binding {
                target: placement.layout
                property: "visible"
                value: placement.revealed > 0
                when: placement.layout !== null
            },
            Binding {
                target: placement.layout
                property: "fullWidth"
                value: placement.rowWidth
                when: placement.layout !== null
            },
            Binding {
                target: placement.layout
                property: "primaryFirst"
                value: placement.primaryFirst
                when: placement.layout !== null
            },
            Binding {
                target: placement.layout
                property: "mirrored"
                value: placement.mirrored
                when: placement.layout !== null
            }
        ]
    }
}
