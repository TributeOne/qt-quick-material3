// SPDX-License-Identifier: BSD-3-Clause

// A vertical stepper with a step in every state, of which the second is the current one: at rest
// and with a press on the third. The part container is the whole, circle_<i> the circles, content
// the content of the current step.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property StepControls controls: stepper.controlsItem as StepControls

    function header(index: int): StepButton {
        return stepper.headerAt(index) as StepButton;
    }

    parts: ({
            container: surface(stepper),
            circle_0: surface(scene.header(0).iconItem.circleItem),
            circle_1: surface(scene.header(1).iconItem.circleItem),
            circle_2: surface(scene.header(2).iconItem.circleItem),
            circle_4: surface(scene.header(4).iconItem.circleItem),
            check: icon(scene.header(0).iconItem.markItem),
            edit: icon(scene.header(1).iconItem.markItem),
            number: text(scene.header(2).iconItem.markItem),
            error: text(scene.header(3).iconItem.markItem),
            title_0: text(scene.header(0).titleItem),
            subtitle_0: text(scene.header(0).subtitleItem),
            title_1: text(scene.header(1).titleItem),
            title_2: text(scene.header(2).titleItem),
            title_3: text(scene.header(3).titleItem),
            subtitle_3: text(scene.header(3).subtitleItem),
            title_4: text(scene.header(4).titleItem),
            content: surface(content),
            continue_button: surface(scene.controls.continueItem.background),
            cancel_button: surface(scene.controls.cancelItem.background),
            continue_text: text(scene.controls.continueItem.labelItem),
            cancel_text: text(scene.controls.cancelItem.labelItem)
        })
    pressPoint: Qt.point(180, 300)
    target: stepper

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Stepper {
        id: stepper

        currentStep: 1
        width: parent.width

        Step {
            isActive: true
            state: Step.Complete
            subtitle: "Supporting text"
            title: "Complete"
        }

        Step {
            isActive: true
            state: Step.Editing
            title: "Editing"

            content: Item {
                id: content

                implicitHeight: 40
            }
        }

        Step {
            title: "Indexed"
        }

        Step {
            state: Step.Error
            subtitle: "Wrong text"
            title: "Error"
        }

        Step {
            state: Step.Disabled
            subtitle: "No text"
            title: "Disabled"
        }
    }
}
