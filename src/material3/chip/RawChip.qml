// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its RawChip (chip.dart), which all its chips are.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// What the chips are made of, the source's RawChip: Chip, ActionChip, ChoiceChip, FilterChip
// and InputChip are this with other defaults. Not for apps: an app uses one of the five, whose
// files say which of the properties below are theirs. A type sets
// - defaults: the colors and the elevations for the chip's states, whether it is a chip that is
//   selected or not, and whether it takes a tap (ChipDefaults.qml),
// - checkable, whether a tap toggles it.
// One that may take no tap is a PassiveChip.
// The reference C below is chip.dart.
//
// From Qt: text is the label (the source's label, a Text), checked is the source's selected and
// clicked() its onPressed. The four paddings are the source's padding, 8 on each side
// (generated/chip_defaults_m3.g.dart:53, and the same in the other four); an app may set them.
//
// avatar is the source's avatar: an item of any kind before the label, which the chip makes
// its child and puts in the middle of a square as high as the label's line. An Icon gets the
// size and the color of the chip's icon theme, 18 and the iconColor of its defaults.
// showCheckmark is whether a selected chip shows the check mark, which has the avatar's place:
// without an avatar the chip grows by that square while it is selected, over an avatar the
// check mark is drawn on a scrim (C:2152-2171). tooltip is the source's tooltip: a Tooltip with
// that message around the chip (C:1421-1423), which a mouse resting on the chip or a long press
// of a finger shows (Tooltip.qml), and the chip's description for assistive technology, or its
// name while the chip has no text. One that takes no tap has none.
//
// deletable is whether the chip can be deleted: the source's chip with onDeleted (C:994). QML
// does not tell whether an app handles a signal, so it is a property, as ListTile.interactive.
// Such a chip has a delete icon after its label, deleteIcon by its name as Icon has it, the
// source's Icons.clear at 18 (filter_chip.dart:261), and the end of the chip is a button of
// its own: a tap in the last 28 inside the padding and in the padding after them, at any
// height, tells deleted() and neither toggles nor clicks the chip (C:1886-1909, 2377-2414;
// chiplayout.h). What the app does then is its own, as in the source. The Tab key reaches the
// delete button after the chip, and Space, Return and Enter delete there.
// deleteButtonTooltipMessage is the message of the tooltip of that button, "Delete"
// (material_localizations.dart:1086), and its name for assistive technology; with an empty
// message the button has no tooltip and is named "Delete". The slot of the icon opens and
// closes over 150 ms when deletable changes, and the icon fades with it (C:1229-1237,
// 1439-1443). A disabled chip keeps the icon, cannot be deleted (C:1297) and shows no tooltip
// of the delete button (C:1290).
//
// The control is the tap target and the background the container: where the theme pads tap
// targets (Theme.tapTargetSize) the control is at least Theme.minInteractiveDimension high and
// wide, changed by the visual density, and the container lies in its middle (C:1468-1483). The
// container is 32 high, less or more by half of the density's vertical adjustment (C:38,
// 1947), and 1 more on every side: the room of the side, which the source keeps around the
// content also where the side is transparent (chiplayout.h). It is as wide as the label with 8
// to each side and the padding; the label's 8 become 4 as the text scale goes to 2
// (generated/chip_defaults_m3.g.dart:64-72). A chip that is given a size never stretches its
// container: the source's Material is in a Center (C:1480-1483), which hands the size it was
// given on as the most the Material may have (flutter 3.47.9:
// rendering/shifted_box.dart:484-491), so the container is as large as it wants to be, in the
// middle of the control, and where the control is smaller, as large as the control (C:1959,
// 2071). A chip that is given less width than it wants cuts its label; one that is given less
// height keeps its content where it was. A chip without a text is a square (see the deviations
// below).
//
// The colors are the defaults' for the chip's state. The label's color, the fill and the check
// mark's color change at once with the state; the slot of the check mark and the check mark
// itself move (chipmotion.h), and the side goes or comes over 75 ms (ChipContainer.qml).
//
// The elevation is the defaults' pressElevation while a pointer taps the chip, from the tap
// down to the tap or its cancelling, which is the control's down under a pointer
// (C:1003-1004, 1080-1111, 1386), and their elevation otherwise. The keyboard activates the
// chip without a tap down (ink_well.dart:921-932), and a disabled chip cannot be tapped
// (C:997-1004). The color of the shadow is that of the defaults for a chip that is not
// selected; for a selected one the defaults name none, so it is the Material's own, the
// scheme's shadow (C:1338-1341, 1387; material.dart:459-460). Both take 75 ms
// (ChipContainer.qml).
//
// For assistive technology a chip that takes a tap is a button, and one that is selectable a
// button that is selected or not, with the label as its name (C:1484-1496); see
// accessibility/TellsChecked.qml for what the platforms hear. The source says of every chip
// whether it is selected, here only one that a tap selects or that is selected does. A chip without a text is named by
// its tooltip, which is then not its description as well, as an IconButton
// (buttons/IconButton.qml): on iOS an element without a name, a value and a description is
// none. The delete button is a button of its own in it, named by its tooltip (C:2449-2453;
// ChipDeleteButton.qml).
//
// Parts, read-only, for measuring and tests: background is the container, labelItem the line
// of the label, avatarItem the item given as avatar, checkmarkItem the square of the check
// mark and deleteIconItem the square of the delete icon, the last three null while there is
// none. The control itself is the tap target. contentItem is the room inside the paddings,
// in which the parts are placed from the container's corner. deleteButtonItem is the delete
// button, null while the chip cannot be deleted: the strip that takes its taps, and what a
// test or the comparison hovers, focuses and presses.
//
// Known deviations from the source: the focused state is the control's visualFocus, the
// focus the keyboard gave, where the source takes any focus (ink_well.dart:1200); there a
// tap gives none, here a click can. Space shows the pressed state while it is held; Return
// and Enter click without a press image, where the source's InkWell starts a splash on
// ActivateIntent (ink_well.dart:924). A chip that is wider than its container, one narrower
// than the padded tap target or one that was given more width, takes a press beside its
// container too, where the source takes it only above and below (C:1550-1571). The splash
// of a chip with a tooltip begins with the press of a finger, where the source's begins
// 100 ms later or with the lift: its tap competes with the tooltip's long press until the
// tap's deadline (flutter 3.47.9: widgets/raw_tooltip.dart:632-650, gestures/tap.dart:212),
// as NavigationDestination.qml ports it for a destination; the elevation of the press
// begins with them.
// A delete button that is taken away is gone at once and takes no tap while its icon fades.
// With a mouse on the delete button of a chip that has a tooltip both tooltips are hovered,
// where the source shows the delete button's only (Tooltip.qml). On iOS, Qt's bridge lists
// the children of an element before the element, so VoiceOver may read the "Delete" of a
// chip before the chip; not yet checked on a device.
// A chip without a text has no label and no room for one, where the source keeps the
// label's padding around an empty label (C:1946-1948): its container is a square as high as
// the source's container, with the slot of the avatar in its middle, left to right and
// right to left (chiplayout.h). The padding adds nothing to the square's width. A selected
// chip shows the check mark there and does not grow, also without an avatar, where the
// source's grows by the slot (C:1864-1868); without an avatar and a check mark the square is
// empty. The tap target pads it as any chip, the square in its middle. One that can be deleted
// is no square: the slots of the avatar and of the delete icon lie side by side between the
// paddings. It changes to that form in one step when it becomes deletable where its
// horizontal and vertical paddings differ or the density is not 0, and one without an avatar
// is narrower than its square while the delete icon's slot opens; its delete button's strip
// then takes a little less than half of it (C:2403-2413). The name of such a chip is its
// tooltip, or the Accessible.name an app gives it, which wins over the tooltip. See also
// PassiveChip.qml, ChipContent.qml and ChipDeleteButton.qml.
//
// Not ported: a label that is no text and a delete icon that is no icon; labelStyle,
// labelPadding, side, shape and the color overrides, deleteIconColor among them;
// visualDensity and materialTapTargetSize of the chip (the Theme has both); iconTheme,
// checkmarkColor, avatarBorder and the box constraints of the slots; chipAnimationStyle,
// ChipTheme, clipBehavior, mouseCursor, focusNode and autofocus.
T.Button {
    id: control

    // What the type is, and the colors and the elevations of the chip's states
    required property ChipDefaults defaults
    // Whether a mouse over the chip is watched. Not for apps: PassiveChip binds it.
    property alias sensesHover: sensor.enabled

    // The source's avatar: an item of any kind before the label (see above)
    property Item avatar: null
    // Whether a selected chip shows the check mark (generated/chip_defaults_m3.g.dart:15)
    property bool showCheckmark: true
    // The message of the chip's tooltip; empty: none
    property string tooltip
    // Whether the chip can be deleted: the source's chip with onDeleted (C:994)
    property bool deletable: false
    // The name of the delete icon (filter_chip.dart:261)
    property string deleteIcon: "clear"
    // The message of the delete button's tooltip, and its name for assistive technology
    // (C:1287-1289; material_localizations.dart:1086); empty: no tooltip, and the name is
    // "Delete"
    property string deleteButtonTooltipMessage: qsTr("Delete")

    // The parts, for measuring and tests
    readonly property Item labelItem: content.labelItem
    readonly property Item avatarItem: control.avatar
    readonly property Item checkmarkItem: content.checkmarkItem
    readonly property Item deleteIconItem: content.deleteIconItem
    // The delete button, for tests and the comparison
    readonly property Item deleteButtonItem: deleteButton.item as Item

    // The delete button was tapped or clicked: the source's onDeleted (C:1297)
    signal deleted

    // Return and Enter click a chip that takes a tap (the source's ActivateIntent, flutter
    // 3.47.9: widgets/app.dart:1265-1267, 1346-1348, chosen at 1392-1403), and toggle it, which
    // comes from the template, as Space does
    function activate(): void {
        if (control.defaults.interactive)
            control.click();
    }

    // Whether a key is one with which the template clicks (Space, and Select where the platform
    // has it) and the chip takes no tap (PassiveChip.qml): it comes from an item in the chip
    // then, or an app gave the chip the focus
    function keepsFromTemplate(key: int): bool {
        return !control.defaults.interactive && (key === Qt.Key_Space || key === Qt.Key_Select);
    }

    implicitWidth: geometry.implicitWidth
    implicitHeight: geometry.implicitHeight
    leftInset: geometry.horizontalInset
    rightInset: geometry.horizontalInset
    topInset: geometry.verticalInset
    bottomInset: geometry.verticalInset
    // padding (generated/chip_defaults_m3.g.dart:53)
    leftPadding: 8
    rightPadding: 8
    topPadding: 8
    bottomPadding: 8
    // labelStyle (generated/chip_defaults_m3.g.dart:24)
    font: control.Theme.textTheme.labelLarge.font

    // A chip is a button that is selected or not, as the source's Semantics says
    // (C:1484-1496), not a check box, which Qt Quick Controls makes of every checkable
    // button; see IconButton.qml for what the platforms make of it.
    Accessible.role: Accessible.Button
    // The label, or the tooltip of a chip without one (see above)
    Accessible.name: control.text !== "" ? control.text : control.tooltip
    Accessible.selected: control.checked
    // iOS alone is told by Qt that it is selected, the other platforms that it is checked,
    // and the template writes its own over both (accessibility/TellsChecked.qml)
    Accessible.checkable: tellsChecked.checkable
    Accessible.checked: tellsChecked.checked
    Accessible.onCheckableChanged: tellsChecked.keep(control.checked)
    Accessible.onCheckedChanged: tellsChecked.keep(control.checked)

    // The keyboard gives the focus, a tap or a click does not, as in the source, whose
    // InkWell takes none (C:1392-1398). So a text field keeps it, and the on-screen keyboard
    // stays. The template takes it on every platform but macOS (Qt 6.11.3:
    // qquickabstractbutton.cpp:101-105).
    focusPolicy: Qt.TabFocus
    // A word still being composed is in a text field's text before clicked() and toggled()
    // (textfield/composedtext.h)
    onReleased: ComposedText.commit()
    onPressedChanged: {
        if (!control.pressed && control.checkable)
            ComposedText.commit();
    }

    Keys.onReturnPressed: control.activate()
    Keys.onEnterPressed: control.activate()
    // Space presses it, and the splash of that press begins in the container's middle
    // (ChipInk.qml)
    Keys.onPressed: event => {
        if (control.defaults.interactive && event.key === Qt.Key_Space && !event.isAutoRepeat)
            press.key = true;
        event.accepted = control.keepsFromTemplate(event.key);
    }
    onDownChanged: {
        if (!control.down)
            press.key = false;
    }
    onWidthChanged: geometry.measure()
    onImplicitWidthChanged: geometry.measure()
    Component.onCompleted: geometry.measure()

    QtObject {
        id: press

        // Space pressed the control, not a pointer
        property bool key: false
        // The source's isTapping: between the tap down of a pointer and the tap or its
        // cancelling, on a chip that can be tapped (C:997-1004, 1080-1111)
        readonly property bool tapping: control.enabled && control.down && !press.key
    }

    TellsChecked {
        id: tellsChecked

        objectName: "tellsChecked"
        control: control
        selected: control.checked
        checkable: control.defaults.tellsSelection && Qt.platform.os !== "ios"
    }

    QtObject {
        id: geometry

        // VisualDensity.baseSizeAdjustment (C:1469-1470)
        readonly property point densityAdjustment: control.Theme.visualDensity.baseSizeAdjustment
        // The smallest tap target (C:1471-1479), with kMinInteractiveDimension
        // (constants.dart:27)
        readonly property bool padded: control.Theme.tapTargetSize === Theme.Padded
        readonly property real minimumTapWidth: geometry.padded ? Math.max(0, control.Theme.minInteractiveDimension + geometry.densityAdjustment.x) : 0
        readonly property real minimumTapHeight: geometry.padded ? Math.max(0, control.Theme.minInteractiveDimension + geometry.densityAdjustment.y) : 0

        // The size of the control: the container, or the tap target around it (C:1480-1483)
        readonly property real implicitWidth: Math.max(content.containerWidth, geometry.minimumTapWidth)
        readonly property real implicitHeight: Math.max(content.containerHeight, geometry.minimumTapHeight)

        // The container: as large as it wants to be and at most as large as the control,
        // whatever size that was given (C:1480-1483, 1959, 2071; flutter 3.47.9:
        // rendering/shifted_box.dart:484-491)
        readonly property real containerWidth: Math.min(content.containerWidth, control.width)
        readonly property real containerHeight: Math.min(content.containerHeight, control.height)
        // What the container is moved in from each side of the control: it is centered
        // (C:1482)
        readonly property real horizontalInset: Math.max(0, (control.width - geometry.containerWidth) / 2)
        readonly property real verticalInset: Math.max(0, (control.height - geometry.containerHeight) / 2)
        // Whether the control is given less width than the container wants; less by a hair
        // of a layout's arithmetic is not less. Asked of the control's own implicit width
        // first, which changes together with its width: while a slot opens, the width the
        // container wants is ahead of both for a moment, and the label of a chip that
        // follows its implicit width would be cut and laid out again within one change.
        // Set by measure() and not bound: a binding that reads the control's implicit width
        // while the chip is made loops.
        property bool givenLess: false
        // The width the container may have then
        readonly property real availableWidth: geometry.givenLess ? control.width : Number.POSITIVE_INFINITY

        function measure(): void {
            geometry.givenLess = control.width < control.implicitWidth - 0.01 && control.width < content.containerWidth - 0.01;
        }
    }

    contentItem: ChipContent {
        id: content

        text: control.text
        font: control.font
        lineHeight: control.Theme.textTheme.labelLarge.pixelLineHeightFor(control.font.pixelSize)
        selected: control.defaults.selected
        selectable: control.defaults.selectable
        interactive: control.defaults.active
        mirrored: control.mirrored
        avatar: control.avatar
        showCheckmark: control.showCheckmark
        deletable: control.deletable
        deleteIcon: control.deleteIcon
        labelColor: control.defaults.labelColor
        iconColor: control.defaults.iconColor
        checkmarkColor: control.defaults.iconColor
        deleteIconColor: control.defaults.deleteIconColor
        // the container's corner, seen from the content item
        containerX: control.leftInset - control.leftPadding
        containerY: control.topInset - control.topPadding
        availableWidth: geometry.availableWidth
        leftPadding: control.leftPadding
        topPadding: control.topPadding
        rightPadding: control.rightPadding
        bottomPadding: control.bottomPadding
        densityDy: geometry.densityAdjustment.y
        // the label's font size as it is drawn by 14 (generated/
        // chip_defaults_m3.g.dart:65-66): the style's size is 14
        // in every text theme (typography.h), times the text scale
        fontSizeRatio: control.Theme.textTheme.labelLarge.fontSize * control.Theme.textScale / 14
        onContainerWidthChanged: geometry.measure()
    }

    // The hover of a mouse, never that of a finger, on every platform; the control's own
    // hovered (and hoverEnabled) is not used
    HoverSensor {
        id: sensor
    }

    // The Tooltip around the chip's content, only of a chip with onPressed or onSelected
    // (C:1421-1423), which a disabled chip of most types does not have (ChipDefaults.qml);
    // the description only beside a text, which is then the name (see above)
    AttachedTooltip {
        target: control
        message: control.defaults.interactive && (control.enabled || control.defaults.tooltipWhileDisabled) ? control.tooltip : ""
        excludeFromSemantics: control.text === ""
    }

    // The delete button, over the content, while the chip can be deleted: the strip at the
    // chip's end in which a tap is its own, at any height of the chip (C:1550-1571,
    // 1886-1909; chiplayout.h)
    Loader {
        id: deleteButton

        x: control.leftInset + content.deleteButtonX
        z: 1
        width: content.deleteButtonWidth
        height: control.height
        active: control.deletable

        sourceComponent: ChipDeleteButton {
            alone: !control.defaults.interactive
            tooltip: control.deleteButtonTooltipMessage
            name: control.deleteButtonTooltipMessage !== "" ? control.deleteButtonTooltipMessage : qsTr("Delete")
            onClicked: control.deleted()
        }
    }

    background: ChipContainer {
        control: control
        hovered: sensor.hovered
        interactive: control.defaults.interactive
        keyPress: press.key
        deleteButton: deleteButton.item as ChipDeleteButton
        deleteIconRect: content.deleteIconRect
        fillColor: control.defaults.fillColor
        sideColor: control.defaults.sideColor
        elevation: press.tapping ? control.defaults.pressElevation : control.defaults.elevation
        shadowColor: control.defaults.shadowColor
    }
}
