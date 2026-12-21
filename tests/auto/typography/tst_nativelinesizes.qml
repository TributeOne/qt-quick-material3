// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// What Theme.nativeLineHeight leaves as it is (decision 0030): the sizes that follow the text
// scale take the font size and the scale, not the line, and so stay the same with the
// native lines: the paddings of the buttons (ButtonGeometry.scaledPadding()), the dialog's
// paddingScale and the room of a text field's floating label. The buttons keep their
// heights up to the text scale 1.5, where the least height of a button is higher than its
// label's line on macOS. The lines themselves are tested in tst_nativelineheight.cpp.
TestCase {
    id: testCase

    name: "NativeLineSizes"
    when: windowShown

    function createStage(textScale: real, nativeLineHeight: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = Theme.MacOS;
        // the system font by its name: the platform's family is another one with the platform
        // plugin offscreen
        stage.Theme.fontFamily = ".AppleSystemUIFont";
        stage.Theme.textScale = textScale;
        stage.Theme.nativeLineHeight = nativeLineHeight;
        return stage;
    }

    // The text field's decoration, the child that has the label's room
    function decorationOf(field: Item): var {
        for (const child of field.children) {
            if (child.topHeight !== undefined)
                return child;
        }
        return null;
    }

    function test_scaledSizesStay_data() {
        return [
            {
                tag: "1",
                textScale: 1
            },
            {
                tag: "1.5",
                textScale: 1.5
            },
            {
                tag: "2",
                textScale: 2
            }
        ];
    }

    function test_scaledSizesStay(data) {
        const off = createStage(data.textScale, false);
        const on = createStage(data.textScale, true);
        const apple = Qt.platform.os === "osx" || Qt.platform.os === "ios";
        compare(on.Theme.textTheme.labelLarge.nativeLineHeight, apple);

        for (const name of ["text", "filled", "outlined", "iconText"]) {
            const a = off[name] as T.AbstractButton;
            const b = on[name] as T.AbstractButton;
            compare(b.leftPadding, a.leftPadding, name + " left");
            compare(b.rightPadding, a.rightPadding, name + " right");
            compare(b.topPadding, a.topPadding, name + " top");
            compare(b.bottomPadding, a.bottomPadding, name + " bottom");
            compare(b.spacing, a.spacing, name + " spacing");
            // the height is the least of the button's up to a scale where its label's line
            // is higher than that: there a native line makes it lower, as it would a text
            if (data.textScale < 2 || !apple)
                compare(b.height, a.height, name + " height");
            else
                verify(b.height < a.height, name + " height");
        }

        compare(on.dialog.paddingScale, off.dialog.paddingScale);
        const before = testCase.decorationOf(off.field);
        const after = testCase.decorationOf(on.field);
        verify(before !== null && after !== null);
        compare(after.topHeight, before.topHeight);
    }

    component Stage: Item {
        property alias text: text
        property alias filled: filled
        property alias outlined: outlined
        property alias iconText: iconText
        property alias dialog: dialog
        property alias field: field

        width: 400
        height: 400

        Column {
            TextButton {
                id: text

                text: "Text"
            }

            FilledButton {
                id: filled

                text: "Filled"
            }

            OutlinedButton {
                id: outlined

                text: "Outlined"
            }

            TextButton {
                id: iconText

                text: "Icon"
                icon.name: "add"
            }

            TextField {
                id: field

                width: 280
                labelText: "Label"
            }
        }

        Dialog {
            id: dialog

            title: "Title"
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }
}
