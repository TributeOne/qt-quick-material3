// SPDX-License-Identifier: BSD-3-Clause

// The scenes text_field/*: one text field of 280 wide with the label
// "Label", centered. A scene sets what its family and its kind add to that:
// filled or border for the family, fieldText, helperText, prefixText or the
// two icons for the kind. What a scene does not set stays the control's default, as in
// the original, whose plain field is the default decoration.
//
// The part container is the field's background, the box the fill and the
// border are painted in; it ends above the supporting text. label is the
// line of the label, at rest or floated, input the editable line, indicator
// the underline at the bottom of the container, or the whole outline of an
// outlined field. supporting is the line below the container: the helper
// text, or the error text in the state error. prefix is the line of the text
// before the input, also while it does not show. prefix_icon and suffix_icon
// are the squares of the two icons. selection is the painted selection.
//
// States: hovered and focused are driven by the program on the field.
// disabled switches the field off. error sets the error text, as the
// original does. Focused with text in the field, the platforms differ: macos
// selects the whole text, which is the part selection, ios puts the cursor
// at the end and has no such part. The painted cursor is the part cursor.

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
    id: scene

    property alias border: field.border
    // Not "text": that is the function of the scene that makes a text part.
    property alias fieldText: field.text
    property alias filled: field.filled
    property alias helperText: field.helperText
    property alias prefixIcon: field.prefixIcon
    property alias prefixText: field.prefixText
    property alias suffixIcon: field.suffixIcon

    parts: {
        const listed = {
            container: surface(field.background),
            label: text(field.labelItem),
            input: text(field.inputItem),
            indicator: surface(field.indicatorItem)
        };
        if (scene.sceneState === "error" || field.helperText.length > 0)
            listed.supporting = text(field.supportingItem);
        if (field.prefixText.length > 0)
            listed.prefix = text(field.prefixItem);
        if (field.prefixIcon.length > 0)
            listed.prefix_icon = icon(field.prefixIconItem);
        if (field.suffixIcon.length > 0)
            listed.suffix_icon = icon(field.suffixIconItem);
        if (scene.sceneState === "focused" && scene.platform === "macos" && field.text.length > 0)
            listed.selection = surface(field.selectionItem);
        const caret = cursor(field);
        if (caret !== null)
            listed.cursor = caret;
        return listed;
    }
    target: field

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    TextField {
        id: field

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        errorText: scene.sceneState === "error" ? "Error text" : ""
        labelText: "Label"
        width: 280
    }
}
