// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtTest
import Material3

// What ShaderWarmup draws (ShaderWays.qml) holds the parts of the style as they draw: a part
// that draws only once something showed it is shown there. Whether a way is drawn at all is
// what tools/pipelines tells, with the graphics card.
TestCase {
    id: testCase

    function magnifiersIn(item: Item): list<TextMagnifier> {
        let found = [];
        for (let i = 0; i < item.children.length; ++i) {
            const child = item.children[i];
            if (child instanceof TextMagnifier)
                found.push(child);
            found = found.concat(testCase.magnifiersIn(child));
        }
        return found;
    }

    // The lens of a magnifier is hidden until its finger is at the line (TextMagnifier.qml)
    function test_theLensShows() {
        const ways = createTemporaryObject(waysComponent, testCase.parent) as ShaderWays;
        verify(ways);
        const magnifiers = testCase.magnifiersIn(ways);
        // plain and in a layer
        compare(magnifiers.length, 2);
        for (const magnifier of magnifiers) {
            compare(magnifier.shown, true);
            compare(magnifier.visible, true);
            compare(magnifier.lensItem, magnifier);
        }
    }

    function cupertinoMagnifiersIn(item: Item): list<CupertinoTextMagnifier> {
        let found = [];
        for (let i = 0; i < item.children.length; ++i) {
            const child = item.children[i];
            if (child instanceof CupertinoTextMagnifier)
                found.push(child);
            found = found.concat(testCase.cupertinoMagnifiersIn(child));
        }
        return found;
    }

    // That of iOS is transparent until it comes, and draws what it shows of its sources only
    // (CupertinoTextMagnifier.qml)
    function test_theLensOfIosShows() {
        const ways = createTemporaryObject(waysComponent, testCase.parent) as ShaderWays;
        verify(ways);
        const magnifiers = testCase.cupertinoMagnifiersIn(ways);
        compare(magnifiers.length, 2);
        for (const magnifier of magnifiers) {
            compare(magnifier.progress, 1);
            compare(magnifier.visible, true);
            compare(magnifier.sources.length, 1);
        }
    }

    name: "ShaderWays"
    when: windowShown
    width: 100
    height: 100

    Component {
        id: waysComponent

        ShaderWays {}
    }
}
