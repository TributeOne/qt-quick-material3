// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// CalendarDatePicker with the date it gives; one in which only some days can be chosen, with a mark
// of the app's own on others; a YearPicker; a DatePickerDialog, with the date it gives; and its
// field alone.
Item {
    id: root

    // What the dialog gave last
    property date day: new Date(2026, 2, 14)

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.topMargin: 16
            spacing: 0

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 0
                text: qsTr("Calendar")
            }

            CalendarDatePicker {
                id: calendar

                objectName: "calendar"
                Layout.fillWidth: true
                Layout.maximumWidth: 360
                locale: Qt.locale("en_US")
                firstDate: new Date(2020, 0, 1)
                lastDate: new Date(2030, 11, 31)
                currentDate: new Date(2026, 2, 3)
                initialDate: new Date(2026, 2, 14)
            }

            PageText {
                objectName: "calendarText"
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.fillWidth: true
                text: calendar.locale.toString(calendar.selectedDate, "dddd, MMMM d, yyyy")
                wrapMode: Text.Wrap
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Some days")
            }

            CalendarDatePicker {
                objectName: "someDays"
                Layout.fillWidth: true
                Layout.maximumWidth: 360
                locale: Qt.locale("en_US")
                firstDate: new Date(2026, 2, 5)
                lastDate: new Date(2026, 4, 20)
                currentDate: new Date(2026, 2, 3)
                selectableDayPredicate: date => date.getDay() !== 0 && date.getDay() !== 6

                dayDelegate: Item {
                    id: marked

                    required property date day
                    required property Item child

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 0
                        width: 4
                        height: 4
                        radius: 2
                        color: root.Theme.colorScheme.tertiary
                        visible: marked.day.getDate() % 9 === 0
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Years")
            }

            YearPicker {
                id: years

                objectName: "years"
                Layout.fillWidth: true
                Layout.maximumWidth: 360
                Layout.preferredHeight: 240
                locale: Qt.locale("en_US")
                firstDate: new Date(1990, 0, 1)
                lastDate: new Date(2030, 11, 31)
                currentDate: new Date(2026, 2, 3)
                selectedDate: new Date(2020, 0, 1)
                onDateChanged: date => years.selectedDate = date
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("In a dialog")
            }

            Flow {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.fillWidth: true
                spacing: 8

                FilledButton {
                    objectName: "openCalendar"
                    tonal: true
                    text: qsTr("From a calendar")
                    onClicked: {
                        dialog.initialEntryMode = DatePickerDialog.Calendar;
                        dialog.open();
                    }
                }

                FilledButton {
                    objectName: "openInput"
                    tonal: true
                    text: qsTr("As a text")
                    onClicked: {
                        dialog.initialEntryMode = DatePickerDialog.Input;
                        dialog.open();
                    }
                }
            }

            PageText {
                objectName: "dialogText"
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 8
                Layout.fillWidth: true
                text: calendar.locale.toString(root.day, "dddd, MMMM d, yyyy")
                wrapMode: Text.Wrap
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("In a field")
            }

            InputDatePickerFormField {
                objectName: "field"
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.fillWidth: true
                Layout.maximumWidth: 328
                locale: Qt.locale("en_US")
                firstDate: new Date(2020, 0, 1)
                lastDate: new Date(2030, 11, 31)
                initialDate: new Date(2026, 2, 14)
            }
        }
    }

    DatePickerDialog {
        id: dialog

        locale: Qt.locale("en_US")
        firstDate: new Date(2020, 0, 1)
        lastDate: new Date(2030, 11, 31)
        currentDate: new Date(2026, 2, 3)
        initialDate: root.day
        onAccepted: {
            if (!isNaN(dialog.selectedDate.getTime()))
                root.day = dialog.selectedDate;
        }
    }
}
