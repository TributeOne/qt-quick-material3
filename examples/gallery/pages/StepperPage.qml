// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// Stepper: a vertical one to walk through, whose steps show what they are; the states of a step; a
// horizontal one with labels; and one with controls of its own.
Item {
    id: root

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.topMargin: 16
            spacing: 0

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 0
                text: qsTr("Vertical")
            }

            Stepper {
                id: walk

                function stateOf(index: int): int {
                    return index < walk.currentStep ? Step.Complete : index === walk.currentStep ? Step.Editing : Step.Indexed;
                }

                objectName: "verticalStepper"
                Layout.fillWidth: true
                continueEnabled: walk.currentStep < 2
                cancelEnabled: walk.currentStep > 0
                onStepTapped: step => walk.currentStep = step
                onStepContinue: walk.currentStep += 1
                onStepCancel: walk.currentStep -= 1

                Step {
                    title: qsTr("Address")
                    subtitle: qsTr("Where it goes")
                    isActive: walk.currentStep >= 0
                    state: walk.stateOf(0)

                    content: TextField {
                        labelText: qsTr("Street")
                    }
                }

                Step {
                    title: qsTr("Delivery")
                    isActive: walk.currentStep >= 1
                    state: walk.stateOf(1)

                    content: PageText {
                        text: qsTr("It is brought to the door.")
                        wrapMode: Text.Wrap
                    }
                }

                Step {
                    title: qsTr("Summary")
                    isActive: walk.currentStep >= 2
                    state: walk.stateOf(2)

                    content: PageText {
                        text: qsTr("Everything is there.")
                        wrapMode: Text.Wrap
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("States")
            }

            Stepper {
                objectName: "statesStepper"
                Layout.fillWidth: true
                currentStep: 1

                controls: Item {}

                Step {
                    title: qsTr("Complete")
                    state: Step.Complete
                    isActive: true
                }

                Step {
                    title: qsTr("Editing")
                    state: Step.Editing
                    isActive: true

                    content: PageText {
                        text: qsTr("The current step")
                    }
                }

                Step {
                    title: qsTr("Indexed")
                }

                Step {
                    title: qsTr("Error")
                    subtitle: qsTr("Something is missing")
                    state: Step.Error
                }

                Step {
                    title: qsTr("Disabled")
                    state: Step.Disabled
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Horizontal")
            }

            Stepper {
                id: row

                objectName: "horizontalStepper"
                Layout.fillWidth: true
                // one height for all steps: that of the second one
                Layout.preferredHeight: 312
                type: Stepper.Horizontal
                continueEnabled: row.currentStep < 2
                cancelEnabled: row.currentStep > 0
                onStepTapped: step => row.currentStep = step
                onStepContinue: row.currentStep += 1
                onStepCancel: row.currentStep -= 1

                Step {
                    title: qsTr("A")
                    label: qsTr("Begin")
                    isActive: row.currentStep >= 0

                    content: PageText {
                        text: qsTr("The first content")
                    }
                }

                Step {
                    title: qsTr("B")
                    isActive: row.currentStep >= 1

                    content: Rectangle {
                        implicitHeight: 96
                        color: root.Theme.colorScheme.primaryContainer
                    }
                }

                Step {
                    title: qsTr("C")
                    label: qsTr("End")
                    isActive: row.currentStep >= 2

                    content: PageText {
                        text: qsTr("The last content")
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Own controls")
            }

            Stepper {
                id: own

                objectName: "ownControlsStepper"
                Layout.fillWidth: true
                onStepTapped: step => own.currentStep = step
                onStepContinue: own.currentStep = (own.currentStep + 1) % 2

                controls: Item {
                    id: buttons

                    required property int stepIndex

                    implicitHeight: 8 + next.height

                    FilledButton {
                        id: next

                        y: 8
                        text: buttons.stepIndex === 1 ? qsTr("From the start") : qsTr("Next")
                        onClicked: own.stepContinue()
                    }
                }

                Step {
                    title: qsTr("First")

                    content: PageText {
                        text: qsTr("A button instead of two")
                    }
                }

                Step {
                    title: qsTr("Second")

                    content: PageText {
                        text: qsTr("And back again")
                    }
                }
            }
        }
    }
}
