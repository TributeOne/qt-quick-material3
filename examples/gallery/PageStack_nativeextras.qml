// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import Material3
import NativeExtras.Navigation

// The gallery's page stack with the PageNavigator of the project qt-native-extras, which
// moves the pages as the original's routes do: the transition of the platform, the back
// swipe, and a page that takes touches while it still comes in. See PageStack_plain.qml.
Item {
    id: root

    property string initialTitle
    property Component initialContent

    // opens a page above the others, with the transition of the stack
    function open(title: string, content: Component): void {
        navigator.push(entry, {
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
            onBackRequested: navigator.pop()
        }
    }

    PageNavigator {
        id: navigator

        objectName: "pageStack"
        anchors.fill: parent
        // the page on top has the keys, and a page that is covered or swiped loses them, with
        // the on-screen keyboard
        focus: true
        pageColor: root.Theme.colorScheme.surface
        // MaterialPageRoute does not darken the page below (material_ui: page.dart,
        // barrierColor), on iOS neither
        barrierColor: "transparent"
        // the original's: at least 20, or the safe area at the left
        edgeWidth: Math.max(20, root.SafeArea.margins.left)
        initialPage: first
    }
}
