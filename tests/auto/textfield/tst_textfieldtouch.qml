// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// TextField under a finger: a touch never shows as hover, and leaves nothing behind; a
// mouse that comes afterwards hovers again. Hover shows on a filled field as the theme's
// hover color blended over the fill (input_decorator.dart:139, :2184-2189), which is
// what is looked at here, in the pixels of the container.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile (the window loses its activation and with it the grab): a disturbance of
    // the test, not a wrong result. Offscreen the application stays active.
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    // A test that writes the clipboard runs only offscreen, where the clipboard is the process's
    // own (Qt 6.11.3: the offscreen platform keeps the default QPlatformClipboard). In a window
    // it is the system's, the user's.
    function skipUnlessOwnClipboard() {
        if (Qt.platform.pluginName !== "offscreen")
            skip("Writes the clipboard, which is the user's in a window; runs only offscreen.");
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    function createField(): TextField {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Rectangle;
        verify(stage);
        // Qt Quick hovers what lies where it last saw a pointer
        mouseMove(stage, stage.width - 2, 1);
        const field = stage.children[0] as TextField;
        verify(field);
        return field;
    }

    // The fill as it is drawn, right of the label and above the input
    function fillOf(field: TextField): color {
        const image = grabImage(field);
        return Pixels.at(image, field, 200, 6);
    }

    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step;
    }

    // generated/input_decorator_defaults_m3.g.dart:41
    function restingFill(field: TextField): color {
        return field.Theme.colorScheme.surfaceContainerHighest;
    }

    function test_touchDoesNotHover() {
        const field = createField();
        const rest = restingFill(field);
        verify(sameColor(fillOf(field), rest));
        const touch = touchEvent(field);
        touch.press(0, field, 100, 30).commit();
        testCase.skipIfActivationLost();
        wait(50);
        verify(sameColor(fillOf(field), rest), "pressed");
        touch.move(0, field, 120, 32).commit();
        wait(50);
        verify(sameColor(fillOf(field), rest), "moved");
        touch.release(0, field, 120, 32).commit();
        testCase.skipIfActivationLost();
        // the touch gives the focus, as a tap does in the source (text_field.dart:1892-1895)
        verify(field.activeFocus);
        // and after a few frames, when Qt Quick hovers again where it last saw a pointer
        wait(100);
        verify(sameColor(fillOf(field), rest), "released");
    }

    function test_mouseAfterATouch() {
        const field = createField();
        const rest = restingFill(field);
        const touch = touchEvent(field);
        touch.press(0, field, 100, 30).commit();
        touch.release(0, field, 100, 30).commit();
        testCase.skipIfActivationLost();
        wait(100);
        verify(sameColor(fillOf(field), rest));
        mouseMove(field, 60, 20);
        tryVerify(() => !sameColor(fillOf(field), rest), 1000, "a mouse hovers");
    }

    // A mouse rests over the field while a finger goes down on it: no hover while the
    // finger is down
    function test_touchWhileTheMouseRests() {
        const field = createField();
        const rest = restingFill(field);
        mouseMove(field, 60, 20);
        tryVerify(() => !sameColor(fillOf(field), rest), 1000, "hovered by the mouse");
        const touch = touchEvent(field);
        touch.press(0, field, 100, 30).commit();
        testCase.skipIfActivationLost();
        tryVerify(() => sameColor(fillOf(field), rest), 1000, "not hovered under the finger");
        touch.release(0, field, 100, 30).commit();
        testCase.skipIfActivationLost();
        mouseMove(field, 62, 20);
        tryVerify(() => !sameColor(fillOf(field), rest), 1000, "hovered again");
    }

    // What the cursor delegate of the field draws
    function caretOf(field: TextField): Item {
        for (let i = 0; i < field.children.length; ++i) {
            const child = field.children[i];
            if (child instanceof TextFieldCursor)
                return (child as TextFieldCursor).caretItem;
        }
        return null;
    }

    // Focused by a finger, then given a text by the system's paste, as a phone does: the
    // text and the cursor stay on the line where the empty field had them, below the
    // floated label, with either border. Qt's text input would scroll its text up as soon
    // as its line is higher than the box between its paddings (tst_textfield.qml,
    // test_textStaysOnItsLine).
    function test_pasteAfterATouch_data(): list<var> {
        return [
            {
                "tag": "underline",
                "border": TextField.Underline
            },
            {
                "tag": "outline",
                "border": TextField.Outline
            }
        ];
    }

    function test_pasteAfterATouch(row: var) {
        testCase.skipUnlessOwnClipboard();
        const field = createField();
        field.border = row.border;
        const touch = touchEvent(field);
        touch.press(0, field, 100, 30).commit();
        touch.release(0, field, 100, 30).commit();
        testCase.skipIfActivationLost();
        verify(field.activeFocus);
        // the label floats in 167 ms
        wait(300);
        const lineTop = field.cursorRectangle.y;
        source.text = "https://node.example.com:8443/a/path/far/longer/than/the/field नमस्ते";
        source.selectAll();
        source.copy();
        field.paste();
        compare(field.text, source.text);
        compare(field.cursorRectangle.y, lineTop, "the cursor stays on the line");
        compare(field.positionToRectangle(0).y, 0, "the text is not scrolled up");
        const caret = testCase.caretOf(field);
        verify(caret.visible);
        const caretTop = caret.mapToItem(field, 0, 0).y;
        const label = field.labelItem;
        verify(label.y + label.height <= caretTop, "label ends at " + (label.y + label.height) + ", caret begins at " + caretTop);
    }

    name: "TextFieldTouch"
    when: windowShown
    width: 400
    height: 300

    // Where a text to paste is copied from
    TextInput {
        id: source

        visible: false
    }

    Component {
        id: stageComponent

        Rectangle {
            width: 320
            height: 112
            color: Theme.colorScheme.surface
            Theme.platform: Theme.IOS
            Theme.brightness: Theme.Light

            TextField {
                x: 20
                y: (112 - height) / 2
                width: 280
                labelText: "Label"
                filled: true
            }
        }
    }
}
