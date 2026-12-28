// SPDX-License-Identifier: BSD-3-Clause

// A horizontal stepper with labels below the icons of the first and the last step. The part
// header is the surface of the steps.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    function header(index: int): StepButton {
        return stepper.headerAt(index) as StepButton;
    }

    parts: ({
            header: surface(stepper.background),
            circle_0: surface(scene.header(0).iconItem.circleItem),
            circle_1: surface(scene.header(1).iconItem.circleItem),
            error: text(scene.header(2).iconItem.markItem),
            label_0: text(scene.header(0).labelItem),
            label_2: text(scene.header(2).labelItem),
            title_0: text(scene.header(0).titleItem),
            title_1: text(scene.header(1).titleItem),
            title_2: text(scene.header(2).titleItem),
            content: surface(content)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Stepper {
        id: stepper

        anchors.fill: parent
        type: Stepper.Horizontal

        Step {
            isActive: true
            label: "Label"
            state: Step.Complete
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
            label: "Last"
            state: Step.Error
            title: "Third"
        }
    }
}
