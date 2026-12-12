# SPDX-License-Identifier: BSD-3-Clause
# The check box: the style's control CheckBox. Helper, not for apps: CheckBoxIndicator,
# the picture of the check box with its animations, which CheckboxListTile of the part
# listtile draws too. The check mark is drawn with Qt Quick Shapes.
find_package(Qt6 REQUIRED COMPONENTS QuickShapes)

material3_add_part(
    QML_FILES
        CheckBox.qml
        CheckBoxIndicator.qml
    QML_DEPENDENCIES QtQuick.Shapes
)
