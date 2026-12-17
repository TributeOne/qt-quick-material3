// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtTest
import Material3

// SelectableText: its lines are those of a Label of the same style, it is selected and copied
// but not changed, and a finger scrolls the page around it. The layout of the lines is tested in
// tst_linelayout.cpp, the presses between them in tst_editorlines.cpp.
TestCase {
    id: testCase

    readonly property string words: "The quick brown fox jumps over the lazy dog, and does it again and again"

    component Pair: Item {
        property alias readable: first
        property alias label: second

        Theme.fontFamily: roboto.name
        Theme.brightness: Theme.Light
        width: 200
        height: 400

        SelectableText {
            id: first

            width: 200
            text: testCase.words
            font: Theme.textTheme.bodyLarge.font
            lineHeight: Theme.textTheme.bodyLarge.lineHeight
        }

        Label {
            id: second

            y: 200
            width: 200
            text: testCase.words
            font: Theme.textTheme.bodyLarge.font
            lineHeight: Theme.textTheme.bodyLarge.pixelLineHeight
            wrapMode: Text.Wrap
        }
    }

    function makePair(): Pair {
        const pair = createTemporaryObject(pairComponent, testCase) as Pair;
        verify(pair);
        return pair;
    }

    function test_linesOfALabel() {
        const pair = makePair();
        const text = pair.readable;
        verify(pair.label.lineCount > 2);
        compare(text.height, pair.label.height);
        compare(text.height, pair.label.lineCount * 24);
        fuzzyCompare(text.baselineOffset, pair.label.baselineOffset, 0.51);
        verify(Qt.colorEqual(text.color, pair.label.color));

        // another line height later
        const second = text.positionToRectangle(text.length).y;
        text.lineHeight = 2;
        compare(text.height, pair.label.lineCount * 32);
        compare(text.positionToRectangle(text.length).y, second + (pair.label.lineCount - 1) * 8 + 4);

        // and another font and text
        text.lineHeight = 1.5;
        text.font = Qt.binding(() => pair.Theme.textTheme.titleLarge.font);
        text.text = "One";
        compare(text.height, 33);
    }

    // As wide as the longest line, whatever the width it has
    function test_implicitWidth() {
        const pair = makePair();
        const text = pair.readable;
        pair.label.width = pair.label.implicitWidth;
        compare(pair.label.lineCount, 1);
        fuzzyCompare(text.implicitWidth, pair.label.implicitWidth, 1);
        text.width = undefined;
        compare(text.width, text.implicitWidth);
        compare(text.height, 24);
    }

    function test_selectAndCopy() {
        const text = makePair().readable;
        const from = text.positionToRectangle(4);
        const to = text.positionToRectangle(9);
        mouseDrag(text, from.x + 1, 12, to.x - from.x, 0);
        compare(text.selectedText, "quick");
        mouseDoubleClickSequence(text, text.positionToRectangle(12).x, 12);
        compare(text.selectedText, "brown");
        keyClick(Qt.Key_X);
        keyClick(Qt.Key_Backspace);
        compare(text.text, testCase.words);
        keySequence(StandardKey.SelectAll);
        compare(text.selectedText, testCase.words);
    }

    function test_fingerScrollsThePage() {
        const page = createTemporaryObject(pageComponent, testCase) as Flickable;
        const touch = touchEvent(page);
        touch.press(0, page, 50, 100).commit();
        for (let y = 90; y >= 30; y -= 10) {
            // Qt gives one move a frame
            wait(20);
            touch.move(0, page, 50, y).commit();
        }
        tryVerify(() => page.contentY > 0);
        touch.release(0, page, 50, 30).commit();
    }

    // A page that another owner keeps (a page stack makes it), shown in an item that is deleted
    // before the page: as the item is deleted, the page hides its header and moves its content
    // while the items above it are going. A SelectableText with the platform's selection
    // controls works out nothing of the style's controls then.
    function test_pageOutlivesItsHolder() {
        failOnWarning(/TypeError/);
        const holder = createTemporaryObject(holderComponent, testCase) as Holder;
        verify(holder);
        const page = rowsPageComponent.createObject(null) as RowsPage;
        verify(page);
        page.parent = holder.inner;
        const repeater = page.repeater as Repeater;
        compare(repeater.count, 3);
        compare(page.Theme.selectionControls, Theme.PlatformControls);
        holder.destroy();
        wait(0);
        page.destroy();
        wait(0);
    }

    // What brings a dragged selection into view is there only with the style's controls, while
    // the text has the focus
    function test_caretRevealOnlyForStyleControls() {
        const text = makePair().readable;
        const handles = text.selectionHandles;
        text.Theme.selectionControls = Theme.PlatformControls;
        text.forceActiveFocus();
        verify(text.activeFocus);
        compare(handles.caretReveal, null);
        text.Theme.selectionControls = Theme.StyleControls;
        verify(handles.caretReveal);
        text.focus = false;
        compare(handles.caretReveal, null);
    }

    width: 400
    height: 400
    visible: true
    when: windowShown
    name: "SelectableText"

    FontLoader {
        id: roboto

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    Component {
        id: pairComponent

        Pair {}
    }

    Component {
        id: pageComponent

        Flickable {
            id: page

            width: 200
            height: 150
            contentHeight: long.height

            SelectableText {
                id: long

                Theme.brightness: Theme.Light
                width: page.width
                text: testCase.words.repeat(10)
            }
        }
    }

    // A row of a list as an app makes it: a title and a subtitle in layouts in layouts, the
    // subtitle a SelectableText on every other row and hidden on the rest, and a button at the end
    component Row: Item {
        id: row

        property alias text: subtitle

        required property int index

        implicitWidth: content.implicitWidth + 32
        implicitHeight: content.implicitHeight + 16

        RowLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            spacing: 0

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Label {
                        Layout.fillWidth: true
                        text: "Title " + row.index
                        wrapMode: Text.Wrap
                    }
                    SelectableText {
                        id: subtitle

                        Layout.fillWidth: true
                        visible: row.index % 2 === 0
                        text: "Row " + row.index
                    }
                }
            }
            RowLayout {
                Layout.leftMargin: implicitWidth > 0 ? 12 : 0
                spacing: 4

                TextButton {
                    text: "More"
                }
            }
        }
    }

    component Holder: Item {
        property alias inner: inner

        width: 400
        height: 400

        Item {
            id: inner

            anchors.fill: parent
        }
    }

    component RowsPage: Page {
        property alias repeater: rowsRepeater

        Theme.brightness: Theme.Light
        width: 200
        height: 400
        header: Label {
            text: "Rows"
        }

        Flickable {
            id: rowsFlickable

            anchors.fill: parent
            contentHeight: rowsColumn.implicitHeight

            ColumnLayout {
                id: rowsColumn

                width: rowsFlickable.width
                spacing: 0

                Repeater {
                    id: rowsRepeater

                    model: 3
                    delegate: Row {
                        Layout.fillWidth: true
                    }
                }
            }
        }
    }

    Component {
        id: holderComponent

        Holder {}
    }

    Component {
        id: rowsPageComponent

        RowsPage {}
    }
}
