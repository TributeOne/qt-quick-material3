# SPDX-License-Identifier: BSD-3-Clause
# The date pickers: the extra types CalendarDatePicker, a month to choose a day from, and
# YearPicker, a list of years. Helpers, not for apps: CalendarDates and CalendarYears
# (calendardates.h), what is chosen and shown and the range, with the arithmetic of the days in
# calendardays.h; DatePickerPages (datepickerpages.h), the months side by side, who moves them and
# the keyboard on them; DatePickerMonth, a month, with a DatePickerWeekday above each column;
# DatePickerDay and DatePickerYear, the buttons, with DatePickerCell (datepickercell.h) as their
# background, which makes a DatePickerInk when it is needed; DatePickerSlot (datepickerslot.h),
# the place of an app's own item for a day; DatePickerModeButton, the title.
material3_add_part(
    SOURCES
        calendardates.h calendardates.cpp calendardays.h
        datepickercell.h datepickercell.cpp
        datepickerpages.h datepickerpages.cpp
        datepickerslot.h datepickerslot.cpp
    QML_FILES
        CalendarDatePicker.qml
        DatePickerDay.qml
        DatePickerInk.qml
        DatePickerModeButton.qml
        DatePickerMonth.qml
        DatePickerWeekday.qml
        DatePickerYear.qml
        YearPicker.qml
)
