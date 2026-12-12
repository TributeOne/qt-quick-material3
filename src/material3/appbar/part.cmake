# SPDX-License-Identifier: BSD-3-Clause
# The app bar: the extra type AppBar on the ToolBar of QtQuick.Templates, and the extra
# types BackButton and CloseButton, the IconButtons the bar puts into its leading slot by
# itself and that an app may put there too.
material3_add_part(
    QML_FILES
        AppBar.qml
        BackButton.qml
        CloseButton.qml
)
