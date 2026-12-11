# SPDX-License-Identifier: BSD-3-Clause
# The buttons: the extra types TextButton, FilledButton, OutlinedButton and IconButton, each
# on the Button of QtQuick.Templates. ButtonGeometry (the sizes), ButtonContainer (fill,
# outline, shadow, state layer) and ButtonContent (icon and label) are what the four are
# made of and are not for apps.
material3_add_part(
    QML_FILES
        TextButton.qml
        FilledButton.qml
        OutlinedButton.qml
        IconButton.qml
        ButtonGeometry.qml
        ButtonContainer.qml
        ButtonContent.qml
)
