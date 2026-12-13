// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Controls
import Material3

// One entry of the page stack: an app bar and a page below it, as one Scaffold of the
// original's is one route. The bar belongs to the page and moves with it when the stack
// changes; PageStack makes one for the start page and one for each page that is opened.
Item {
    id: root

    required property string title
    // what is shown below the bar
    required property Component content
    // whether a page lies below this one; the bar has a back button then
    property bool canPop: false

    // the page itself
    readonly property Item page: loader.item as Item

    // The page's list, for the bar's scrolled-under color: the Flickable that is a direct
    // child of the page's root, as most pages have it; null on pages without one
    readonly property Flickable scrollTarget: {
        if (root.page === null || !root.canPop)
            return null;
        for (const child of root.page.children) {
            const flickable = child as Flickable;
            if (flickable !== null)
                return flickable;
        }
        return null;
    }

    signal backRequested

    // Gives the page's Flickables another scroller when the gallery is built for it, and
    // does nothing otherwise (galleryscrollers.h, docs/decisions/0020). It needs the window,
    // which the entry gets when the stack takes it.
    Window.onWindowChanged: {
        if (root.Window.window !== null && root.page !== null)
            GalleryScrollers.attach(root.page);
    }

    // What the on-screen keyboard covers of the page, as room at its end, so that the last
    // text fields come above it: a page reaches down to the window's edge. The fields go
    // there by themselves. The original's Scaffold ends its body above the keyboard instead.
    Binding {
        target: root.scrollTarget
        property: "bottomMargin"
        value: ViewInsets.bottom
    }

    // a page covers the one below it
    Rectangle {
        anchors.fill: parent
        color: root.Theme.colorScheme.surface
    }

    Loader {
        id: loader

        // beside the camera of a phone that lies on its side; the bar minds that itself
        anchors.fill: parent
        anchors.topMargin: bar.height
        anchors.leftMargin: root.Window.contentItem ? root.Window.contentItem.SafeArea.margins.left : 0
        anchors.rightMargin: root.Window.contentItem ? root.Window.contentItem.SafeArea.margins.right : 0
        sourceComponent: root.content
    }

    AppBar {
        id: bar

        width: parent.width
        title: root.title
        canPop: root.canPop
        scrollTarget: (root.page as ScrollbarPage)?.scrolledList ?? root.scrollTarget
        onBackRequested: root.backRequested()
    }
}
