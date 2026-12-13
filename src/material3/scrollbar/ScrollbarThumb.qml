// SPDX-License-Identifier: BSD-3-Clause

import QtQuick

// The thumb of a scroll bar, which ScrollbarLook (scrollbarlook.h) makes when it is first seen
// and gives its place, its size and its color; and the insets it keeps away from, which are
// nobody's business before that. Not for apps.
Rectangle {
    id: root

    // The control
    required property Item bar

    // Whose insets they are: those of a Flickable for a bar in it, since Qt hands them on to
    // nothing inside of one (Qt 6.11.3: QQuickSafeArea::updateSafeArea())
    readonly property Item room: root.bar.parent instanceof Flickable ? root.bar.parent : root.bar
    readonly property var safeMargins: root.room.SafeArea.margins
    readonly property var windowMargins: root.Window.contentItem?.SafeArea.margins

    // its place is not on whole pixels, and the original draws it there
    antialiasing: true
}
