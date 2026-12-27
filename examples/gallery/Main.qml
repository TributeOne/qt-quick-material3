// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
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

    width: 400
    height: 720
    visible: true
    title: qsTr("Material 3 gallery")

    // On a phone the window is the whole screen, as the original's is: the app bar's color
    // reaches under the status bar and the pages reach under the home indicator. Without the
    // flag Qt keeps the window out of both. Not on the desktop, where the flag would put the
    // page under the title bar.
    flags: Qt.platform.os === "ios" || Qt.platform.os === "android" ? Qt.Window | Qt.ExpandedClientAreaHint : Qt.Window
    // ApplicationWindow would keep its content out of the insets (by default its paddings are
    // those insets); the pages go to the window's edges, as the source's Scaffold does, and
    // what is at an edge minds the inset itself: the app bar of each page those at the top and
    // the sides, GalleryRoute those beside the page. A bar in a window that has the paddings as
    // well would mind them twice.
    topPadding: 0
    leftPadding: 0
    rightPadding: 0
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

    // Gives the popups' Flickables another scroller when the gallery is built for it, and does
    // nothing otherwise (galleryscrollers.h, docs/decisions/0020): the overlay once, where the
    // popups open. Each page does it for its own (GalleryRoute.qml).
    Component.onCompleted: {
        GalleryScrollers.attach(window.Overlay.overlay);
        GalleryScrollers.attachSelectionTools(window);
    }

    // Every way of drawing the style has, once in the first picture
    ShaderWarmup {}

    PageList {
        id: pageList
    }

    // The pages, each with its own app bar, which moves with it
    PageStack {
        id: stack

        anchors.fill: parent
        initialTitle: window.title
        initialContent: StartPage {
            titles: pageList.titles
            onBrightnessSelected: brightness => {
                window.Theme.brightness = brightness;
                // the system's part of the app as well, above all the text of the status
                // bar, which lies over the app bar: dark text on the light one and light
                // text on the dark one. It is the app's as a whole, not a page's.
                Application.styleHints.colorScheme = brightness === Theme.Light ? Qt.Light : brightness === Theme.Dark ? Qt.Dark : Qt.Unknown;
            }
            onPlatformSelected: platform => window.Theme.platform = platform
            // the level of every page, and of what a page opens: a popup follows the theme
            // of the window (docs/decisions/0017)
            onStyleVariantSelected: styleVariant => window.Theme.styleVariant = styleVariant
            onPageSelected: index => stack.open(pageList.titles[index], pageList.pages[index])
        }
    }
}
