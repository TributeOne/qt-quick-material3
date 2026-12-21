// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// A text that gives a style's multiple has that style's line with Theme.nativeLineHeight too
// (decision 0030): a SelectableText with bodyLarge's font and multiple has the lines of a Label
// with bodyLarge's font and pixelLineHeight, with the input off and on. A multiple of no style
// stays the app's.
TestCase {
    id: testCase

    name: "NativeLineTexts"
    when: windowShown

    function createPair(nativeLineHeight: bool): Pair {
        const pair = createTemporaryObject(pairComponent, testCase) as Pair;
        verify(pair);
        pair.Theme.platform = Theme.MacOS;
        // the system font by its name: the platform's family is another one with the platform
        // plugin offscreen
        pair.Theme.fontFamily = ".AppleSystemUIFont";
        pair.Theme.nativeLineHeight = nativeLineHeight;
        return pair;
    }

    function test_selectableTextHasTheLabelsLines_data() {
        return [
            {
                tag: "off",
                nativeLineHeight: false
            },
            {
                tag: "on",
                nativeLineHeight: true
            }
        ];
    }

    function test_selectableTextHasTheLabelsLines(data) {
        const pair = createPair(data.nativeLineHeight);
        const style = pair.Theme.textTheme.bodyLarge;
        compare(pair.label.height, 2 * style.pixelLineHeight);
        compare(pair.readable.height, pair.label.height);
        if (style.nativeLineHeight)
            verify(style.pixelLineHeight !== 24);

        // another style's multiple and size
        const title = pair.Theme.textTheme.titleLarge;
        pair.readable.font = title.font;
        pair.readable.lineHeight = title.lineHeight;
        compare(pair.readable.height, 2 * title.pixelLineHeight);

        // a multiple of no style
        pair.readable.lineHeight = 2;
        compare(pair.readable.height, 2 * 44);
    }

    component Pair: Item {
        property alias readable: readable
        property alias label: label

        width: 300
        height: 200

        SelectableText {
            id: readable

            width: 300
            text: "One\nTwo"
            font: Theme.textTheme.bodyLarge.font
            lineHeight: Theme.textTheme.bodyLarge.lineHeight
        }

        Label {
            id: label

            y: 100
            width: 300
            text: "One\nTwo"
            font: Theme.textTheme.bodyLarge.font
            lineHeight: Theme.textTheme.bodyLarge.pixelLineHeight
        }
    }

    Component {
        id: pairComponent

        Pair {}
    }
}
