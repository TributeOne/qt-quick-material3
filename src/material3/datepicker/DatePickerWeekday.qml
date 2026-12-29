// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the name of a weekday of its
// CalendarDatePicker (calendar_date_picker.dart, _DayPicker).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The name of a weekday above the days of a CalendarDatePicker. Not for apps. It is nothing that is
// told: a day says its weekday itself (calendar_date_picker.dart:1218-1222).
Item {
    id: root

    required property DatePickerPages pages
    required property int column

    readonly property Label nameItem: label
    readonly property DatePickerSlot slot: slotLoader.item as DatePickerSlot
    // generated/date_picker_defaults_m3.g.dart:67, with the scale of the grid
    // (calendar_date_picker.dart:1286-1289)
    readonly property textStyle style: root.Theme.textTheme.bodyLarge.clampTextScale(root.pages.landscape ? 1.5 : 2)

    Label {
        id: label

        Accessible.ignored: true
        x: ((label.parent?.width ?? 0) - label.width) / 2
        y: ((label.parent?.height ?? 0) - label.height) / 2
        visible: root.slot === null || root.slot.takesShown
        text: root.pages.dates.weekdayText(root.column, root.pages.dates.locale)
        textFormat: Text.PlainText
        font: root.style.font
        lineHeight: root.style.pixelLineHeight
        color: root.Theme.colorScheme.onSurface
    }

    // weekdayBuilder (calendar_date_picker.dart:1202-1216)
    Loader {
        id: slotLoader

        anchors.fill: parent
        active: root.pages.weekdayDelegate !== null
        sourceComponent: DatePickerSlot {
            component: root.pages.weekdayDelegate
            shown: label
            values: ({
                    weekday: root.pages.dates.weekdayAt(root.column, root.pages.dates.locale)
                })
        }
    }
}
