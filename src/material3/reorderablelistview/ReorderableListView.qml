// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its ReorderableListView (reorderable_list.dart); and from
// the Flutter framework 3.47.9 (https://github.com/flutter/flutter), whose SliverReorderableList
// (widgets/reorderable_list.dart) that is made of.
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration
// and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// A list whose rows the person puts into another order by dragging them: the source's
// ReorderableListView (reorderable_list.dart:83), an extra type of this style
// (docs/decisions/0015).
//
//     ReorderableListView {
//         id: list
//
//         model: ListModel {
//             id: songs
//             // ...
//         }
//         delegate: ListTile {
//             required property string name
//
//             width: ListView.view.width
//             title: name
//         }
//         onReorderItem: (oldIndex, newIndex) => songs.move(oldIndex, newIndex, 1)
//     }
//
// Short references in this file: R reorderable_list.dart, RL flutter:
// widgets/reorderable_list.dart, SH flutter: widgets/scrollable_helpers.dart.
//
// How it stands to Qt's ListView: it is one. Model, delegate, header, footer, orientation,
// layoutDirection, spacing, margins, cacheBuffer, currentIndex, reuseItems and what else a ListView
// has are the ListView's own, so whatever is a model there is one here, and the rows are made and
// go as there. Nothing is put around a delegate: the row is dragged as it is, with the state it
// has. The reorder is asked for and never done here. When a row is dropped, reorderItem(oldIndex,
// newIndex) says what the app is to do in its own model, a move of one row; an app that does
// nothing has the row back in its old place. Both are there with the next picture. An app that
// moves its row in the handler has it, and all rows in sight, where the drop left them.
//
// Scrolling stays the Flickable's, and flick() is never called, so an app that scrolls its lists
// with other physics does so here too. contentY, or contentX, is written in these cases only:
//
// - while a dragged row is held beyond an edge, step by step;
// - once right after the handler of reorderItem and within the bounds of the list, so that all rows
//   in sight stay where the drop left them, as in the source. A ListView whose model moves a row
//   over the edge of the view keeps the first row in sight in its place, and all others jump by the
//   moved row: the list is scrolled by just that. And it goes to its beginning where all its rows
//   are made anew, for a JavaScript array that is replaced, a model that is reset or one that tells
//   layoutChanged() without a hint: the list is scrolled back to where it was. It is not scrolled
//   where the app did not move the row, where it moves rows later than in the handler, where the
//   model takes the row out and puts it in again, where the list is being scrolled, and where it
//   has a transition of its own for move, which for a row that was moved over the edge would begin
//   elsewhere. Nor with one for moveDisplaced or displaced, where the ListView lets go of the
//   dropped row: that is one that goes behind the last row it keeps, or before the first one in
//   sight where it does not have its rows from the beginning.
//
// An app that scrolls the list in its handler of reorderItem keeps that place. There is one it has
// to scroll to later (Qt.callLater()): the beginning, in a handler that also replaces the array,
// resets the model or has it tell layoutChanged() without a hint, since the list is there by itself
// then.
//
// A mouse does not scroll the list by dragging it, as in the source; an app that wants that sets
// acceptedButtons. A scroller that holds a press back and gives it again later counts into the long
// press, and one that lies over the list has to leave a handle its press
// (QQuickItem::keepTouchGrab() of who has it).
//
// Where a mouse is used, on macOS, Windows and Linux, every row has a handle, the icon of two
// lines, at its end or, in a horizontal list, at the bottom: it lies over the row, 8 pixels from
// the edge, so the row keeps room for it (R:437-472). A mouse drags at once there, a finger after
// 18 pixels. Elsewhere there is no handle, and a long press of 500 ms on the row begins the drag
// (R:474-477), of a mouse too, since the source's listener asks for no kind of pointer
// (RL:1491-1493). Theme.platform decides. buildDefaultDragHandles: false takes both away, for rows
// that have a ReorderableDragStartListener or a ReorderableDelayedDragStartListener of their own.
//
// proxyDecorator is a component for what lies behind the dragged row, in place of the default: an
// Item, which gets the size of the row and the row as its last child, so what is done to the item,
// its scale or its opacity, is done to the row. Where it has these properties, they are set: index,
// the row's, and animation, which goes from 0 to 1 in 250 ms when the row is picked up and back
// when it is let go (R:484-494, RL:1558-1581):
//
//     proxyDecorator: Rectangle {
//         property real animation: 0
//
//         color: Theme.colorScheme.secondaryContainer
//         scale: 1 + 0.05 * animation
//     }
//
// dragBoundary is an item the dragged row does not leave, the source's dragBoundaryProvider; null,
// the default, is none, where the source looks for a DragBoundary around the list (RL:1523).
// autoScrollerVelocityScalar, 50, is how many steps in a second the list scrolls at an edge, each
// of at most 20 pixels (RL:611); a step ends with a frame, so the list is somewhat slower than
// that, and the slower the longer the frames are, as in the source. 0 is no scrolling at the edges.
// mouseCursor is the shape over a handle, an open hand and a closed one while a row is held
// (R:426-430).
//
// reorderStart(index) and reorderEnd(index) come when a row is picked up and when it is let go, the
// second with the index before which it lands, counted with the row still in its place: 3 for a row
// that goes from 0 to 2. reorderItem comes when the row is at its new place, after 250 ms or, where
// it was held for less, after as long as that, with the index the row then has, and not when it
// stays. reordering is true from the start until the handler of that is over, so an app that holds
// changes of its model back until it is false makes them after the move.
//
// A drag that is cancelled while the row is held tells neither reorderEnd nor reorderItem; one that
// is cancelled on the way to the new place, after reorderEnd, does not tell reorderItem. It is
// cancelled by cancelReorder(), a pointer the system takes away, a list that is hidden or disabled
// or whose window is hidden, another press that could begin a drag (anywhere on a row where a long
// press does, else on a handle), or a model that is replaced, whose rows change in number or whose
// dragged row gets another index meanwhile. Other rows that change places among themselves do not
// end it, as in the source (RL:796-800). The row is back in its place then. An app that wants to
// know listens to reordering. A window or an application that is no longer the active one ends no
// drag, as in the source: that ends with the pointer or when the system cancels it (flutter:
// gestures/multidrag.dart:258-274).
//
// For assistive technology the source has actions on every row, "Move up", "Move to the end" and so
// on (RL:1157-1203). Qt Quick has no way for an app to add an action with a name of its own
// (Accessible has a fixed set of signals), so they are functions here: moveToStart(index),
// moveBefore(index), moveAfter(index) and moveToEnd(index). They ask for a move with reorderItem,
// as a drop does, and do nothing where there is no such move. An app offers them where it can, in a
// menu of the row or on keys. The source has no keys for them.
//
// Motion: the rows make room in 250 ms along easeInOut, the dropped row goes to its place along
// easeOut, in 250 ms or in as long as it was held, if that was less. In a list that nobody sees all
// of it is there at once. In Material 3 Expressive the surface of the dragged row becomes the
// container that Compose's list item has while it is dragged (reordermotion.h).
//
// Parts, for measuring and tests: proxyItem, the item behind the dragged row, null otherwise;
// handleAt(index), the handle of a row that exists, or null; reorderArea, what does the work, not
// for apps.
//
// Known deviations from the source:
// - The dragged row keeps its state, and is the delegate itself; the source builds it a second time
//   in the overlay unless its key is a global one. Only the focus leaves it: an item in the row
//   that has it loses it when the row is picked up, so a text field ends its editing and a keyboard
//   on the screen goes, and gets it back when the row is in its place.
// - While its old place is out of the view, the dragged row is drawn from a texture, since a
//   ListView draws no row there. The texture lies on whole pixels of the screen, up to half a pixel
//   from where the row would be. What reaches more than 32 pixels beyond the row is cut off then.
//   As in every layer of Qt Quick, a row with an opacity of its own is faded as a whole and not
//   item by item, a decorator that scales the row makes it softer, and the edges of text that Qt
//   draws with the parts of a pixel, its default but for OpenGL ES, have slightly other colors, by
//   up to 27 of 255.
// - A model that is replaced during a drag ends it, also by one with as many rows, since the rows
//   are made anew; the source looks at the number only (RL:798).
// - The dragged row stays bound to what the app gives it: where its size changes meanwhile, it has
//   the new one, where the source keeps that from the start (RL:1518, 1526).
// - A finger drags a handle after 18 pixels, whatever the list does. In the source it does so at
//   the press where nothing else waits for the finger (flutter: gestures/arena.dart:251-256), as in
//   a horizontal list that has room for all its rows (widgets/scroll_view.dart:140-146). Whether
//   something else waits, a page around the list, an item in the row, Qt Quick does not tell.
// - In a ReorderableDragStartListener with an item in it that takes presses, a finger drags after
//   QStyleHints::startDragDistance() pixels instead of 18 (reorderabledragstartlistener.h).
// - A list that an app scrolls by more than a page at once during a drag ends the drag: a ListView
//   makes all its rows anew then, the dragged one too.
// - All rows between the old place and the view stay alive during a drag, since the ListView drops
//   none beyond one that it has to keep.
// - The handle of a row that was dropped or put back is there at once. The source's row is an empty
//   box while it is dragged and gets its child, the handle with it, with the next frame
//   (RL:978-987, 1293-1296), so a press before that frame drags nothing there.
// - A row whose own place is out of the view is not drawn, also where the gap shifts it into the
//   view: where the row is held at the far edge, a strip of up to its height is empty there.
// - The list scrolls at its edges also with interactive: false. The source asks its physics
//   (SH:216-221), but a list whose app has replaced the scrolling says just that
//   (docs/decisions/0020).
// - The highlight of a ListView stays at the place of the current row while the rows make room.
// - Where the row goes when it is let go is measured by a row that exists on either side of the gap
//   (reordermath.h). Where the list was scrolled away from the gap meanwhile and has neither any
//   more, the row leaves the view on the side of the gap; the source fails there (RL:1131-1133).
// - A row that comes into sight while another is dragged lies beside the gap from the beginning. In
//   the source it lies under it until the gap moves the next time (RL:875-884).
// - The list stops scrolling when the row is let go. In the source it goes on until the row has
//   dropped.
// - A row that is longer than the list does not scroll it (the source asserts that there is none).
// - Every item of the source has to have a key (R:408-413). A row here is its index.
// - The model moves rows as the ListView does: transitions of the app for move and moveDisplaced
//   run after the drop. A JavaScript array that is replaced makes all rows anew, which loses the
//   state in them; a model that can move a row keeps it.
//
// Not ported: onReorder, which is deprecated (R:98-103); itemExtent, itemExtentBuilder and
// prototypeItem, a delegate has its size; shrinkWrap and anchor; primary, scrollController and
// physics, which are the Flickable's here; dragStartBehavior; keyboardDismissBehavior;
// restorationId; padding, whose place the margins of the Flickable have along the list, and the
// delegate across it. ListView's sections do not take part in a drag: their headings stay where
// they are.
ListView {
    id: root

    property bool buildDefaultDragHandles: true // R:111
    property real autoScrollerVelocityScalar: 50
    property Component proxyDecorator: null
    property Item dragBoundary: null
    // A Qt::CursorShape
    property int mouseCursor: area.held ? Qt.ClosedHandCursor : Qt.OpenHandCursor

    // Not bindings: an app may end the drag in the handler of each, which a binding that is still
    // at work then would not see
    readonly property alias reordering: area.reordering

    readonly property alias proxyItem: area.proxyItem
    readonly property ReorderArea reorderArea: area

    signal reorderStart(int index)
    signal reorderEnd(int index)
    signal reorderItem(int oldIndex, int newIndex)

    function cancelReorder() {
        area.cancel();
    }

    function moveToStart(index: int) {
        area.requestMove(index, 0);
    }

    function moveBefore(index: int) {
        area.requestMove(index, index - 1);
    }

    // to the space before index + 2, which is after the one at index + 1 (RL:1165-1167)
    function moveAfter(index: int) {
        area.requestMove(index, index + 2);
    }

    function moveToEnd(index: int) {
        area.requestMove(index, root.count);
    }

    function handleAt(index: int): Item {
        return area.handleAt(index);
    }

    // clipBehavior (R:131)
    clip: true
    // A mouse does not drag the list (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
    acceptedButtons: Qt.NoButton

    ReorderArea {
        id: area

        // the platforms on which a mouse is used (R:419-421)
        readonly property bool pointed: root.Theme.platform === Theme.MacOS || root.Theme.platform === Theme.Windows || root.Theme.platform === Theme.Linux

        // over the view and not a part of the content
        parent: root
        width: root.width
        height: root.height
        horizontal: root.orientation === ListView.Horizontal
        reversed: area.horizontal ? root.effectiveLayoutDirection === Qt.RightToLeft : root.verticalLayoutDirection === ListView.BottomToTop
        // LayoutMirroring turns the direction of every ListView around, also of a vertical one
        mirrored: root.effectiveLayoutDirection !== root.layoutDirection
        longPress: root.buildDefaultDragHandles && !area.pointed
        handle: root.buildDefaultDragHandles && area.pointed ? defaultHandle : null
        overlay: overlayPopup
        picture: rowPicture
        decorator: root.proxyDecorator ?? defaultProxy
        boundary: root.dragBoundary
        velocityScalar: root.autoScrollerVelocityScalar

        onStarted: index => root.reorderStart(index)
        onEnded: index => root.reorderEnd(index)
        onMoved: (oldIndex, newIndex) => root.reorderItem(oldIndex, newIndex)
    }

    Component {
        id: defaultHandle

        ReorderableListHandle {
            cursorShape: root.mouseCursor
        }
    }

    Component {
        id: defaultProxy

        ReorderableListProxy {}
    }

    // The dragged row while the list has it hidden (reorderarea.h, syncPicture()), in place of it
    // in the item that stands for the list's content. A texture of the row leaves out what the row
    // does to itself, which is done here once more.
    Component {
        id: rowPicture

        Item {
            id: picture

            required property Item row
            property bool shown: false
            // to whole pixels of the screen
            property point off: Qt.point(0, 0)

            // Around the row, for a shadow; the sides are whole at the pixel ratios of eighths
            readonly property real margin: 32

            // the row can go before its picture does
            x: (picture.row?.x ?? 0) + picture.off.x
            y: (picture.row?.y ?? 0) + picture.off.y
            z: picture.row?.z ?? 0
            width: picture.row?.width ?? 0
            height: picture.row?.height ?? 0
            opacity: picture.row?.opacity ?? 0
            scale: picture.row?.scale ?? 1
            rotation: picture.row?.rotation ?? 0
            transformOrigin: picture.row?.transformOrigin ?? Item.Center
            clip: picture.row?.clip ?? false
            visible: picture.shown

            ShaderEffectSource {
                x: -picture.margin
                y: -picture.margin
                width: Math.ceil(picture.width / 8) * 8 + 2 * picture.margin
                height: Math.ceil(picture.height / 8) * 8 + 2 * picture.margin
                sourceItem: picture.shown ? picture.row : null
                sourceRect: Qt.rect(-picture.margin, -picture.margin, width, height)
                hideSource: picture.shown
            }
        }
    }

    Component {
        id: overlayPopup

        ReorderableListOverlay {
            mirroring: area.mirrored
        }
    }
}
