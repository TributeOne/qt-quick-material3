// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its SearchAnchor with the search view it opens and its
// SearchController (search_anchor.dart), with the defaults of Material 3
// (generated/search_view_defaults_m3.g.dart), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter).
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: the full-screen view with a contained field and the docked view
// with a gap, from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/SearchBar.kt). Copyright 2022 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// What a search view opens from, and the view: the source's SearchAnchor (search_anchor.dart:123),
// an extra type of this style (docs/decisions/0015).
//
//     SearchAnchor {
//         id: anchor
//
//         width: parent.width
//         viewHintText: qsTr("Search songs")
//         suggestionsBuilder: text => root.songs.filter(song => song.includes(text))
//         delegate: ListTile {
//             required property string modelData
//
//             width: ListView.view.width
//             title: modelData
//             onClicked: anchor.closeView(modelData)
//         }
//         onAccepted: anchor.closeView()
//     }
//
// Short references: a bare line number is search_anchor.dart, D is
// generated/search_view_defaults_m3.g.dart and SB compose material3: SearchBar.kt.
//
// The anchor holds one item, child, which it shows, the source's builder: with none it makes a
// SearchBar with a search icon and viewHintText, the source's SearchAnchor.bar (1345-1439). barItem is the
// SearchBar in it, made or given, null for another item. A SearchBar shares its text with the
// view, opens it when it is tapped and when something is typed into it, and its accepted() is
// the anchor's too (1407-1415). Another item, an IconButton say, opens it by a tap that the item
// does not take itself (enableTapHandling, 678-680); one that takes it calls openView(). With
// enableTapHandling: false the anchor never opens the view by itself. An item that is no control
// makes the anchor a button for assistive technology, named by viewHintText unless the app gives
// Accessible.name.
//
// The source's SearchController is the anchor itself: openView(), closeView(text), isOpen and
// text. isOpen changes when the way open or shut begins, which is when the source calls
// viewOnOpen and viewOnClose (793-817). closeView() with a text gives the anchor that text.
// textEdited() and accepted() are the view's onChanged and onSubmitted; accepted() leaves the
// view open.
//
// The suggestions are a model with a delegate. suggestionsBuilder is a function that gets the
// text, with the word that is still being composed in it, and returns an array or, where they
// come later, a Promise for one (1137-1146). It is asked when the view opens and at every change
// of the text while it is open; an answer to an older text is dropped, and until the new one
// comes the ones there are stay. An app that has a model of its own sets suggestions instead and
// has it follow text. The delegate is a ListView's; nothing is made before the view opens, and
// all of it is gone when it has closed. What choosing one does is the delegate's: closeView(text)
// mostly. viewBuilder is a component to show in the place of the list; it reads currentSuggestions.
//
// isFullScreen is whether the view fills the window: on iOS, Android and Fuchsia unless it is set
// (660-666). It is read when the view opens. A docked view lies over the anchor, as wide as it and
// two thirds of the window high within viewConstraints (at least 360 x 240, D 43), and is moved
// into the window where it does not fit (841-893). It closes when the size of the window changes
// (570-577), but not for an on-screen keyboard: on iOS, Android and Fuchsia a change of the height
// alone does not close it, elsewhere none that comes and goes with the keyboard. A full-screen one
// follows.
//
// The view is modal and closes by Escape, the back key and a press beside it. The header is a
// SearchBar with a back button, or viewLeading, and, while there is a text, a button that clears
// it, or viewTrailing (1150-1167). It gets the focus, with the cursor and the selection of the bar,
// behind the text where nothing was selected: the header of the source has the bar's controller and
// takes the focus by itself (1267), which selects nothing on any platform (flutter 3.47.9:
// widgets/editable_text.dart:3364-3371, 4225-4232, 4963-4979). When the view closes nothing gets
// the focus back, neither the anchor nor the field that had it before (807-815).
//
// Motion (SearchViewMotion): 600 ms along easeInOutCubicEmphasized from the rectangle of the
// anchor to the view's and back, the view, what is in it, the line below the header and the list
// each fading in a part of it; the anchor fades in 150 ms, linearly (681-686). The rectangles are
// taken when the view opens and when it closes: where the anchor has gone meanwhile, the view
// closes into its new place.
//
// Material 3 Expressive (docs/decisions/0032): the source has no form of that level. Compose
// Material 3 has two expanded search bars of it, marked @material3expressive (SB:616, 796), and
// these are the views here:
// - full screen: the field stays a pill in the field's color on a page in surfaceContainerLow,
//   without a divider; it goes from the bar's place to the top, 8 from the sides, 4 below the safe
//   area, with 8 below it, by the fast spatial spring, open and shut, and the page fades in with it
//   (SB:619-658, 1416-1419, 3519-3766).
// - docked: the field stays where it is, with the radius 28, and the suggestions lie 2 below it on
//   a surface of their own with the radius 12, as high as they are, at most to half of the
//   window's height, over a scrim. That surface unrolls by the default spatial spring and goes by
//   the fast one, and its content slides in from half of the height it has at first
//   (SB:799-838, 1460-1463, 3366-3515).
// In both the suggestions fade in 100 ms after 50 ms and out in 100 ms (SB:3972-3982), and there is
// no shadow. The bar below stays as it is. The view keeps the level and the form it opened with.
//
// Parts, for measuring and tests: popup, the Popup the view is in, null before the first opening;
// viewItem, the surface of the view (of the suggestions in the docked view of Material 3
// Expressive), headerItem, its SearchBar, dividerItem, and suggestionsItem, the ListView or the
// item of viewBuilder; null while there is no view.
//
// Differences from the source:
// - Without viewTrailing there is the button that clears: an empty list does not take it away. An
//   Item without a size does.
// - A word that is still being composed in the bar does not open the view; what is committed does.
// - openView() while the view is open and closeView() while it is closed open and close nothing.
// - A view that is opened again while it closes turns round; the source lays a new one over it.
// - With viewPadding the content is as wide as the surface; the source's is cut off at its end by
//   the padding.
// - A disabled anchor is drawn at 38 % (672) where its child does not show by itself that it is
//   disabled, as every control does.
// - On a phone or a tablet a docked view stays also where the window is made lower or higher by
//   something else than the keyboard.
// - Qt Quick's software renderer cuts the list to the rectangle of a docked view and not to its
//   round corners.
//
// Differences from Compose: an anchor that is no SearchBar has one of 56 in its middle to begin
// with; the suggestions keep above the on-screen keyboard, the safe area and the edge of the window,
// and where viewConstraints.minHeight (240, Compose's minimum too, SB:3474, 3915) does not fit below
// the anchor, the docked view moves up until it does, as that of Material 3, where Compose's lies
// over the edge (SB:914-922); the predictive back gesture of Android closes the view when it is
// over, without following the finger.
//
// Not ported: SearchViewTheme; surfaceTintColor; the shapes other than a radius; smartDashesType
// and smartQuotesType; the bar's parameters, which are properties of the SearchBar.
Item {
    id: control

    default property Item child: null

    // What the bar and the view have in common
    property string text
    property bool enableTapHandling: true // 240, 547
    property bool isFullScreen: {
        const platform = control.Theme.platform;
        return platform === Theme.IOS || platform === Theme.Android || platform === Theme.Fuchsia;
    }

    property var suggestions: []
    property var suggestionsBuilder: null
    property Component delegate: null
    property Component viewBuilder: null

    property Item viewLeading: null
    property list<Item> viewTrailing
    property string viewHintText: (control.child as SearchBar)?.placeholderText ?? "" // 1394
    property color viewBackgroundColor: inner.formExpressive && inner.formFullScreen ? control.Theme.colorScheme.surfaceContainerLow : control.Theme.colorScheme.surfaceContainerHigh // D 21, SB:1781
    property real viewElevation: inner.formExpressive ? 0 : 6 // D 24, SB:1750
    property color viewSideColor: "#00000000" // D 29
    property real viewSideWidth: 1 // flutter 3.47.9: painting/borders.dart:71
    property real viewRadius: inner.formFullScreen ? 0 : inner.formExpressive ? 12 : 28 // D 32-34, SB:1789
    property real viewBarPadding: 8 // D 46
    // Between the rectangle of a docked view and its surface, on every side
    property real viewPadding: 0
    // The height of the header; without one it is 72 in full screen and 56 docked (1271-1277,
    // D 18), with Material 3 Expressive the bar's
    property real headerHeight: NaN
    property font headerFont: control.Theme.textTheme.bodyLarge.font // D 37
    property color headerTextColor: control.Theme.colorScheme.onSurface // D 37
    property color headerHintColor: control.Theme.colorScheme.onSurfaceVariant // D 40
    property color dividerColor: control.Theme.colorScheme.outline // D 52
    // D 43
    readonly property SearchBarConstraints viewConstraints: SearchBarConstraints {
        maxWidth: Infinity
        minHeight: 240
    }
    // Whether a docked view is only as high as its suggestions, at least viewConstraints.minHeight
    // (D 49); with Material 3 Expressive it always is
    property bool shrinkWrap: false

    // Of the field in the view (textCapitalization and keyboardType, textInputAction)
    property int inputMethodHints: control.barItem?.inputMethodHints ?? Qt.ImhNoAutoUppercase
    property int enterKeyType: control.barItem?.EnterKey.type ?? Qt.EnterKeyDefault

    readonly property bool isOpen: inner.open
    readonly property SearchBar barItem: inner.shownChild as SearchBar
    // The suggestions of suggestionsBuilder, or suggestions without one
    readonly property var currentSuggestions: control.suggestionsBuilder !== null ? inner.answer : control.suggestions

    readonly property T.Popup popup: inner.popup
    readonly property Item viewItem: inner.view?.surfaceItem ?? null
    readonly property Item headerItem: inner.view?.header ?? null
    readonly property Item dividerItem: inner.view?.dividerItem ?? null
    readonly property Item suggestionsItem: inner.view?.listItem ?? null

    // The search was submitted, in the view or in the bar
    signal accepted
    // The text was changed by typing in the view
    signal textEdited

    // 606-644
    function openView(): void {
        if (inner.open || control.Window.window === null)
            return;
        // An app may open the view while it creates the page, before the anchor has its item: the
        // way open begins with that item's rectangle (795-796). Its place in a Column or a Layout
        // comes with the first frame (onAfterAnimating)
        inner.complete();
        if (inner.popup === null)
            inner.popup = popupComponent.createObject(control) as T.Popup;
        if (!inner.popup.visible) {
            inner.expressive = inner.levelExpressive;
            inner.fullScreen = control.isFullScreen;
        }
        // takes the focus from the bar, with which Qt ends a word that is being composed there
        // (6.11.3: qquickpopup.cpp:808-809, qquickdeliveryagent.cpp:456-459)
        inner.popup.open();
        // an app that hears of isOpen or text may have let the page go; so in the functions below
        if (MenuPanel.isAlive(control))
            inner.takeFocus();
    }

    // 646-651
    function closeView(selectedText: var): void {
        if (selectedText !== undefined && selectedText !== null) {
            // a word that is still being composed would come after the text: a field that is given
            // the text it has keeps the word (6.11.3: qquicktextinput.cpp:130-140)
            if (inner.view?.header.activeFocus || control.barItem?.activeFocus)
                ComposedText.commit();
            control.text = String(selectedText);
            if (!MenuPanel.isAlive(control))
                return;
            inner.spread(true);
        }
        if (inner.open)
            inner.popup.close();
    }

    // GestureDetector(onTap: _openView) (678-680) for assistive technology. A control says itself
    // what it is
    Accessible.role: Accessible.Button
    Accessible.name: control.viewHintText
    Accessible.ignored: !control.enableTapHandling || (inner.shownChild as T.Control) !== null || control.barItem !== null
    Accessible.onPressAction: {
        if (control.enabled && control.enableTapHandling)
            control.openView();
    }

    implicitWidth: inner.shownChild === null ? 0 : inner.fills ? inner.shownChild.implicitWidth : inner.shownChild.width
    implicitHeight: inner.shownChild === null ? 0 : inner.fills ? inner.shownChild.implicitHeight : inner.shownChild.height

    onChildChanged: inner.adopt()
    onTextChanged: inner.spread(false)

    Component.onCompleted: inner.complete()

    QtObject {
        id: inner

        property bool made: false
        // The child, or the bar that is made without one
        property Item shownChild: null
        property SearchBar madeBar: null
        // A child without a size that it asks for keeps its own
        readonly property bool fills: inner.shownChild !== null && (inner.shownChild.implicitWidth > 0 || inner.shownChild.implicitHeight > 0)

        readonly property bool levelExpressive: control.Theme.styleVariant === Theme.Material3Expressive
        // What the view opened with
        property bool expressive: false
        property bool fullScreen: false
        // Of the view that is there, or of the next one (the defaults of an open view, 1168-1171)
        readonly property bool formExpressive: inner.popup?.visible ? inner.expressive : inner.levelExpressive
        readonly property bool formFullScreen: inner.popup?.visible ? inner.fullScreen : control.isFullScreen

        property bool open: false
        property T.Popup popup: null
        property SearchViewContent view: null

        // The window, and where the anchor and the popup's parent lie in it
        readonly property Item overlay: control.T.Overlay.overlay
        readonly property size room: Qt.size(inner.overlay?.width ?? 0, inner.overlay?.height ?? 0)
        property point origin
        property rect anchorRect
        // No frame since the view opened: the source reads the rectangle after the layout
        property bool unplaced: false

        // Material 3: the value of the source's route animation, and which of the two curves it
        // goes along (SearchViewMotion)
        property real progress: 0
        property bool backwards: false
        readonly property real curved: SearchViewMotion.curved(inner.progress, inner.backwards)

        // Material 3 Expressive: the springs of the place of the field, and of the suggestions of
        // a docked view, made when a view of that level first opens. The value of the first is not
        // kept between 0 and 1 (SB:3482, 3657), its share is (SB:1252).
        property SpringMotion place: null
        property SpringMotion slide: null
        readonly property real value: inner.place?.value ?? 0
        readonly property real share: Math.max(0, Math.min(1, inner.value))
        // SB:1277: below that Compose has no expanded bar any more
        readonly property bool shown: !inner.expressive || inner.value > 0.02
        property real contentOpacity: 0
        // Whether the surface of a docked view's suggestions is there: from the moment it slides
        // in until it has slid out (AnimatedVisibility, SB:3411-3429)
        property bool listShown: false
        // They begin to slide with the next frame of the way
        property bool slideDue: false
        readonly property bool unfolded: inner.listShown || inner.slideDue || (inner.slide?.running ?? false)
        property int enterTime: 0
        property int exitTime: 0

        // Why the suggestions are asked for once
        property string askedText
        property bool asked: false
        property int callId: 0 // 1137-1141
        property var answer: []

        onRoomChanged: inner.windowResized()
        // SB:3408-3410: the suggestions of a docked view come a tenth of the way later
        onValueChanged: {
            if (!inner.expressive || inner.fullScreen)
                return;
            if (inner.slideDue)
                inner.slideOn();
            else if (inner.open && inner.value > 0.1 && !inner.listShown)
                inner.slideIn();
        }

        function complete(): void {
            if (inner.made)
                return;
            inner.made = true;
            inner.adopt();
        }

        function adopt(): void {
            if (!inner.made)
                return;
            const old = inner.shownChild;
            let item = control.child;
            if (item === null) {
                if (inner.madeBar === null)
                    inner.madeBar = barComponent.createObject(control) as SearchBar;
                item = inner.madeBar;
            }
            if (item === old)
                return;
            if (old !== null && old.parent === holder)
                old.parent = null;
            item.parent = holder;
            inner.shownChild = item;
            if (inner.fills) {
                item.x = Qt.binding(() => holder.room);
                item.y = Qt.binding(() => holder.room);
                item.width = Qt.binding(() => control.width);
                item.height = Qt.binding(() => control.height);
            } else {
                item.x = holder.room;
                item.y = holder.room;
            }
            // the text the anchor was given, or the one of its bar
            const bar = control.barItem;
            if (bar !== null && control.text === "")
                control.text = bar.text;
            if (MenuPanel.isAlive(control))
                inner.spread(false);
        }

        // The anchor's text to the bar and the view. A text that is set, and not typed, takes the
        // selection of the source's controller away; one that closeView() was given does also where
        // it is the same as before
        function spread(chosen: bool): void {
            for (const field of [control.barItem, inner.view?.header ?? null]) {
                if (field !== null && (chosen || field.text !== control.text))
                    inner.put(field, chosen);
            }
            inner.ask();
        }

        // 777-790
        function findAnchor(): void {
            if (inner.overlay === null)
                return;
            const at = control.mapToItem(inner.overlay, 0, 0);
            inner.anchorRect = Qt.rect(at.x, at.y, control.width, control.height);
            inner.origin = Qt.point(at.x, at.y);
        }

        // 570-577. A window that an on-screen keyboard makes lower has the size it had, for the
        // source (MediaQueryData.size). Where a platform has one, the window may change before the
        // keyboard says so: there the height alone counts for nothing. Elsewhere it is compared with
        // the one without a keyboard, NaN while that is not known.
        property real wholeWidth: 0
        property real wholeHeight: NaN
        function windowResized(): void {
            const width = inner.wholeWidth;
            const height = inner.wholeHeight;
            inner.keepRoom();
            if (!inner.open || inner.expressive || inner.fullScreen)
                return;
            const platform = control.Theme.platform;
            const phone = platform === Theme.IOS || platform === Theme.Android || platform === Theme.Fuchsia;
            if (inner.room.width !== width || (!phone && !isNaN(height) && inner.wholeHeight !== height))
                inner.popup.close();
        }

        function keepRoom(): void {
            inner.wholeWidth = inner.room.width;
            if (!InputMethod.visible)
                inner.wholeHeight = inner.room.height;
        }

        // The header has the focus, with the text and the selection of the bar
        function takeFocus(): void {
            const header = inner.view?.header ?? null;
            if (header === null)
                return;
            const bar = control.barItem;
            header.text = control.text;
            header.forceActiveFocus(Qt.PopupFocusReason);
            header.cursorPosition = header.length;
            if (bar !== null)
                inner.select(bar, header);
            inner.ask();
        }

        // A field that has the focus then selects the text on the desktops, and in every other case the
        // cursor goes behind it (flutter 3.47.9: widgets/editable_text.dart:4918-4927, 4961-4980,
        // 2116-2128). On purpose only for the text of closeView(): one that the app sets often comes
        // from a binding, in the middle of typing, and the next key would replace it
        function put(field: SearchBar, chosen: bool): void {
            const platform = control.Theme.platform;
            field.text = control.text;
            field.cursorPosition = field.length;
            if (chosen && field.activeFocus && (platform === Theme.MacOS || platform === Theme.Linux || platform === Theme.Windows))
                field.selectAll();
        }

        // The source's bar and header have one controller, and with it one selection, whose cursor is
        // at the end it was made to: select() has it at the greater one
        function select(from: SearchBar, to: SearchBar): void {
            if (from.text !== to.text)
                return;
            // while a field tells of an edit its selectionStart and selectionEnd are still those of
            // before it (6.11.3)
            if (from.selectedText === "") {
                to.cursorPosition = from.cursorPosition;
                return;
            }
            const backwards = from.cursorPosition === from.selectionStart;
            to.cursorPosition = backwards ? from.selectionEnd : from.selectionStart;
            to.moveCursorSelection(from.cursorPosition, TextInput.SelectCharacters);
        }

        // The scope of the anchor is unfocused after the view (807-815). A popup gives the focus back
        // to the item that had it unless another one has it by then: the anchor takes it for the way
        // back, on which no key does anything, and closed() drops it. An item that the app gave the
        // focus to, or a popup above the view, keeps it.
        function leaveFocus(): void {
            const has = control.Window.activeFocusItem;
            if (has === null || inner.contains(inner.popup.contentItem.parent, has) || inner.contains(has, control))
                control.forceActiveFocus(Qt.PopupFocusReason);
        }

        function contains(outer: Item, item: Item): bool {
            for (let above = item; above !== null; above = above.parent) {
                if (above === outer)
                    return true;
            }
            return false;
        }

        // The bar was tapped. After it has taken the focus, which it does after tapped()
        function barTapped(): void {
            if (control.enableTapHandling)
                Qt.callLater(control.openView);
        }

        function barEdited(): void {
            control.text = control.barItem.text;
            if (!MenuPanel.isAlive(control) || !control.enableTapHandling || inner.open)
                return;
            // a word that comes with a tap on it: the bar still has the focus and the cursor to
            // take with the tap, which the view has from it then, as in barTapped()
            if (ComposedText.isTapped())
                Qt.callLater(control.openView);
            else
                control.openView();
        }

        // The source's TextEditingValue.text, which has the composed word in it
        function textOf(field: SearchBar): string {
            const text = field.text;
            const at = field.cursorPosition;
            return field.preeditText === "" ? text : text.slice(0, at) + field.preeditText + text.slice(at);
        }

        // 1130-1146
        function ask(): void {
            const header = inner.view?.header ?? null;
            if (header === null || control.suggestionsBuilder === null)
                return;
            const text = inner.textOf(header);
            if (inner.asked && text === inner.askedText)
                return;
            inner.asked = true;
            inner.askedText = text;
            inner.callId += 1;
            const callId = inner.callId;
            const result = control.suggestionsBuilder(text);
            if (typeof result?.then !== "function") {
                inner.answered(callId, result);
                return;
            }
            // The anchor may be gone when the answer comes: self is an empty object then
            const self = inner;
            result.then(answer => self?.answered?.(callId, answer), error => self?.failed?.(callId, error));
        }

        function answered(callId: int, result: var): void {
            if (callId !== inner.callId || inner.view === null)
                return;
            // a copy: an app may keep its array and change it
            inner.answer = result?.length === undefined ? [] : Array.from(result);
        }

        function failed(callId: int, error: var): void {
            console.warn("SearchAnchor: the suggestions were rejected:", error);
        }

        // didPush() (793-800); in Material 3 Expressive animateToExpanded() (SB:1286-1298)
        function prepareShow(): void {
            inner.findAnchor();
            inner.unplaced = true;
            inner.wholeHeight = NaN;
            inner.keepRoom();
            inner.open = true;
            if (!MenuPanel.isAlive(control))
                return;
            if (!inner.expressive) {
                if (inner.progress === 0)
                    inner.backwards = false;
                return;
            }
            if (inner.place === null) {
                inner.place = SpringParts.motion.createObject(control) as SpringMotion;
                inner.slide = SpringParts.motion.createObject(control) as SpringMotion;
            }
            // SB:1418, 1462
            inner.place.stopAtEnd = false;
            inner.place.spring = inner.spring(inner.fullScreen ? Springs.FastSpatial : Springs.DefaultSpatial);
            inner.enterTime = Math.max(Durations.short1 + Durations.short2, inner.place.restTime(inner.place.value, 1, inner.place.velocity));
            inner.place.animateTo(1);
            contentFadeOut.stop();
            contentFadeIn.restart();
        }

        // didPop() (803-817); in Material 3 Expressive animateToCollapsed() (SB:1301-1316)
        function prepareHide(): void {
            inner.findAnchor();
            inner.open = false;
            if (!MenuPanel.isAlive(control))
                return;
            if (control.barItem !== null)
                inner.select(inner.view.header, control.barItem);
            inner.leaveFocus();
            if (!inner.expressive) {
                if (inner.progress === 1)
                    inner.backwards = true;
                return;
            }
            // SB:1419, 1463
            inner.place.stopAtEnd = true;
            inner.place.spring = inner.spring(Springs.FastSpatial);
            inner.exitTime = Math.max(1, inner.place.passTime(inner.place.value, 0, inner.place.velocity));
            inner.place.animateTo(0);
            if (inner.listShown)
                inner.slideOut();
            contentFadeIn.stop();
            contentFadeOut.restart();
        }

        function begin(): void {
            if (inner.expressive)
                return;
            run.from = inner.progress;
            run.duration = Math.round(SearchViewMotion.openDuration * (1 - inner.progress));
            run.restart();
        }

        // At the end of the way open, to the last digit
        function settle(): void {
            if (!inner.expressive) {
                run.stop();
                inner.progress = 1;
                return;
            }
            inner.place.value = 1;
            if (!inner.fullScreen) {
                inner.slideDue = false;
                inner.listShown = true;
                inner.slide.value = 0;
            }
            contentFadeIn.complete();
        }

        function closed(): void {
            control.focus = false;
            run.stop();
            inner.view = null;
            inner.progress = 0;
            inner.backwards = false;
            if (inner.place !== null) {
                inner.place.value = 0;
                inner.slide.value = 0;
            }
            inner.slideDue = false;
            inner.listShown = false;
            contentFadeOut.stop();
            inner.contentOpacity = 0;
            // the next view asks anew (1049-1053)
            inner.asked = false;
            inner.answer = [];
            inner.callId += 1;
        }

        function spring(role: int): springDescription {
            return Springs.spring(control.Theme.motionScheme, role);
        }

        // The suggestions come from half of the height that their surface has when it appears, a tenth
        // of the way in, and go half of the height it has when the way back begins (SB:3418-3429).
        // Where they turn round they go on from where they are. In Compose the visibility is
        // composed in one frame of the way (SB:3408-3417), and the slide counts its time from the
        // next: slideOn().
        function slideIn(): void {
            if (!inner.slide.running)
                inner.slide.value = -inner.view.listHeightAt(inner.value) / 2;
            inner.slideDue = true;
            inner.listShown = true;
        }

        function slideOut(): void {
            inner.slideDue = true;
            inner.listShown = false;
        }

        function slideOn(): void {
            inner.slide.spring = inner.spring(inner.listShown ? Springs.DefaultSpatial : Springs.FastSpatial);
            inner.slide.animateTo(inner.listShown ? 0 : -inner.view.listHeightAt(inner.value) / 2);
            inner.slideDue = false;
        }
    }

    NumberAnimation {
        id: run

        target: inner
        property: "progress"
        to: 1
    }

    // SB:3972-3982
    SequentialAnimation {
        id: contentFadeIn

        PauseAnimation {
            duration: Durations.short1
        }
        NumberAnimation {
            target: inner
            property: "contentOpacity"
            to: 1
            duration: Durations.short2
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Easings.standardAccelerate
        }
    }

    NumberAnimation {
        id: contentFadeOut

        target: inner
        property: "contentOpacity"
        to: 0
        duration: Durations.short2
        easing.type: Easing.BezierSpline
        easing.bezierCurve: Easings.standardDecelerate
    }

    // The child fades as one picture with the shadow it may have, a layer of an item that is larger
    // by room for it (ElevationShadow.qml: at most 7/3 of the elevation), as in SearchBar.qml
    Item {
        id: holder

        readonly property real room: Math.max(16, Math.ceil((control.barItem?.elevation ?? 0) * 7 / 3))

        x: -holder.room
        y: -holder.room
        width: control.width + 2 * holder.room
        height: control.height + 2 * holder.room
        // 668-673. With Material 3 Expressive the bar stays below the view (SB:283-304)
        opacity: !control.enabled && (inner.shownChild as T.Control) === null ? SearchViewMotion.disabledOpacity : inner.open && !inner.expressive ? 0 : 1
        layer.enabled: holder.opacity > 0 && holder.opacity < 1

        Behavior on opacity {
            NumberAnimation {
                duration: SearchViewMotion.anchorFadeDuration
            }
        }
    }

    // GestureDetector(onTap: _openView) (678-680): a tap that the child does not take
    TapHandler {
        enabled: control.enableTapHandling && control.barItem === null
        gesturePolicy: TapHandler.ReleaseWithinBounds
        grabPermissions: PointerHandler.ApprovesTakeOverByAnything
        onTapped: control.openView()
    }

    Connections {
        target: control.barItem

        function onTapped() {
            inner.barTapped();
        }

        function onTextEdited() {
            inner.barEdited();
        }

        function onTextChanged() {
            control.text = control.barItem.text;
        }

        function onAccepted() {
            control.accepted();
        }
    }

    Connections {
        target: inner.view?.header ?? null

        function onTextChanged() {
            control.text = inner.view.header.text;
        }

        function onPreeditTextChanged() {
            inner.ask();
        }
    }

    // What lies around the anchor may move it with nothing that tells it so: the popup, whose place
    // is counted from the anchor, keeps its own. An idle window has none of it.
    Connections {
        target: inner.popup?.visible ? control.Window.window : null

        function onAfterAnimating() {
            const at = control.mapToItem(inner.overlay, 0, 0);
            inner.origin = Qt.point(at.x, at.y);
            // Compose asks for the bar's place in every frame (SB:3777-3782); here all is laid out
            if (inner.expressive || inner.unplaced)
                inner.anchorRect = Qt.rect(at.x, at.y, control.width, control.height);
            inner.unplaced = false;
        }
    }

    // SearchAnchor.bar (1403-1437)
    Component {
        id: barComponent

        SearchBar {
            barPadding: 16
            placeholderText: control.viewHintText
            leading: Icon {
                name: "search"
            }
        }
    }

    Component {
        id: popupComponent

        T.Popup {
            id: popup

            // The place of the view's own item in the window
            readonly property rect place: inner.view?.place ?? Qt.rect(0, 0, 0, 0)

            parent: control
            x: popup.place.x - inner.origin.x
            y: popup.place.y - inner.origin.y
            width: popup.place.width
            height: popup.place.height
            padding: 0
            popupType: T.Popup.Item // docs/decisions/0010
            modal: true // 768: barrierDismissible
            focus: true
            closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnReleaseOutside

            onAboutToShow: inner.prepareShow()
            onAboutToHide: inner.prepareHide()
            onOpened: {
                inner.settle();
                // the list came with an opacity that grows (accessibility/fadedin.h)
                FadedIn.tell(popup.contentItem);
            }
            onClosed: inner.closed()

            enter: Transition {
                SequentialAnimation {
                    ScriptAction {
                        script: inner.begin()
                    }
                    PauseAnimation {
                        duration: inner.expressive ? inner.enterTime : Math.round(SearchViewMotion.openDuration * (1 - inner.progress))
                    }
                }
            }

            exit: Transition {
                SequentialAnimation {
                    ScriptAction {
                        script: run.stop()
                    }
                    NumberAnimation {
                        target: inner
                        property: "progress"
                        to: 0
                        duration: inner.expressive ? inner.exitTime : Math.round(SearchViewMotion.openDuration * inner.progress)
                    }
                }
            }

            // A view that closes takes no pointer
            Binding {
                target: popup.contentItem.parent
                property: "containmentMask"
                value: noPointer
                when: !inner.open
                restoreMode: Binding.RestoreBindingOrValue
            }

            NoPointer {
                id: noPointer
            }

            contentItem: Item {
                // The back key of Android: the template closes by Escape alone on some platforms
                Keys.onBackPressed: control.closeView()
                // An item in the overlay inherits nothing of the page
                LayoutMirroring.enabled: control.LayoutMirroring.enabled
                LayoutMirroring.childrenInherit: true

                Loader {
                    anchors.fill: parent
                    active: popup.visible
                    sourceComponent: contentComponent
                    onLoaded: inner.view = this.item as SearchViewContent
                }
            }

            // Transparent (765); with the docked view of Material 3 Expressive the scrim
            // (SB:806, 937, 1795-1797)
            T.Overlay.modal: DialogBarrier {
                dialog: popup
                barrierColor: inner.expressive && !inner.fullScreen ? Qt.rgba(control.Theme.colorScheme.scrim.r, control.Theme.colorScheme.scrim.g, control.Theme.colorScheme.scrim.b, 0.32) : "#00000000"
                driven: true
                share: inner.shown ? inner.share : 0
            }
        }
    }

    Component {
        id: contentComponent

        SearchViewContent {
            expressive: inner.expressive
            fullScreen: inner.fullScreen
            visible: inner.shown
            room: inner.room
            anchorRect: inner.anchorRect
            bar: control.barItem
            safeArea: Qt.rect(inner.overlay?.SafeArea.margins.left ?? 0, inner.overlay?.SafeArea.margins.top ?? 0, inner.overlay?.SafeArea.margins.right ?? 0, inner.overlay?.SafeArea.margins.bottom ?? 0)

            progress: inner.progress
            curved: inner.curved
            backwards: inner.backwards
            value: inner.value
            slide: inner.slide?.value ?? 0
            unfolded: inner.unfolded
            contentOpacity: inner.contentOpacity

            backgroundColor: control.viewBackgroundColor
            elevation: control.viewElevation
            sideColor: control.viewSideColor
            sideWidth: control.viewSideWidth
            radius: control.viewRadius
            viewPadding: control.viewPadding
            constraints: control.viewConstraints
            shrinkWrap: control.shrinkWrap
            headerHeight: control.headerHeight
            dividerColor: control.dividerColor

            suggestions: control.currentSuggestions
            delegate: control.delegate
            viewBuilder: control.viewBuilder
            leading: control.viewLeading
            trailing: control.viewTrailing

            enterKeyType: control.enterKeyType

            header.barPadding: control.viewBarPadding
            header.placeholderText: control.viewHintText
            header.font: control.headerFont
            header.color: control.headerTextColor
            header.placeholderTextColor: control.headerHintColor
            header.inputMethodHints: control.inputMethodHints

            onEdited: control.textEdited()
            onSubmitted: control.accepted()
            onCloseRequested: control.closeView()
        }
    }
}
