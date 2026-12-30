// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// The style's Dialog and the extra type AlertDialog: sizes and places against the measure
// files of the original (tools/golden/reference/alert_dialog), the paddings of the cases
// no reference has against the source, colors, the place and the size in the window, and
// titles that wrap. The fade and the pixels are in tst_dialogfade.cpp, the barrier and the
// keys in tst_dialogmodal.qml, the buttons in tst_dialogbuttonbox.qml.
//
// The window is the scene of the reference: 360 x 320. Text is set in Roboto, the family
// of the reference, loaded from tools/golden/fonts.
TestCase {
    id: testCase

    // What QFont makes of the letter spacing 0.1 of labelLarge leaves the width of a
    // button's label a few hundredths off the reference (tests/auto/buttons)
    readonly property real textTolerance: 0.1

    // The scene of the reference (tools/golden/lib/scenes/alert_dialog.dart). A popup
    // takes its theme from its parent item (docs/decisions/0017), here the test case,
    // which sets none: the dialog is given the theme itself.
    component SceneDialog: AlertDialog {
        id: sceneDialog

        property bool actions: true
        property alias cancelButton: cancel
        property alias okButton: ok

        Theme.fontFamily: roboto.name
        title: "Title"
        content: "Supporting text"

        footer: DialogButtonBox {
            TextButton {
                id: cancel

                text: "Cancel"
                visible: sceneDialog.actions
            }

            TextButton {
                id: ok

                text: "OK"
                visible: sceneDialog.actions
            }
        }
    }

    component PlainDialog: Dialog {
        Theme.fontFamily: roboto.name
        Theme.platform: Theme.MacOS
    }

    // A footer with a long button the app hides, and a short one
    component HiddenButtonDialog: PlainDialog {
        id: hiddenButtonDialog

        property bool hideButton: true

        title: "Title"

        footer: DialogButtonBox {
            TextButton {
                text: "A button the app hides, with a long label"
                visible: !hiddenButtonDialog.hideButton
            }

            TextButton {
                text: "OK"
            }
        }
    }

    function openScene(properties: var, platform: int, dark: bool): SceneDialog {
        const dialog = createTemporaryObject(sceneComponent, testCase, properties) as SceneDialog;
        verify(dialog);
        dialog.Theme.platform = platform;
        dialog.Theme.brightness = dark ? Theme.Dark : Theme.Light;
        dialog.open();
        tryCompare(dialog, "opened", true);
        return dialog;
    }

    function openDialog(component: Component, properties: var): Dialog {
        const dialog = createTemporaryObject(component, testCase, properties) as Dialog;
        verify(dialog);
        dialog.open();
        tryCompare(dialog, "opened", true);
        return dialog;
    }

    // The box of a part in the window
    function box(part: Item): rect {
        return part.mapToItem(null, Qt.rect(0, 0, part.width, part.height));
    }

    function compareBox(part: Item, expected: var, what: string) {
        verify(part, what);
        const actual = box(part);
        fuzzyCompare(actual.x, expected[0], textTolerance, what + " x");
        fuzzyCompare(actual.y, expected[1], 0.001, what + " y");
        fuzzyCompare(actual.width, expected[2], textTolerance, what + " width");
        fuzzyCompare(actual.height, expected[3], 0.001, what + " height");
    }

    function compareExactBox(part: Item, expected: var, what: string) {
        verify(part, what);
        const actual = box(part);
        compare(actual.x, expected[0], what + " x");
        compare(actual.y, expected[1], what + " y");
        compare(actual.width, expected[2], what + " width");
        compare(actual.height, expected[3], what + " height");
    }

    function sameColor(a: color, b: color): bool {
        return Qt.colorEqual(a, b);
    }

    function test_robotoIsLoaded() {
        compare(roboto.status, FontLoader.Ready);
        compare(robotoMedium.status, FontLoader.Ready);
        const dialog = openScene({}, Theme.MacOS, false);
        compare((dialog.titleItem as Text).fontInfo.family, "Roboto");
        compare((dialog.contentTextItem as Text).fontInfo.family, "Roboto");
        compare(testCase.Window.width, 360);
        compare(testCase.Window.height, 320);
    }

    // The parts of every measure file of tools/golden/reference/alert_dialog, in logical
    // pixels of the scene
    function test_reference_data(): list<var> {
        return [
            {
                "tag": "actions.enabled.ios.light.json",
                "platform": Theme.IOS,
                "dark": false,
                "container": [40, 66, 280, 188],
                "title": [64, 90, 232, 32],
                "content": [64, 138, 232, 20],
                "action0": [156.484, 186, 67.516, 40],
                "action1": [232, 186, 64, 40]
            },
            {
                "tag": "actions.enabled.ios.dark.json",
                "platform": Theme.IOS,
                "dark": true,
                "container": [40, 66, 280, 188],
                "title": [64, 90, 232, 32],
                "content": [64, 138, 232, 20],
                "action0": [156.484, 186, 67.516, 40],
                "action1": [232, 186, 64, 40]
            },
            {
                "tag": "actions.enabled.macos.light.json",
                "platform": Theme.MacOS,
                "dark": false,
                "container": [40, 74, 280, 172],
                "title": [64, 98, 232, 32],
                "content": [64, 146, 232, 20],
                "action0": [164.484, 190, 67.516, 32],
                "action1": [240, 190, 56, 32]
            },
            {
                "tag": "actions.enabled.macos.dark.json",
                "platform": Theme.MacOS,
                "dark": true,
                "container": [40, 74, 280, 172],
                "title": [64, 98, 232, 32],
                "content": [64, 146, 232, 20],
                "action0": [164.484, 190, 67.516, 32],
                "action1": [240, 190, 56, 32]
            },
            {
                "tag": "plain.enabled.macos.light.json",
                "platform": Theme.MacOS,
                "dark": false,
                "actions": false,
                "container": [40, 102, 280, 116],
                "title": [64, 126, 232, 32],
                "content": [64, 174, 232, 20]
            },
            {
                "tag": "icon.enabled.ios.light.json",
                "platform": Theme.IOS,
                "dark": false,
                "icon": [168, 70, 24, 24],
                "container": [40, 46, 280, 228],
                "title": [64, 110, 232, 32],
                "content": [64, 158, 232, 20],
                "action0": [156.484, 206, 67.516, 40],
                "action1": [232, 206, 64, 40]
            },
            {
                "tag": "icon.enabled.macos.light.json",
                "platform": Theme.MacOS,
                "dark": false,
                "icon": [168, 78, 24, 24],
                "container": [40, 54, 280, 212],
                "title": [64, 118, 232, 32],
                "content": [64, 166, 232, 20],
                "action0": [164.484, 210, 67.516, 32],
                "action1": [240, 210, 56, 32]
            }
        ];
    }

    function test_reference(data: var) {
        const dialog = openScene({
            "actions": data.actions ?? true,
            "icon": data.icon !== undefined ? "delete_outline" : ""
        }, data.platform, data.dark);

        compareExactBox(dialog.background, data.container, "container");
        compareExactBox(dialog.titleItem, data.title, "title");
        compareExactBox(dialog.contentTextItem, data.content, "content");
        if (data.icon !== undefined)
            compareExactBox(dialog.iconItem, data.icon, "icon");
        else
            compare(dialog.iconItem, null);
        if (data.action0 !== undefined) {
            // the buttons as the interface promises them: footer.itemAt(i), the painted
            // box its background
            const footer = dialog.footer as DialogButtonBox;
            compare(footer.count, 2);
            compare(footer.itemAt(0), dialog.cancelButton);
            compare(footer.itemAt(1), dialog.okButton);
            compareBox((footer.itemAt(0) as TextButton).background, data.action0, "action_0");
            compareBox((footer.itemAt(1) as TextButton).background, data.action1, "action_1");
            // the right edge of the last button is where the reference has it, exactly
            compare(box((footer.itemAt(1) as TextButton).background).x, data.action1[0]);
            verify((footer.itemAt(0) as TextButton).labelItem);
        } else {
            // hidden buttons: the box takes no room
            compare(dialog.footer.height, 0);
            compare(dialog.implicitFooterHeight, 0);
        }
    }

    // The baselines of the measure files, below the upper edge of the line: 24.163 for
    // the title and 14.795 for the content in all seven (122.163 - 98, 160.795 - 146 in
    // actions.enabled.macos.light.json). The port places the glyphs by the line height
    // in whole pixels (docs/decisions/0009), which the reference does not: computed with
    // Roboto's metrics that is 0.040 and 0.010 off. Qt gives the offsets in 128ths of a
    // pixel.
    function test_baselines() {
        const dialog = openScene({}, Theme.MacOS, false);
        const title = dialog.titleItem as Text;
        const content = dialog.contentTextItem as Text;
        console.log("baselines: title " + title.baselineOffset + " (reference 24.163), content " + content.baselineOffset + " (reference 14.795)");
        fuzzyCompare(title.baselineOffset, 24.163, 0.041);
        fuzzyCompare(content.baselineOffset, 14.795, 0.011);
        // in the window: the line's top plus the offset, as the reference measures it
        fuzzyCompare(box(title).y + title.baselineOffset, 122.163, 0.041);
        fuzzyCompare(box(content).y + content.baselineOffset, 160.795, 0.011);
    }

    // Insets of the safe area, as a phone's window has them, on the overlay
    function setInsets(item: Item, left: real, top: real, right: real, bottom: real) {
        item.SafeArea.additionalMargins.left = left;
        item.SafeArea.additionalMargins.top = top;
        item.SafeArea.additionalMargins.right = right;
        item.SafeArea.additionalMargins.bottom = bottom;
    }

    // SafeArea around the dialog (dialog.dart:1849-1850): the dialog is in the middle of the
    // part of the window inside the insets, and keeps 40 and 24 from that part's edges. The
    // keyboard covers the lower inset, which counts no more then.
    function test_safeArea() {
        const dialog = openScene({
            "actions": false
        }, Theme.MacOS, false);
        const overlay = dialog.Overlay.overlay;
        compareExactBox(dialog.background, [40, 102, 280, 116], "no insets");
        try {
            // the room is 20 to 360 and 40 to 290: 340 - 80 wide, its middle at 190, 165
            setInsets(overlay, 20, 40, 0, 30);
            compareExactBox(dialog.background, [60, 107, 260, 116], "insets");
            setInsets(overlay, 0, 40, 20, 30);
            compareExactBox(dialog.background, [40, 107, 260, 116], "inset at the right");

            // a keyboard lower than the inset moves nothing, a higher one ends the room
            ViewInsets.bottom = 20;
            wait(150);
            compareExactBox(dialog.background, [40, 107, 260, 116], "low keyboard");
            ViewInsets.bottom = 100;
            tryVerify(() => Math.abs(box(dialog.background).y - 72) < 0.001, 5000, "above the keyboard");
            ViewInsets.bottom = undefined;
            tryVerify(() => Math.abs(box(dialog.background).y - 107) < 0.001, 5000, "without the keyboard");

            // a place of the app's own stays
            dialog.anchors.centerIn = undefined;
            dialog.x = 10;
            dialog.y = 12;
            const own = box(dialog.background);
            compare(own.x, 10);
            compare(own.y, 12);
        } finally {
            ViewInsets.bottom = undefined;
            setInsets(overlay, 0, 0, 0, 0);
        }
    }

    function test_safeAreaLimitsTheHeight() {
        const dialog = openDialog(highComponent, {});
        const overlay = dialog.Overlay.overlay;
        compare(dialog.height, 320 - 48);
        try {
            setInsets(overlay, 0, 40, 0, 30);
            compare(dialog.height, 320 - 48 - 70);
            compare(box(dialog.background).y, 40 + 24);
        } finally {
            setInsets(overlay, 0, 0, 0, 0);
        }
    }

    // A phone with a notch and a home indicator (dialog.dart:1849-1850). Without useSafeArea all of
    // the window is the room, and the keyboard, which is no part of the safe area, ends it
    // for both (dialog.dart:270-272).
    function test_useSafeArea_data(): list<var> {
        return [
            {
                "tag": "true",
                "safe": true,
                // the middle of 40 to 290, of 40 to 290 and of 40 to 220
                "still": 107,
                "low": 107,
                "high": 72,
                // 24 from both ends of the room
                "highest": [64, 202],
                "aboveTheKeyboard": [64, 132]
            },
            {
                "tag": "false",
                "safe": false,
                // the middle of 0 to 320, of 0 to 300 and of 0 to 220
                "still": 102,
                "low": 92,
                "high": 52,
                "highest": [24, 272],
                "aboveTheKeyboard": [24, 172]
            }
        ];
    }

    function test_useSafeArea(data: var) {
        const dialog = openScene({
            "actions": false
        }, Theme.MacOS, false);
        const overlay = dialog.Overlay.overlay;
        verify(dialog.useSafeArea, "it is on by itself");
        dialog.useSafeArea = data.safe;
        const at = y => tryVerify(() => Math.abs(box(dialog.background).y - y) < 0.001, 5000, "y " + y);
        try {
            setInsets(overlay, 0, 40, 0, 30);
            compareExactBox(dialog.background, [40, data.still, 280, 116], "notch");
            // lower than the inset of the home indicator, and higher
            ViewInsets.bottom = 20;
            wait(150);
            at(data.low);
            compareExactBox(dialog.background, [40, data.low, 280, 116], "low keyboard");
            ViewInsets.bottom = 100;
            at(data.high);
            ViewInsets.bottom = undefined;
            at(data.still);
            // a notch at the side of a phone that lies on it
            setInsets(overlay, 20, 0, 0, 0);
            // until the keyboard's inset is all gone: above, it was still on its way under the safe area's 30
            at(102);
            compareExactBox(dialog.background, data.safe ? [60, 102, 260, 116] : [40, 102, 280, 116], "side");
        } finally {
            ViewInsets.bottom = undefined;
            setInsets(overlay, 0, 0, 0, 0);
        }
    }

    function test_useSafeAreaLimitsTheHeight_data(): list<var> {
        return test_useSafeArea_data();
    }

    function test_useSafeAreaLimitsTheHeight(data: var) {
        const dialog = openDialog(highComponent, {
            "useSafeArea": data.safe
        });
        const overlay = dialog.Overlay.overlay;
        try {
            setInsets(overlay, 0, 40, 0, 30);
            compare([box(dialog.background).y, dialog.height], data.highest);
            ViewInsets.bottom = 100;
            tryCompare(dialog, "height", data.aboveTheKeyboard[1]);
            tryVerify(() => Math.abs(box(dialog.background).y - data.aboveTheKeyboard[0]) < 0.001, 5000, "y");
        } finally {
            ViewInsets.bottom = undefined;
            setInsets(overlay, 0, 0, 0, 0);
        }
    }

    function test_colors_data(): list<var> {
        // generated/color_scheme_defaults.g.dart: surfaceContainerHigh :47 and :99,
        // onSurface :36 and :88, secondary :20 and :72
        return [
            {
                "tag": "light",
                "dark": false,
                "container": "#ece6f0",
                "text": "#1d1b20",
                "icon": "#625b71"
            },
            {
                "tag": "dark",
                "dark": true,
                "container": "#2b2930",
                "text": "#e6e0e9",
                "icon": "#ccc2dc"
            }
        ];
    }

    function test_colors(data: var) {
        const dialog = openScene({
            "icon": "delete_outline"
        }, Theme.MacOS, data.dark);
        // dialog_defaults_m3.g.dart:27
        verify(sameColor((dialog.background as Rectangle).color, data.container), "container " + (dialog.background as Rectangle).color);
        compare((dialog.background as Rectangle).color, dialog.Theme.colorScheme.surfaceContainerHigh);
        // dialog_defaults_m3.g.dart:15
        compare((dialog.background as Rectangle).radius, 28);
        // the text theme's color (typography.dart:240-245, 371-380)
        verify(sameColor((dialog.titleItem as Text).color, data.text), "title " + (dialog.titleItem as Text).color);
        verify(sameColor((dialog.contentTextItem as Text).color, data.text), "content " + (dialog.contentTextItem as Text).color);
        // dialog_defaults_m3.g.dart:24
        verify(sameColor((dialog.iconItem as Icon).color, data.icon), "icon " + (dialog.iconItem as Icon).color);
        compare((dialog.iconItem as Icon).name, "delete_outline");
        // an app's own color
        dialog.iconColor = "#ff0000";
        verify(sameColor((dialog.iconItem as Icon).color, "#ff0000"));
    }

    function test_textStyles() {
        const dialog = openScene({}, Theme.MacOS, false);
        const title = dialog.titleItem as Text;
        // headlineSmall (generated/typography_defaults_m3.g.dart:62-70)
        compare(title.font.pixelSize, 24);
        compare(title.font.weight, Font.Normal);
        compare(title.lineHeight, 32);
        const content = dialog.contentTextItem as Text;
        // bodyMedium (generated/typography_defaults_m3.g.dart:142-150)
        compare(content.font.pixelSize, 14);
        compare(content.font.weight, Font.Normal);
        compare(content.font.letterSpacing, 0.25);
        compare(content.lineHeight, 20);
        // dialog.dart:861
        compare(title.effectiveHorizontalAlignment, Text.AlignLeft);
        dialog.icon = "info";
        compare(title.effectiveHorizontalAlignment, Text.AlignHCenter);
        dialog.icon = "";
        compare(title.effectiveHorizontalAlignment, Text.AlignLeft);
    }

    // What no reference shows: the paddings by what the dialog has (dialog.dart:812-824,
    // 841-847, 873-879, dialog_defaults_m3.g.dart:45-46). Heights of the parts on macOS:
    // icon 24, title 32, content 20, buttons 32.
    function test_paddingsByParts_data(): list<var> {
        return [
            {
                "tag": "title only",
                "title": "Title",
                // 24 + 32 + 20
                "height": 76,
                "titleY": 24
            },
            {
                "tag": "content only",
                "content": "Supporting text",
                // 16 + 20 + 24
                "height": 60,
                "contentY": 16
            },
            {
                "tag": "title and actions",
                "title": "Title",
                "actions": true,
                // 24 + 32 + 20 + 32 + 24
                "height": 132,
                "titleY": 24,
                "actionsY": 76
            },
            {
                "tag": "content and actions",
                "content": "Supporting text",
                "actions": true,
                // 16 + 20 + 24 + 32 + 24
                "height": 116,
                "contentY": 16,
                "actionsY": 60
            },
            {
                "tag": "icon only",
                "icon": "info",
                // 24 + 24 + 24
                "height": 72,
                "iconY": 24
            },
            {
                "tag": "icon and content",
                "icon": "info",
                "content": "Supporting text",
                // 24 + 24 + 0, then 16 + 20 + 24
                "height": 108,
                "iconY": 24,
                "contentY": 64
            },
            {
                "tag": "icon and title",
                "icon": "info",
                "title": "Title",
                // 24 + 24 + 16, then 0 + 32 + 20
                "height": 116,
                "iconY": 24,
                "titleY": 64
            },
            {
                "tag": "actions only",
                "actions": true,
                // with nothing above them the actions have 24 above (dialog.dart:900-903):
                // 24 + 32 + 24
                "height": 80,
                "actionsY": 24
            },
            {
                "tag": "nothing",
                "height": 0
            }
        ];
    }

    function test_paddingsByParts(data: var) {
        const dialog = openScene({
            "title": data.title ?? "",
            "content": data.content ?? "",
            "icon": data.icon ?? "",
            "actions": data.actions ?? false
        }, Theme.MacOS, false);
        compare(dialog.height, data.height);
        compare(dialog.width, 280);
        const top = dialog.y;
        compare(top, (320 - data.height) / 2);
        if (data.titleY !== undefined) {
            compareExactBox(dialog.titleItem, [64, top + data.titleY, 232, 32], "title");
        } else {
            compare(dialog.titleItem, null);
        }
        if (data.contentY !== undefined) {
            compareExactBox(dialog.contentTextItem, [64, top + data.contentY, 232, 20], "content");
        } else {
            compare(dialog.contentTextItem, null);
        }
        if (data.iconY !== undefined) {
            compareExactBox(dialog.iconItem, [168, top + data.iconY, 24, 24], "icon");
        } else {
            compare(dialog.iconItem, null);
        }
        if (data.actionsY !== undefined) {
            compareExactBox(dialog.okButton, [240, top + data.actionsY, 56, 32], "OK");
        }
        verify(dialog.header.visible === (data.title !== undefined || data.icon !== undefined));
    }

    // The paddings to the sides and above the first part shrink with the text scale, to a
    // third at 2 and above: _scalePadding (dialog.dart:798-804, 1896-1901) as the source applies
    // it (dialog.dart:827-833, 850-858, 881-889); those between the parts and below stay
    function test_paddingsAtTextScale_data(): list<var> {
        return [
            {
                "tag": "2",
                "scale": 2,
                "factor": 1 / 3
            },
            {
                "tag": "1.5",
                "scale": 1.5,
                "factor": 2 / 3
            },
            {
                "tag": "3",
                "scale": 3,
                "factor": 1 / 3
            },
            {
                "tag": "1",
                "scale": 1,
                "factor": 1
            },
            {
                "tag": "0.5",
                "scale": 0.5,
                "factor": 1
            }
        ];
    }

    function test_paddingsAtTextScale(data: var) {
        const dialog = openScene({}, Theme.MacOS, false);
        dialog.Theme.textScale = data.scale;
        compare(dialog.paddingScale, data.factor);
        const side = 24 * data.factor;
        // title and content: the title's top scaled, the content's top 16 stays
        compare(dialog.leftPadding, side);
        compare(dialog.rightPadding, side);
        compare(dialog.topPadding, 16);
        compare(dialog.bottomPadding, 24);
        fuzzyCompare(box(dialog.titleItem).x - box(dialog.background).x, side, 0.001, "title x");
        fuzzyCompare(box(dialog.titleItem).y - box(dialog.background).y, side, 0.001, "title y");
        fuzzyCompare(dialog.titleItem.width, dialog.width - 2 * side, 0.001, "title width");

        // an icon above: its top scaled, the title right below it
        dialog.icon = "info";
        fuzzyCompare(box(dialog.iconItem).y - box(dialog.background).y, side, 0.001, "icon y");
        fuzzyCompare(box(dialog.titleItem).y - box(dialog.iconItem).y, 24 + 16, 0.001, "title below the icon");
        compare(dialog.topPadding, 16);

        // content alone: its top scaled
        dialog.icon = "";
        dialog.title = "";
        compare(dialog.topPadding, 16 * data.factor);
        compare(dialog.bottomPadding, 24);
    }

    // Written by an app with what Qt's Dialog has, the dialog is the source's: the places
    // of actions.enabled.macos.light.json
    function test_plainDialogLooksLikeTheSource() {
        const dialog = openDialog(standardComponent, {});
        compareExactBox(dialog.background, [40, 74, 280, 172], "container");
        compareExactBox(dialog.titleItem, [64, 98, 232, 32], "title");
        // the content is the app's Label, in its own width
        const label = dialog.contentChildren[0] as Item;
        compare(box(label).x, 64);
        compare(box(label).y, 146);
        compare(label.height, 20);
        const footer = dialog.footer as DialogButtonBox;
        compare(footer.count, 2);
        const cancel = footer.itemAt(0) as TextButton;
        const ok = footer.itemAt(1) as TextButton;
        verify(cancel);
        verify(ok);
        compare(cancel.text, "Cancel");
        compare(ok.text, "OK");
        compare(footer.standardButton(Dialog.Cancel), cancel);
        compareBox(cancel.background, [164.484, 190, 67.516, 32], "action_0");
        compareBox(ok.background, [240, 190, 56, 32], "action_1");

        // the title is Qt's and may change while the dialog is open
        dialog.title = "";
        compare(dialog.titleItem, null);
        verify(!dialog.header.visible);
        // 16 + 20 + 24 + 32 + 24
        compare(dialog.height, 116);
        dialog.title = "Title";
        compare(dialog.height, 172);
    }

    // A Dialog without children has no content: no padding, and 20 below the title
    // (dialog.dart:845)
    function test_plainDialogWithoutContent() {
        const dialog = openDialog(emptyComponent, {});
        compare(dialog.topPadding, 0);
        compare(dialog.bottomPadding, 0);
        compare(dialog.height, 76);
        compareExactBox(dialog.titleItem, [64, 146, 232, 32], "title");
    }

    // Several children give the content no implicit height, in every style of Qt: the
    // app says how high it is. The paddings are there all the same.
    function test_plainDialogWithSeveralChildren() {
        const dialog = openDialog(severalComponent, {});
        compare(dialog.topPadding, 16);
        compare(dialog.bottomPadding, 24);
        // 24 + 32 + 16 + 50 + 24
        compare(dialog.height, 146);
        compare(dialog.contentItem.y, 72);
        compare(dialog.contentItem.height, 50);
    }

    // dialog.dart:277-278, 944, 35: as wide as the widest part asks to be, at least 280,
    // at most the window less 40 on each side
    function test_width() {
        const dialog = openScene({
            "content": "A text that is longer than the dialog is wide by itself and has to wrap"
        }, Theme.MacOS, false);
        compare(dialog.width, 280);
        const content = dialog.contentTextItem as Text;
        verify(content.implicitWidth > 232);
        verify(content.lineCount > 1);
        // the part is the whole block of the lines
        compare(content.height, content.lineCount * 20);
        compare(dialog.height, 24 + 32 + 16 + content.lineCount * 20 + 24 + 32 + 24);
        compare(box(dialog.background).y, (320 - dialog.height) / 2);

        // in a wider window the same dialog is as wide as its text, up to the window's
        // width less 80
        testCase.Window.window.width = 500;
        tryCompare(dialog, "width", Math.min(420, Math.ceil(content.implicitWidth) + 48));
        compare(box(dialog.background).x, (500 - dialog.width) / 2);
        // in a narrow one the minimum gives way (BoxConstraints.enforce)
        testCase.Window.window.width = 300;
        tryCompare(dialog, "width", 220);
        compare(box(dialog.background).x, 40);
        testCase.Window.window.width = 360;
        tryCompare(dialog, "width", 280);
    }

    // contentContent stands where the text would, with its paddings (dialog.dart:872-894),
    // as wide as the room between them and as high as it asks to be
    function test_contentItem() {
        const dialog = openScene({
            "content": ""
        }, Theme.MacOS, false);
        // 24 + 32 + 20 + 32 + 24
        compare(dialog.height, 132);
        const item = createTemporaryObject(blockComponent, testCase) as Item;
        dialog.contentContent = item;
        // 24 + 32 + 16 + 50 + 24 + 32 + 24
        tryCompare(dialog, "height", 202);
        compare(dialog.width, 280);
        const top = (320 - 202) / 2;
        compareExactBox(dialog.titleItem, [64, top + 24, 232, 32], "title");
        compareExactBox(item, [64, top + 72, 232, 50], "content");
        compareExactBox(dialog.okButton, [240, top + 146, 56, 32], "OK");
        compare(dialog.contentTextItem, null);

        // it may grow while the dialog is open
        item.implicitHeight = 80;
        tryCompare(dialog, "height", 232);
        compare(item.height, 80);

        // taken away, the dialog has no content again and the item is no child
        dialog.contentContent = null;
        tryCompare(dialog, "height", 132);
        verify(item.parent === null);
    }

    // Without a title the item has the text's 16 above it
    function test_contentItemWithoutTitle() {
        const item = createTemporaryObject(blockComponent, testCase) as Item;
        const dialog = openScene({
            "title": "",
            "content": "",
            "actions": false,
            "contentContent": item
        }, Theme.MacOS, false);
        // 16 + 50 + 24
        compare(dialog.height, 90);
        compareExactBox(item, [64, 115 + 16, 232, 50], "content");
    }

    // Where both are set the item wins, as with titleContent of a ListTile, and the text is
    // back when the item goes
    function test_contentItemWinsOverTheText() {
        const dialog = openScene({}, Theme.MacOS, false);
        const label = dialog.contentTextItem as Text;
        verify(label);
        const item = createTemporaryObject(blockComponent, testCase) as Item;
        dialog.contentContent = item;
        compare(dialog.contentTextItem, null);
        compare(label.text, "");
        verify(item.visible);
        tryCompare(dialog, "height", 202);
        dialog.contentContent = null;
        compare(dialog.contentTextItem, label);
        compare(label.text, "Supporting text");
        tryCompare(dialog, "height", 172);
    }

    // Another item takes the place of the first, which is let go
    function test_contentItemReplaced() {
        const first = createTemporaryObject(blockComponent, testCase) as Item;
        const second = createTemporaryObject(blockComponent, testCase, {
            "implicitHeight": 30
        }) as Item;
        const dialog = openScene({
            "contentContent": first
        }, Theme.MacOS, false);
        compare(dialog.height, 202);
        dialog.contentContent = second;
        tryCompare(dialog, "height", 182);
        verify(first.parent === null);
        compareExactBox(second, [64, 69 + 72, 232, 30], "content");
    }

    // The item's own width counts for the dialog's: at least 280, at most the window less
    // 40 on each side (dialog.dart:277-278, 944, 35)
    function test_contentItemWidth() {
        const item = createTemporaryObject(blockComponent, testCase, {
            "implicitWidth": 300
        }) as Item;
        const dialog = openScene({
            "contentContent": item
        }, Theme.MacOS, false);
        compare(dialog.width, 280);
        compare(item.width, 232);
        testCase.Window.window.width = 500;
        tryCompare(dialog, "width", 348);
        compare(item.width, 300);
        testCase.Window.window.width = 360;
        tryCompare(dialog, "width", 280);
    }

    // An item that asks for more than the window has gets the room that the title and the
    // actions leave (Flexible, dialog.dart:939)
    function test_contentItemIsLimitedByTheWindow() {
        const item = createTemporaryObject(blockComponent, testCase, {
            "implicitHeight": 1000
        }) as Item;
        const dialog = openScene({
            "contentContent": item
        }, Theme.MacOS, false);
        compare(dialog.height, 320 - 48);
        // 272 less 24 + 32 + 16 above it and 24 + 32 + 24 below
        compareExactBox(item, [64, 24 + 72, 232, 120], "content");
    }

    // What the item is for: a field that takes the keys. Its text has the dialog's font.
    function test_contentItemTakesText() {
        const field = createTemporaryObject(fieldComponent, testCase) as TextField;
        const dialog = openScene({
            "title": "Rename",
            "contentContent": field
        }, Theme.MacOS, false);
        compare(field.width, 232);
        compare(field.height, field.implicitHeight);
        field.forceActiveFocus();
        tryCompare(field, "activeFocus", true);
        keyClick(Qt.Key_A);
        compare(field.text, "a");
        dialog.close();
        tryCompare(dialog, "visible", false);
        compare(field.text, "a");
    }

    // An app that reads the implicit size before open() gets what the open dialog has:
    // the header counts with its title and icon. Buttons the app hides: see
    // test_hiddenButtonCountsBeforeOpen().
    function test_implicitSizeBeforeOpen_data(): list<var> {
        return [
            {
                tag: "title",
                component: emptyComponent
            },
            {
                tag: "long title",
                component: longTitleComponent
            },
            {
                tag: "icon and title",
                component: iconComponent
            }
        ];
    }

    function test_implicitSizeBeforeOpen(data: var) {
        // wide enough that the window does not cap the width
        testCase.Window.window.width = 800;
        try {
            tryCompare(testCase.Overlay.overlay, "width", 800);
            const dialog = createTemporaryObject(data.component, testCase) as Dialog;
            verify(dialog);
            const width = dialog.implicitWidth;
            const height = dialog.implicitHeight;
            dialog.open();
            tryCompare(dialog, "opened", true);
            compare(width, dialog.implicitWidth, "implicitWidth");
            compare(height, dialog.implicitHeight, "implicitHeight");
            dialog.close();
            tryCompare(dialog, "visible", false);
            compare(dialog.implicitWidth, width, "implicitWidth after close()");
            compare(dialog.implicitHeight, height, "implicitHeight after close()");
        } finally {
            testCase.Window.window.width = 360;
        }
    }

    // Known deviation (Dialog.qml): before open() a button of the footer that the app
    // hides counts, as if it were shown; while the dialog is open it does not. Every item
    // of a closed popup is hidden, and Qt offers no public way to read an item's own
    // visible flag below a hidden parent, so the box cannot tell the button apart then.
    function test_hiddenButtonCountsBeforeOpen() {
        // wide enough that the window does not cap the width
        testCase.Window.window.width = 800;
        try {
            tryCompare(testCase.Overlay.overlay, "width", 800);
            const shown = createTemporaryObject(hiddenButtonComponent, testCase, {
                hideButton: false
            }) as HiddenButtonDialog;
            verify(shown);
            const dialog = createTemporaryObject(hiddenButtonComponent, testCase) as HiddenButtonDialog;
            verify(dialog);
            // the long button makes the dialog wider than 280
            verify(shown.implicitWidth > 280);
            compare(dialog.implicitWidth, shown.implicitWidth, "before open()");
            dialog.open();
            tryCompare(dialog, "opened", true);
            compare(dialog.implicitWidth, 280, "while open");
        } finally {
            testCase.Window.window.width = 360;
        }
    }

    // dialog.dart:35: 24 above and below; the content gets what is left
    // (dialog.dart:935-941)
    function test_heightIsLimitedByTheWindow() {
        const dialog = openScene({
            "content": "Line\nLine\nLine\nLine\nLine\nLine\nLine\nLine\nLine\nLine\nLine\nLine\nLine\nLine\nLine"
        }, Theme.MacOS, false);
        compare(dialog.height, 320 - 48);
        compare(box(dialog.background).y, 24);
        // the buttons stay where they belong
        compare(box(dialog.okButton).y + 32 + 24, 24 + 272);
        compare(dialog.contentTextItem.height, 272 - 24 - 32 - 16 - 24 - 32 - 24);
    }

    // An app reported a binding loop on implicitHeight with titles that wrap in the
    // dialog of another style. Any warning that names a binding loop fails this.
    function test_wrappingTitleMakesNoBindingLoop_data(): list<var> {
        return [
            {
                "tag": "AlertDialog",
                "component": sceneComponent
            },
            {
                "tag": "AlertDialog, width from the window",
                "component": sceneComponent,
                "bindWidth": true
            },
            {
                "tag": "Dialog",
                "component": standardComponent
            },
            {
                "tag": "Dialog, width from the window",
                "component": standardComponent,
                "bindWidth": true
            }
        ];
    }

    function test_wrappingTitleMakesNoBindingLoop(data: var) {
        failOnWarning(/[Bb]inding loop/);
        const longTitle = "A title that is far too long for one line of a dialog in a narrow window";
        const dialog = createTemporaryObject(data.component, testCase, {
            "title": longTitle
        }) as Dialog;
        verify(dialog);
        if (data.bindWidth)
            dialog.width = Qt.binding(() => Math.min(440, testCase.Window.width - 32));
        dialog.open();
        tryCompare(dialog, "opened", true);
        const title = dialog.titleItem as Text;
        verify(title.lineCount > 1, "lines: " + title.lineCount);
        compare(title.width, dialog.width - 48);
        // the part is the whole block of the lines
        compare(title.height, title.lineCount * 32);
        compare(dialog.implicitHeaderHeight, 24 + title.lineCount * 32);
        const lines = title.lineCount;

        // the title changes while the dialog is open, and the window's width
        dialog.title = "Short";
        compare(title.lineCount, 1);
        dialog.title = longTitle + " " + longTitle;
        verify(title.lineCount > lines);
        for (const width of [300, 500, 240, 360]) {
            testCase.Window.window.width = width;
            tryCompare(testCase.Window, "width", width);
            tryVerify(() => title.width === dialog.width - 48);
            compare(dialog.implicitHeaderHeight, 24 + title.lineCount * 32);
        }
        dialog.close();
        tryCompare(dialog, "visible", false);
        dialog.open();
        tryCompare(dialog, "opened", true);
        compare(title.height, title.lineCount * 32);
    }

    // The dialog centers itself in the window whatever its parent is; an app overrides it
    function test_place() {
        const holder = createTemporaryObject(holderComponent, testCase);
        const dialog = createTemporaryObject(sceneComponent, holder, {
            "actions": false
        }) as SceneDialog;
        dialog.Theme.platform = Theme.MacOS;
        dialog.open();
        tryCompare(dialog, "opened", true);
        compare(dialog.parent, holder);
        compareExactBox(dialog.background, [40, 102, 280, 116], "centered in the window");
        // a height that is odd: the middle is between whole pixels (Alignment.center)
        dialog.height = 117;
        compare(box(dialog.background).y, 101.5);
        dialog.height = undefined;

        dialog.anchors.centerIn = holder;
        compareExactBox(dialog.background, [100 + 50 - 140, 150 + 40 - 58, 280, 116], "centered in its parent");
        dialog.anchors.centerIn = undefined;
        dialog.x = -90;
        dialog.y = 4;
        compareExactBox(dialog.background, [10, 154, 280, 116], "at x and y");
        dialog.width = 300;
        dialog.height = 150;
        compareExactBox(dialog.background, [10, 154, 300, 150], "with its own size");
    }

    function test_defaults() {
        const dialog = createTemporaryObject(sceneComponent, testCase) as SceneDialog;
        compare(dialog.popupType, Popup.Item);
        compare(dialog.modal, true);
        compare(dialog.dim, true);
        compare(dialog.focus, true);
        compare(dialog.barrierDismissible, true);
        compare(dialog.closePolicy, Popup.CloseOnEscape | Popup.CloseOnReleaseOutside);
        dialog.barrierDismissible = false;
        compare(dialog.closePolicy, Popup.NoAutoClose);
        compare(dialog.spacing, 0);
        compare(dialog.leftPadding, 24);
        compare(dialog.rightPadding, 24);
        compare(dialog.topPadding, 16);
        compare(dialog.bottomPadding, 24);
        compare(dialog.icon, "");
        // an app can make it modeless
        dialog.modal = false;
        compare(dialog.modal, false);
    }

    width: 360
    height: 320

    FontLoader {
        id: roboto

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    FontLoader {
        id: robotoMedium

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Medium.ttf")
    }

    Component {
        id: highComponent

        PlainDialog {
            title: "Title"

            Item {
                implicitWidth: 100
                implicitHeight: 1000
            }
        }
    }

    Component {
        id: sceneComponent

        SceneDialog {}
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
        id: emptyComponent

        PlainDialog {
            title: "Title"
        }
    }

    Component {
        id: longTitleComponent

        PlainDialog {
            title: "A title that is longer than the narrowest dialog"
        }
    }

    Component {
        id: iconComponent

        AlertDialog {
            Theme.fontFamily: roboto.name
            Theme.platform: Theme.MacOS
            icon: "favorite"
            title: "Title"
            content: "Supporting text"
        }
    }

    Component {
        id: blockComponent

        Rectangle {
            implicitWidth: 100
            implicitHeight: 50
        }
    }

    Component {
        id: fieldComponent

        TextField {
            labelText: "Name"
            border: TextField.Outline
        }
    }

    Component {
        id: hiddenButtonComponent

        HiddenButtonDialog {}
    }

    Component {
        id: severalComponent

        PlainDialog {
            title: "Title"
            contentHeight: 50

            Label {
                text: "One"
            }

            Label {
                y: 20
                text: "Two"
            }
        }
    }

    Component {
        id: holderComponent

        Item {
            x: 100
            y: 150
            width: 100
            height: 80
        }
    }
}
