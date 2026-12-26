# SPDX-License-Identifier: BSD-3-Clause
# The check box: the style's control CheckBox. Helper, not for apps: CheckBoxIndicator,
# the picture of the check box with its animations, which CheckboxListTile of the part
# listtile draws too. The check mark is drawn with Qt Quick Shapes, as the filled outline of
# its stroke: CheckMarkOutline (checkmarkoutline.h), that outline as a function, which the
# check mark of the part chip is drawn by too.
find_package(Qt6 REQUIRED COMPONENTS QuickShapes)

material3_add_part(
    SOURCES checkmarkoutline.h
    QML_FILES
        CheckBox.qml
        CheckBoxIndicator.qml
    QML_DEPENDENCIES QtQuick.Shapes
)
