# SPDX-License-Identifier: BSD-3-Clause
# The side sheet, from Material's library for Android views (docs/decisions/0025): the extra
# type SideSheet, standard (an item of the page) or modal (a popup), with its coplanar and
# detached forms. Not for apps: SideSheetMotion (sidesheetmotion.h), its numbers and rules
# as functions.
material3_add_part(
    SOURCES sidesheetmotion.h sidesheetmotion.cpp
    QML_FILES SideSheet.qml
)
