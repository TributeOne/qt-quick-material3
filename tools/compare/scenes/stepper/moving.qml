// SPDX-License-Identifier: BSD-3-Clause

// A vertical stepper 100 ms after its current step went from the first to the second. The part
// content is the content of the second step.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    function header(index: int): StepButton {
        return stepper.headerAt(index) as StepButton;
    }

    parts: ({
            container: surface(stepper),
            circle_0: surface(scene.header(0).iconItem.circleItem),
            circle_1: surface(scene.header(1).iconItem.circleItem),
            title_0: text(scene.header(0).titleItem),
            title_1: text(scene.header(1).titleItem),
            content: surface(content)
        })

    Component.onCompleted: {
        // what is shown before the change, and then the change, without a frame in between
        stepper.ensurePolished();
        stepper.bodyAt(0).ensurePolished();
        stepper.bodyAt(1).ensurePolished();
        stepper.currentStep = 1;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Stepper {
        id: stepper

        width: parent.width

        Step {
            isActive: true
            title: "First"

            content: Item {
                implicitHeight: 40
            }
        }

        Step {
            isActive: stepper.currentStep === 1
            title: "Second"

            content: Item {
                id: content

                implicitHeight: 80
            }
        }
    }
}
