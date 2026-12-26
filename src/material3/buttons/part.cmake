# SPDX-License-Identifier: BSD-3-Clause
# The buttons: the extra types TextButton, FilledButton, OutlinedButton, IconButton and
# FloatingActionButton, each on the Button of QtQuick.Templates, and ButtonSizeVariant and
# ButtonShapeVariant, the values of sizeVariant and shapeVariant of a button of Material 3
# Expressive. ButtonGeometry (the sizes), ButtonContainer (fill, outline, shadow), ButtonInk
# (its state layers) and ButtonContent (icon and label) are what the five are made of and are
# not for apps; nor are ExpressiveLabelButton (expressivelabelbutton.h), what the label
# buttons of Material 3 Expressive have per size and shape, ButtonShapeMotion
# (buttonshapemotion.h), the shape of a container on its way, with the rules as functions,
# ButtonToggle, what a toggle button tells assistive technology, and ButtonParts, the
# components of what a container makes when it is first needed.
material3_add_part(
    SOURCES
        buttonsizevariant.h buttonshapevariant.h
        expressivelabelbutton.h
        buttonshapemotion.h buttonshapemotion.cpp
    QML_FILES
        TextButton.qml
        FilledButton.qml
        OutlinedButton.qml
        IconButton.qml
        FloatingActionButton.qml
        ButtonGeometry.qml
        ButtonContainer.qml
        ButtonInk.qml
        ButtonContent.qml
        ButtonToggle.qml
    QML_SINGLETONS ButtonParts.qml
    # the radii of a shape on its way round as the source's do (buttonshapemotion.cpp)
    NO_FP_CONTRACT_SOURCES buttonshapemotion.cpp
)
