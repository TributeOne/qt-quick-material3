// SPDX-License-Identifier: BSD-3-Clause

pragma Singleton
import QtQuick
import QtQuick.Templates as T
import Material3

// What a Menu and its entries make when they first need it, and nothing an app uses: the
// components are here once for all of them, since a menu of Material 3 without groups would
// carry them for nothing (as SpringParts has the springs).
//
// The look of an entry may outlive the entry's context, so it calls no function of the entry:
// what it asks is here (ButtonParts.qml says why).
QtObject {
    id: root

    // Math.max() for the sizes of a MenuItem and a MenuBarItem, in the context of this singleton.
    // The template makes the entry of a submenu and the item of a bar's menu, bindings and all,
    // while the page is still being made (Qt 6.11.3: qquickmenu.cpp, qquickmenubar.cpp,
    // contentData_append()). In the delegate of a Repeater or a view with a number or an array as
    // its model, the context of the page then still has the model's item with a metaobject that
    // makes a property, undefined, of each name it is asked for (qqmldmlistaccessordata.cpp,
    // createProperty(); qqmldelegatemodel.cpp, initializeRequiredProperties()), and it is asked
    // before the global object (qv4qmlcontext.cpp, getPropertyAndBase()): Math is undefined there.
    // That is so until a binding has found Math once: it keeps the place then, for every object of
    // its file in this engine (lookupInGlobalObject()).
    // With what qmlcachegen has compiled to C++ that does not matter, since Math.max() is no call by
    // name in it. Of the sizes here it has not compiled the implicitWidth of a MenuItem, which was
    // wrong in normal use, nor expressiveHeight(). The implicitHeight and the verticalPadding of a
    // MenuItem and the sizes of a MenuBarItem were compiled, and can be wrong only where Qt does
    // not use that, as with QML_DISABLE_DISK_CACHE, a debugger or a preview (qv4engine.cpp:2255-2265),
    // or with QV4_FORCE_INTERPRETER (qv4executablecompilationunit.cpp:152).
    function larger(a: real, b: real): real {
        return Math.max(a, b);
    }

    // The icon of the selected entry: the app's, else the one it has, else a check
    function iconWhenSelected(entry: MenuItem): string {
        if (entry.selectedIcon !== "")
            return entry.selectedIcon;
        return !entry.checkable ? "" : entry.icon.name !== "" ? entry.icon.name : "check";
    }

    // What an entry shows: its text, and what is at the end
    function shownText(entry: MenuItem): string {
        return entry.anchored ? MenuPanel.plain(entry.text) : entry.text;
    }

    function endText(entry: MenuItem): string {
        if (entry.trailingText !== "" || !entry.anchored || entry.action === null)
            return entry.trailingText;
        return MenuPanel.shortcut(entry.action.shortcut, entry.Theme.platform);
    }

    function endIcon(entry: MenuItem): string {
        return entry.trailingIcon !== "" ? entry.trailingIcon : entry.subMenu !== null ? "arrow_right" : "";
    }

    // The width of what is in the row of an entry with Material 3 Expressive (MenuItemContent.qml),
    // with iconShare of the width of an icon that only a selected entry has
    function rowWidth(entry: MenuItem, iconShare: real): real {
        let width = Math.max(MenuMotion.textWidth(root.shownText(entry), entry.font), entry.supportingText !== "" ? MenuMotion.textWidth(entry.supportingText, entry.Theme.textTheme.bodyMedium.font) : 0);
        if (entry.icon.name !== "")
            width += 28;
        else if (root.iconWhenSelected(entry) !== "")
            width += 20 * iconShare + 8;
        const label = root.endText(entry);
        const icon = root.endIcon(entry);
        const text = label !== "" ? MenuMotion.textWidth(label, entry.Theme.textTheme.labelLarge.font) : 0;
        const trailing = text + (text > 0 && icon !== "" ? 8 : 0) + (icon !== "" ? 20 : 0);
        return width + (trailing > 0 ? 8 + Math.max(20, trailing) : 0);
    }

    // What MenuPanelContent.qml asks. Functions, so that an entry of a popup menu has no binding
    // for them. Whether a checkable entry is one of several
    function isExclusive(entry: MenuItem): bool {
        if (!entry.checkable)
            return false;
        if (entry.autoExclusive || entry.T.ButtonGroup.group?.exclusive)
            return true;
        const action = entry.action;
        return action !== null && (action.T.ActionGroup.group?.exclusive ?? false);
    }

    function partSpacing(entry: MenuItem): real {
        return MenuPanel.spacing(entry.Theme.visualDensity.baseSizeAdjustment.x);
    }

    function leadingSize(entry: MenuItem): real {
        return !entry.anchored ? 0 : entry.checkable ? 18 : entry.icon.name !== "" ? 24 : 0;
    }

    // The width of the row of MenuPanelContent.qml, also before that is made
    function panelRowWidth(entry: MenuItem): real {
        const spacing = root.partSpacing(entry);
        const leading = root.leadingSize(entry);
        const end = entry.anchored ? root.endText(entry) : "";
        let width = MenuMotion.textWidth(root.shownText(entry), entry.font);
        if (leading > 0)
            width += leading + spacing;
        if (entry.anchored && entry.trailingIcon !== "")
            width += spacing + 24;
        if (end !== "")
            width += spacing + MenuMotion.textWidth(end, entry.font);
        return entry.subMenu !== null ? width + spacing + 24 : width;
    }

    // The height of the container: 12 above and below the content, and at least 44
    function containerHeight(entry: MenuItem): real {
        const content = entry.contentItem === null ? (entry.supportingText !== "" ? 40 : 20) : entry.implicitContentHeight;
        return Math.max(44, content + 2 * 12 + entry.topPadding + entry.bottomPadding);
    }

    // What is above and below the container in the entry: 2 with a second line, and without one
    // what the container lacks of the 48 that can be pressed
    function containerGap(entry: MenuItem): real {
        return entry.supportingText !== "" ? 2 : Math.max(0, (48 - root.containerHeight(entry)) / 2);
    }

    // The scroll bar of a menu whose entries do not fit (MenuEntries.scrolls).
    // - The menu of a bar or an anchor and every submenu: the source's _MenuPanel has a Scrollbar
    //   of its own on every platform, inside the padding of the panel, whose thumb stays while the
    //   menu is open and not while it opens or closes (menu_anchor.dart:3787-3805).
    // - A popup menu has a plain SingleChildScrollView (popup_menu.dart:784), which gets the bar of
    //   the app's scroll behavior: on the desktop one that comes with the scrolling and the mouse,
    //   on a phone none (app.dart:800-819).
    // - With Material 3 Expressive none: Compose's DropdownMenu scrolls without one, and its
    //   DropdownMenuPopup does not scroll (compose material3: Menu.kt:1863-1870, 1884-1911).
    // Assistive technology is told nothing of it, as in the source.
    readonly property Component scrollBar: Component {
        ScrollBar {
            id: bar

            required property MenuEntries entries
            readonly property bool desktop: bar.Theme.platform === Theme.MacOS || bar.Theme.platform === Theme.Linux || bar.Theme.platform === Theme.Windows

            // over the end of the entries, whose width stays (flutter 3.47.9: widgets/scrollbar.dart:
            // 492-502)
            x: bar.entries.x + (bar.mirrored ? 0 : bar.entries.width - bar.width)
            y: bar.entries.y
            height: bar.entries.height
            // The thumb reaches both ends also where the menu goes below an inset of the window: the
            // source takes the padding of its MediaQuery away from every bar of a menu (menu_anchor.dart:
            // 3731-3741; popup_menu.dart:1052-1057)
            Component.onCompleted: (bar.background as ScrollbarLook).ignoresInsets = true
            // a menu that opens again begins without the bar
            policy: !bar.entries.visible || bar.entries.expressive ? T.ScrollBar.AlwaysOff : bar.entries.panel ? (bar.entries.open ? T.ScrollBar.AlwaysOn : T.ScrollBar.AsNeeded) : bar.desktop ? T.ScrollBar.AsNeeded : T.ScrollBar.AlwaysOff
            // a closing menu takes no pointer (MenuEntries.pointerMask)
            interactive: bar.Theme.platform !== Theme.Android && !bar.entries.closing
            Accessible.ignored: true
        }
    }

    // The separator between two groups (menugroups.h)
    readonly property Component edge: Component {
        MenuGroupEdge {}
    }

    // The title of the group a menu begins with, with Material 3 Expressive
    readonly property Component title: Component {
        MenuGroupTitle {}
    }

    // The groups' surfaces of a menu with Material 3 Expressive
    readonly property Component surfaces: Component {
        MenuSurfaces {}
    }

    // The scale by which such a menu opens and closes
    readonly property Component scaling: Component {
        Scale {}
    }

    // What moves a submenu, or the menu of a bar or an anchor, to its place
    readonly property Component shift: Component {
        Translate {}
    }

    // The background of an entry of a menu of a bar or an anchor, and the contentItem of one or of
    // an entry with a submenu, with Theme.Material3
    readonly property Component panelInk: Component {
        MenuPanelInk {}
    }
    readonly property Component panelContent: Component {
        MenuPanelContent {}
    }

    // The background and the contentItem of an entry with that level
    readonly property Component container: Component {
        MenuItemContainer {}
    }
    readonly property Component content: Component {
        MenuItemContent {}
    }
}
