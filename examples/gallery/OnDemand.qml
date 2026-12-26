// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Templates as T

// A dialog or a sheet that is made when it is first opened, as the original's builder makes it,
// and kept after that: written into sourceComponent, and opened with show(). What is written
// into a popup is otherwise made with the page, open or not, and most of the objects of the
// pages Bottom Sheet and Dialog were such closed popups (docs/components.md, "A dialog or a sheet
// made when it is opened").
Loader {
    id: root

    function show(): void {
        root.active = true;
        (root.item as T.Popup).open();
    }

    active: false
}
