// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// The lines of a text begin at the start of the layout they are in, whatever they are
// written in: the source's TextAlign.start goes by the Directionality around the text, where
// Qt's own choice goes by the letters. Each text of the style that can be narrower than its
// room, also by what an ellipsis leaves of it, with Latin and with Hebrew letters, in a layout that is not mirrored, in a mirrored
// page (childrenInherit) and in a control that is mirrored alone.
TestCase {
    id: testCase

    readonly property string latin: "Supporting text that takes more than one line"
    readonly property string hebrew: "שלום עולם שלום עולם שלום"

    name: "TextStart"
    when: windowShown

    function test_start_data(): var {
        const rows = [];
        for (const part of ["tile", "button", "banner", "menuItem", "dialog", "dialogContent", "dialogOption", "tab", "fieldTexts", "fieldError", "tooltip", "snackBar", "appBar", "hint", "input", "multiline", "selectable"]) {
            for (const script of ["latin", "hebrew"]) {
                for (const mirrored of ["no", "page", "alone"])
                    rows.push({
                        "tag": part + ", " + script + ", mirrored: " + mirrored,
                        "part": part,
                        "text": script === "latin" ? testCase.latin : testCase.hebrew,
                        "mirrored": mirrored
                    });
            }
        }
        return rows;
    }

    function test_start(data: var) {
        const stage = createTemporaryObject(stageComponent, testCase.parent, {
            "text": data.text
        }) as Stage;
        verify(stage);
        const part = stage.parts[data.part];
        if (data.mirrored !== "no") {
            // a popup has its place in the overlay, not in the page, and its mirroring from
            // the window; here its own item gets it
            const own = part.control instanceof Item ? part.control : part.control.background.parent;
            const target = data.mirrored === "page" && part.control instanceof Item ? stage : own;
            target.LayoutMirroring.enabled = true;
            target.LayoutMirroring.childrenInherit = data.mirrored === "page";
        }
        const texts = part.texts();
        verify(texts.length > 0);
        for (const text of texts) {
            verify(text);
            compare(text.effectiveHorizontalAlignment, data.mirrored === "no" ? Text.AlignLeft : Text.AlignRight);
        }
    }

    component Part: QtObject {
        required property QtObject control
        required property var texts
    }

    component Stage: Item {
        id: stage

        property string text
        readonly property var parts: ({
                "tile": tilePart,
                "button": buttonPart,
                "banner": bannerPart,
                "menuItem": menuItemPart,
                "dialog": dialogPart,
                "dialogContent": dialogContentPart,
                "dialogOption": dialogOptionPart,
                "tab": tabPart,
                "fieldTexts": fieldTextsPart,
                "fieldError": fieldErrorPart,
                "tooltip": tooltipPart,
                "snackBar": snackBarPart,
                "appBar": appBarPart,
                "hint": hintPart,
                "input": inputPart,
                "multiline": multilinePart,
                "selectable": selectablePart
            })

        // the texts below an item that show the stage's text
        function textsBelow(item: Item): var {
            let found = item instanceof Text && (item as Text).text === stage.text ? [item] : [];
            for (const child of item.children)
                found = found.concat(stage.textsBelow(child));
            return found;
        }

        width: 160
        height: 600

        ListTile {
            id: tile

            width: 160
            title: stage.text
            subtitle: stage.text
        }

        FilledButton {
            id: button

            width: 120
            text: stage.text
        }

        MaterialBanner {
            id: banner

            width: 160
            text: stage.text
        }

        MenuItem {
            id: menuItem

            width: 160
            text: stage.text
        }

        AlertDialog {
            id: dialog

            title: stage.text
            content: stage.text
        }

        SimpleDialogOption {
            id: dialogOption

            width: 160
            text: stage.text
        }

        TabButton {
            id: tab

            width: 100
            text: stage.text
        }

        TextField {
            id: labelledField

            width: 160
            labelText: stage.text
            helperText: stage.text
        }

        TextField {
            id: wrongField

            width: 160
            errorText: stage.text
        }

        Tooltip {
            id: tooltip

            message: stage.text
        }

        SnackBar {
            id: snackBar

            content: stage.text
        }

        AppBar {
            id: appBar

            width: 160
            title: stage.text
        }

        TextField {
            id: emptyField

            width: 160
            placeholderText: stage.text
        }

        TextField {
            id: filledField

            width: 160
            text: stage.text
        }

        MultilineTextField {
            id: multiline

            width: 160
            text: stage.text
            placeholderText: stage.text
        }

        SelectableText {
            id: selectable

            width: 160
            text: stage.text
        }

        Part {
            id: tilePart

            control: tile
            texts: () => [tile.titleItem, tile.subtitleItem]
        }

        Part {
            id: buttonPart

            control: button
            texts: () => [button.labelItem]
        }

        Part {
            id: bannerPart

            control: banner
            texts: () => [banner.labelItem]
        }

        Part {
            id: menuItemPart

            control: menuItem
            texts: () => [menuItem.labelItem]
        }

        Part {
            id: dialogPart

            control: dialog
            texts: () => stage.textsBelow(dialog.header)
        }

        Part {
            id: dialogContentPart

            control: dialog
            texts: () => [dialog.contentItem]
        }

        Part {
            id: dialogOptionPart

            control: dialogOption
            texts: () => [dialogOption.contentItem]
        }

        Part {
            id: tabPart

            control: tab
            texts: () => stage.textsBelow(tab)
        }

        Part {
            id: fieldTextsPart

            control: labelledField
            texts: () => stage.textsBelow(labelledField)
        }

        Part {
            id: fieldErrorPart

            control: wrongField
            texts: () => stage.textsBelow(wrongField)
        }

        Part {
            id: tooltipPart

            control: tooltip
            texts: () => [tooltip.labelItem]
        }

        Part {
            id: snackBarPart

            control: snackBar
            texts: () => [snackBar.labelItem]
        }

        Part {
            id: appBarPart

            control: appBar
            texts: () => stage.textsBelow(appBar)
        }

        Part {
            id: hintPart

            control: emptyField
            texts: () => stage.textsBelow(emptyField)
        }

        Part {
            id: inputPart

            control: filledField
            texts: () => [filledField]
        }

        Part {
            id: multilinePart

            control: multiline
            texts: () => [multiline.hintItem, multiline.editor]
        }

        Part {
            id: selectablePart

            control: selectable
            texts: () => [selectable]
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }
}
