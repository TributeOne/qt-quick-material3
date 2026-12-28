// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Autocomplete (autocomplete.dart), and from the Flutter
// framework 3.47.9 (https://github.com/flutter/flutter): the RawAutocomplete it is built on
// (widgets/autocomplete.dart).
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A text field that offers options for what is typed into it: the source's Autocomplete, an extra
// type of this style (docs/decisions/0015).
//
//     Autocomplete {
//         width: parent.width
//         optionsBuilder: text => root.cities.filter(city => city.toLowerCase().includes(text.toLowerCase()))
//         onSelected: option => root.city = option
//
//         fieldViewBuilder: TextField {
//             labelText: qsTr("City")
//         }
//     }
//
// Short references: "raw" is flutter: widgets/autocomplete.dart.
//
// optionsBuilder is a function that gets the text and returns the options for it, an array of any
// values (raw:281, 475-512). It is asked when the text has changed, and once when the field first
// gets the focus. The text has the word that is still being composed in it, as the source's
// controller has. Options that come later, from the network say, are a Promise for an array, which
// the source's FutureOr is:
//
//     optionsBuilder: text => new Promise((resolve, reject) => server.search(text, resolve, reject))
//
// Until it is resolved the options stay as they are, and an answer to a text that is no longer the
// field's, or that comes after an option was selected, is dropped. One that is rejected changes nothing and is a warning. A
// signal of a model or a component from C++ is wrapped in the same way. An empty array, null or
// undefined is no options.
//
// displayStringForOption is a function that gives the text of an option, String(option) by default:
// what the list shows, and what the field gets when the option is selected (raw:270, 522-532).
//
// The options show while the field has the focus and there are any (raw:425-444). They go when one
// is selected, when the field loses the focus, also with its window, and with Escape; the next
// change of the text, the focus or an arrow key brings them back. selected(option) is the source's
// onSelected. The option that is selected already does nothing when it is chosen again and leaves
// the list open (raw:522-525).
//
// Selecting writes the text of the field, which ends a binding the app has on it, as every write from
// QML does: an app that sets the text itself writes fieldItem.text, or initialValue for the first one,
// and hears of the choice in selected(). The field that fieldViewBuilder makes fills the Autocomplete:
// anchors it brings along are replaced.
//
// The field keeps the focus all the time: no option takes it, and a press in the list is none
// outside the field (raw:648-658; PressOutside). Its keys while there are options, each kept from the
// field (raw:399-409, 541-574): Up and Down go to the option before and the one after, Page Up and
// Page Down by four, with Command on Apple's platforms and Control elsewhere (Qt's ControlModifier on
// all of them) Up and Down go to the first and the last; none goes round the ends. Return and Enter
// select the highlighted option while the list shows (raw:515-519), Escape hides it. Each of these keys
// ends here: a form or a dialog around the field does not hear of it, and accepted() and
// editingFinished() of the field do not come for a Return that selects, nor does a validator keep it
// from selecting. Without a list both keys are the field's and go on as ever. A Return while a word is
// being composed only ends that, and one that is held down selects nothing more. The highlight stays at its index when the options
// change, within them (raw:505, 541-543). When it moves, the list brings it to its middle as far as
// it can scroll (autocomplete.dart:285-301). A list that is opened again begins at its start,
// wherever the highlight is.
//
// The field: fieldViewBuilder is a component for it, by default a TextField; the Autocomplete makes
// it, and its size is the Autocomplete's, which asks for the field's own size. It is a text field on
// Qt's TextField: the style's, a SearchBar, one of the app's. initialValue is the text it begins
// with, for which no options are asked before the field gets the focus. Or the field stands somewhere
// else, in an app bar say, and is named by field (the source's focusNode with its
// textEditingController, raw:210-236): nothing is made then, the Autocomplete has no size of its
// own, and the options show where it lies. fieldItem is the field in use, null until the
// Autocomplete is complete, so a binding asks fieldItem?.text. forceActiveFocus() and focus: true on
// the Autocomplete give the focus to it.
//
// The list lies over the page (a popup of the window, docs/decisions/0010), as wide as the
// Autocomplete, below it (optionsViewOpenDirection: Autocomplete.Down), above it (Autocomplete.Up) or
// where there is more room, below when both are the same (Autocomplete.MostSpace). It is as high as its
// options, at most optionsMaxHeight and at most the room between the Autocomplete and the edge of the
// window, less the safe area and the on-screen keyboard (ViewInsets). With less than 48 of room it
// takes 48 and lies over the field (raw:585-635). It follows the Autocomplete in every frame, in a
// Flickable that scrolls and in what a transform moves, a Dialog above the keyboard say.
//
// optionsViewBuilder is a component to show in the place of the list. It reads options and
// highlightedIndex, which is always one of them while it is there, and calls select(option); it is as
// wide as the Autocomplete and as high as its implicitHeight, within the room. The focus stays in the
// field whatever it holds, a Button say, and the Tab key passes it by (flutter:
// widgets/autocomplete.dart:658).
//
// For assistive technology an option is a button with its text as the name, and the highlighted one
// is selected (autocomplete.dart:322-324): with the arrow keys the option they leave and the one they
// come to tell of the change, while the focus stays in the field. When options come where there were
// none, and when the last go, that is announced (raw:446-468, 501-503). The highlighted option is not
// announced, neither here nor in the source.
//
// Material 3 Expressive (docs/decisions/0032): no difference. The source's has no form of that
// level, and Compose Material 3 has no counterpart: its ExposedDropdownMenuBox, which can be used to
// build one, is a field with a menu that the app opens and fills (compose material3 1.5.0:
// ExposedDropdownMenu.kt:101-110, 137-143), the counterpart of the source's DropdownMenu
// (dropdown_menu.dart:192), and the tokens named Autocomplete are the colors of the field in it
// (ExposedDropdownMenu.kt:515-583, 676-746). The field here is the TextField, with its own form of
// that level.
//
// Parts, for measuring and tests: fieldItem; optionsItem, the surface of the list or the item of
// optionsViewBuilder, null while the options do not show; optionAt(i), an option of the list with
// its labelItem and highlightItem, null for one that is scrolled away.
//
// Known deviations from the source:
// - An array that is returned at once shows at once; the source awaits it too, until just before the
//   next frame.
// - optionsBuilder is not asked when only the cursor moves: the source asks and drops the answer
//   (raw:483-500).
// - Return leaves the field the focus, as Qt's TextField does.
// - An answer that comes after an option was selected is dropped: in the source it brings the list back
//   over the choice (raw:485-498, 522-539).
// - Where the highlighted option is not made yet, far off the shown ones, the source goes to the end
//   of the list (autocomplete.dart:293-296); here it comes to the middle as any other.
// - The size and place of the list are not those of a field that is scaled or turned (raw:595-600).
// - A page under a Scaffold of the source has no insets of the keyboard left; here the list ends
//   above the keyboard everywhere.
// - The source's ExcludeFocus keeps the focus out of the options (raw:658). Qt has nothing of the kind:
//   an item of optionsViewBuilder that takes the focus gives it back at once. The field hears of no
//   loss, but Qt has the platform put a word that is being composed into the text before the focus moves
//   (Qt 6.11.3: qquickdeliveryagent.cpp:458), also by a press that is given up. The word is in the
//   options already (textOf()), so nothing is asked anew unless the platform puts in another one.
// - Options that come while a press is on the shown ones wait for its end, so that it selects what is
//   under it: in the source they come at once, and the press takes the option that is there then.
// - A rejected Promise is a warning; the source has an uncaught error.
// - The announcements are made on every platform; the source asks whether it supports them (raw:447).
//
// Not ported: a field of more than one line; the selection in initialValue, which is the end of the
// text; the static onFieldSubmitted (raw:313): accepted() of the field is heard wherever it stands;
// AutocompleteHighlightedOption and the intents (raw:750-828), whose place highlightedIndex and the
// keys have.
Item {
    id: control

    // The source's order (raw:101-123)
    enum OptionsViewOpenDirection {
        Up,
        Down,
        MostSpace
    }

    required property var optionsBuilder
    property var displayStringForOption: option => String(option)
    property Component fieldViewBuilder: Component {
        TextField {}
    }
    // The field that stands elsewhere
    property T.TextField field: null
    property string initialValue
    property Component optionsViewBuilder: null
    property real optionsMaxHeight: 200 // autocomplete.dart:98
    property int optionsViewOpenDirection: Autocomplete.Down // autocomplete.dart:100

    // The options for the present text, and the index of the one the keys have come to
    readonly property var options: inner.options
    readonly property int highlightedIndex: inner.highlighted

    readonly property T.TextField fieldItem: control.field !== null ? control.field : inner.built
    readonly property Item optionsItem: inner.shown ? inner.popup?.shownItem ?? null : null

    // An option was selected, by a press, the Return key or select()
    signal selected(var option)

    function optionAt(index: int): Item {
        return inner.shown ? inner.popup?.list?.optionAt(index) ?? null : null;
    }

    // Selects an option: its text is the field's, the list goes (raw:522-539)
    function select(option: var): void {
        const field = control.fieldItem;
        if (field === null || (inner.hasSelection && option === inner.selection))
            return;
        const text = String(control.displayStringForOption(option));
        inner.selecting = true;
        inner.selection = option;
        inner.hasSelection = true;
        // a word that is still being composed would come after the new text
        if (field.activeFocus)
            ComposedText.commit();
        // what is still asked for would open the list again
        inner.callId += 1;
        field.text = text;
        field.cursorPosition = field.length;
        inner.lastText = inner.textOf(field);
        inner.asked = true;
        control.selected(option);
        inner.open = false;
        inner.selecting = false;
    }

    implicitWidth: inner.built !== null ? inner.built.implicitWidth : 0
    implicitHeight: inner.built !== null ? inner.built.implicitHeight : 0

    onActiveFocusChanged: inner.handFocusOn()
    onFieldViewBuilderChanged: inner.build()
    // Later: a field that stands elsewhere may be going with the whole page
    onFieldChanged: Qt.callLater(inner.build)
    onFieldItemChanged: inner.takeField()
    onVisibleChanged: inner.showOrHide()
    // The app's field outlives the Autocomplete (raw:700-707)
    Component.onDestruction: inner.leaveField()

    Component.onCompleted: {
        inner.made = true;
        inner.build();
        inner.takeField();
    }

    // The state, the source's _RawAutocompleteState
    QtObject {
        id: inner

        property bool made: false
        // The field of fieldViewBuilder
        property T.TextField built: null
        // The field whose keys are heard
        property T.TextField heard: null

        property var options: []
        property int highlighted: 0
        property var selection: undefined
        property bool hasSelection: false
        property bool selecting: false
        // The text for which the options were asked last, if they were
        property string lastText
        property bool asked: false
        // Counts the texts, so that an answer to an older one is known (raw:470-473)
        property int callId: 0

        // The source's OverlayPortalController: the options are to show
        property bool open: false
        readonly property bool shown: inner.open && control.visible && control.Window.window !== null
        // Made when the options first show
        property AutocompletePopup popup: null

        // The answer that came while a press was on the options
        property var held: null

        function giveHeld(): void {
            const held = inner.held;
            inner.held = null;
            held?.();
        }

        // Whether the Return key that is down was taken here
        property bool returnTaken: false

        // Where the Autocomplete lies in the window
        property point place: Qt.point(0, 0)
        readonly property Item overlay: control.T.Overlay.overlay
        // The room in the window above and below it (raw:602-615)
        readonly property real spaceAbove: inner.place.y - (inner.overlay?.SafeArea.margins.top ?? 0)
        readonly property real spaceBelow: (inner.overlay?.height ?? 0) - Math.max(inner.overlay?.SafeArea.margins.bottom ?? 0, ViewInsets.bottom) - inner.place.y - control.height
        // raw:616-620
        readonly property bool opensUp: control.optionsViewOpenDirection === Autocomplete.Up || (control.optionsViewOpenDirection === Autocomplete.MostSpace && inner.spaceAbove > inner.spaceBelow)
        // raw:622-629; kMinInteractiveDimension, flutter: widgets/constants.dart:19
        readonly property real room: Math.max(inner.opensUp ? inner.spaceAbove : inner.spaceBelow, 48)
        // The edge at which the list begins, from the Autocomplete's top: its lower one when it opens
        // up. Beside the Autocomplete where there is room, else as far over it as it takes
        // (raw:631-635, 646-647).
        readonly property real edge: inner.opensUp ? inner.room - inner.spaceAbove : control.height + inner.spaceBelow - inner.room

        onShownChanged: {
            if (!inner.shown)
                return;
            inner.findPlace();
            if (inner.popup === null)
                inner.popup = popupComponent.createObject(control) as AutocompletePopup;
        }

        function findPlace(): void {
            if (inner.shown && inner.overlay !== null)
                inner.place = control.mapToItem(inner.overlay, 0, 0);
        }

        // The source's TextEditingValue.text, which has the composed word in it
        function textOf(field: T.TextField): string {
            const text = field.text;
            const at = field.cursorPosition;
            return field.preeditText === "" ? text : text.slice(0, at) + field.preeditText + text.slice(at);
        }

        // raw:475-512
        function textChanged(): void {
            const field = control.fieldItem;
            if (field === null || inner.selecting)
                return;
            const text = inner.textOf(field);
            if (inner.asked && text === inner.lastText)
                return;
            inner.asked = true;
            inner.lastText = text;
            inner.callId += 1;
            inner.ask(inner.callId, text);
        }

        function ask(callId: int, text: string): void {
            const result = control.optionsBuilder(text);
            if (typeof result?.then !== "function") {
                inner.answered(callId, text, result);
                return;
            }
            // The Autocomplete may be gone when the answer comes: self is an empty object then, and an
            // app's own object with a then would have the error in its callback
            const self = inner;
            result.then(options => self.answered?.(callId, text, options), error => self.failed?.(callId, error));
        }

        function failed(callId: int, error: var): void {
            console.warn("Autocomplete: the options were rejected:", error);
        }

        function answered(callId: int, text: string, result: var): void {
            if (callId !== inner.callId)
                return;
            // the option under a press stays what it is until the press is over
            if (inner.shown && inner.popup?.pressed) {
                inner.held = () => inner.answered(callId, text, result);
                return;
            }
            // a copy: an app may keep its array and change it
            const options = result?.length === undefined ? [] : Array.from(result);
            if ((options.length > 0) !== (inner.options.length > 0))
                inner.announce(options.length > 0);
            // Nothing that shows the options may find the highlight outside them: the list goes before
            // they do, and the highlight comes down before there are fewer
            const before = inner.highlighted;
            if (options.length === 0)
                inner.open = false;
            inner.highlighted = Math.max(0, Math.min(before, options.length - 1));
            inner.options = options;
            if (inner.highlighted !== before)
                inner.popup?.list?.showHighlight();
            if (inner.hasSelection && text !== String(control.displayStringForOption(inner.selection))) {
                inner.hasSelection = false;
                inner.selection = undefined;
            }
            inner.showOrHide();
        }

        // flutter: widgets/localizations.dart:299, 302
        function announce(found: bool): void {
            control.fieldItem?.Accessible.announce(found ? qsTr("Search results found") : qsTr("No results found"), Accessible.Polite);
        }

        // raw:425
        function canShow(): bool {
            return control.visible && (control.fieldItem?.activeFocus ?? false) && inner.options.length > 0;
        }

        // raw:438-444
        function showOrHide(): void {
            inner.open = inner.canShow();
        }

        // raw:541-543
        function highlight(index: int): void {
            inner.highlighted = Math.max(0, Math.min(index, inner.options.length - 1));
        }

        // The index a key goes to, NaN for a key that is none of the list's (raw:394-409, 545-567)
        function target(event: KeyEvent): real {
            const modifiers = event.modifiers & ~Qt.KeypadModifier;
            const plain = modifiers === Qt.NoModifier;
            const toEnd = modifiers === Qt.ControlModifier;
            switch (event.key) {
            case Qt.Key_Up:
                return plain ? inner.highlighted - 1 : toEnd ? 0 : NaN;
            case Qt.Key_Down:
                return plain ? inner.highlighted + 1 : toEnd ? inner.options.length - 1 : NaN;
            case Qt.Key_PageUp:
                return plain ? inner.highlighted - 4 : NaN; // _pageSize, raw:337
            case Qt.Key_PageDown:
                return plain ? inner.highlighted + 4 : NaN;
            }
            return NaN;
        }

        function hides(event: KeyEvent): bool {
            return inner.shown && event.key === Qt.Key_Escape && event.modifiers === Qt.NoModifier;
        }

        // A Return while the list shows, and the rest of one that is held down after it was taken
        function submits(event: KeyEvent): bool {
            if ((event.key !== Qt.Key_Return && event.key !== Qt.Key_Enter) || (event.modifiers & ~(Qt.KeypadModifier | Qt.ShiftModifier)))
                return false;
            return inner.shown || (event.isAutoRepeat && inner.returnTaken);
        }

        function takes(event: KeyEvent): bool {
            return !event.accepted && (inner.hides(event) || inner.submits(event) || (inner.canShow() && !isNaN(inner.target(event))));
        }

        // The keys of the list come before the shortcuts of the window and of a popup around the
        // field, whose Escape would close it
        function overrideShortcut(event: KeyEvent): void {
            if (inner.takes(event))
                event.accepted = true;
        }

        function keyPressed(event: KeyEvent): void {
            const taken = inner.takes(event);
            const submits = taken && inner.submits(event);
            if (!event.isAutoRepeat)
                inner.returnTaken = submits;
            if (!taken)
                return;
            event.accepted = true;
            if (submits) {
                inner.submitted(event.isAutoRepeat);
                return;
            }
            if (inner.hides(event)) {
                inner.open = false;
                return;
            }
            // raw:569-574
            inner.open = true;
            inner.highlight(inner.target(event));
        }

        // raw:515-519
        function submitted(again: bool): void {
            if (again)
                return;
            if (control.fieldItem.preeditText !== "")
                ComposedText.commit();
            else
                control.select(inner.options[inner.highlighted]);
        }

        // The first focus asks for the options (raw:389-391), every one shows them (raw:427-434)
        function focusChanged(): void {
            if (control.fieldItem?.activeFocus)
                inner.textChanged();
            inner.showOrHide();
        }

        function inOptions(item: Item): bool {
            for (let at = item; at !== null; at = at.parent) {
                if (at === inner.popup?.contentItem)
                    return true;
            }
            return false;
        }

        function handFocusOn(): void {
            if (control.activeFocus && control.fieldItem !== null)
                control.fieldItem.forceActiveFocus(Qt.OtherFocusReason);
        }

        // Makes the field, or a new one of another component, which goes on with the text and the
        // focus of the old one: the source's have the controller and the focus node of the state
        function build(): void {
            if (!inner.made)
                return;
            const old = inner.built;
            if (control.field !== null || control.fieldViewBuilder === null) {
                inner.built = null;
                old?.destroy();
                return;
            }
            if (old !== null && inner.builtBy === control.fieldViewBuilder)
                return;
            const item = control.fieldViewBuilder.createObject(control);
            const built = item as T.TextField;
            if (built === null) {
                console.warn("Autocomplete: fieldViewBuilder is no text field");
                item?.destroy();
                return;
            }
            inner.builtBy = control.fieldViewBuilder;
            built.anchors.fill = control;
            if (old !== null)
                built.text = old.text;
            else if (control.initialValue !== "")
                built.text = control.initialValue;
            const focused = old?.activeFocus ?? false;
            inner.built = built;
            if (focused)
                built.forceActiveFocus(Qt.OtherFocusReason);
            old?.destroy();
        }

        property Component builtBy: null

        // Hears the keys of the field after the app's own handlers, as SearchBar.qml does: Keys emits
        // pressed only for a key that no handler of its own signal accepted, and calls the handlers of
        // pressed in the order in which they were connected
        function takeField(): void {
            const field = control.fieldItem;
            if (!inner.made || field === inner.heard)
                return;
            inner.leaveField();
            inner.heard = field;
            if (field !== null) {
                field.Keys.pressed.connect(inner.keyPressed);
                field.Keys.shortcutOverride.connect(inner.overrideShortcut);
            }
            inner.handFocusOn();
            inner.focusChanged();
        }

        // A connection to a function lasts as long as the field, not as long as the function's owner
        function leaveField(): void {
            if (inner.heard === null)
                return;
            inner.heard.Keys.pressed.disconnect(inner.keyPressed);
            inner.heard.Keys.shortcutOverride.disconnect(inner.overrideShortcut);
            inner.heard = null;
        }
    }

    Connections {
        target: control.fieldItem

        function onTextChanged() {
            inner.textChanged();
        }

        function onPreeditTextChanged() {
            inner.textChanged();
        }

        function onActiveFocusChanged() {
            inner.focusChanged();
        }
    }

    // The popup's parent. Qt places a popup anew when its parent or what is around that changes its
    // geometry, and not for a transform (Qt 6.11.3: qquickpopuppositioner.cpp:20-25, 372-377). So the
    // place in the window is this item's size, which nothing else asks for: when the place changes, the
    // popup is mapped into the window again. The overlay itself as the parent would take the popup out of
    // the Autocomplete's Theme.
    Item {
        id: anchor

        width: inner.place.x
        height: inner.place.y
    }

    // What lies around the Autocomplete may move it with nothing that tells it so: it looks where it
    // is before every frame while the options show, as the source's layout does (raw:594-612). An idle
    // window has none.
    Connections {
        target: inner.shown ? control.Window.window : null

        function onAfterAnimating() {
            inner.findPlace();
        }

        // raw:658: before the field hears that it lost the focus, which would close the options
        function onActiveFocusItemChanged() {
            if (inner.inOptions(control.Window.activeFocusItem))
                control.fieldItem?.forceActiveFocus(Qt.OtherFocusReason);
        }
    }

    onHeightChanged: inner.findPlace()

    Component {
        id: popupComponent

        AutocompletePopup {
            parent: anchor
            width: control.width
            visible: inner.shown
            field: control.fieldItem
            view: control.optionsViewBuilder !== null ? control.optionsViewBuilder : listComponent
            room: inner.room
            edge: inner.edge
            opensUp: inner.opensUp
            turned: control.LayoutMirroring.enabled
            onPressedChanged: {
                if (!pressed)
                    inner.giveHeld();
            }
        }
    }

    Component {
        id: listComponent

        AutocompleteOptions {
            options: inner.options
            displayStringForOption: control.displayStringForOption
            highlightedIndex: inner.highlighted
            maxHeight: control.optionsMaxHeight
            room: inner.room

            onSelected: index => control.select(inner.options[index])
        }
    }
}
