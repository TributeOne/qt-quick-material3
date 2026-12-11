// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import Material3
import QtQuick.Controls
import QtTest

// The decoration of TextField written as an app writes it, with Material3 before QtQuick.Controls: the
// properties and the enumerators of the border reach the style's field, and qmllint knows
// them (this file is linted by all_qmllint).
TestCase {
    function test_outline() {
        verify(field.labelItem);
        compare(field.border, TextField.Outline);
        compare(field.indicatorItem, field.background);
        field.border = TextField.Underline;
        verify(field.indicatorItem !== field.background);
    }

    name: "TextFieldImportMaterial3First"
    when: windowShown
    width: 320
    height: 112

    TextField {
        id: field

        width: 280
        labelText: "Label"
        border: TextField.Outline
    }
}
