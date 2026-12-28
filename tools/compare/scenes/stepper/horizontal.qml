// SPDX-License-Identifier: BSD-3-Clause

// A horizontal stepper with a complete step, one with its number and one with an error: at rest,
// with a press on the second, and without anything to continue to or to cancel. The part header is
// the surface of the steps.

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
            header: surface(stepper.background),
            circle_0: surface(scene.header(0).iconItem.circleItem),
            circle_1: surface(scene.header(1).iconItem.circleItem),
            check: icon(scene.header(0).iconItem.markItem),
            number: text(scene.header(1).iconItem.markItem),
            error: text(scene.header(2).iconItem.markItem),
            title_0: text(scene.header(0).titleItem),
            subtitle_0: text(scene.header(0).subtitleItem),
            title_1: text(scene.header(1).titleItem),
            title_2: text(scene.header(2).titleItem),
            content: surface(content),
            continue_button: surface(scene.controls.continueItem.background),
            cancel_button: surface(scene.controls.cancelItem.background),
            continue_text: text(scene.controls.continueItem.labelItem),
            cancel_text: text(scene.controls.cancelItem.labelItem)
        })
    pressPoint: Qt.point(210, 36)
    target: stepper

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Stepper {
        id: stepper

        anchors.fill: parent
        cancelEnabled: scene.sceneState !== "disabled"
        continueEnabled: scene.sceneState !== "disabled"
        type: Stepper.Horizontal

        Step {
            isActive: true
            state: Step.Complete
            subtitle: "Sub"
            title: "First"

            content: Item {
                id: content

                implicitHeight: 40
            }
        }

        Step {
            title: "Second"
        }

        Step {
            state: Step.Error
            title: "Third"
        }
    }
}
