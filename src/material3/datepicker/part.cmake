# SPDX-License-Identifier: BSD-3-Clause
# The date pickers: the extra types CalendarDatePicker, a month to choose a day from, YearPicker, a
# list of years, DatePickerDialog, a dialog with the calendar or a field, and
# InputDatePickerFormField, that field. Helpers, not for apps: CalendarDates and CalendarYears
# (calendardates.h), what is chosen and shown and the range, with the arithmetic of the days in
# calendardays.h; DatePickerPages (datepickerpages.h), the months side by side, who moves them and
# the keyboard on them; DatePickerMonth, a month, with a DatePickerWeekday above each column;
# DatePickerDay and DatePickerYear, the buttons, with DatePickerCell (datepickercell.h) as their
# background, which makes a DatePickerInk when it is needed; DatePickerSlot (datepickerslot.h),
# the place of an app's own item for a day; DatePickerModeButton, the title;
# CalendarFormat (calendarformat.h), how a date is written and read; DatePickerDialogBody
# (datepickerdialogbody.h), what is in the dialog, which takes no pointer while it closes;
# DatePickerSlide (datepickerslide.h), the calendar or the field of the dialog on its way in or out.
material3_add_part(
    SOURCES
        calendardates.h calendardates.cpp calendardays.h
        calendarformat.h calendarformat.cpp
        datepickercell.h datepickercell.cpp
        datepickerdialogbody.h datepickerdialogbody.cpp
        datepickerpages.h datepickerpages.cpp
        datepickerslide.h datepickerslide.cpp
        datepickerslot.h datepickerslot.cpp
    QML_FILES
        CalendarDatePicker.qml
        DatePickerDay.qml
        DatePickerDialog.qml
        DatePickerInk.qml
        DatePickerModeButton.qml
        DatePickerMonth.qml
        DatePickerWeekday.qml
        DatePickerYear.qml
        InputDatePickerFormField.qml
        YearPicker.qml
)
