# SPDX-License-Identifier: BSD-3-Clause
# The extra type Wrap, a Flow with a spacing of its own between the lines. Not for apps:
# WrapLayout (wraplayout.h), its layout, ChildLayout (childlayout.h), an item that places its
# children, also for the rows of a SimpleDialog, for a DataTable and for a MaterialButtonGroup, and the source's OverflowBar: overflowrow.h, its
# arithmetic, also for the buttons of a dialog, and OverflowBarLayout (overflowbarlayout.h), an
# item with it for the actions of a MaterialBanner.
material3_add_part(
    SOURCES
        childlayout.h childlayout.cpp
        overflowbarlayout.h overflowbarlayout.cpp
        overflowrow.h overflowrow.cpp
        wraplayout.h wraplayout.cpp
    QML_FILES Wrap.qml
)
