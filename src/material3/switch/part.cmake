# SPDX-License-Identifier: BSD-3-Clause
# The switch: the style's control Switch. Helpers, not for apps: SwitchIndicator, the
# picture of the switch, which SwitchListTile of the part listtile draws too; SwitchMotion
# (switchmotion.h), what the picture shows at a moment; switchinput.h, the tap and the drag
# as the source's recognizers see them.
material3_add_part(
    SOURCES
        switchinput.h switchinput.cpp
        switchmotion.h switchmotion.cpp
    QML_FILES
        Switch.qml
        SwitchIndicator.qml
)
