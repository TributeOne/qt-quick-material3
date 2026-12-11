// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// An AlertDialog whose title wraps, with content and three actions that do not fit side
// by side, as the gallery's DialogPage has it: created, opened and closed, and while the
// window's width makes the actions stack and stand side by side again, without a single
// warning (an app saw a binding loop on implicitHeight with wrapping titles in the dialog
// of another style). Runs offscreen and in a real window alike.
TestCase {
    id: testCase

    name: "DialogLongAlert"
    when: windowShown

    // The window of the gallery, and the narrow scene of the reference
    function test_longAlert_data(): list<var> {
        const rows = [];
        for (const width of [400, 360]) {
            for (const dark of [false, true]) {
                for (const platform of [Theme.MacOS, Theme.IOS]) {
                    rows.push({
                        "tag": width + (dark ? " dark" : " light") + (platform === Theme.MacOS ? " macOS" : " iOS"),
                        "width": width,
                        "dark": dark,
                        "platform": platform
                    });
                }
            }
        }
        return rows;
    }

    // Offscreen, the first text that is laid out makes the font database look for the
    // family "Sans Serif" and warn how long that took: a warning of the platform, before
    // the tests begin
    function initTestCase() {
        const text = createTemporaryObject(textComponent, testCase) as Text;
        verify(text.implicitWidth > 0);
    }

    function init() {
        failOnWarning(/.*/);
    }

    function cleanup() {
        testCase.Window.window.width = 400;
        tryCompare(testCase.Window, "width", 400);
    }

    // Whether the buttons stand below each other: each one lower than the one before
    function stacked(footer: DialogButtonBox): bool {
        for (let i = 1; i < footer.count; ++i) {
            if (footer.itemAt(i).y <= footer.itemAt(i - 1).y)
                return false;
        }
        return true;
    }

    function sideBySide(footer: DialogButtonBox): bool {
        for (let i = 1; i < footer.count; ++i) {
            if (footer.itemAt(i).x <= footer.itemAt(i - 1).x)
                return false;
        }
        return true;
    }

    // What the dialog's height is made of, once the bindings have settled
    function verifySettled(dialog: AlertDialog) {
        const title = dialog.titleItem as Text;
        const footer = dialog.footer as DialogButtonBox;
        compare(title.width, dialog.width - 48);
        compare(title.height, title.lineCount * 32);
        compare(dialog.implicitHeaderHeight, 24 + title.height);
        compare(dialog.contentTextItem.height, dialog.contentTextItem.implicitHeight);
        compare(dialog.height, dialog.implicitHeaderHeight + 16 + dialog.contentTextItem.height + 24 + footer.implicitHeight);
        let buttons = 0;
        let highest = 0;
        for (let i = 0; i < footer.count; ++i) {
            buttons += footer.itemAt(i).height;
            highest = Math.max(highest, footer.itemAt(i).height);
        }
        compare(footer.implicitHeight, (stacked(footer) ? buttons : highest) + 24);
    }

    function test_longAlert(data: var) {
        testCase.Window.window.width = data.width;
        tryCompare(testCase.Window, "width", data.width);

        // created closed, as the page creates it
        const dialog = createTemporaryObject(longComponent, testCase) as AlertDialog;
        verify(dialog);
        dialog.Theme.platform = data.platform;
        dialog.Theme.brightness = data.dark ? Theme.Dark : Theme.Light;
        wait(0);

        dialog.open();
        tryCompare(dialog, "opened", true);
        const title = dialog.titleItem as Text;
        const footer = dialog.footer as DialogButtonBox;
        verify(title.lineCount > 1, "lines: " + title.lineCount);
        compare(dialog.width, data.width - 80);
        verify(stacked(footer), "stacked");
        verifySettled(dialog);

        // the window grows until the buttons stand side by side, and shrinks again
        for (const width of [data.width + 1, 520, 640, 760, 900, 1100, 900, 640, 520, 401, data.width]) {
            testCase.Window.window.width = width;
            tryCompare(testCase.Window, "width", width);
            tryVerify(() => dialog.width === Math.min(width - 80, dialog.implicitWidth));
            verifySettled(dialog);
        }
        testCase.Window.window.width = 1100;
        tryCompare(testCase.Window, "width", 1100);
        tryVerify(() => sideBySide(footer), 1000, "side by side");
        testCase.Window.window.width = data.width;
        tryCompare(testCase.Window, "width", data.width);
        tryVerify(() => stacked(footer), 1000, "stacked again");
        verifySettled(dialog);

        dialog.close();
        tryCompare(dialog, "visible", false);
        dialog.open();
        tryCompare(dialog, "opened", true);
        verifySettled(dialog);
    }

    width: 400
    height: 720

    Component {
        id: textComponent

        Text {
            text: "Text"
        }
    }

    // examples/gallery/pages/DialogPage.qml, longDialog
    Component {
        id: longComponent

        AlertDialog {
            id: longDialog

            title: "A title that is far too long for one line of a dialog"
            content: "The actions do not fit side by side and stand below each other."

            footer: DialogButtonBox {
                TextButton {
                    text: "A first long action"
                    onClicked: longDialog.close()
                }

                TextButton {
                    text: "Another long action"
                    onClicked: longDialog.close()
                }

                TextButton {
                    text: "Third"
                    onClicked: longDialog.close()
                }
            }
        }
    }
}
