// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): a day of its CalendarDatePicker
// (calendar_date_picker.dart, _Day).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A day of a CalendarDatePicker. Not for apps. Short references: C calendar_date_picker.dart, G
// generated/date_picker_defaults_m3.g.dart.
//
// One day of the shown month is a stop of the Tab key, and the arrow keys go on from it
// (DatePickerPages); a tap gives no focus, as with an InkResponse of the source.
T.AbstractButton {
    id: control

    required property DatePickerPages pages
    // Its Julian day, and its number in the month
    required property int day
    required property int number

    readonly property CalendarDates dates: control.pages.dates
    readonly property bool selected: control.dates.selectedDay === control.day
    readonly property bool isToday: control.dates.today === control.day
    readonly property bool allowed: control.day >= control.dates.firstDay && control.day <= control.dates.lastDay && control.dates.allows(control.day, control.dates.selectableDayPredicate)
    // The hover of a mouse alone: a finger hovers what it lies on too (HoverSensor)
    readonly property bool mouseHovered: control.enabled && control.hovered && control.pages.mouseOver

    // G:70, with the scale of the grid (C:1286-1289)
    readonly property textStyle style: control.Theme.textTheme.bodyLarge.clampTextScale(control.pages.landscape ? 1.5 : 2)

    readonly property Rectangle circleItem: circle
    readonly property Label numberItem: label
    readonly property DatePickerSlot slot: slotLoader.item as DatePickerSlot
    // Whether what the picker itself shows is there
    readonly property bool plain: control.slot === null || control.slot.takesShown

    // Whether Space has pressed it and not a pointer (DatePickerInk)
    property bool pressedByKey: false

    // Whether its focus, when it had it last, was one to show
    property bool showedFocus: false

    enabled: control.allowed
    onVisualFocusChanged: {
        if (control.activeFocus)
            control.showedFocus = control.visualFocus;
    }
    onActiveFocusChanged: {
        if (!control.activeFocus)
            return;
        control.showedFocus = control.visualFocus;
        control.pages.dayFocused(control.day);
    }
    onEnabledChanged: {
        if (control.enabled)
            control.pages.dayEnabled();
        else
            control.pages.dayDisabled(control, control.showedFocus);
    }
    hoverEnabled: true
    focusPolicy: control.pages.tabDay === control.day ? Qt.TabFocus : Qt.NoFocus
    text: control.dates.numberText(control.number, control.dates.locale)
    // C:1437-1442
    padding: control.pages.landscape ? 0 : 4

    Accessible.role: Accessible.Button
    // C:1444-1451
    Accessible.name: control.text + ", " + control.dates.fullText(control.day, control.dates.locale) + (control.isToday ? ", " + qsTr("Today") : "")
    Accessible.selectable: true
    Accessible.selected: control.selected
    Accessible.checkable: tellsChecked.checkable
    Accessible.checked: tellsChecked.checked
    Accessible.onCheckableChanged: tellsChecked.keep(control.selected)
    Accessible.onCheckedChanged: tellsChecked.keep(control.selected)

    // flutter: widgets/app.dart:1265-1267, 1346-1348. A key that is held is one tap; its repeats
    // go nowhere, not to a dialog around the picker either.
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Space && !event.isAutoRepeat)
            control.pressedByKey = true;
        event.accepted = false;
    }
    Keys.onReturnPressed: event => control.press(event)
    Keys.onEnterPressed: event => control.press(event)

    function press(event: KeyEvent): void {
        if (!event.isAutoRepeat)
            control.click();
    }

    // A word still being composed is in a text field's text before the date is chosen
    // (textfield/composedtext.h)
    onReleased: ComposedText.commit()
    onDownChanged: {
        if (!control.down)
            control.pressedByKey = false;
    }
    onClicked: control.dates.chooseDay(control.day)

    TellsChecked {
        id: tellsChecked

        control: control
        selected: control.selected
    }

    background: DatePickerCell {
        id: cell

        readonly property colorScheme colors: control.Theme.colorScheme
        // G:73-81, 120-128
        readonly property color ownColor: control.isToday ? cell.colors.primary : cell.colors.onSurface

        control: control
        hovered: control.mouseHovered
        round: true
        overlayColor: control.selected ? cell.colors.onPrimary : cell.colors.onSurfaceVariant // G:93-117
        selected: control.selected
        disabled: !control.allowed
        fill: control.selected ? cell.colors.primary : "#00000000" // G:84-90, 131
        foreground: control.selected ? cell.colors.onPrimary : control.allowed ? cell.ownColor : Qt.rgba(cell.ownColor.r, cell.ownColor.g, cell.ownColor.b, 0.38)

        // CircleBorder (G:19), with the side of today in the color of the text (C:1383-1395, G:134)
        Rectangle {
            id: circle

            x: (parent.width - circle.width) / 2
            y: (parent.height - circle.height) / 2
            width: Math.min(parent.width, parent.height) - 2 * control.padding
            height: circle.width
            radius: circle.width / 2
            antialiasing: true
            visible: control.plain
            color: cell.shownFill
            border.width: control.isToday ? 1 : 0
            border.color: control.isToday ? cell.shownForeground : "#00000000"
        }
    }

    contentItem: Item {
        Label {
            id: label

            Accessible.ignored: true
            x: ((label.parent?.width ?? 0) - label.width) / 2
            y: ((label.parent?.height ?? 0) - label.height) / 2
            visible: control.plain
            text: control.text
            textFormat: Text.PlainText
            font: control.style.font
            lineHeight: control.style.pixelLineHeight
            color: cell.shownForeground
        }

        // dayBuilder (C:1398-1422)
        Loader {
            id: slotLoader

            anchors.fill: parent
            active: control.pages.dayDelegate !== null
            sourceComponent: DatePickerSlot {
                component: control.pages.dayDelegate
                shown: label
                values: ({
                        day: control.dates.dateOf(control.day),
                        selected: control.selected,
                        disabled: !control.allowed,
                        hovered: control.mouseHovered,
                        focused: control.visualFocus,
                        pressed: control.down
                    })
            }
        }
    }
}
