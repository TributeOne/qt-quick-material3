// SPDX-License-Identifier: BSD-3-Clause

import QtQuick
import QtQuick.Templates as T

// Where the dragged row of a ReorderableListView is, and nothing an app uses: over everything else
// in the window, as the source's overlay entry (flutter: widgets/reorderable_list.dart:914-917).
// A popup and not an item in the window's overlay, so that the row has the theme and the font of
// its list there too (docs/decisions/0017). It has no size, takes no press beside the row and
// closes only when the row is let go.
T.Popup {
    id: popup

    // Whether the layout of the list is mirrored, which a popup does not take over
    required property bool mirroring

    width: 0
    height: 0
    padding: 0
    // no way of its own into the window
    margins: -1
    popupType: T.Popup.Item // docs/decisions/0010
    modal: false
    focus: false
    closePolicy: T.Popup.NoAutoClose

    contentItem: Item {
        LayoutMirroring.enabled: popup.mirroring
        LayoutMirroring.childrenInherit: true
    }
}
