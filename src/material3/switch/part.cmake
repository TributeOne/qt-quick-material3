# SPDX-License-Identifier: BSD-3-Clause
# The switch: the style's control Switch, a first stage (see Switch.qml for what is open).
# Helper, not for apps: SwitchIndicator, the picture of the switch, which SwitchListTile of
# the part listtile draws too.
material3_add_part(
    QML_FILES
        Switch.qml
        SwitchIndicator.qml
)
