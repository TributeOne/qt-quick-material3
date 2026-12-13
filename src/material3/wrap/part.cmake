# SPDX-License-Identifier: BSD-3-Clause
# The extra type Wrap, a Flow with a spacing of its own between the lines. Not for apps:
# WrapLayout (wraplayout.h), its layout, and ChildLayout (childlayout.h), an item that places its
# children, also for the rows of a SimpleDialog.
material3_add_part(
    SOURCES childlayout.h childlayout.cpp wraplayout.h wraplayout.cpp
    QML_FILES Wrap.qml
)
