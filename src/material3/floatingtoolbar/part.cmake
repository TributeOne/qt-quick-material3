# SPDX-License-Identifier: BSD-3-Clause
# From Compose Material 3 (docs/decisions/0032): the floating toolbars of Material 3
# Expressive, the extra types HorizontalFloatingToolbar and VerticalFloatingToolbar on Item,
# FloatingToolbarFloatingActionButton, the button beside one, on the Button of
# QtQuick.Templates, and FloatingToolbarVerticalNestedScroll
# (floatingtoolbarverticalnestedscroll.h), an object that asks a toolbar to collapse and to
# expand as a Flickable scrolls. Not for apps: FloatingToolbarContainer, the container of a toolbar,
# FloatingToolbarLayout (floatingtoolbarlayout.h), the item both toolbars are built on, which
# places their contents and their button and lets them come and go, and FloatingToolbarSlot
# (floatingtoolbarslot.h), the row or the column of one content.
material3_add_part(
    SOURCES
        floatingtoolbarslot.h floatingtoolbarslot.cpp
        floatingtoolbarlayout.h floatingtoolbarlayout.cpp
        floatingtoolbarverticalnestedscroll.h floatingtoolbarverticalnestedscroll.cpp
    QML_FILES
        FloatingToolbarContainer.qml
        FloatingToolbarFloatingActionButton.qml
        HorizontalFloatingToolbar.qml
        VerticalFloatingToolbar.qml
)
