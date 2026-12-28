# SPDX-License-Identifier: BSD-3-Clause
# The buttons: the extra types TextButton, FilledButton, OutlinedButton, ElevatedButton,
# IconButton and FloatingActionButton, each on the Button of QtQuick.Templates, and
# ButtonSizeVariant, ButtonShapeVariant and IconButtonWidthVariant, the values of
# sizeVariant, shapeVariant and iconButtonWidth of a button of Material 3 Expressive.
# ButtonGeometry (the sizes),
# ButtonContainer (fill, outline, shadow), ButtonInk (its state layers) and ButtonContent
# (icon and label) are what the six are made of and are not for apps; nor are
# ExpressiveLabelButton (expressivelabelbutton.h), what the label buttons of Material 3
# Expressive have per size and shape, ExpressiveIconButton (expressiveiconbutton.h), the
# same of an IconButton per size, width and shape, ButtonShapeMotion
# (buttonshapemotion.h), the shape of a container on its way, with the rules as functions,
# CornerShapeMotion (cornershapemotion.h), a shape of four corners on its way as Compose
# Material 3 moves the shape of a toggle button, for the buttons of a connected
# MaterialButtonGroup and of a SplitButton, ButtonToggle, what a toggle button tells assistive
# technology, ElevatedButtonFillWait, the way of the fill of an ElevatedButton that is
# disabled, and ButtonParts, the components of what a container makes when it is first needed.
material3_add_part(
    SOURCES
        buttonsizevariant.h buttonshapevariant.h
        iconbuttonwidthvariant.h
        expressivelabelbutton.h expressiveiconbutton.h
        buttonshapemotion.h buttonshapemotion.cpp
        cornershapemotion.h cornershapemotion.cpp
    QML_FILES
        TextButton.qml
        FilledButton.qml
        OutlinedButton.qml
        ElevatedButton.qml
        IconButton.qml
        FloatingActionButton.qml
        ButtonGeometry.qml
        ButtonContainer.qml
        ButtonInk.qml
        ButtonContent.qml
        ButtonToggle.qml
        ElevatedButtonFillWait.qml
    QML_SINGLETONS ButtonParts.qml
    # the radii of a shape on its way round as the source's do (buttonshapemotion.cpp)
    NO_FP_CONTRACT_SOURCES buttonshapemotion.cpp
)
