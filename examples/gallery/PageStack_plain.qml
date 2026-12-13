// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

// The gallery's page stack, the default: Qt's StackView with the transition of its Basic
// style. The other source of this type, PageStack_nativeextras.qml, has the same interface;
// the build selects one (CMakeLists.txt, docs/decisions/0020).
Item {
    id: root

    property string initialTitle
    property Component initialContent

    // opens a page above the others, with the transition of the stack
    function open(title: string, content: Component): void {
        stack.push(entry, {
            title: title,
            content: content,
            canPop: true
        });
    }

    Component {
        id: first

        GalleryRoute {
            title: root.initialTitle
            content: root.initialContent
        }
    }

    Component {
        id: entry

        GalleryRoute {
            onBackRequested: stack.pop()
        }
    }

    StackView {
        id: stack

        objectName: "pageStack"
        anchors.fill: parent
        initialItem: first
    }
}
