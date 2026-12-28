# SPDX-License-Identifier: BSD-3-Clause
# The extra types ExpansionPanelList and ExpansionPanel. Not for apps: ExpansionPanelsLayout and
# ExpansionPanelFrame, the items they are, ExpansionPanelMotion and MergeableMaterial, what moves
# in a panel and between the panels, ExpansionPanelHeader and ExpandIcon, what takes the taps.
material3_add_part(
    SOURCES
        expansionpanelframe.h expansionpanelframe.cpp
        expansionpanelmotion.h expansionpanelmotion.cpp
        expansionpanelslayout.h expansionpanelslayout.cpp
        implicitway.h
        mergeablematerial.h mergeablematerial.cpp
    QML_FILES ExpandIcon.qml ExpansionPanel.qml ExpansionPanelHeader.qml ExpansionPanelList.qml
)
