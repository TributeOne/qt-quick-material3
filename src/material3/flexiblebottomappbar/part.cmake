# SPDX-License-Identifier: BSD-3-Clause
# From Compose Material 3 (docs/decisions/0032): the docked toolbar of Material 3 Expressive,
# the extra type FlexibleBottomAppBar on the ToolBar of QtQuick.Templates. Not for apps:
# FlexibleBottomAppBarRow (flexiblebottomappbarrow.h), the row that places its items.
material3_add_part(
    SOURCES
        flexiblebottomappbarrow.h flexiblebottomappbarrow.cpp
    QML_FILES
        FlexibleBottomAppBar.qml
)
