// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its SearchBar (search_anchor.dart) with the defaults of
// Material 3 (generated/search_bar_defaults_m3.g.dart), and the TextField it holds
// (text_field.dart) with the InputDecoration it gives it (input_decorator.dart). Values of the
// Flutter framework (https://github.com/flutter/flutter) are read in its version 3.47.9, except
// the one rule of the focus by the tab key, which is the style's TextField's and was read in the
// version 3.41.7 (TextField.qml).
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which springs of the motion scheme fade the hint, from
// Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/internal/TextFieldImpl.kt, the text field that its
// search bar holds). Copyright 2022 The Android Open Source Project. Used under the Apache
// License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A bar in the shape of a pill to type a search into: the source's SearchBar
// (search_anchor.dart:1538), an extra type of this style (docs/decisions/0015) on the template
// TextField. The search view that opens from it is SearchAnchor's.
//
//     SearchBar {
//         width: parent.width
//         placeholderText: qsTr("Search")
//         EnterKey.type: Qt.EnterKeySearch
//         onAccepted: model.search(text)
//
//         leading: Icon {
//             name: "search"
//         }
//         trailing: [
//             IconButton {
//                 icon.name: "more_vert"
//                 text: qsTr("More")
//             }
//         ]
//     }
//
// The bar is the text field: what Qt's TextField has works on it and keeps its name. text is the
// text of the source's controller, placeholderText its hintText (search_anchor.dart:1588,
// :1944), accepted() its onSubmitted (:1614, :1940), textEdited() its onChanged (:1610, :1939),
// inputMethodHints its keyboardType (:1715, :1960) and the attached EnterKey.type its
// textInputAction (:1710, :1959); readOnly, enabled and focus are its readOnly, enabled and
// autoFocus. As in the style's TextField the field draws its own cursor and selection, shows the
// style's handles, toolbar and magnifier of a selection with Theme.StyleControls, gives up the
// focus when something else is pressed, and keeps its line in view (TextField.qml).
//
// leading is the item before the text, typically an Icon or an IconButton (:1593), trailing the
// items after it, in a row, not more than two (:1601). The bar makes them its children and places
// them; they keep their size, and each stands in the vertical middle (the Row's
// CrossAxisAlignment.center, flutter: widgets/basic.dart:5312). An Icon or an IconButton held
// directly gets the bar's icon color, onSurface in leading and onSurfaceVariant in trailing, as
// the source's IconTheme around them gives it (search_anchor.dart:1878-1891; an IconButton takes
// it as its foreground, icon_button.dart:1190-1205, a PopupMenuButton as its icon color,
// popup_menu.dart:1831); an icon's own color wins (flutter: widgets/icon.dart:294).
//
// The layout is the source's row (search_anchor.dart:1921-1971): 8 from the bar's start, leading,
// 8, the text, 8, the trailing items, 8 from the end (barPadding,
// generated/search_bar_defaults_m3.g.dart:53-54, given twice: around the row and around the
// text). The text is bodyLarge's line in the vertical middle of the bar: the source's field is
// dense, without a border and without a content padding (search_anchor.dart:1949-1955), so it is
// exactly as high as its line at every density (input_decorator.dart:1137-1149, :1163-1170), and
// the row centers it. The hint lies where the text is.
//
// Its size follows constraints, the source's BoxConstraints around the bar (a ConstrainedBox,
// search_anchor.dart:1616-1623, :1894-1895), by default at least 360 and at most 800 wide and at
// least 56 high (generated/search_bar_defaults_m3.g.dart:67-68), set as constraints.minWidth,
// constraints.maxWidth, constraints.minHeight and constraints.maxHeight. The bar asks for
// maxWidth, the most they allow, which its row takes where there is room (flutter:
// widgets/basic.dart:5311). It is as high as the highest of the text's line and the items in
// the slots, but at least minHeight and at most maxHeight (flutter: rendering/flex.dart:45), and
// the row keeps everything in its vertical middle: with constraints.minHeight: 48 the line of 24
// begins at 12. A minHeight above maxHeight is taken as the source's release build takes it
// (SearchBarConstraints.qml): the bar is minHeight high where its content is lower, else
// maxHeight, and a minWidth above maxWidth is the width it asks for.
//
// The Tab key goes through the bar in the order of the source's row (search_anchor.dart:
// 1923-1970), which its app traverses in reading order (flutter: widgets/app.dart:1834-1835,
// widgets/focus_traversal.dart:1541-1566): what in leading takes the focus, the text, what in
// trailing takes it; Shift+Tab goes back. The InkWell takes no focus (search_anchor.dart:1910).
// Qt's chain visits a parent before its children (Item.activeFocusOnTab), and the items in the
// slots are the bar's children: so the bar itself is no stop of the chain (its activeFocusOnTab
// is false, not for apps), and an item of its own between the leading slot and the trailing row
// is, which gives the bar the focus with the reason it got. The Tab key in the text goes on from
// that item, after an app's own handling of the key, as on Qt's TextField: a Keys handler of the
// app's on the bar that accepts Tab, or its KeyNavigation.tab or backtab, keeps the key
// (keyPressed()). An app that sets activeFocusOnTab back to true gets Qt's own chain, in which
// the bar comes before its slots; while it is enabled the bar stays a stop either way.
//
// The surface is surfaceContainerHigh (backgroundColor, :18-19) in the shape of a stadium
// (:48-50), at the elevation 6 (:22) with a shadow in the scheme's shadow (shadowColor, :25) and
// no tint (:28-29). The text is bodyLarge in onSurface, the hint bodyLarge in onSurfaceVariant
// (:56-64); a disabled bar keeps these colors and is shown at 38 % as a whole
// (search_anchor.dart:51, :1896-1897).
//
// The ink is the source's InkWell over the whole surface (search_anchor.dart:1906-1920): a mouse
// over the bar lays onSurface at 8 % over it, a press onSurface at 10 % with the ripple, in the
// stadium (generated/search_bar_defaults_m3.g.dart:31-44); the focus shows nothing, the InkWell
// takes none (search_anchor.dart:1910). A press on the text's line shows no ink: it is the
// TextField's, which wins it over the InkWell around it (the reference's pressed picture of a
// press on the text is the one at rest); a press beside the line, on a leading Icon or in the
// padding, is the InkWell's. A tap anywhere on the bar, however long it is held, is tapped(), the
// source's onTap (:1604, :1912-1917, :1935-1936), and gives the field the focus. A press that an
// item in a slot takes (an IconButton) is that item's: the bar shows no press and takes no focus.
//
// For assistive technology the bar is one element, the editable text of a search
// (Accessible.searchEdit; Semantics(inputType: SemanticsInputType.search),
// search_anchor.dart:1930-1931; the InkWell is no element, :1911). Its name is the hint while the
// hint shows (input_decorator.dart:2386-2398), as in the style's TextField; an app's own
// Accessible.name replaces it. A button in a slot is an element of its own.
//
// Parts, for measurement and tests: background is the container, an item that is exactly the box
// of the surface. The surface and its shadow are drawn inside it, in a larger item that is a
// layer while the bar fades, as in Menu.qml: a layer is drawn into the bounds of its own item,
// so the surface itself could not hold its shadow. leadingItem is the item in leading,
// trailingItem the row of the trailing items, inputItem the line the text is edited in, hintItem
// the line of the hint, selectionItem, startHandleItem and endHandleItem as in TextField; null
// while there is no such part.
//
// Differences from the source:
// - A press beside the text, on a leading Icon or in the padding, places the cursor at the
//   nearest end of the text, as a press on the text does: the template's input is the whole bar.
//   In the source such a tap only gives the focus, and the cursor stays where it was.
// - While the bar is disabled the surface and its shadow fade as one picture, the text, the hint
//   and the items in the slots each over it. The source fades the whole bar as one picture
//   (Opacity, search_anchor.dart:1896-1897); the template's text cannot be put into the
//   picture of its own background. Where a letter lies over the surface it is mixed with the
//   faded surface instead of with what is behind the bar: at 38 % a quarter of the difference
//   between the two.
// - The bar does not keep the width between constraints.minWidth and constraints.maxWidth: it
//   takes the width it is given, as every item in Qt Quick does, and only asks for maxWidth.
//   Where maxWidth has no end, it asks for minWidth: the source's row takes the width of its
//   parent there, which an item in Qt Quick does not know. An item in a slot that is higher
//   than maxHeight keeps its height and stands out of the bar in the middle, where the source
//   gives it at most maxHeight.
// - At the end of the chain the Tab key in the text goes on to the first stop of the window,
//   Shift+Tab to the last, also in a window inside another one (a child window, or one in
//   QWidget::createWindowContainer()), where Qt's own step from a stop hands the focus to the
//   parent window (Qt 6.11.3: qquickitem.cpp, QQuickItemPrivate::focusNextPrev()). An item's
//   next stop in QML always wraps (Item.nextItemInFocusChain()), and Qt has no public way to
//   hand the focus to the parent window.
// - Those of the style's TextField (TextField.qml) that concern its text.
//
// Not ported: the controller and the focus node (Qt's text and focus are the bar's own);
// onTapOutside (releaseFocusOnPressOutside, as in TextField), surfaceTintColor, overlayColor,
// side, shape, textStyle and hintStyle as properties (the font and the colors are Qt's font,
// color and placeholderTextColor), textCapitalization, contextMenuBuilder, smartDashesType,
// smartQuotesType, SearchBarTheme, an icon theme that an app sets around the bar
// (search_anchor.dart:1868-1875), and the 200 ms in which the source's Material goes over to
// another elevation (material.dart:205).
T.TextField {
    id: control

    // The item before the text (search_anchor.dart:1593)
    property Item leading: null
    // The items after the text, in a row (search_anchor.dart:1601)
    property list<Item> trailing
    // generated/search_bar_defaults_m3.g.dart:22
    property real elevation: 6
    // The padding around the row and around the text at the start and at the end, the source's
    // padding (search_anchor.dart:1921-1929), by default
    // generated/search_bar_defaults_m3.g.dart:53-54
    property real barPadding: 8
    // The limits of the bar's size, the source's BoxConstraints (search_anchor.dart:1623), by
    // default generated/search_bar_defaults_m3.g.dart:67-68. Set as constraints.minHeight and
    // the like.
    readonly property SearchBarConstraints constraints: SearchBarConstraints {}
    // generated/search_bar_defaults_m3.g.dart:18-19
    property color backgroundColor: control.Theme.colorScheme.surfaceContainerHigh
    // generated/search_bar_defaults_m3.g.dart:25
    property color shadowColor: control.Theme.colorScheme.shadow
    // text_field.dart:312
    property real cursorWidth: 2
    // The color scheme's primary (app.dart:966-967, text_field.dart:1638)
    property color cursorColor: control.Theme.colorScheme.primary
    // What stays free above and below the line when the bar brings it into view
    // (search_anchor.dart:1567, :1961), as in TextField
    property real scrollPadding: 20
    // Whether the bar brings its line into view, as in TextField
    property bool revealEnabled: true
    // Whether the bar gives up the focus when something else in the window is pressed, as in
    // TextField (the source's default onTapOutside, search_anchor.dart:1937)
    property bool releaseFocusOnPressOutside: true

    readonly property Item leadingItem: control.leading
    readonly property Item trailingItem: control.trailing.length > 0 ? trailingRow : null
    // The line the text is edited in: between the paddings, as high as the style's line
    readonly property Item inputItem: inputBox
    // The line of the hint, while the bar has one
    readonly property Item hintItem: control.placeholderText !== "" ? hintLine : null
    // The highlight of the selection, as far as it lies in the input
    readonly property Item selectionItem: selectionBox.visible ? selectionBox : null
    // As in TextField
    readonly property Item startHandleItem: handles.startHandleItem
    readonly property Item endHandleItem: handles.endHandleItem
    // Not for apps, as in TextField
    readonly property alias selectionHandles: handles

    // The bar was tapped, anywhere but on an item in a slot that takes the press (the source's
    // onTap, search_anchor.dart:1604)
    signal tapped
    // The Share button of the selection's toolbar was pressed, as in TextField
    signal shareRequested(string text)

    // Makes the leading item the child of its slot, and lets go of one it replaces
    function adoptLeading(): void {
        const old = geometry.adoptedLeading;
        if (old !== null && old !== control.leading && old.parent === leadingSlot) {
            old.parent = null;
            geometry.untint(old);
        }
        const item = control.leading;
        if (item !== null && item !== old) {
            item.parent = leadingSlot;
            item.x = 0;
            item.y = 0;
            geometry.tint(item, true);
        }
        geometry.adoptedLeading = item;
    }

    // Makes the trailing items the children of the row, in their order. One that is in its place
    // stays there: Qt's Row hides an item while it has no size, and one that is taken out of it
    // meanwhile and put in again is never shown (AppBar.qml, adoptActions())
    function adoptTrailing(): void {
        for (let i = 0; i < geometry.adoptedTrailing.length; ++i) {
            const old = geometry.adoptedTrailing[i] as Item;
            if (old.parent === trailingRow && control.trailing.indexOf(old) < 0) {
                old.parent = null;
                geometry.untint(old);
            }
        }
        let inPlace = true;
        for (let i = 0; i < control.trailing.length; ++i) {
            const item = control.trailing[i] as Item;
            inPlace = inPlace && trailingRow.children[i] === item;
            if (inPlace)
                continue;
            // behind the others
            item.parent = null;
            item.parent = trailingRow;
            geometry.centerInRow(item);
            geometry.tint(item, false);
        }
        geometry.adoptedTrailing = control.trailing;
        // the row's size at once, which the paddings and the height follow, and not with the
        // next polish
        trailingRow.forceLayout();
    }

    // Tab and Shift+Tab in the text go on from its stop between the slots; not for apps.
    // Connected to the bar's Keys when the bar is complete, after an app's Keys handlers on the
    // bar, which so come first, as an app's handling comes before Qt's own step (Qt 6.11.3:
    // qquickitem.cpp, QQuickItemPrivate::deliverKeyEvent()): Keys emits pressed only for a key
    // that no handler of its own signal (onTabPressed) accepted (QQuickKeysAttached::
    // keyPressed()), and calls the handlers of pressed in the order in which they were
    // connected. A key that an app's handler accepted, or that an app's KeyNavigation.tab or
    // backtab takes, stays theirs. A modifier other than Shift is not for the chain, as in Qt's
    // own. Only while the bar itself has the focus: the key in an item in a slot comes here too,
    // and its stop is in the chain already. While an app makes the bar itself a stop, Qt's own
    // step goes on from the bar.
    function keyPressed(event: KeyEvent): void {
        if (event.accepted || (event.key !== Qt.Key_Tab && event.key !== Qt.Key_Backtab))
            return;
        if (!control.activeFocus || control.activeFocusOnTab || (event.modifiers & (Qt.ControlModifier | Qt.AltModifier)))
            return;
        if ((event.key === Qt.Key_Tab ? control.KeyNavigation.tab : control.KeyNavigation.backtab) !== null)
            return;
        const forward = event.key === Qt.Key_Tab && !(event.modifiers & Qt.ShiftModifier);
        const next = tabStop.nextItemInFocusChain(forward);
        if (next === null || next === tabStop)
            return;
        event.accepted = true;
        next.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason);
    }

    // As wide as the constraints allow, as high as the row within them (the row's size within
    // its constraints, flutter: rendering/flex.dart:45, :1298-1306), see above
    implicitWidth: control.constraints.constrainWidth(Number.isFinite(control.constraints.maxWidth) ? control.constraints.maxWidth : control.constraints.minWidth)
    implicitHeight: control.constraints.constrainHeight(Math.max(leadingSlot.height, trailingRow.height, geometry.lineHeight))

    leftPadding: geometry.mirrored ? geometry.endInset : geometry.startInset
    // In a mirrored layout the text ends before the room the source keeps for the cursor at the
    // right (flutter: rendering/editable.dart:25, :1279, :2279), as in TextField; the hint does not
    rightPadding: geometry.mirrored ? geometry.startInset + control.cursorWidth + 1 : geometry.endInset
    // The text stands at the top of the line, with the letters in its middle, as in TextField
    topPadding: geometry.inputTop + inputBox.leading
    // The box of the text reaches down to the end of the bar, so that the template does not
    // scroll the text up (TextField.qml)
    bottomPadding: 0

    // generated/search_bar_defaults_m3.g.dart:57-58; the color stays in a disabled bar, which is
    // faded as a whole (search_anchor.dart:1942: the style is the field's, over its disabled one)
    font: control.Theme.textTheme.bodyLarge.font
    color: control.Theme.colorScheme.onSurface
    // generated/search_bar_defaults_m3.g.dart:62-63 (search_anchor.dart:1946)
    placeholderTextColor: control.Theme.colorScheme.onSurfaceVariant
    selectionColor: "transparent"
    selectedTextColor: control.color
    verticalAlignment: TextInput.AlignTop
    // TextAlign.start, by the layout and not by the letters: Qt turns the side round in a
    // mirrored layout
    horizontalAlignment: TextInput.AlignLeft
    // textCapitalization none (generated/search_bar_defaults_m3.g.dart:71): the keyboard begins
    // with small letters, as in TextField (text_field.dart:279)
    inputMethodHints: Qt.ImhNoAutoUppercase
    // _kDisableSearchBarOpacity (search_anchor.dart:51, :1896-1897)
    opacity: control.enabled ? 1 : 0.38

    // The text's stop of the Tab key is tabStop, see above; true gives back Qt's own chain
    activeFocusOnTab: false

    Accessible.searchEdit: true
    Accessible.name: geometry.hintShown ? control.placeholderText : ""

    onLeadingChanged: control.adoptLeading()
    onTrailingChanged: control.adoptTrailing()
    Component.onCompleted: {
        control.adoptLeading();
        control.adoptTrailing();
        geometry.made = true;
        // a word that is tapped or held while it is being composed (composedtext.h)
        ComposedText.keepWord(control);
        // after an app's handlers, see keyPressed()
        control.Keys.pressed.connect(control.keyPressed);
    }

    // As in TextField: the whole text is selected when the focus comes by the tab key on macOS,
    // Linux and Windows (flutter 3.41.7:
    // packages/flutter/lib/src/widgets/editable_text.dart:2106-2119, :4776-4794)
    onActiveFocusChanged: {
        geometry.changed(1);
        // only the bar with the focus has one
        if (control.activeFocus) {
            inputBox.caretReveal = revealComponent.createObject(control) as CaretReveal;
        } else if (inputBox.caretReveal !== null) {
            // at once, it goes only later: two that follow one input stop each other
            inputBox.caretReveal.input = null;
            inputBox.caretReveal.destroy();
            inputBox.caretReveal = null;
        }
        if (!control.activeFocus || (control.focusReason !== Qt.TabFocusReason && control.focusReason !== Qt.BacktabFocusReason))
            return;
        const platform = control.Theme.platform;
        if (platform === Theme.MacOS || platform === Theme.Linux || platform === Theme.Windows)
            control.selectAll();
    }

    cursorDelegate: TextFieldCursor {
        // the display text is named, since the input lays its text out again silently
        function placeOf(cursor: rect, text: string): rect {
            return cursor;
        }

        place: placeOf(control.cursorRectangle, control.displayText)
        position: control.cursorPosition
        shown: control.cursorVisible && !control.readOnly && control.selectionStart === control.selectionEnd
        start: control.leftPadding
        cursorWidth: control.cursorWidth
        color: control.cursorColor
        lineHeight: inputBox.height
        leading: inputBox.leading
        floating: handles.floatingState
        nearFloating: handles.floatingNearCaret
    }

    // The container: the box of the surface. The surface and its shadow are one picture, a layer
    // of an item that is larger than the surface by room for the shadow (ElevationShadow.qml: at
    // most 7/3 of the elevation), while the bar is faded: the shadow is also drawn under the
    // surface and would show through it otherwise (as in Menu.qml). A layer is drawn into the
    // bounds of its own item, so the surface's own could not hold the shadow.
    background: Item {
        Item {
            id: picture

            readonly property real room: Math.ceil(control.elevation * 7 / 3)

            anchors.fill: parent
            anchors.margins: -picture.room
            layer.enabled: control.opacity < 1

            // material.dart:915-920 with the elevation and the shadow color above
            ElevationShadow {
                anchors.fill: parent
                anchors.margins: picture.room
                radius: Shapes.full // StadiumBorder, generated/search_bar_defaults_m3.g.dart:49-50
                elevation: control.elevation
                color: control.shadowColor
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: picture.room
                radius: height / 2 // StadiumBorder, generated/search_bar_defaults_m3.g.dart:49-50
                color: control.backgroundColor

                // The InkWell's overlay color (generated/search_bar_defaults_m3.g.dart:31-44):
                // onSurface at 8 % hovered and 10 % pressed, also for the splash
                // (ink_well.dart:1132-1135); none focused, and the InkWell has no focus
                // (search_anchor.dart:1910). In the stadium (:1919).
                StateLayer {
                    id: ink

                    anchors.fill: parent
                    radius: Shapes.full
                    color: control.Theme.colorScheme.onSurface
                    hoverOpacity: 0.08
                    focusOpacity: 0
                    pressedOpacity: 0.1
                    hovered: sensor.hovered
                    pressed: geometry.inkPressed
                    pressX: geometry.inkPress.x
                    pressY: geometry.inkPress.y
                }
            }
        }
    }

    // What the bar knows and the Items do not show, not for apps
    QtObject {
        id: geometry

        readonly property bool mirrored: control.LayoutMirroring.enabled
        // Where the text begins and ends, from the start and from the end: the padding around
        // the row, the slot, and the padding around the text (search_anchor.dart:1921-1929)
        readonly property real startInset: 2 * control.barPadding + leadingSlot.width
        readonly property real endInset: 2 * control.barPadding + trailingRow.width
        // The line of bodyLarge, 24, and the same multiple for a font size of the app's
        // (generated/typography_defaults_m3.g.dart:135, :138; textleading.h)
        readonly property real lineHeight: control.Theme.textTheme.bodyLarge.pixelLineHeightFor(control.font.pixelSize)
        // The top of the line: in the vertical middle (see above)
        readonly property real inputTop: (control.height - geometry.lineHeight) / 2
        // Text that is being composed is text (the source has it in the field's value)
        readonly property bool empty: control.length === 0 && control.preeditText === ""

        // Material 3 Expressive (docs/decisions/0032). The source's search bar has no form of
        // that level. The placeholder of the text field in Compose's search bar has the
        // opacity 1 with the focus and in an empty field, and 0 in a field without the focus
        // that has a text; it goes there by the slow effects spring of the motion scheme when
        // a field without the focus is emptied or an empty one gets the focus, and by the
        // fast one otherwise, and it is not shown at all while the field has a text (compose
        // material3: internal/TextFieldImpl.kt:127-132, 186-190, 2046-2071). Here, when the
        // bar's theme has that level at the moment its text comes or goes or its focus
        // changes, the hint's opacity is that spring's (hintSpring), with the numbers of
        // Springs for Theme.motionScheme, from what is shown and with the velocity it has,
        // kept between 0 and 1, in the place of the 20 ms. So a bar without the focus that
        // is emptied gets its hint slowly, and one with the focus has it back at once, where
        // the source's fades in. A theme that goes back to Material 3 while the spring is on
        // its way leaves it the hint until it rests; then the 20 ms have it again. Nothing
        // else of the bar moves by the motion scheme: its way into the search view is the
        // SearchAnchor's, and the colors and the place under a list that scrolls are those of
        // Compose's AppBarWithSearch, an app bar of the plain level (compose material3:
        // SearchBar.kt:341-590, 2822-2935), and not its search bar's. The spring is made with
        // the first change of that level (SpringParts); a bar of Material 3 has none.
        property SpringMotion hintSpring: null
        property bool sprung: false
        // the 20 ms are off, a moment before and after the spring has the hint
        property bool loose: false
        // the bar has been made: what it is made with is no change
        property bool made: false

        // Compose's InputPhase: 0 focused, 1 without the focus and empty, 2 without it and
        // not empty
        function phaseOf(focused: bool, empty: bool): int {
            return focused ? 0 : empty ? 1 : 2;
        }

        // The focus (told 1) or whether the bar is empty (told 2) has changed
        function changed(told: int) {
            if (!geometry.made)
                return;
            if (control.Theme.styleVariant !== Theme.Material3Expressive) {
                if (!geometry.sprung)
                    return;
                if (!geometry.hintSpring.running) {
                    // the 20 ms first, so that they take what is shown
                    geometry.loose = false;
                    geometry.sprung = false;
                    return;
                }
            }
            const focused = control.activeFocus;
            const now = geometry.phaseOf(focused, geometry.empty);
            const before = told === 1 ? geometry.phaseOf(!focused, geometry.empty) : geometry.phaseOf(focused, !geometry.empty);
            const end = now === 2 ? 0 : 1;
            if (geometry.hintSpring === null)
                geometry.hintSpring = SpringParts.motion.createObject(control) as SpringMotion;
            const spring = geometry.hintSpring;
            if (!geometry.sprung) {
                // The hint of a bar that had a text was not shown: it has the opacity of the
                // phase before, and one that is still not shown that of its end
                spring.value = !geometry.empty ? end : told === 2 ? (before === 2 ? 0 : 1) : hintLine.opacity;
                geometry.loose = true;
                geometry.sprung = true;
            }
            if (spring.running ? spring.target === end : spring.value === end)
                return;
            const slow = (before === 1 && now === 0) || (before === 2 && now === 1);
            spring.spring = Springs.spring(control.Theme.motionScheme, slow ? Springs.SlowEffects : Springs.FastEffects);
            spring.animateTo(end);
        }

        onEmptyChanged: geometry.changed(2)
        // The hint is there while the field is empty (input_decorator.dart:2388)
        readonly property bool hintShown: control.placeholderText !== "" && geometry.empty
        // Whether the ink shows a press, and where it began. Set when the press begins, the
        // place first: a TapHandler tells of a finger's press before its point has the new
        // place, so a binding on the point would give the state layer the last press's place.
        property bool inkPressed: false
        property point inkPress
        // The icon themes of the slots (search_anchor.dart:1878-1891)
        readonly property color leadingIconColor: control.Theme.colorScheme.onSurface
        readonly property color trailingIconColor: control.Theme.colorScheme.onSurfaceVariant
        // The items the bar has made its children, to let go of them when they are replaced
        property Item adoptedLeading: null
        property list<Item> adoptedTrailing

        // Color.withOpacity keeps 8 bits of the opacity (flutter: dart:ui painting.dart:347)
        function withOpacity(color: color, opacity: real): color {
            return Qt.rgba(color.r, color.g, color.b, Math.round(255 * opacity) / 255);
        }

        // Whether a press at the point is on the text's line, the box of the source's
        // TextField, which takes it from the InkWell around it: no ink there (the reference
        // search_bar/hint at pressed-0150). The hover is the InkWell's over the field too.
        function onInput(at: point): bool {
            return at.x >= inputBox.x && at.x < inputBox.x + inputBox.width && at.y >= inputBox.y && at.y < inputBox.y + inputBox.height;
        }

        // CrossAxisAlignment.center of the row (flutter: widgets/basic.dart:5312), by the
        // item's parent and no id, see leadingSlot
        function centerInRow(item: Item): void {
            item.y = Qt.binding(() => item.parent ? (item.parent.height - item.height) / 2 : 0);
        }

        // Gives an Icon or an IconButton the icon theme of its slot
        function tint(item: Item, inLeading: bool): void {
            const icon = item as Icon;
            if (icon !== null) {
                geometry.tintIcon(icon, inLeading);
                return;
            }
            // A PopupMenuButton's icon is the icon theme's color (popup_menu.dart:1831), which
            // it has as its color while the app gave it none (AppBar.qml, hasDefaultColor())
            const menuButton = item as PopupMenuButton;
            if (menuButton !== null) {
                if (Qt.colorEqual(menuButton.color, geometry.defaultMenuColor(menuButton)))
                    geometry.colorMenuButton(menuButton, inLeading);
                return;
            }
            const button = item as IconButton;
            if (button !== null)
                geometry.tintButton(button, inLeading);
        }

        // By themselves, since Qt compiles no function with another one in it
        function tintIcon(icon: Icon, inLeading: bool): void {
            icon.themeColor = Qt.binding(() => inLeading ? geometry.leadingIconColor : geometry.trailingIconColor);
        }

        // The theme's icon color, the PopupMenuButton's own (PopupMenuButton.qml)
        function defaultMenuColor(button: PopupMenuButton): color {
            return button.Theme.dark ? "#ffffff" : "#dd000000";
        }

        function uncolorMenuButton(button: PopupMenuButton): void {
            button.color = Qt.binding(() => geometry.defaultMenuColor(button));
        }

        function colorMenuButton(button: PopupMenuButton, inLeading: bool): void {
            button.color = Qt.binding(() => inLeading ? geometry.leadingIconColor : geometry.trailingIconColor);
        }

        function tintButton(button: IconButton, inLeading: bool): void {
            button.themeColor = Qt.binding(() => inLeading ? geometry.leadingIconColor : geometry.trailingIconColor);
        }

        // An item that left the bar has no icon theme any more; a PopupMenuButton that has the
        // color of a slot gets its own back
        function untint(item: Item): void {
            const icon = item as Icon;
            if (icon !== null)
                icon.themeColor = "transparent";
            const menuButton = item as PopupMenuButton;
            if (menuButton !== null && (Qt.colorEqual(menuButton.color, geometry.leadingIconColor) || Qt.colorEqual(menuButton.color, geometry.trailingIconColor)))
                geometry.uncolorMenuButton(menuButton);
            const button = item as IconButton;
            if (button !== null)
                button.themeColor = "transparent";
        }
    }

    // The hover that is shown is a mouse's, never a finger's (HoverSensor.qml)
    HoverSensor {
        id: sensor
    }

    // A tap anywhere on the bar, of any pointer (search_anchor.dart:1912-1917): it does not take
    // the press from the input, which places the cursor and selects as in TextField, or from an
    // item in a slot, which takes it first
    TapHandler {
        id: inkTap

        // A tap however long it is held: the InkWell has no onLongPress
        // (search_anchor.dart:1906-1920), so its tap has no time limit; Qt's limit of a tap is the
        // long press, which 0 turns off
        longPressThreshold: 0

        onTapped: {
            ink.confirm();
            control.tapped();
            if (!control.activeFocus)
                control.forceActiveFocus(Qt.MouseFocusReason);
        }
        onCanceled: ink.cancel()
        onPressedChanged: {
            if (inkTap.pressed) {
                // read when the press begins, see geometry.inkPress
                const at = inkTap.point.pressPosition;
                geometry.inkPress = at;
                geometry.inkPressed = !geometry.onInput(at);
            } else {
                geometry.inkPressed = false;
            }
        }
    }

    // As in TextField: no selection UI of the platform with the style's controls
    // (editorhints.h)
    EditorHints {
        target: control
        hints: control.Theme.selectionControls === Theme.StyleControls ? Qt.ImhNoEditMenu | Qt.ImhNoTextHandles : 0
    }

    // As in TextField: the taps and long presses of a finger or a stylus, for the style's handles
    TapHandler {
        id: tap

        enabled: handles.gestures
        acceptedDevices: PointerDevice.TouchScreen | PointerDevice.Stylus
        // kLongPressTimeout (flutter: gestures/constants.dart:29)
        longPressThreshold: 0.5

        onTapped: handles.tapped(tap.point.position, tap.tapCount)
        onLongPressed: handles.longPressed(tap.point.position)
        onPressedChanged: {
            // the finger of a long press that is held is the handles' (LongPressDrag)
            if (!tap.pressed && !handles.longPressHeld)
                handles.released();
        }
    }

    // As in TextField: a secondary click of a mouse or a touchpad, for the style's toolbar or menu
    // of a selection
    TapHandler {
        id: secondaryTap

        enabled: handles.styleControls
        acceptedButtons: Qt.RightButton
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad

        onTapped: handles.secondaryClicked(secondaryTap.point.pressPosition)
    }

    TapHandler {
        id: mouseTap

        enabled: handles.toolbarShowing
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad

        onPressedChanged: {
            if (mouseTap.pressed)
                handles.mousePressed();
        }
        onTapped: handles.mouseClicked()
    }

    TextSelectionHandles {
        id: handles

        input: control
        fieldHeight: control.height
        viewport: inputBox
        caretReveal: inputBox.caretReveal
        lineHeight: inputBox.height
        leading: inputBox.leading
        cursorColor: control.cursorColor
        cursorWidth: control.cursorWidth

        onShareRequested: text => control.shareRequested(text)
    }

    Component {
        id: revealComponent

        CaretReveal {
            // The source's caret: as high as the line, on iOS and macOS 2 higher, half of it on
            // either side (TextFieldCursor.qml)
            readonly property real extra: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS ? 1 : 0

            input: control
            caretRectangle: Qt.rect(control.cursorRectangle.x, inputBox.y - extra, 1, inputBox.height + 2 * extra)
            scrollPadding: control.scrollPadding
            revealEnabled: control.revealEnabled
        }
    }

    Component {
        id: outsideComponent

        PressOutside {
            field: control
            sparesFingers: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.Android || control.Theme.platform === Theme.Fuchsia
        }
    }

    FontMetrics {
        id: metrics

        font: control.font
    }

    // The slot of the leading item, 8 from the start, in the vertical middle
    // (search_anchor.dart:1922-1926)
    Item {
        id: leadingSlot

        x: geometry.mirrored ? control.width - control.barPadding - leadingSlot.width : control.barPadding
        y: (control.height - leadingSlot.height) / 2
        // The item at its origin. The slot asks its own children and not the bar's properties:
        // the bindings run again while an item leaves a bar that is being destroyed, when the
        // bar's ids are null.
        width: leadingSlot.childrenRect.width
        height: leadingSlot.childrenRect.height
    }

    // The text's stop of the Tab key: after the leading slot and before the trailing row in the
    // order of the children, which the chain follows, see above. It gives the bar the focus with
    // the reason it got it with. It draws nothing and is no element for assistive technology.
    T.Control {
        id: tabStop

        // What Qt asks of a stop where the system keeps the Tab key to text fields (a setting of
        // macOS): a text that can be edited (Qt 6.11.0: qquickitem.cpp,
        // QQuickItemPrivate::canAcceptTabFocus()), as the bar's
        readonly property bool readOnly: control.readOnly
        readonly property string text: control.text

        // none while an app makes the bar itself a stop, see above
        focusPolicy: control.activeFocusOnTab ? Qt.NoFocus : Qt.TabFocus
        Accessible.ignored: true

        onActiveFocusChanged: {
            if (tabStop.activeFocus)
                control.forceActiveFocus(tabStop.focusReason);
        }
    }

    // The trailing items after the text, 8 from the end (search_anchor.dart:1922, :1969); in a
    // mirrored layout the first one is nearest to the text, as in the source's row
    Row {
        id: trailingRow

        LayoutMirroring.enabled: geometry.mirrored
        x: geometry.mirrored ? control.barPadding : control.width - control.barPadding - trailingRow.width
        y: (control.height - trailingRow.height) / 2
    }

    // The hint, where the input is (input_decorator.dart:1572-1574), while the field is empty,
    // fading in and out (input_decorator.dart:2388-2395), one line with an ellipsis
    // (text_field.dart:1248-1249, input_decorator.dart:2382-2386); as in TextFieldDecoration.qml
    Text {
        id: hintLine

        Accessible.ignored: true
        x: control.leftPadding
        y: geometry.inputTop
        width: inputBox.width
        visible: control.placeholderText !== "" && geometry.empty && hintLine.opacity > 0
        // TextAlign.start, by the layout and not by the letters. Qt turns the side round itself
        // where the text inherits the mirroring.
        horizontalAlignment: geometry.mirrored && !hintLine.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        opacity: geometry.sprung ? Math.max(0, Math.min(1, geometry.hintSpring.value)) : geometry.empty ? 1 : 0
        text: control.placeholderText
        textFormat: Text.PlainText
        elide: Text.ElideRight
        maximumLineCount: 1
        font: control.font
        lineHeightMode: Text.FixedHeight
        lineHeight: geometry.lineHeight
        topPadding: TextLeading.topPadding(hintLine.font, hintLine.lineHeight, hintLine.verticalAlignment)
        bottomPadding: TextLeading.bottomPadding(hintLine.font, hintLine.lineHeight, hintLine.verticalAlignment)
        color: control.placeholderTextColor

        Behavior on opacity {
            enabled: !geometry.loose

            NumberAnimation {
                // _kHintFadeTransitionDuration (input_decorator.dart:65) along _kTransitionCurve
                // (input_decorator.dart:43), Curves.fastOutSlowIn, which is Easings.legacy
                duration: 20
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Easings.legacy
            }
        }
    }

    // Has no part in what is drawn: the box of the input's line, as in TextField
    Item {
        id: inputBox

        // what the line has above the letters: half of what it is higher than the font
        readonly property real leading: (geometry.lineHeight - (metrics.ascent + metrics.descent)) / 2
        // what keeps the line in view while the bar has the focus, else null
        property CaretReveal caretReveal: null
        // what watches for a press elsewhere, likewise
        property PressOutside pressOutside: null

        readonly property bool watched: control.activeFocus && control.releaseFocusOnPressOutside

        onWatchedChanged: {
            if (inputBox.watched) {
                inputBox.pressOutside = outsideComponent.createObject(control) as PressOutside;
            } else if (inputBox.pressOutside !== null) {
                // at once, it goes only later
                inputBox.pressOutside.field = null;
                inputBox.pressOutside.destroy();
                inputBox.pressOutside = null;
            }
        }

        x: control.leftPadding
        y: geometry.inputTop
        width: Math.max(0, control.width - geometry.startInset - geometry.endInset)
        height: geometry.lineHeight
        baselineOffset: control.baselineOffset - inputBox.y
    }

    // The highlight of the selection, as in TextField: the primary color at 40 %
    // (app.dart:964-965), behind the text and above the surface, only while the bar has the
    // focus (text_field.dart:1750-1751)
    Rectangle {
        id: selectionBox

        // What it depends on beyond the two ends of the selection is named, since the template's
        // positions follow the text and how far it is scrolled silently
        readonly property rect box: selectionBox.boxOf(control.selectionStart, control.selectionEnd, control.displayText, control.contentWidth, control.cursorRectangle)

        // From the top of the letters to the bottom of the line (TextField.qml, boxOf())
        function boxOf(selectionStart: int, selectionEnd: int, text: string, contentWidth: real, cursor: rect): rect {
            const start = control.positionToRectangle(selectionStart).x;
            const end = control.positionToRectangle(selectionEnd).x;
            const left = Math.max(inputBox.x, control.leftPadding + Math.min(start, end));
            const right = Math.min(inputBox.x + inputBox.width, control.leftPadding + Math.max(start, end));
            return Qt.rect(left, inputBox.y + inputBox.leading, Math.max(0, right - left), inputBox.height - inputBox.leading);
        }

        z: -0.5
        visible: control.activeFocus && control.selectionStart !== control.selectionEnd
        x: selectionBox.box.x
        y: selectionBox.box.y
        width: selectionBox.box.width
        height: selectionBox.box.height
        color: geometry.withOpacity(control.Theme.colorScheme.primary, 0.4)
    }
}
