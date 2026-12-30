// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its DropdownMenu (dropdown_menu.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// A text field with a menu of its choices: the source's DropdownMenu, an extra type of this style
// (docs/decisions/0015).
//
//     DropdownMenu {
//         labelText: qsTr("Color")
//         initialSelection: "blue"
//         onSelected: value => root.color = value
//
//         DropdownMenuEntry { value: "blue"; label: qsTr("Blue") }
//         DropdownMenuEntry { value: "pink"; label: qsTr("Pink") }
//         DropdownMenuEntry { value: "gray"; label: qsTr("Gray"); enabled: false }
//     }
//
// Short references: DM is dropdown_menu.dart.
//
// The entries are descriptions, its children or a list that is set as dropdownMenuEntries; an app
// that has them in a model makes them with a Component and createObject(). selected(value) is the
// source's onSelected: an entry was chosen, by a press or the Return key. A Return while the menu is
// open and no entry is highlighted gives null (DM:1207-1226). initialSelection is the value of the
// entry whose label is in the field at first, or once it is set to another one (DM:828-836,
// 879-889); a value that no entry has leaves the text. Without one it is an entry whose value is
// null, as null is what the source compares with then. text is the text of the field; choosing an
// entry writes it, which ends a binding the app has on it.
//
// The menu opens with a tap on the field, with the button at its end and with what is typed, and
// closes with the next tap, with Escape, with a press beside it and, as closeBehavior says, with a
// press on an entry (DM:142-153): with DropdownMenu.All, the default, before selected(), where an
// app may open it again, with DropdownMenu.Self after it, with DropdownMenu.None not at all. All
// and Self close the same here: All is there for the menus around, and Qt has closed those when
// this one opened. The Return key closes it in every case (DM:1207-1226). open() and close() are
// those of the source's MenuController, isOpen too: open() shows the entries that a filter has
// left.
//
// What is typed highlights the first entry that has it in its label, without regard to case, and
// brings it to the upper edge of the menu (enableSearch, DM:929-937, 976-987, 1250-1265); the
// highlight stays on an entry that still has the text (DM:958-974). Nothing else scrolls the menu.
// With enableFilter the menu shows only the entries that have the text, from the first letter typed
// on: a menu that is opened shows all (DM:1194-1200, 1394-1401). filterCallback(entries, text) and
// searchCallback(entries, text) take the place of both rules: a function that returns the entries
// to show, and one that returns the index of the entry to highlight, null or -1 for none
// (DM:1244-1261).
//
// Keys while the menu is open: Up and Down highlight the entry before and after, round the ends and
// past disabled ones, and write its label into the field; nothing is filtered or searched until
// the next letter (DM:1141-1179). Return chooses the highlighted entry and closes, Escape closes. Up
// and Down do nothing while it is closed, and end here then too, as in the source.
//
// requestFocusOnTap says whether the field takes the focus, and with it whether there is anything
// to type into: undefined, the default, is true on macOS, Linux and Windows and false on iOS,
// Android and Fuchsia (DM:906-914). Without it, and with selectOnly, the field is a button: read
// only, with a hand as the pointer and without a selection (DM:916, 1311-1314, 1377-1379). With
// selectOnly alone it can have the focus still, and Return opens the menu (DM:1181-1187).
//
// The focus never goes into the menu. The field keeps it, or where the field takes none, and after
// a press on the button at its end, an item of the DropdownMenu that shows nothing has it, whose
// keys are the same (DM:1189-1205, 1495-1508). forceActiveFocus() and focus: true on the
// DropdownMenu give it to the one of both that takes it.
//
// The size: as wide as its widest entry or its label, with room for the icon and the button, at
// least 112 (DM:63, 1720-1744), or as wide as it is made: the source's width, and for its
// expandedInsets width: parent.width. The entries are measured once, when the DropdownMenu is made
// (DM:1232-1239): an app that has them later gives it a width. The menu is as wide as the field, or
// wider where an entry needs it (DM:1282-1301); in a field that is made as wide as it is, a label
// that is too long for it wraps (DM:1077-1085). The entries are 48 high, with the standard density
// on every platform (DM:1814), while the field has that of the platform. The menu begins right
// below the field, moved by alignmentOffset, and is at most menuHeight high, 0 for no limit
// (DM:1303-1307). An entry's label is level with the text of the field, also beside an icon of the
// field (DM:1002-1015), and so is an entry's icon with that where the density is the standard one.
//
// The field is a TextField with an outline; border and filled are the TextField's, for the source's
// inputDecorationTheme (DM:1818-1821). leadingIcon, trailingIcon and selectedTrailingIcon, which
// shows while the menu is open, are names of icons; showTrailingIcon: false leaves the button out.
// What else a TextField has, font, inputMethodHints, validator, horizontalAlignment, scrollPadding,
// is set at fieldItem.
//
// For assistive technology a field that is a button is one, its label and its text the name, and the
// button at its end is left out then (DM:1347-1366, 1531-1537). On iOS the description says whether
// the menu is open, as the source's hint does (DM:1349-1355). What an app writes to the role and the
// name of fieldItem while it is a button, and to its description on iOS, is replaced by these.
//
// Material 3 Expressive (docs/decisions/0032): the field and the menu have their forms of that level,
// those of TextField and Menu, and the entries begin at 16, where the text of the field does
// (compose material3 1.5.0: ExposedDropdownMenu.kt:790-795, 1085-1086). Compose's
// ExposedDropdownMenuBox, the counterpart, is a field with a menu that the app fills
// (ExposedDropdownMenu.kt:101-138), whose arrow turns by half without a motion (:461-464); here
// the source's two icons do the same.
//
// Parts, for measuring and tests: fieldItem; buttonItem, the button at its end, null without one;
// menu; entryAt(i), an entry that the menu shows now, with its labelItem, iconItem,
// trailingIconItem and markItem, the ground of the highlight. The menu's entries are made when it
// first opens.
//
// Known deviations from the source:
// - Return leaves the field the focus, as Qt's TextField does. While the menu is closed, a Return
//   that chooses the highlighted entry again is the field's too, and goes on to a form or a dialog.
// - Without entries nothing opens: MenuAnchor opens no empty menu.
// - A width that is given by the page and not by width, the source's expandedInsets, cannot be told
//   from it here: labels wrap in both, where the source's menu grows beyond the field with
//   expandedInsets. A width equal to what the DropdownMenu asks for is none that was given.
//
// Not ported: labelWidget and the style of an entry, decorationBuilder, menuStyle, the
// DropdownMenuTheme, maxLines, cursorHeight, restorationId, focusNode and trailingIconFocusNode, and
// DropdownMenuFormField, whose form and validation this style has no counterpart for.
Item {
    id: control

    // The source's DropdownMenuCloseBehavior (DM:143-153)
    enum CloseBehavior {
        All,
        Self,
        None
    }

    default property list<DropdownMenuEntry> dropdownMenuEntries
    property var initialSelection: undefined

    property alias text: field.text
    property alias labelText: field.labelText
    property alias hintText: field.placeholderText
    property alias helperText: field.helperText
    property alias errorText: field.errorText
    property alias leadingIcon: field.prefixIcon
    property string trailingIcon: "arrow_drop_down" // DM:1543
    property string selectedTrailingIcon: "arrow_drop_up" // DM:1544
    property bool showTrailingIcon: true
    property alias border: field.border
    property alias filled: field.filled

    property bool enableFilter: false
    property bool enableSearch: true
    property var filterCallback: null
    property var searchCallback: null
    property var requestFocusOnTap: undefined
    property bool selectOnly: false
    property int closeBehavior: DropdownMenu.All
    property real menuHeight: 0
    property alias alignmentOffset: panel.alignmentOffset

    readonly property alias isOpen: anchor.isOpen
    readonly property TextField fieldItem: field
    readonly property IconButton buttonItem: control.showTrailingIcon ? arrow : null
    readonly property Menu menu: panel

    // An entry was chosen: its value, or null for a Return without one
    signal selected(var value)

    function open(): void {
        inner.openMenu();
    }

    function close(): void {
        anchor.close();
    }

    function entryAt(index: int): Item {
        return panel.itemAt(index);
    }

    implicitWidth: DropdownMenuParts.fieldWidth(inner.widestEntry, inner.labelWidth, inner.buttonRoom, field.prefixIcon !== "" ? 24 : 0)
    // The button with its padding is a part of the field's content (DM:1529-1530)
    implicitHeight: Math.max(field.implicitHeight, inner.buttonRoom + field.bottomPadding)

    onActiveFocusChanged: inner.handFocusOn()
    onDropdownMenuEntriesChanged: inner.takeEntries()
    onInitialSelectionChanged: inner.takeInitialSelection()
    // DM:858-869
    onEnableFilterChanged: {
        if (inner.made && !control.enableFilter) {
            inner.filterOn = false;
            inner.refresh();
        }
    }
    onEnableSearchChanged: {
        if (inner.made && !control.enableSearch) {
            inner.searchOn = false;
            inner.highlight = -1;
            inner.refresh();
        }
    }
    Component.onCompleted: {
        inner.measured = DropdownMenuParts.measuresOf(control.dropdownMenuEntries);
        inner.made = true;
        inner.searchOn = control.enableSearch;
        inner.takeEntries();
        inner.takeInitialSelection();
        if (MenuPanel.isAlive(control))
            inner.handFocusOn();
    }

    // The state, the source's _DropdownMenuState
    QtObject {
        id: inner

        property bool made: false
        // DM:802-803, 857-874, 1394-1401. searchOn is off after an arrow key until the next letter,
        // filterOn before the first one.
        property bool filterOn: false
        property bool searchOn: true
        property var shown: []
        property int highlight: -1

        // The text is being written from here
        property bool writing: false
        // The text as it was last, whoever wrote it, with a word that is being composed
        property string lastText
        // What the width follows of the entries: as they were when the DropdownMenu was made
        property var measured: null
        // Whether the Return key that is down was taken here
        property bool returnTaken: false

        // DM:906-916
        readonly property bool focusable: control.requestFocusOnTap ?? (control.Theme.platform === Theme.MacOS || control.Theme.platform === Theme.Linux || control.Theme.platform === Theme.Windows)
        readonly property bool isButton: !inner.focusable || control.selectOnly
        readonly property bool mirrored: control.LayoutMirroring.enabled

        readonly property bool expressive: control.Theme.styleVariant === Theme.Material3Expressive
        readonly property font entryFont: control.Theme.textTheme.labelLarge.font
        readonly property real densityWidth: control.Theme.visualDensity.baseSizeAdjustment.x
        // The measures of an entry. The density takes nothing from paddings that are set
        // (DM:1008-1015; button_style_button.dart:530-533). Those of an entry in the menu have the
        // standard one, those by which the field is measured, outside the menu, the platform's
        // (DM:1232-1239, 1814; menu_anchor.dart:3933-3935, 3994-3995).
        readonly property real labelGap: inner.expressive ? 0 : 4
        readonly property real padding: inner.paddingOf(0)

        // Before what comes first in an entry, and behind what comes last
        function paddingOf(density: real): real {
            return inner.expressive ? 16 : 12 + Math.max(0, density);
        }

        // An icon of an entry with the space between it and the label
        function iconOf(density: real): real {
            return inner.expressive ? 20 + 8 : 24 + MenuPanel.spacing(density);
        }

        // Beside an icon of the field an entry without one begins where the field's text does
        // (DM:1008-1010): behind the room of that icon, the smallest size of a control
        readonly property real iconRoom: field.prefixIcon === "" ? 0 : control.Theme.visualDensity.adjustedWidth(control.Theme.minInteractiveDimension) + (inner.expressive ? 4 : 0)

        // DM:1420-1451
        readonly property real buttonRoom: control.showTrailingIcon ? arrow.implicitWidth + 2 * 4 : 0
        readonly property real labelWidth: MenuMotion.textWidth(control.labelText, field.font)
        readonly property real widestEntry: {
            let widest = 0;
            for (const entry of inner.measured ?? control.dropdownMenuEntries)
                widest = Math.max(widest, inner.widthOf(entry, inner.densityWidth, inner.paddingOf(inner.densityWidth), -1));
            return widest;
        }

        function startOf(entry: DropdownMenuEntry): real {
            return entry !== null && entry.leadingIcon === "" && inner.iconRoom > 0 ? inner.iconRoom : inner.padding;
        }

        // The width with a label that is as wide as limit at most, below 0 as wide as it is
        function widthOf(entry: var, density: real, start: real, limit: real): real {
            const label = MenuMotion.textWidth(entry.label, inner.entryFont);
            return DropdownMenuParts.entryWidth(limit < 0 ? label : Math.min(label, limit), entry.leadingIcon !== "", entry.trailingIcon !== "", inner.iconOf(density), start + inner.labelGap, inner.paddingOf(density));
        }

        // The width of an entry in the menu. In a field with a width of its own the label is at
        // most as wide as that has room for (DM:1077-1085).
        function widthInMenu(entry: DropdownMenuEntry): real {
            if (entry === null)
                return 0;
            const start = inner.startOf(entry);
            const room = Math.max(0, control.width - start - inner.labelGap - inner.padding);
            // a layout rounds up what the field asks for (Qt 6.11.3: qquicklayout.cpp:1245), which
            // is no width of its own
            const more = control.width - control.implicitWidth;
            return inner.widthOf(entry, 0, start, more >= 0 && more < 1 ? -1 : room);
        }

        // The text with the word that is still being composed, as the source's controller has it
        function textOf(): string {
            const text = field.text;
            const at = field.cursorPosition;
            return field.preeditText === "" ? text : text.slice(0, at) + field.preeditText + text.slice(at);
        }

        function write(text: string): void {
            inner.writing = true;
            // a word that is still being composed would come after the new text
            if (field.activeFocus)
                ComposedText.commit();
            field.text = text;
            field.cursorPosition = field.length;
            inner.lastText = text;
            inner.writing = false;
        }

        // DM:870-875
        function takeEntries(): void {
            if (!inner.made)
                return;
            inner.highlight = -1;
            inner.shown = DropdownMenuParts.listOf(control.dropdownMenuEntries);
            inner.refresh();
        }

        // DM:828-836, 879-889; the source builds after both, which searches
        function takeInitialSelection(): void {
            if (!inner.made)
                return;
            const wanted = control.initialSelection ?? null;
            const entry = inner.shown.find(entry => entry.value === wanted);
            if (entry !== undefined)
                inner.write(entry.label);
            if (MenuPanel.isAlive(control))
                inner.refresh();
        }

        // What the source's build() does each time (DM:1242-1265)
        function refresh(): void {
            const text = inner.textOf();
            if (inner.filterOn) {
                const filtered = typeof control.filterCallback === "function" ? control.filterCallback(inner.shown, text) : null;
                inner.shown = DropdownMenuParts.listOf(filtered ?? DropdownMenuParts.filter(DropdownMenuParts.listOf(control.dropdownMenuEntries), text));
            }
            if (inner.searchOn) {
                if (typeof control.searchCallback === "function")
                    inner.highlight = DropdownMenuParts.indexOf(control.searchCallback(inner.shown, text), inner.shown.length);
                else if (!DropdownMenuParts.keepsHighlight(inner.shown, inner.highlight, text))
                    inner.highlight = DropdownMenuParts.search(inner.shown, text);
            }
            inner.makeEntries();
            if (inner.searchOn && inner.highlight >= 0)
                Qt.callLater(inner.scrollToSearched);
        }

        property bool opened: false

        // As many entries in the menu as are shown, each with the description at its place
        function makeEntries(): void {
            if (!inner.opened)
                return;
            while (panel.count > inner.shown.length)
                panel.removeItem(panel.itemAt(panel.count - 1));
            while (panel.count < inner.shown.length) {
                // not visible, or it would make its look before it knows its menu
                const entry = entryComponent.createObject(control, {
                    place: panel.count,
                    visible: false
                }) as DropdownMenuItem;
                panel.addItem(entry);
                entry.takeCloseOnActivate();
                entry.visible = true;
            }
        }

        // The menu's height follows its entries by now (DM:929-937)
        function scrollToSearched(): void {
            if (control.isOpen && inner.highlight >= 0)
                panel.entryList.positionViewAtIndex(inner.highlight, ListView.Beginning);
        }

        function openMenu(): void {
            inner.opened = true;
            // a page may open it before it is complete, which takes the entries only then
            if (!inner.made)
                inner.shown = DropdownMenuParts.listOf(control.dropdownMenuEntries);
            inner.makeEntries();
            if (control.isOpen)
                return;
            // the source's menu is made anew, and with it the place it is scrolled to
            // (menu_anchor.dart: _MenuPanelState)
            panel.entryList.positionViewAtBeginning();
            anchor.open();
        }

        // The field or its button was pressed (DM:1189-1205)
        function pressed(takesFocus: bool): void {
            if (control.isOpen) {
                inner.highlight = -1;
                anchor.close();
            } else {
                inner.shown = DropdownMenuParts.listOf(control.dropdownMenuEntries);
                if (inner.textOf() !== "")
                    inner.filterOn = false;
                inner.openMenu();
                if (takesFocus)
                    keys.forceActiveFocus(Qt.MouseFocusReason);
            }
            if (MenuPanel.isAlive(control))
                inner.refresh();
        }

        // DM:1394-1401
        function edited(): void {
            if (inner.writing || field.readOnly)
                return;
            const text = inner.textOf();
            // a composed word that becomes text was told before (flutter 3.47.9:
            // widgets/editable_text.dart:4764-4766)
            if (text === inner.lastText)
                return;
            inner.lastText = text;
            inner.shown = DropdownMenuParts.listOf(control.dropdownMenuEntries);
            inner.openMenu();
            if (!MenuPanel.isAlive(control))
                return;
            inner.filterOn = control.enableFilter;
            inner.searchOn = control.enableSearch;
            inner.refresh();
        }

        // DM:1110-1119. An app may let the page go in what it hears here, of isOpen, of text and in
        // selected(). A Loader ends the page's context at once, and no function is left then
        // (MenuPanel.isAlive()); so wherever a function here goes on after the app has heard.
        function choose(place: int): void {
            const entry = inner.shown[place] ?? null;
            if (entry === null)
                return;
            // menu_anchor.dart:1374-1385
            if (control.closeBehavior === DropdownMenu.All)
                anchor.close();
            if (!MenuPanel.isAlive(control))
                return;
            inner.write(entry.label);
            inner.highlight = control.enableSearch ? place : -1;
            inner.filterOn = false;
            control.selected(entry.value);
            if (!MenuPanel.isAlive(control))
                return;
            if (control.closeBehavior === DropdownMenu.Self)
                anchor.close();
            if (MenuPanel.isAlive(control))
                inner.refresh();
        }

        // DM:1207-1226
        function submitted(): void {
            const entry = inner.shown[inner.highlight] ?? null;
            if (entry === null) {
                if (control.isOpen)
                    control.selected(null);
            } else if (entry.enabled) {
                inner.write(entry.label);
                control.selected(entry.value);
            }
            if (!MenuPanel.isAlive(control))
                return;
            if (!control.enableSearch)
                inner.highlight = -1;
            anchor.close();
        }

        // DM:1141-1179
        function step(by: int): void {
            const next = control.isOpen ? DropdownMenuParts.step(inner.shown, inner.highlight, by) : -1;
            if (next < 0)
                return;
            inner.filterOn = false;
            inner.searchOn = false;
            inner.highlight = next;
            inner.write(inner.shown[next].label);
        }

        function isReturn(event: KeyEvent): bool {
            return event.key === Qt.Key_Return || event.key === Qt.Key_Enter;
        }

        function takes(event: KeyEvent): bool {
            if (event.modifiers & ~Qt.KeypadModifier)
                return false;
            if (event.key === Qt.Key_Up || event.key === Qt.Key_Down)
                return true;
            if (event.key === Qt.Key_Escape)
                return control.isOpen;
            return inner.isReturn(event) && (event.isAutoRepeat ? inner.returnTaken : control.isOpen || control.selectOnly);
        }

        // An open menu's keys come before the shortcuts of the window and of a popup around the
        // field, whose Escape would close it
        function overrideShortcut(event: KeyEvent): void {
            if (control.isOpen && inner.takes(event))
                event.accepted = true;
        }

        function keyPressed(event: KeyEvent): void {
            const taken = inner.takes(event);
            if (!event.isAutoRepeat)
                inner.returnTaken = taken && inner.isReturn(event);
            if (!taken) {
                if (inner.isReturn(event) && !event.isAutoRepeat && !(event.modifiers & ~Qt.KeypadModifier))
                    inner.submitted();
                event.accepted = false;
                return;
            }
            event.accepted = true;
            if (event.key === Qt.Key_Escape) {
                anchor.close();
            } else if (!inner.isReturn(event)) {
                inner.step(event.key === Qt.Key_Down ? 1 : -1);
            } else if (!event.isAutoRepeat) {
                if (field.preeditText !== "")
                    ComposedText.commit();
                else if (control.isOpen)
                    inner.submitted();
                else
                    control.open();
            }
        }

        // A key that nobody takes at the button goes on to the field, whose child it is, and would
        // edit the text. In the source the button is no part of what is edited. Tab, the keys that
        // press the button and shortcuts go their way.
        function keyAtButton(event: KeyEvent): void {
            if (event.key === Qt.Key_Up || event.key === Qt.Key_Down || event.key === Qt.Key_Escape)
                inner.keyPressed(event);
            else
                event.accepted = inner.wouldEdit(event);
        }

        function wouldEdit(event: KeyEvent): bool {
            switch (event.key) {
            case Qt.Key_Tab:
            case Qt.Key_Backtab:
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                return false;
            case Qt.Key_Left:
            case Qt.Key_Right:
            case Qt.Key_Home:
            case Qt.Key_End:
            case Qt.Key_Backspace:
            case Qt.Key_Delete:
                return true;
            }
            if (event.modifiers & (Qt.ControlModifier | Qt.MetaModifier))
                return [StandardKey.Paste, StandardKey.Cut, StandardKey.Copy, StandardKey.Undo, StandardKey.Redo, StandardKey.SelectAll, StandardKey.Delete, StandardKey.DeleteEndOfLine, StandardKey.DeleteCompleteLine].some(key => event.matches(key));
            return event.text !== "";
        }

        function handFocusOn(): void {
            if (!inner.made || !control.activeFocus)
                return;
            if (inner.focusable)
                field.forceActiveFocus(Qt.OtherFocusReason);
            else
                keys.forceActiveFocus(Qt.OtherFocusReason);
        }

        // The menu lies in the window's overlay, which knows nothing of the direction of the page.
        // The popup drops what it was told when it is given to the overlay (Qt 6.11.3), so it is
        // told as it opens.
        function turnMenu(): void {
            const popup = panel.contentItem.parent;
            if (popup === null)
                return;
            popup.LayoutMirroring.childrenInherit = true;
            popup.LayoutMirroring.enabled = inner.mirrored;
        }

        onMirroredChanged: {
            if (control.isOpen)
                inner.turnMenu();
        }
    }

    HoverSensor {
        id: sensor
    }

    // Has the keys where the field does not (DM:1495-1508)
    Item {
        id: keys

        Keys.onPressed: event => inner.keyPressed(event)
        Keys.onShortcutOverride: event => inner.overrideShortcut(event)
    }

    MenuAnchor {
        id: anchor

        anchors.fill: parent

        menu: Menu {
            id: panel

            focus: false
            // DM:1814
            Theme.visualDensity: "standard"
            reservedPadding: 0 // DM:1319
            implicitWidth: Math.max(control.width, panel.panelWidth())
            implicitHeight: control.menuHeight > 0 ? Math.min(control.menuHeight, panel.wholeHeight) : panel.wholeHeight

            readonly property real wholeHeight: implicitContentHeight + 2 * panel.panelPadding

            onAboutToShow: inner.turnMenu()
        }

        TextField {
            id: field

            anchors.fill: parent
            border: TextField.Outline // DM:1820
            readOnly: inner.isButton
            selectByMouse: !inner.isButton
            activeFocusOnPress: inner.focusable
            activeFocusOnTab: inner.focusable
            LayoutMirroring.enabled: inner.mirrored

            onTextEdited: inner.edited()
            // the source hears of every change of a word that is being composed
            onPreeditTextChanged: {
                if (field.activeFocus && inner.textOf() !== inner.lastText)
                    inner.edited();
            }
            // Tab selects the whole text of a field on the desktops
            onActiveFocusChanged: {
                if (inner.isButton)
                    field.deselect();
            }

            Keys.onPressed: event => inner.keyPressed(event)
            Keys.onShortcutOverride: event => inner.overrideShortcut(event)

            onTextChanged: inner.lastText = inner.textOf()

            // The first tap of a series only (flutter 3.47.9: widgets/text_selection.dart,
            // onSingleTapUp). A long press of a finger is none, after 500 ms; a mouse and a stylus
            // have none (text_selection.dart:3699-3705; gestures/constants.dart:29).
            TapHandler {
                id: tap

                acceptedDevices: PointerDevice.TouchScreen
                longPressThreshold: 0.5
                onTapped: {
                    if (tap.tapCount === 1)
                        inner.pressed(!inner.focusable);
                }
            }

            TapHandler {
                id: click

                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad | PointerDevice.Stylus
                longPressThreshold: 0
                onTapped: {
                    if (click.tapCount === 1)
                        inner.pressed(!inner.focusable);
                }
            }

            HoverHandler {
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                cursorShape: inner.isButton ? Qt.PointingHandCursor : Qt.IBeamCursor
            }

            // A child of the field, so that a press on it is none beside the field. Not checkable:
            // the field gives its icon one color, also while the menu is open
            // (input_decorator.dart:2571-2582).
            IconButton {
                id: arrow

                readonly property colorScheme colors: control.Theme.colorScheme

                x: inner.mirrored ? 4 : field.width - arrow.width - 4
                y: (field.height - field.bottomPadding - arrow.height) / 2
                visible: control.showTrailingIcon
                icon.name: control.isOpen ? control.selectedTrailingIcon : control.trailingIcon
                color: control.errorText === "" ? arrow.colors.onSurfaceVariant : sensor.hovered ? arrow.colors.onErrorContainer : arrow.colors.error
                Accessible.ignored: inner.isButton
                Accessible.name: control.labelText

                onClicked: inner.pressed(true)
                Keys.onPressed: event => inner.keyAtButton(event)

                HoverHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    cursorShape: Qt.ArrowCursor
                }
            }
        }
    }

    // The field gives the button the color of its icon alone, not that of its hover and its focus:
    // those are a selected button's while the menu is open (input_decorator.dart:2571-2579;
    // generated/icon_button_defaults_m3.g.dart:40-66)
    Binding {
        target: arrow.background
        property: "overlayColor"
        value: control.isOpen ? arrow.colors.primary : arrow.colors.onSurfaceVariant
    }

    Binding {
        target: arrow.background
        property: "pressedOverlayColor"
        value: control.isOpen ? arrow.colors.primary : arrow.colors.onSurfaceVariant
    }

    // The input ends 4 before the button (input_decorator.dart: inputToSuffixGap)
    Binding {
        target: field
        property: "rightPadding"
        value: inner.buttonRoom + 4
        when: control.showTrailingIcon && !inner.mirrored
    }

    Binding {
        target: field
        property: "leftPadding"
        value: inner.buttonRoom + 4
        when: control.showTrailingIcon && inner.mirrored
    }

    Binding {
        target: field.Accessible
        property: "role"
        value: Accessible.Button
        when: inner.isButton
    }

    Binding {
        target: field.Accessible
        property: "name"
        value: [control.labelText, field.text !== "" ? field.text : control.hintText].filter(part => part !== "").join("\n")
        when: inner.isButton
    }

    // flutter: material_localizations.dart:1298-1301
    Binding {
        target: field.Accessible
        property: "description"
        value: [control.errorText !== "" ? control.errorText : control.helperText, control.isOpen ? qsTr("Expanded") : qsTr("Collapsed")].filter(part => part !== "").join("\n")
        when: control.Theme.platform === Theme.IOS
    }

    Connections {
        target: field.Accessible
        enabled: inner.isButton

        function onPressAction() {
            inner.pressed(!inner.focusable);
        }
    }

    Component {
        id: entryComponent

        DropdownMenuItem {
            id: entry

            required property int place

            description: inner.shown[entry.place] ?? null
            enabled: control.enabled && (entry.description?.enabled ?? false)
            marked: entry.place === inner.highlight && entry.enabled
            startPadding: inner.startOf(entry.description)
            endPadding: inner.padding
            labelGap: inner.labelGap
            implicitWidth: inner.widthInMenu(entry.description)
            // choose() closes the menu (DM:1100, 1116-1118). The template would close it after
            // selected(), also one that the app has opened again there.
            closeOnActivate: false

            onTriggered: inner.choose(entry.place)
        }
    }
}
