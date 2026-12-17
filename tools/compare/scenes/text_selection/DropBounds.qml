// SPDX-License-Identifier: BSD-3-Clause

// The bounds of a handle's painted drop, as the original's scenes measure
// them (tools/golden/lib/scenes/text_selection.dart, _drop): the circle that
// fills the 22 box and the square over its top left quarter, under the
// handle's turn. A handle turned by a quarter, or not at all, fills its box;
// the collapsed one, turned by an eighth, reaches above it to the corner of
// its square: 22 x 26.556. Not drawn; it stands where the drop is, for the
// part.

import QtQuick

Item {
    id: root

    // The drawn handle (startHandleItem or endHandleItem), not turned
    property Item handle: null
    property bool collapsed: false

    // what the corner of the square, turned to the top, reaches above the box
    readonly property real above: root.collapsed ? 11 * Math.SQRT2 - 11 : 0
    // the handle's place is read for the binding: mapToItem() does not tell when it moves
    readonly property point corner: root.handle ? root.cornerOf(root.handle, root.handle.parent.x + root.handle.parent.y) : Qt.point(0, 0)

    function cornerOf(handle: Item, moved: real): point {
        return handle.mapToItem(root.parent, 0, 0);
    }

    x: root.corner.x
    y: root.corner.y - root.above
    width: 22
    height: 22 + root.above
}
