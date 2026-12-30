// SPDX-License-Identifier: BSD-3-Clause

// What the scenes date_picker/dialog* have in common: a DatePickerDialog, opened when the scene is
// created. The state error is after OK with the text 2/30/2016, and the states switching-<ms> count
// from the button that changes from the calendar to the field, of an open dialog: neither the dialog
// nor its scrim fades in then, as in the original's pictures, where both have come long before.
//
// The part container is the dialog's surface, help and date the two lines of its header, mode the icon of
// the button beside them, action_<i> the painted boxes of Cancel and OK and action_label_<i> their
// texts. The parts of the calendar are those of the scene month. field is the outline of the field,
// with label, input, selection, cursor and supporting as in the scenes text_field/*.

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3
import Material3Compare

Scene {
    id: scene

    property alias mode: dialog.initialEntryMode
    property real textScale: 1
    property bool mirrored: false
    readonly property bool switching: scene.sceneState.startsWith("switching-")
    // The parts are made
    property bool ready: false

    function headerParts(): var {
        const cancel = dialog.cancelButton;
        const ok = dialog.confirmButton;
        return {
            container: surface(dialog.background),
            help: text(dialog.helpItem),
            date: text(dialog.dateItem),
            mode: icon(dialog.modeButton.iconItem),
            action_0: surface(cancel.background),
            action_1: surface(ok.background),
            action_label_0: text(cancel.labelItem),
            action_label_1: text(ok.labelItem)
        };
    }

    function addCalendar(parts: var, picker: CalendarDatePicker): void {
        parts.title = text(picker.modeButton.titleItem);
        parts.arrow = icon(picker.modeButton.arrowItem);
        parts.previous = icon(picker.previousButton.iconItem);
        parts.next = icon(picker.nextButton.iconItem);
        for (let column = 0; column < 7; ++column)
            parts["weekday_" + column] = text(picker.weekdayItem(column)?.nameItem);
        for (const number of [1, 3, 15, 31])
            parts["day_" + number] = surface(picker.dayItem(new Date(2016, 0, number))?.contentItem);
        for (let number = 1; number <= 31; ++number)
            parts["label_" + number] = text(picker.dayItem(new Date(2016, 0, number))?.numberItem);
    }

    function addField(parts: var, field: InputDatePickerFormField): void {
        parts.field = surface(field.background);
        parts.label = text(field.labelItem);
        parts.input = text(field.inputItem);
        if (field.selectionItem !== null)
            parts.selection = surface(field.selectionItem);
        const caret = cursor(field);
        if (caret !== null)
            parts.cursor = caret;
        if (field.errorText !== "")
            parts.supporting = text(field.supportingItem);
    }

    parts: {
        if (!scene.ready)
            return {};
        const listed = scene.headerParts();
        if (dialog.calendarPicker !== null)
            scene.addCalendar(listed, dialog.calendarPicker);
        if (dialog.inputField !== null)
            scene.addField(listed, dialog.inputField);
        return listed;
    }

    Component.onCompleted: {
        if (scene.switching) {
            dialog.enter = null;
            dialog.T.Overlay.modal = stillScrim;
        }
        // a popup goes by the overlay
        const overlay = scene.T.Overlay.overlay;
        overlay.LayoutMirroring.enabled = scene.mirrored;
        overlay.LayoutMirroring.childrenInherit = true;
        dialog.open();
        if (scene.sceneState === "error") {
            dialog.inputField.text = "2/30/2016";
            dialog.confirm();
            // The press on OK takes the field's focus on a desktop, a finger on iOS does not
            // (flutter: widgets/editable_text.dart:6883-6906): so does the style's, which the test
            // okTakesTheFocus holds. Then there is no cursor.
            if (scene.platform === "macos")
                dialog.inputField.focus = false;
        }
        dialog.calendarPicker?.pagesItem.ensurePolished();
        if (scene.switching)
            dialog.toggleEntryMode();
        scene.ready = true;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    // The scrim of the open dialog; everywhere else it is the dialog's own
    Component {
        id: stillScrim

        Rectangle {
            color: dialog.barrierColor
        }
    }

    Item {
        Theme.textScale: scene.textScale

        DatePickerDialog {
            id: dialog

            currentDate: new Date(2016, 0, 3)
            firstDate: new Date(2016, 0, 2)
            initialDate: new Date(2016, 0, 15)
            lastDate: new Date(2016, 0, 27)
            locale: Qt.locale("en_US")
        }
    }
}
