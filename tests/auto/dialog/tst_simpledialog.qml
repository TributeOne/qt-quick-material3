// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// SimpleDialog and SimpleDialogOption: the sizes and places the source's numbers give, rows that
// do not fit the window, the keys, and what a dialog made late and one that closes do. What
// Dialog does for both is in the tests beside this one.
TestCase {
    id: testCase

    property int clicks: 0

    // A popup takes its theme from its parent item, and the test case sets none
    component SceneDialog: SimpleDialog {
        Theme.fontFamily: roboto.name
        Theme.platform: Theme.MacOS
        Theme.brightness: Theme.Light
        title: "Sort by"
    }

    component OptionsDialog: SceneDialog {
        id: options

        property int count: 0
        property alias first: one
        property alias second: two
        property alias repeater: more

        SimpleDialogOption {
            id: one

            text: "Name"
            onClicked: {
                testCase.clicks += 1;
                options.close();
            }
        }
        SimpleDialogOption {
            id: two

            text: "Date"
        }
        Repeater {
            id: more

            model: options.count

            SimpleDialogOption {
                required property int index

                text: "Row " + index
            }
        }
    }

    component RadiosDialog: SceneDialog {
        property alias before: above
        property alias first: one
        property alias second: two
        property alias field: edit

        SimpleDialogOption {
            id: above

            text: "Option"
        }
        RadioListTile {
            id: one

            title: "One"
            checked: true
        }
        RadioListTile {
            id: two

            title: "Two"
        }
        TextField {
            id: edit
        }
    }

    // Rows the app adds when the dialog is made, before the dialog is complete
    component LateDialog: SceneDialog {
        id: late

        Component.onCompleted: {
            for (let i = 0; i < 3; ++i)
                late.rows.push(rowComponent.createObject(late.flickable.contentItem));
        }
    }

    function makeDialog(component: Component, properties: var): SimpleDialog {
        const dialog = createTemporaryObject(component, testCase, properties) as SimpleDialog;
        verify(dialog);
        return dialog;
    }

    function open(dialog: SimpleDialog) {
        dialog.open();
        tryCompare(dialog, "opened", true);
    }

    // The top of an item in the dialog's surface
    function topIn(dialog: SimpleDialog, item: Item): real {
        return item.mapToItem(dialog.background, 0, 0).y;
    }

    function init() {
        testCase.clicks = 0;
    }

    // Title 24 + 28, then 12, rows of 8 + 20 + 8, and 16 (dialog.dart:1097, 1152, 1155)
    function test_sizes() {
        const dialog = makeDialog(optionsComponent, {}) as OptionsDialog;
        const closedHeight = dialog.implicitHeight;
        open(dialog);
        compare(dialog.width, 280);
        compare(dialog.height, 24 + 28 + 12 + 2 * 36 + 16);
        compare(closedHeight, dialog.height);
        compare(topIn(dialog, dialog.titleItem), 24);
        compare((dialog.titleItem as Label).font.pixelSize, 22);
        compare(topIn(dialog, dialog.first), 64);
        compare(topIn(dialog, dialog.second), 100);
        compare(dialog.first.width, 280);
        compare(topIn(dialog, dialog.first.labelItem), 72);
        // one element for assistive technology, the option
        verify(dialog.first.labelItem.Accessible.ignored);
        compare(dialog.first.labelItem.mapToItem(dialog.background, 0, 0).x, 24);
        compare((dialog.first.labelItem as Label).font.pixelSize, 14);
        // the theme reaches the rows too
        dialog.Theme.brightness = Theme.Dark;
        verify(Qt.colorEqual((dialog.first.labelItem as Label).color, dialog.Theme.colorScheme.onSurface));
        verify(!dialog.flickable.interactive || !dialog.flickable.clip);

        // in steps of 56 (dialog.dart:1339)
        dialog.second.implicitWidth = 300;
        tryCompare(dialog, "width", 336);
        compare(dialog.first.width, 336);

        // a text that does not fit wraps, and the dialog is higher by its line
        const height = dialog.height;
        dialog.second.implicitWidth = 100;
        dialog.first.text = "A name that is so long that it does not fit into one line of the dialog, whatever the window leaves";
        tryCompare(dialog, "width", testCase.Window.width - 80);
        tryVerify(() => dialog.first.height === 56 && dialog.height === height + 20);
    }

    // At the text scale 2 the paddings are a third (_scalePadding, dialog.dart:1281-1289,
    // 1896-1901): the title's above and to the sides (:1294-1302), the rows' below, and above
    // without a title (:1319-1329)
    function test_paddingsAtTextScale() {
        const dialog = makeDialog(optionsComponent, {}) as OptionsDialog;
        dialog.Theme.textScale = 2;
        open(dialog);
        compare(dialog.paddingScale, 1 / 3);
        compare(topIn(dialog, dialog.titleItem), 8);
        compare(dialog.titleItem.mapToItem(dialog.background, 0, 0).x, 8);
        const title = dialog.titleItem.height;
        // 12 below the title stays
        compare(topIn(dialog, dialog.first), 8 + title + 12);
        const rows = dialog.second.y + dialog.second.height - dialog.first.y;
        compare(dialog.height, 8 + title + 12 + rows + 16 / 3);
        // without a title the rows have 4 above them
        dialog.title = "";
        tryCompare(dialog, "height", 4 + rows + 16 / 3);
    }

    function test_manyRowsScroll() {
        const dialog = makeDialog(optionsComponent, {
            count: 30
        }) as OptionsDialog;
        open(dialog);
        compare(dialog.height, testCase.Window.height - 48);
        const view = dialog.flickable;
        compare(view.contentHeight, 12 + 32 * 36 + 16);
        compare(view.height, dialog.height - 52);
        verify(view.clip);
        compare(view.contentY, 0);

        // the keyboard brings its row into view, below a title that stands
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            keyClick(Qt.Key_Tab);
        else
            // a Mac whose Tab key leaves out buttons
            dialog.first.forceActiveFocus(Qt.TabFocusReason);
        compare(dialog.first.visualFocus, true);
        keyClick(Qt.Key_Up);
        verify(dialog.first.activeFocus);
        keyClick(Qt.Key_Down);
        verify(dialog.second.activeFocus);
        for (let i = 0; i < 30; ++i)
            keyClick(Qt.Key_Down);
        const last = dialog.repeater.itemAt(29) as SimpleDialogOption;
        verify(last.activeFocus);
        compare(last.mapToItem(view, 0, last.height).y, view.height);
        compare(topIn(dialog, dialog.titleItem), 24);
        keyClick(Qt.Key_Down);
        verify(last.activeFocus);
    }

    // In a group the arrow keys choose, and a text field keeps its keys
    function test_arrowsOfTheRows() {
        const dialog = makeDialog(radiosComponent, {}) as RadiosDialog;
        open(dialog);
        dialog.before.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Down);
        verify(dialog.first.activeFocus);
        keyClick(Qt.Key_Down);
        verify(dialog.second.activeFocus);
        verify(dialog.second.checked);
        keyClick(Qt.Key_Down);
        verify(dialog.first.activeFocus);
        verify(dialog.first.checked);
        dialog.field.forceActiveFocus();
        keyClick(Qt.Key_Up);
        verify(dialog.field.activeFocus);
    }

    function test_option() {
        const dialog = makeDialog(optionsComponent, {}) as OptionsDialog;
        open(dialog);
        dialog.second.forceActiveFocus(Qt.TabFocusReason);
        const spy = createTemporaryObject(spyComponent, testCase, {
            target: dialog.second
        }) as SignalSpy;
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Space);
        compare(spy.count, 2);
        mouseClick(dialog.second, 270, 2);
        compare(spy.count, 3);
        verify(dialog.opened);
        dialog.second.enabled = false;
        mouseClick(dialog.second);
        compare(spy.count, 3);
    }

    // The source's route ignores the pointer while it closes
    function test_noSecondTapWhileClosing() {
        const dialog = makeDialog(optionsComponent, {}) as OptionsDialog;
        open(dialog);
        const middle = dialog.first.mapToItem(testCase.parent, 100, 18);
        mouseClick(testCase.parent, middle.x, middle.y);
        compare(testCase.clicks, 1);
        verify(dialog.visible);
        mouseClick(testCase.parent, middle.x, middle.y);
        compare(testCase.clicks, 1);
        tryCompare(dialog, "visible", false);
        // and opened again it takes them
        open(dialog);
        mouseClick(testCase.parent, middle.x, middle.y);
        compare(testCase.clicks, 2);
    }

    // docs/components.md, "A dialog or a sheet made when it is opened"
    function test_madeWhenOpened() {
        const loader = createTemporaryObject(loaderComponent, testCase) as Loader;
        loader.active = true;
        const dialog = loader.item as SimpleDialog;
        dialog.open();
        compare(dialog.height, 24 + 28 + 12 + 3 * 36 + 16);
        tryCompare(dialog, "opened", true);
        compare(dialog.height, 24 + 28 + 12 + 3 * 36 + 16);
    }

    width: 500
    height: 400
    visible: true
    when: windowShown
    name: "SimpleDialog"

    FontLoader {
        id: roboto

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    Component {
        id: optionsComponent

        OptionsDialog {}
    }

    Component {
        id: radiosComponent

        RadiosDialog {}
    }

    Component {
        id: rowComponent

        SimpleDialogOption {
            text: "Late"
        }
    }

    Component {
        id: loaderComponent

        Loader {
            active: false
            sourceComponent: LateDialog {}
        }
    }

    Component {
        id: spyComponent

        SignalSpy {
            signalName: "clicked"
        }
    }
}
