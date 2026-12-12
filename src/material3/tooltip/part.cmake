# SPDX-License-Identifier: BSD-3-Clause
# The tooltip: the extra type Tooltip on the Popup of QtQuick.Templates. Not for apps:
# tooltipmotion.h (the singleton TooltipMotion: the times, the fade and the place as
# functions) and tooltipcoordinator.h (TooltipCoordinator: what all tooltips share, the
# presses and Escape of their windows).
material3_add_part(
    SOURCES
        tooltipmotion.h tooltipmotion.cpp
        tooltipcoordinator.h tooltipcoordinator.cpp
    QML_FILES Tooltip.qml
)
