// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Stepper (stepper.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// What the headers of a vertical and of a horizontal Stepper have in common: the button that a
// step is, its input and what assistive technology is told. Not for apps.
T.AbstractButton {
    id: control

    required property StepperFrame stepper
    required property Step step
    required property int index

    // What the icon says: its number or the exclamation mark. The icons of the other states say
    // nothing (stepper.dart:511-516).
    readonly property string mark: control.step.icon !== null || control.step.state === Step.Editing || control.step.state === Step.Complete ? "" : control.step.state === Step.Error ? "!" : String(control.index + 1)
    property string label

    // The parts of the header, null where a step has none
    property StepIcon iconItem: null
    property Item titleItem: null
    property Item subtitleItem: null
    property Item labelItem: null

    // Whether the subtitle belongs to the name (listtiletexts.h). Set by tests only.
    property bool toldAsOnIos: Qt.platform.os === "ios"

    // Whether a mouse is over the step, never a finger
    readonly property bool mouseHovered: sensor.hovered
    readonly property StepLook look: stepLook

    text: control.step.title
    // onTap and canRequestFocus (stepper.dart:881, 894, 912, 917)
    enabled: control.step.state !== Step.Disabled
    // The keyboard gives the focus, a tap does not, as an InkWell of the source
    focusPolicy: Qt.TabFocus

    Accessible.role: Accessible.Button
    Accessible.name: [control.mark, control.label, control.step.title, control.toldAsOnIos ? control.step.subtitle : ""].filter(text => text !== "").join("\n")
    Accessible.description: control.toldAsOnIos ? "" : control.step.subtitle

    // Space comes from the template
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()
    // A word still being composed is in a text field's text before clicked()
    // (textfield/composedtext.h)
    onReleased: ComposedText.commit()

    HoverSensor {
        id: sensor
    }

    StepLook {
        id: stepLook

        frame: control.stepper
        step: control.step
    }
}
