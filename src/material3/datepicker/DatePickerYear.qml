// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): a year of its YearPicker
// (calendar_date_picker.dart, _YearPickerState._buildYearItem).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A year of a YearPicker. Not for apps. Short references: C calendar_date_picker.dart, G
// generated/date_picker_defaults_m3.g.dart.
//
// The ink fills the cell and lies below the shape of the year (C:1695-1733), so on the selected
// year it is seen beside the shape. It has the color of a year that is not selected everywhere:
// the source gives all years one statesController, which says selected only when the last year that
// was built is (C:1587, 1726-1730).
T.AbstractButton {
    id: control

    required property CalendarYears years
    required property int year
    required property bool mouseOver
    // Whether it is the year that the Tab key comes to
    required property bool isTabStop

    // Where a parent in C++ deletes the picker, its years go before the list: a contentItem is made
    // last (T.Control defers it), and children go in the order they were made in
    readonly property bool selected: control.years?.selectedYear === control.year
    readonly property bool isCurrent: control.years?.currentYear === control.year
    readonly property bool allowed: control.year >= (control.years?.firstYear ?? 0) && control.year <= (control.years?.lastYear ?? 0)
    readonly property bool mouseHovered: control.enabled && control.hovered && control.mouseOver
    // C:1640-1651
    readonly property real textScale: Math.min(control.Theme.textScale, 3)

    readonly property Rectangle shapeItem: shape
    readonly property Label yearItem: label

    // Whether Space has pressed it and not a pointer (DatePickerInk)
    property bool pressedByKey: false

    enabled: control.allowed
    hoverEnabled: true
    focusPolicy: control.isTabStop ? Qt.TabFocus : Qt.NoFocus
    text: control.years?.numberText(control.year, control.years.locale) ?? ""

    Accessible.role: Accessible.Button
    Accessible.name: control.text
    Accessible.selectable: true
    Accessible.selected: control.selected
    Accessible.checkable: tellsChecked.checkable
    Accessible.checked: tellsChecked.checked
    Accessible.onCheckableChanged: tellsChecked.keep(control.selected)
    Accessible.onCheckedChanged: tellsChecked.keep(control.selected)

    // As on a day (DatePickerDay)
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

    onReleased: ComposedText.commit()
    onDownChanged: {
        if (!control.down)
            control.pressedByKey = false;
    }

    TellsChecked {
        id: tellsChecked

        control: control
        selected: control.selected
    }

    background: DatePickerCell {
        id: cell

        readonly property colorScheme colors: control.Theme.colorScheme
        // G:120-128, 140-148
        readonly property color ownColor: control.isCurrent ? cell.colors.primary : cell.colors.onSurfaceVariant

        control: control
        hovered: control.mouseHovered
        overlayColor: cell.colors.onSurfaceVariant // G:173-181
        selected: control.selected
        disabled: !control.allowed
        fill: control.selected ? cell.colors.primary : "#00000000" // G:151-157
        foreground: control.selected ? cell.colors.onPrimary : control.allowed ? cell.ownColor : Qt.rgba(cell.ownColor.r, cell.ownColor.g, cell.ownColor.b, 0.38)
    }

    contentItem: Item {
        // StadiumBorder (G:20), with the side of the current year in the color of the text
        // (C:1678-1689)
        Rectangle {
            id: shape

            x: (parent.width - shape.width) / 2
            y: (parent.height - shape.height) / 2
            // it is no larger than its room, as a Container in a Center
            width: Math.min(72 * control.textScale, parent.width)
            height: Math.min(36 * control.textScale, parent.height)
            radius: Math.min(shape.width, shape.height) / 2
            antialiasing: true
            color: cell.shownFill
            border.width: control.isCurrent ? 1 : 0
            border.color: control.isCurrent ? cell.shownForeground : "#00000000"
        }

        Label {
            id: label

            Accessible.ignored: true
            x: (parent.width - label.width) / 2
            y: (parent.height - label.height) / 2
            text: control.text
            textFormat: Text.PlainText
            // G:137
            font: control.Theme.textTheme.bodyLarge.font
            lineHeight: control.Theme.textTheme.bodyLarge.pixelLineHeight
            color: cell.shownForeground
        }
    }
}
