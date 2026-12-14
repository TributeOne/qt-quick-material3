// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import Material3Gallery

// The gallery without its window (examples/gallery/Main.qml): the page stack with the start
// page, filling the item it is put into.
Item {
    id: root

    readonly property list<string> titles: pageList.titles

    function open(page: int): void {
        stack.open(pageList.titles[page], pageList.pages[page]);
    }

    anchors.fill: parent

    PageList {
        id: pageList
    }

    PageStack {
        id: stack

        anchors.fill: parent
        initialTitle: "Material 3 gallery"
        initialContent: StartPage {
            titles: pageList.titles
        }
    }
}
