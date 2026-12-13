// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Controls
import Material3

// The gallery's window. Controls that this project has not ported yet are Qt's Basic ones
// here, on purpose (docs/decisions/0007). They read the palette, not Theme, so the window's
// palette is bound to the theme below: the Basic controls follow the brightness chosen on
// the start page instead of the system's, and light and dark can be judged. They stay Basic
// controls. This is the gallery's doing; the style's ApplicationWindow sets no palette.
ApplicationWindow {
    id: window

    // the index of the open page in the page list, -1 on the start page
    property int currentPage: -1

    // The open page's list, for the header's scrolled-under color: the Flickable that is a
    // direct child of the page's root, as most pages have it; null on the start page and
    // on pages without one
    function flickableOf(page: Item): Flickable {
        if (page === null)
            return null;
        for (const child of page.children) {
            const flickable = child as Flickable;
            if (flickable !== null)
                return flickable;
        }
        return null;
    }

    width: 400
    height: 720
    visible: true
    title: qsTr("Material 3 gallery")

    // On a phone the window is the whole screen, as the original's is: the app bar's color
    // reaches under the status bar and the pages reach under the home indicator. Without the
    // flag Qt keeps the window out of both. Not on the desktop, where the flag would put the
    // page under the title bar.
    flags: Qt.platform.os === "ios" || Qt.platform.os === "android" ? Qt.Window | Qt.ExpandedClientAreaHint : Qt.Window
    // ApplicationWindow would keep its content above the lower inset (by default its
    // bottomPadding is that inset); the pages go to the window's edge, as the source's
    // Scaffold lets its body, and what is at the edge minds the inset itself
    bottomPadding: 0

    // The palette roles the Basic style reads in the controls the gallery uses (Button,
    // ComboBox, TextField, Slider, ItemDelegate), each from a role of
    // the color scheme. A window's palette reaches its controls and its popups.
    palette {
        window: window.Theme.colorScheme.surface
        windowText: window.Theme.colorScheme.onSurface
        base: window.Theme.colorScheme.surfaceContainerLowest
        text: window.Theme.colorScheme.onSurface
        button: window.Theme.colorScheme.surfaceContainer
        buttonText: window.Theme.colorScheme.onSurface
        // the fill of a highlighted or checked button is dark, its text brightText
        brightText: window.Theme.colorScheme.surface
        highlight: window.Theme.colorScheme.primary
        highlightedText: window.Theme.colorScheme.onPrimary
        placeholderText: window.Theme.colorScheme.onSurfaceVariant
        light: window.Theme.colorScheme.surfaceContainerLow
        midlight: window.Theme.colorScheme.surfaceContainerHighest
        mid: window.Theme.colorScheme.outline
        dark: window.Theme.colorScheme.onSurfaceVariant
    }

    header: AppBar {
        title: window.currentPage >= 0 ? pageList.titles[window.currentPage] : window.title
        canPop: window.currentPage >= 0
        scrollTarget: window.currentPage >= 0 ? window.flickableOf(stack.currentItem) : null
        onBackRequested: {
            stack.pop();
            window.currentPage = -1;
        }
    }

    // Gives the pages' and the popups' Flickables another scroller when the gallery is built
    // for it, and does nothing otherwise (galleryscrollers.h, docs/decisions/0020): the open
    // page whenever it changes, and the overlay once, where the popups open
    Component.onCompleted: GalleryScrollers.attach(window.Overlay.overlay)

    PageList {
        id: pageList
    }

    // What the on-screen keyboard covers of the open page, as room at its end, so that the
    // last text fields come above it. Here once for all pages, which reach down to the
    // window's edge. The fields go there by themselves. The original's Scaffold ends its
    // body above the keyboard instead.
    Binding {
        target: window.flickableOf(stack.currentItem)
        property: "bottomMargin"
        value: ViewInsets.bottom
    }

    StackView {
        id: stack

        anchors.fill: parent
        onCurrentItemChanged: {
            if (stack.currentItem !== null)
                GalleryScrollers.attach(stack.currentItem);
        }
        initialItem: StartPage {
            titles: pageList.titles
            onBrightnessSelected: brightness => {
                window.Theme.brightness = brightness;
                // the system's part of the app as well, above all the text of the status
                // bar, which lies over the app bar: dark text on the light one and light
                // text on the dark one. It is the app's as a whole, not a page's.
                Application.styleHints.colorScheme = brightness === Theme.Light ? Qt.Light : brightness === Theme.Dark ? Qt.Dark : Qt.Unknown;
            }
            onPlatformSelected: platform => window.Theme.platform = platform
            onPageSelected: index => {
                window.currentPage = index;
                stack.push(pageList.pages[index]);
            }
        }
    }
}
