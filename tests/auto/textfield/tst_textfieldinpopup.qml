// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// TextField inside the module's Dialog, in an app whose color scheme is dark and whose
// theme is light: the dialog's fields have the light colors before open(), right after it
// and settled, without a fade from dark. The source's dialog takes the theme of the place
// it is shown from (InheritedTheme.capture). Two places for the light theme:
// - "window": Theme.brightness light on the window, nothing on the dialog;
// - "item": Theme.brightness light on an item in the window, which declares the dialog;
//   the window has no Theme.
// The dark color scheme: Theme.System, the default brightness, follows
// QStyleHints::colorScheme (src/material3/theme/theme.cpp, systemIsDark()), which the test
// sets to dark through Application.styleHints.colorScheme (writable since Qt 6.8) and
// resets afterwards. Offscreen the platform ignores that request, and the test skips
// itself. A change of the theme that an app makes on purpose is animated by the source
// through AnimatedTheme, which is not ported; it is not tested here.
//
// It prints the colors at moments after open(), in real time, for the report.
TestCase {
    id: testCase

    // The three fields of the dialog
    component Fields: Column {
        readonly property alias filledField: filled
        readonly property alias outlinedField: outlined
        readonly property alias focusedField: focused

        spacing: 8

        TextField {
            id: filled

            width: 280
            filled: true
            labelText: "Filled"
        }

        TextField {
            id: outlined

            width: 280
            border: TextField.Outline
            labelText: "Outlined"
        }

        TextField {
            id: focused

            width: 280
            filled: true
            focus: true
            labelText: "Focused"
        }
    }

    // A window of its own for each case, with the dialog, its fields and the item whose
    // Theme is the light one
    component Scene: Window {
        property Dialog dialog
        property Fields fields
        property Item themed

        // On the main screen: without a position Qt placed the window partly outside any
        // screen
        x: 80
        y: 80
        width: 480
        height: 480
        visible: true
    }

    // The light theme on the window
    component WindowScene: Scene {
        dialog: windowDialog
        fields: windowFields
        themed: contentItem
        Theme.brightness: Theme.Light
        Theme.platform: Theme.MacOS

        Dialog {
            id: windowDialog

            Fields {
                id: windowFields
            }
        }
    }

    // The light theme on an item in the window, which declares the dialog
    component ItemScene: Scene {
        dialog: itemDialog
        fields: itemFields
        themed: lightItem

        Item {
            id: lightItem

            anchors.fill: parent
            Theme.brightness: Theme.Light
            Theme.platform: Theme.MacOS

            Dialog {
                id: itemDialog

                Fields {
                    id: itemFields
                }
            }
        }
    }

    function init() {
        Application.styleHints.colorScheme = Qt.ColorScheme.Dark;
    }

    function cleanup() {
        Application.styleHints.colorScheme = Qt.ColorScheme.Unknown;
    }

    // What may differ: 8 bits per channel
    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step && Math.abs(a.a - b.a) <= step;
    }

    function textOf(part: Item): Text {
        return part instanceof Text ? part as Text : part.children[0] as Text;
    }

    function outlineOf(field: TextField): Outline {
        const children = field.background.children;
        for (let i = 0; i < children.length; ++i) {
            if (children[i] instanceof Outline)
                return children[i] as Outline;
        }
        return null;
    }

    // The colors of a field: the border as drawn, the label, the fill, the input
    function colorsOf(field: TextField): var {
        const outlined = field.border === TextField.Outline;
        return {
            "border": outlined ? outlineOf(field).color : (field.indicatorItem as Rectangle).color,
            "label": textOf(field.labelItem).color,
            "fill": (field.background as Rectangle).color,
            "input": field.color
        };
    }

    function describe(colors: var): string {
        return "border " + colors.border + ", label " + colors.label + ", fill " + colors.fill + ", input " + colors.input;
    }

    // The settled colors of a field in the light theme, by the source's defaults
    // (generated/input_decorator_defaults_m3.g.dart:41, :59-60, :65, :88, :134-137;
    // generated/text_field_defaults_m3.g.dart:12-15)
    function lightColors(field: TextField, s: colorScheme, focused: bool): var {
        const filled = field.filled;
        return {
            "border": focused ? s.primary : filled ? s.onSurfaceVariant : s.outline,
            "label": focused ? s.primary : s.onSurfaceVariant,
            "fill": filled ? s.surfaceContainerHighest : Qt.rgba(0, 0, 0, 0),
            "input": s.onSurface
        };
    }

    function compareColors(field: TextField, expected: var, names: var, what: string) {
        const actual = colorsOf(field);
        for (const name of names)
            verify(sameColor(actual[name], expected[name]), what + ", " + name + ": " + actual[name] + ", expected " + expected[name]);
    }

    function createScene(where: string): Scene {
        const scene = createTemporaryObject(where === "window" ? windowComponent : itemComponent, testCase) as Scene;
        verify(scene);
        // Offscreen the platform keeps its own color scheme (Qt.ColorScheme.Unknown, which
        // Theme takes as light) and ignores the application's request: this needs a window
        if (Application.styleHints.colorScheme !== Qt.ColorScheme.Dark)
            skip("The platform does not take a color scheme from the application: " + Application.styleHints.colorScheme);
        verify(waitForRendering(scene.contentItem));
        return scene;
    }

    function fieldOf(scene: Scene, name: string): TextField {
        return name === "filled" ? scene.fields.filledField : name === "outlined" ? scene.fields.outlinedField : scene.fields.focusedField;
    }

    function test_unfocusedField_data(): list<var> {
        const rows = [];
        for (const where of ["window", "item"]) {
            for (const field of ["filled", "outlined"])
                rows.push({
                    "tag": where + ", " + field,
                    "where": where,
                    "field": field
                });
        }
        return rows;
    }

    // Light before, right after and settled, for each of the four colors
    function test_unfocusedField(row: var) {
        const scene = createScene(row.where);
        const field = fieldOf(scene, row.field);
        const expected = lightColors(field, scene.themed.Theme.colorScheme, false);
        const all = ["border", "label", "fill", "input"];
        compare(field.Theme.dark, false, "dark before open()");
        compareColors(field, expected, all, "before open()");

        scene.dialog.open();
        wait(20);
        console.log(row.tag, "20 ms after open():", describe(colorsOf(field)));
        compareColors(field, expected, all, "20 ms after open()");
        wait(380);
        console.log(row.tag, "400 ms after open():", describe(colorsOf(field)));
        compareColors(field, expected, all, "settled");
    }

    function test_focusedField_data(): list<var> {
        return [
            {
                "tag": "window",
                "where": "window"
            },
            {
                "tag": "item",
                "where": "item"
            }
        ];
    }

    // The field that gets the focus with the opening: light before; right after, the fill
    // and the input light (its border and label are then on their way from the light
    // theme's enabled colors to primary, which is the focus's own transition); settled
    // all four. The focus comes when the field's window is active, which in a real window
    // can take longer than the transition: the test waits for activeFocus, then for the
    // transition (167 ms, input_decorator.dart:42) to end, and checks that the settled
    // colors stay.
    function test_focusedField(row: var) {
        const scene = createScene(row.where);
        const field = fieldOf(scene, "focused");
        const s = scene.themed.Theme.colorScheme;
        compare(field.Theme.dark, false, "dark before open()");
        compareColors(field, lightColors(field, s, false), ["border", "label", "fill", "input"], "before open()");

        scene.dialog.open();
        wait(20);
        console.log(row.tag, "focused, 20 ms after open():", describe(colorsOf(field)));
        compareColors(field, lightColors(field, s, true), ["fill", "input"], "20 ms after open()");
        tryVerify(() => field.activeFocus, 5000, "the field gets the focus");
        const settled = lightColors(field, s, true);
        const all = ["border", "label", "fill", "input"];
        tryVerify(() => all.every(name => sameColor(colorsOf(field)[name], settled[name])), 1000, "the four colors reach the light focused ones");
        console.log(row.tag, "focused, settled:", describe(colorsOf(field)));
        // twice the transition later: nothing runs on
        wait(2 * 167);
        compareColors(field, settled, all, "settled");
    }

    name: "TextFieldInPopup"
    when: windowShown

    Component {
        id: windowComponent

        WindowScene {}
    }

    Component {
        id: itemComponent

        ItemScene {}
    }
}
