// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtTest
import Material3

// The style's DialogButtonBox, the source's actions of an AlertDialog (dialog.dart:898-918):
// the order of the buttons on every layout of Qt, the row at the end edge with 8 between
// the buttons, the column when they do not fit (flutter: widgets/overflow_bar.dart,
// read at 3.41.7), what the box does with buttons an app hides, and the signals that close
// a dialog. Also here: a footer an app makes itself, which is no box.
//
// The window is the scene of the reference: 360 x 320.
TestCase {
    id: testCase

    component PlainDialog: Dialog {
        Theme.platform: Theme.MacOS
        Theme.brightness: Theme.Light
    }

    // A footer whose first button changes the buttons once, as change says, the moment it
    // has a new width
    component ChangingButtons: DialogButtonBox {
        id: changing

        property string change: ""
        property int changes: 0

        function changeNow() {
            const what = changing.change;
            if (what === "")
                return;
            changing.change = "";
            ++changing.changes;
            if (what === "add")
                changing.addItem(extraButtonComponent.createObject(changing.contentItem) as Item);
            else if (what === "remove")
                changing.removeItem(changing.itemAt(1));
            else
                changing.itemAt(2).destroy();
        }

        TextButton {
            text: "One"
            onWidthChanged: changing.changeNow()
        }

        TextButton {
            text: "Two"
        }

        TextButton {
            text: "Three"
        }
    }

    // A press in a real window is given up when another application becomes active
    // meanwhile: a disturbance of the test, not a wrong result (as in tests/auto/ink).
    // A test that presses calls skipIfActivationLost() after the press, before what it
    // asserts about it. Offscreen the application stays active.
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    function openDialog(component: Component, properties: var): Dialog {
        const dialog = createTemporaryObject(component, testCase, properties) as Dialog;
        verify(dialog);
        dialog.open();
        tryCompare(dialog, "opened", true);
        return dialog;
    }

    // The box of an item in the window
    function box(item: Item): rect {
        return item.mapToItem(null, Qt.rect(0, 0, item.width, item.height));
    }

    function textsOf(footer: DialogButtonBox): string {
        const texts = [];
        for (let i = 0; i < footer.count; ++i)
            texts.push((footer.itemAt(i) as TextButton).text);
        return texts.join(",");
    }

    // One order on every platform: the layout is pinned, whatever the platform's default
    function test_layoutIsPinned() {
        const dialog = openDialog(standardComponent, {});
        const footer = dialog.footer as DialogButtonBox;
        compare(footer.buttonLayout, DialogButtonBox.AndroidLayout);
    }

    // Which layout of Qt keeps what order. Buttons without a role stay in the order they
    // are written in on every layout; buttons with a role are sorted by it, differently
    // per layout. The pinned AndroidLayout puts what rejects before what accepts.
    function test_orderPerLayout_data(): list<var> {
        return [
            {
                "tag": "Win",
                "layout": DialogButtonBox.WinLayout
            },
            {
                "tag": "Mac",
                "layout": DialogButtonBox.MacLayout
            },
            {
                "tag": "Kde",
                "layout": DialogButtonBox.KdeLayout
            },
            {
                "tag": "Gnome",
                "layout": DialogButtonBox.GnomeLayout
            },
            {
                "tag": "Android",
                "layout": DialogButtonBox.AndroidLayout
            }
        ];
    }

    function test_orderPerLayout(data: var) {
        const plain = openDialog(threeButtonsComponent, {});
        const plainFooter = plain.footer as DialogButtonBox;
        plainFooter.buttonLayout = data.layout;
        compare(textsOf(plainFooter), "One,Two,Three", "no roles");

        const standard = openDialog(standardComponent, {});
        const standardFooter = standard.footer as DialogButtonBox;
        standardFooter.buttonLayout = data.layout;
        console.log(data.tag + ": standard buttons " + textsOf(standardFooter));
        if (data.layout === DialogButtonBox.AndroidLayout)
            compare(textsOf(standardFooter), "Cancel,OK");
    }

    // Each button in the order of the box, at the end edge, 8 apart (dialog.dart:899,
    // 910-911), each in its own size, centered on the highest
    function test_row() {
        const dialog = openDialog(threeButtonsComponent, {});
        const footer = dialog.footer as DialogButtonBox;
        const one = box(footer.itemAt(0) as Item);
        const two = box(footer.itemAt(1) as Item);
        const three = box(footer.itemAt(2) as Item);
        const background = box(dialog.background);
        // dialog_defaults_m3.g.dart:45-46: 24 to the right and below
        compare(three.x + three.width, background.x + background.width - 24);
        compare(three.y + three.height, background.y + background.height - 24);
        compare(two.x + two.width + 8, three.x);
        compare(one.x + one.width + 8, two.x);
        compare(one.y, three.y);
        // a button keeps its own width: "One" is narrower than the minimum, 56 on macOS
        compare(one.width, 56);
        // a lower button stands in the middle of the highest (flutter:
        // widgets/overflow_bar.dart:572)
        (footer.itemAt(1) as Item).implicitHeight = 20;
        compare(box(footer.itemAt(1) as Item).y, one.y + 6);
        compare(footer.height, 32 + 24);
    }

    // Right to left: the end edge is the left one (flutter: widgets/overflow_bar.dart:519,
    // 557-558)
    function test_mirrored() {
        const dialog = openDialog(threeButtonsComponent, {});
        const footer = dialog.footer as DialogButtonBox;
        footer.LayoutMirroring.enabled = true;
        verify(footer.mirrored);
        const background = box(dialog.background);
        const one = box(footer.itemAt(0) as Item);
        const two = box(footer.itemAt(1) as Item);
        const three = box(footer.itemAt(2) as Item);
        compare(three.x, background.x + 24);
        compare(three.x + three.width + 8, two.x);
        compare(two.x + two.width + 8, one.x);
    }

    // When the row does not fit, all buttons stand below each other, the first on top,
    // each at the end edge, with nothing between them (dialog.dart:912-914, flutter:
    // widgets/overflow_bar.dart:520-539)
    function test_overflow() {
        const dialog = openDialog(longButtonsComponent, {});
        const footer = dialog.footer as DialogButtonBox;
        compare(dialog.width, 280);
        const background = box(dialog.background);
        let y = box(footer).y;
        for (let i = 0; i < footer.count; ++i) {
            const button = box(footer.itemAt(i) as Item);
            compare(button.x + button.width, background.x + background.width - 24, "button " + i + " at the end edge");
            compare(button.y, y, "button " + i + " below the one before");
            y += button.height;
        }
        compare(footer.height, 3 * 32 + 24);
        compare(dialog.implicitFooterHeight, 3 * 32 + 24);
        // in a wider window the dialog grows, and the row fits again
        testCase.Window.window.width = 800;
        tryVerify(() => dialog.width > 280);
        const first = box(footer.itemAt(0) as Item);
        compare(box(footer.itemAt(1) as Item).y, first.y);
        compare(footer.height, 32 + 24);
        testCase.Window.window.width = 360;
        tryCompare(dialog, "width", 280);
        compare(footer.height, 3 * 32 + 24);
    }

    // A button an app hides takes no room
    function test_hiddenButton() {
        const dialog = openDialog(threeButtonsComponent, {});
        const footer = dialog.footer as DialogButtonBox;
        const three = box(footer.itemAt(2) as Item);
        (footer.itemAt(2) as Item).visible = false;
        compare(box(footer.itemAt(1) as Item).x + (footer.itemAt(1) as Item).width, three.x + three.width);
        for (let i = 0; i < 3; ++i)
            (footer.itemAt(i) as Item).visible = false;
        // without a button that is shown the box takes no room, its paddings neither
        compare(footer.height, 0);
        compare(dialog.implicitFooterHeight, 0);
    }

    // An app may add, remove or delete a button when another one tells its new size, which
    // the box does while it places its buttons: all the buttons of then are placed
    function test_buttonsChangeDuringTheLayout_data(): list<var> {
        return [
            {
                "tag": "add",
                "texts": "Longer,Two,Three,Four"
            },
            {
                "tag": "remove",
                "texts": "Longer,Three"
            },
            {
                "tag": "delete",
                "texts": "Longer,Two"
            }
        ];
    }

    function test_buttonsChangeDuringTheLayout(data: var) {
        const dialog = openDialog(changingButtonsComponent, {});
        const footer = dialog.footer as ChangingButtons;
        compare(textsOf(footer), "One,Two,Three");
        footer.change = data.tag;
        (footer.itemAt(0) as TextButton).text = "Longer";
        tryVerify(() => footer.changes === 1);
        compare(footer.change, "");
        tryVerify(() => textsOf(footer) === data.texts, 5000, textsOf(footer));
        wait(0);

        // at the end edge, 8 apart, each in its own size
        let end = box(dialog.background).x + dialog.width - 24;
        for (let i = footer.count - 1; i >= 0; --i) {
            const button = footer.itemAt(i) as TextButton;
            compare(button.width, button.implicitWidth, button.text);
            fuzzyCompare(box(button).x + button.width, end, 0.01, button.text);
            end = box(button).x - 8;
        }
    }

    // A standard button is the style's TextButton; a button with a role closes the dialog
    // as in every style of Qt
    function test_standardButtonsCloseTheDialog() {
        const dialog = openDialog(standardComponent, {});
        const footer = dialog.footer as DialogButtonBox;
        const ok = footer.standardButton(Dialog.Ok) as TextButton;
        verify(ok);
        acceptedSpy.target = dialog;
        mouseClick(ok);
        testCase.skipIfActivationLost();
        compare(acceptedSpy.count, 1);
        tryCompare(dialog, "visible", false);
        compare(dialog.result, Dialog.Accepted);
    }

    // A dialog without buttons gives the box no room (plain.enabled.macos.light.json: the
    // container 116 high)
    function test_noButtons() {
        const dialog = openDialog(noButtonsComponent, {});
        verify(!dialog.footer.visible);
        compare(dialog.implicitFooterHeight, 0);
        // 24 + 32 + 16 + 20 + 24
        compare(dialog.height, 116);
    }

    // The actions have nothing above them, 24 where the dialog has neither an icon nor a
    // title nor content: they are inset from every edge then (dialog.dart:900-908). The
    // buttons are 32 high on macOS.
    function test_topPaddingByWhatIsAbove_data(): list<var> {
        return [
            {
                "tag": "buttons only",
                "component": buttonsOnlyComponent,
                "topPadding": 24,
                // 24 + 32 + 24
                "height": 80
            },
            {
                "tag": "title",
                "component": titleAndButtonsComponent,
                "topPadding": 0,
                // 24 + 32 + 20, then 0 + 32 + 24
                "height": 132
            },
            {
                "tag": "content",
                "component": contentAndButtonsComponent,
                "topPadding": 0,
                // 16 + 20 + 24, then 0 + 32 + 24
                "height": 116
            },
            {
                "tag": "icon",
                "component": iconAndButtonsComponent,
                "topPadding": 0,
                // 24 + 24 + 24, then 0 + 32 + 24
                "height": 128
            }
        ];
    }

    function test_topPaddingByWhatIsAbove(data: var) {
        const dialog = openDialog(data.component, {});
        const footer = dialog.footer as DialogButtonBox;
        verify(footer);
        compare(footer.topPadding, data.topPadding);
        compare(footer.leftPadding, 24);
        compare(footer.rightPadding, 24);
        compare(footer.bottomPadding, 24);
        compare(dialog.height, data.height);
        const button = footer.itemAt(0);
        compare(box(button).y, box(dialog.background).y + dialog.height - 24 - 32);
        compare(button.height, 32);
    }

    // The padding follows what the dialog has while it is open
    function test_topPaddingFollowsTheTitle() {
        const dialog = openDialog(buttonsOnlyComponent, {});
        const footer = dialog.footer as DialogButtonBox;
        compare(footer.topPadding, 24);
        compare(dialog.height, 80);
        dialog.title = "Title";
        compare(footer.topPadding, 0);
        tryCompare(dialog, "height", 132);
        dialog.title = "";
        compare(footer.topPadding, 24);
        tryCompare(dialog, "height", 80);
    }

    // The same before open(): the implicit height is that of the open dialog
    function test_topPaddingBeforeOpen() {
        const dialog = createTemporaryObject(buttonsOnlyComponent, testCase) as Dialog;
        verify(dialog);
        compare((dialog.footer as DialogButtonBox).topPadding, 24);
        compare(dialog.implicitHeight, 80);
    }

    // A padding the app sets stays, as the source's actionsPadding takes the place of the
    // default with its 24 (dialog.dart:908)
    function test_topPaddingOfTheApp() {
        const dialog = openDialog(ownPaddingComponent, {});
        const footer = dialog.footer as DialogButtonBox;
        compare(footer.topPadding, 8);
        // 8 + 32 + 24
        compare(dialog.height, 64);
    }

    // A box that is no dialog's footer has nothing above its buttons
    function test_topPaddingOutsideADialog() {
        const footer = createTemporaryObject(looseBoxComponent, testCase) as DialogButtonBox;
        verify(footer);
        compare(footer.topPadding, 0);
        // 0 + 32 + 24
        compare(footer.implicitHeight, 56);
    }

    // A header an app makes itself stands above the buttons
    function test_topPaddingBelowAnAppHeader() {
        const dialog = openDialog(appHeaderComponent, {});
        const footer = dialog.footer as DialogButtonBox;
        compare(footer.topPadding, 0);
        // 40, then 0 + 32 + 24
        compare(dialog.height, 96);
    }

    // A footer an app makes itself, as apps do with a RowLayout: it is placed at the lower
    // edge, as wide as the dialog, as in every style of Qt. It gets no padding from the
    // style and brings its own.
    function test_appFooter() {
        const dialog = openDialog(appFooterComponent, {});
        const footer = dialog.footer as RowLayout;
        verify(footer);
        verify(footer.visible);
        const background = box(dialog.background);
        const footerBox = box(footer);
        compare(footerBox.x, background.x);
        compare(footerBox.width, background.width);
        compare(footerBox.y + footerBox.height, background.y + background.height);
        compare(dialog.implicitFooterHeight, footer.implicitHeight);
        // 24 + 32 + 16 + 20 + 24, then the footer
        compare(dialog.height, 116 + footer.implicitHeight);
        // the app's margins are its own
        const cancel = footer.children[1] as Item;
        const ok = footer.children[2] as Item;
        compare(box(ok).x + ok.width, background.x + background.width - 24);
        compare(box(cancel).x + cancel.width + 8, box(ok).x);
    }

    width: 360
    height: 320

    SignalSpy {
        id: acceptedSpy

        signalName: "accepted"
    }

    Component {
        id: standardComponent

        PlainDialog {
            title: "Title"
            standardButtons: Dialog.Ok | Dialog.Cancel

            Label {
                text: "Supporting text"
            }
        }
    }

    Component {
        id: threeButtonsComponent

        PlainDialog {
            title: "Title"

            Label {
                text: "Supporting text"
            }

            footer: DialogButtonBox {
                TextButton {
                    text: "One"
                }

                TextButton {
                    text: "Two"
                }

                TextButton {
                    text: "Three"
                }
            }
        }
    }

    Component {
        id: changingButtonsComponent

        PlainDialog {
            title: "Title"
            width: 340

            footer: ChangingButtons {}
        }
    }

    Component {
        id: extraButtonComponent

        TextButton {
            text: "Four"
        }
    }

    Component {
        id: longButtonsComponent

        PlainDialog {
            title: "Title"

            Label {
                text: "Supporting text"
            }

            footer: DialogButtonBox {
                TextButton {
                    text: "A first long action"
                }

                TextButton {
                    text: "Another long action"
                }

                TextButton {
                    text: "Third"
                }
            }
        }
    }

    Component {
        id: noButtonsComponent

        PlainDialog {
            title: "Title"

            Label {
                text: "Supporting text"
            }
        }
    }

    Component {
        id: buttonsOnlyComponent

        PlainDialog {
            footer: DialogButtonBox {
                TextButton {
                    text: "OK"
                }
            }
        }
    }

    Component {
        id: titleAndButtonsComponent

        PlainDialog {
            title: "Title"

            footer: DialogButtonBox {
                TextButton {
                    text: "OK"
                }
            }
        }
    }

    Component {
        id: contentAndButtonsComponent

        PlainDialog {
            Label {
                text: "Supporting text"
            }

            footer: DialogButtonBox {
                TextButton {
                    text: "OK"
                }
            }
        }
    }

    Component {
        id: iconAndButtonsComponent

        AlertDialog {
            Theme.platform: Theme.MacOS
            Theme.brightness: Theme.Light
            icon: "info"

            footer: DialogButtonBox {
                TextButton {
                    text: "OK"
                }
            }
        }
    }

    Component {
        id: ownPaddingComponent

        PlainDialog {
            footer: DialogButtonBox {
                topPadding: 8

                TextButton {
                    text: "OK"
                }
            }
        }
    }

    Component {
        id: looseBoxComponent

        DialogButtonBox {
            Theme.platform: Theme.MacOS

            TextButton {
                text: "OK"
            }
        }
    }

    Component {
        id: appHeaderComponent

        PlainDialog {
            header: Item {
                implicitHeight: 40
            }

            footer: DialogButtonBox {
                TextButton {
                    text: "OK"
                }
            }
        }
    }

    Component {
        id: appFooterComponent

        PlainDialog {
            title: "Title"

            Label {
                text: "Supporting text"
            }

            footer: RowLayout {
                spacing: 8

                Item {
                    Layout.fillWidth: true
                }

                TextButton {
                    text: "Cancel"
                    Layout.bottomMargin: 24
                }

                TextButton {
                    text: "OK"
                    Layout.rightMargin: 24
                    Layout.bottomMargin: 24
                }
            }
        }
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
