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

    PageList {
        id: pageList
    }

    StackView {
        id: stack

        anchors.fill: parent
        initialItem: StartPage {
            titles: pageList.titles
            onBrightnessSelected: brightness => window.Theme.brightness = brightness
            onPlatformSelected: platform => window.Theme.platform = platform
            onPageSelected: index => {
                window.currentPage = index;
                stack.push(pageList.pages[index]);
            }
        }
    }
}
