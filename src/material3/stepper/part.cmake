# SPDX-License-Identifier: BSD-3-Clause
# The stepper: the extra types Stepper and Step (step.h, a description). Helpers, not for apps:
# StepperFrame (stepperframe.h), the item a Stepper is, with what its steps share; StepLook
# (steplook.h), the motion of a step's icon and colors; StepBody and StepSlot (stepbody.h), the
# box of a content with its motion and the place of the app's item in it; stepmotion.h, the ways
# of a color and of a height; StepButton, what a StepHeader (vertical) and a StepTab (horizontal)
# have in common, with StepIcon and StepTexts in them; StepTabInk, the ink of a StepTab;
# StepControls, the buttons Continue and Cancel.
material3_add_part(
    SOURCES
        step.h step.cpp
        stepbody.h stepbody.cpp
        steplook.h steplook.cpp
        stepmotion.h stepmotion.cpp
        stepperframe.h stepperframe.cpp
    QML_FILES
        StepButton.qml
        StepControls.qml
        Stepper.qml
        StepHeader.qml
        StepIcon.qml
        StepTab.qml
        StepTabInk.qml
        StepTexts.qml
)
