# SPDX-License-Identifier: BSD-3-Clause
# The time picker: the extra type TimePicker, an hour and a minute to choose from a dial, and the
# value type timeOfDay (timeofday.h). Helpers, not for apps: TimeFormat (timeformat.h), how a
# language writes a time; TimePickerModel (timepickermodel.h), what is chosen and what is being
# chosen; TimeDial (timedial.h), where the selector is and what a finger does, with TimePickerDial,
# what is seen of it; TimePickerNumber, the button of the hour and of the minute; TimePickerPeriod,
# AM and PM, with TimePickerPeriodButton; TimePickerBox, the fill and the ink of these buttons.
material3_add_part(
    SOURCES
        timedial.h timedial.cpp
        timeformat.h timeformat.cpp
        timeofday.h timeofday.cpp
        timepickermodel.h timepickermodel.cpp
    QML_FILES
        TimePicker.qml
        TimePickerBox.qml
        TimePickerDial.qml
        TimePickerNumber.qml
        TimePickerPeriod.qml
        TimePickerPeriodButton.qml
)
