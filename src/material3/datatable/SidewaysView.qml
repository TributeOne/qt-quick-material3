// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Templates as T
import Material3

// A row that is moved sideways where it is wider than its room, the source's
// SingleChildScrollView in a PaginatedDataTable. Not for apps.
Flickable {
    id: root

    // Whether it begins with its right end
    property bool fromRight: false
    // How far it has been moved from the end it begins with. That is the source's ScrollPosition,
    // which counts from there (flutter 3.47.9: widgets/basic.dart:4559-4564,
    // widgets/single_child_scroll_view.dart:242-248) and is kept, within the bounds, when the
    // content or the room becomes wider or narrower (widgets/scroll_physics.dart:577-650).
    property real distance: 0
    // The widths with which contentX was placed: at others it is the Flickable that moves it into
    // its new bounds, and nobody has moved the content
    property real placedWidth: -1
    property real placedContentWidth: -1

    function farthest(): real {
        return Math.max(0, root.contentWidth - root.width);
    }

    // A finger, a wheel, a ScrollBar, the Tab key or the app has moved it
    function remember(): void {
        const moved = root.fromRight ? root.farthest() - root.contentX : root.contentX;
        root.distance = Math.max(0, Math.min(moved, root.farthest()));
    }

    function settle(): void {
        root.placedWidth = root.width;
        root.placedContentWidth = root.contentWidth;
        // nothing is written over a movement
        if (root.moving) {
            root.remember();
            return;
        }
        root.distance = Math.min(root.distance, root.farthest());
        root.contentX = root.fromRight ? root.farthest() - root.distance : root.distance;
    }

    // Whether the Tab key gave an item the focus. A text field is no Control.
    function reachedByTab(item: Item): bool {
        const reason = (item as T.TextField)?.focusReason ?? (item as T.TextArea)?.focusReason ?? -1;
        return reason === Qt.TabFocusReason || reason === Qt.BacktabFocusReason || ((item as T.Control)?.visualFocus ?? false);
    }

    // What gets the focus by the Tab key is brought into sight, as far as needed (flutter:
    // widgets/focus_traversal.dart:213-218, 657-663)
    function show(item: Item): void {
        let around = item;
        while (around && around !== root.contentItem)
            around = around.parent;
        if (!around || !root.reachedByTab(item))
            return;
        const place = item.mapToItem(root.contentItem, 0, 0, item.width, item.height);
        const atEnd = place.x + place.width - root.width;
        // one that is wider than the view fills it
        const x = Math.min(Math.max(place.x, atEnd), Math.max(Math.min(place.x, atEnd), root.contentX));
        root.contentX = Math.max(0, Math.min(x, root.contentWidth - root.width));
    }

    Window.onActiveFocusItemChanged: root.show(root.Window.activeFocusItem)

    contentHeight: root.height
    boundsBehavior: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds
    flickableDirection: Flickable.HorizontalFlick
    // what fits takes no drag from a list around it
    interactive: root.contentWidth > root.width
    clip: root.contentWidth > root.width
    // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
    acceptedButtons: Qt.NoButton

    onContentXChanged: {
        if (root.width === root.placedWidth && root.contentWidth === root.placedContentWidth)
            root.remember();
    }
    onContentWidthChanged: root.settle()
    onWidthChanged: root.settle()
    onFromRightChanged: root.settle()
    Component.onCompleted: root.settle()
}
