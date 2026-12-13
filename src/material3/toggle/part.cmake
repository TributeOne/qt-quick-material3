# SPDX-License-Identifier: BSD-3-Clause
# What a check box and a radio button have in common, the framework's ToggleableStateMixin.
# Not for apps: ToggleMotion (togglemotion.h), the way between off and on and the radial
# reaction, for the parts checkbox and radio, and ToggleCircle, a circle that a radio button makes
# when it is first seen.
material3_add_part(
    SOURCES togglemotion.h togglemotion.cpp
    QML_FILES ToggleCircle.qml
)
