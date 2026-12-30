// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

TestCase {
    id: testCase

    // An icon below an item whose layout direction the test sets
    component Directed: Item {
        property alias icon: iconItem

        width: 48
        height: 48

        Icon {
            id: iconItem

            size: 48
        }
    }

    // A window with a menu, a dialog and a popup that all stay open
    component OpenWindow: Window {
        property alias menu: menuItem
        property alias dialog: dialogItem
        property alias popup: popupItem

        // a popup menu draws its entries' icons in this level only
        Theme.styleVariant: Theme.Material3Expressive
        width: 400
        height: 400

        Menu {
            id: menuItem

            closePolicy: Popup.NoAutoClose

            MenuItem {
                text: "Edit"
                icon.name: "edit"
            }
        }

        Dialog {
            id: dialogItem

            closePolicy: Popup.NoAutoClose
            contentItem: Item {
                // its icon is the style's own
                CloseButton {}
            }
        }

        Popup {
            id: popupItem

            closePolicy: Popup.NoAutoClose

            Icon {
                name: "home"
            }
        }
    }

    // Black unless the test says otherwise: the tests that look at pixels read the ink
    // against the white background below.
    function createIcon(properties: var): Icon {
        return createTemporaryObject(iconComponent, testCase, Object.assign({
            color: "#000000"
        }, properties)) as Icon;
    }

    function createDirected(name: string): Directed {
        const directed = createTemporaryObject(directedComponent, testCase) as Directed;
        directed.icon.name = name;
        directed.icon.color = "#000000";
        return directed;
    }

    function glyphOf(icon: Icon): Text {
        return icon.children[0] as Text;
    }

    // How many pixels of a grabbed image are drawn on. An item is grabbed as the window
    // shows it: a black icon on the white background.
    function inkOf(image: var): int {
        let count = 0;
        for (let y = 0; y < image.height; ++y) {
            for (let x = 0; x < image.width; ++x) {
                if (image.red(x, y) < 255)
                    ++count;
            }
        }
        return count;
    }

    // The share of pixels in which two grabbed images of the same size differ, the second
    // one read from right to left if flipped is set. A pixel differs when it is drawn on in
    // one image and not in the other; less than that is the edge of a shape that Qt's text
    // rendering places a fraction of a pixel apart in the mirror image.
    function differenceOf(first: var, second: var, flipped: bool): real {
        let count = 0;
        for (let y = 0; y < first.height; ++y) {
            for (let x = 0; x < first.width; ++x) {
                const other = flipped ? second.width - 1 - x : x;
                if (Math.abs(first.red(x, y) - second.red(other, y)) > 160)
                    ++count;
            }
        }
        return count / (first.width * first.height);
    }

    function test_defaults() {
        const icon = createIcon({});
        verify(icon);
        compare(icon.name, "");
        compare(icon.size, 24); // flutter: widgets/icon_theme_data.dart:52
        compare(icon.valid, false);
        compare(icon.implicitWidth, 24);
        compare(icon.implicitHeight, 24);
        compare(icon.width, 24);
        compare(icon.height, 24);
    }

    function test_sizeSetsWidthAndHeight() {
        const icon = createIcon({
            name: "play_arrow",
            size: 40
        });
        compare(icon.width, 40);
        compare(icon.height, 40);
        compare(glyphOf(icon).font.pixelSize, 40);
        icon.size = 18;
        compare(icon.width, 18);
        compare(icon.height, 18);
        compare(glyphOf(icon).font.pixelSize, 18);
    }

    function test_glyphIsCenteredInALargerItem() {
        const icon = createIcon({
            name: "play_arrow",
            width: 100,
            height: 60
        });
        const glyph = glyphOf(icon);
        // the glyph keeps the icon's size and is not stretched
        compare(glyph.font.pixelSize, 24);
        fuzzyCompare(glyph.x + glyph.width / 2, 50, 0.5);
        fuzzyCompare(glyph.y + glyph.height / 2, 30, 0.5);
    }

    function test_valid() {
        const icon = createIcon({
            name: "play_arrow"
        });
        compare(icon.valid, true);
        icon.name = "";
        compare(icon.valid, false);
        icon.name = "zoom_out_rounded";
        compare(icon.valid, true);
        // the upstream name of ten_k: a name of the font's list, not of the source
        ignoreWarning(/no icon named "10k"/);
        icon.name = "10k";
        compare(icon.valid, false);
    }

    // The same names with Material Symbols Rounded, switched while the icon is there
    function test_iconSet_data() {
        return [
            {
                tag: "outline",
                name: "settings",
                // MaterialSymbolsRounded.codepoints
                code: 0xe8b8,
                family: "Material Symbols Rounded Outline"
            },
            {
                tag: "the style in a name counts nothing",
                name: "home_outlined",
                code: 0xe9b2,
                family: "Material Symbols Rounded Outline"
            },
            {
                tag: "filled",
                name: "play_arrow_filled",
                code: 0xe037,
                family: "Material Symbols Rounded Filled"
            },
            {
                tag: "another name there",
                name: "info_outline",
                code: 0xe88e,
                family: "Material Symbols Rounded Outline"
            },
            {
                tag: "no symbol",
                name: "wordpress",
                // MaterialIconsRound-Regular.codepoints:2185
                code: 0xea9f,
                family: "Material Icons Round"
            }
        ];
    }

    // The first Icon that draws a name below an item
    function iconBelow(item: Item): Icon {
        for (const child of item.children) {
            const icon = child as Icon;
            const found = icon !== null && icon.name !== "" ? icon : iconBelow(child);
            if (found !== null)
                return found;
        }
        return null;
    }

    // What is open follows a change of the set at once: a menu, a dialog and a popup, with
    // icons the app set and icons the style's parts set
    function test_iconSetReachesWhatIsOpen() {
        if (IconData.symbolFontFamilies()[0] === "")
            skip("built without Material Symbols Rounded");
        const window = createTemporaryObject(openComponent, testCase) as OpenWindow;
        window.show();
        window.menu.open();
        window.dialog.open();
        window.popup.open();
        tryCompare(window.popup, "opened", true);
        tryCompare(window.dialog, "opened", true);
        tryCompare(window.menu, "opened", true);
        const icons = [iconBelow(window.menu.itemAt(0)), iconBelow(window.dialog.contentItem), iconBelow(window.popup.contentItem)];
        for (const icon of icons) {
            verify(icon);
            compare(glyphOf(icon).font.family, "Material Icons");
        }
        window.Theme.iconSet = Theme.MaterialSymbolsRounded;
        for (const icon of icons)
            compare(glyphOf(icon).font.family, "Material Symbols Rounded Outline");
        window.Theme.iconSet = undefined;
        for (const icon of icons)
            compare(glyphOf(icon).font.family, "Material Icons");
    }

    function test_iconSet(data: var) {
        if (IconData.symbolFontFamilies()[0] === "")
            skip("built without Material Symbols Rounded");
        const icon = createIcon({
            name: data.name
        });
        const glyph = glyphOf(icon);
        const before = [glyph.text, glyph.font.family];
        verify(icon.valid);
        icon.Theme.iconSet = Theme.MaterialSymbolsRounded;
        verify(icon.valid);
        compare(glyph.font.family, data.family);
        compare(glyph.text.codePointAt(0), data.code);
        // the lines of all the fonts are one em high, so the glyph is centered as before
        compare(glyph.height, icon.size);
        icon.Theme.iconSet = undefined;
        compare([glyph.text, glyph.font.family], before);
    }

    // With the source's icons _filled is the icon without it, unless that is a name itself
    function test_filledOfTheSourcesIcons() {
        const icon = createIcon({
            name: "play_arrow"
        });
        const glyph = glyphOf(icon);
        const playArrow = glyph.text;
        icon.name = "play_arrow_filled";
        compare(icon.valid, true);
        compare(glyph.text, playArrow);
        compare(glyph.font.family, "Material Icons");
    }

    function test_glyphIsTheCodePoint() {
        const icon = createIcon({
            name: "play_arrow"
        });
        const glyph = glyphOf(icon);
        compare(glyph.text.length, 1);
        compare(glyph.text.codePointAt(0), 0xe037); // MaterialIcons-Regular.codepoints:1509
        icon.name = "arrow_back";
        compare(glyph.text.length, 1);
        compare(glyph.text.codePointAt(0), 0xe5c4); // MaterialIcons-Regular.codepoints:164
    }

    function test_fontFamilyFollowsTheName_data() {
        return [
            {
                tag: "regular",
                name: "play_arrow",
                family: "Material Icons"
            },
            {
                tag: "outlined",
                name: "play_arrow_outlined",
                family: "Material Icons Outlined"
            },
            {
                tag: "rounded",
                name: "play_arrow_rounded",
                family: "Material Icons Round"
            },
            {
                tag: "sharp",
                name: "play_arrow_sharp",
                family: "Material Icons Sharp"
            },
            // tools/icons/reassigned.txt: the original's drawing is the outlined one
            {
                tag: "playlist_add",
                name: "playlist_add",
                family: "Material Icons Outlined"
            }
        ];
    }

    function test_fontFamilyFollowsTheName(data) {
        compare(IconData.fontFamilies.length, 4);
        const icon = createIcon({
            name: "square"
        });
        const glyph = glyphOf(icon);
        compare(glyph.font.family, "Material Icons");
        icon.name = data.name;
        compare(IconData.fontFamily(data.name), data.family);
        compare(glyph.font.family, data.family);
        // the font the text is drawn with, not only the one asked for
        compare(glyph.fontInfo.family, data.family);
    }

    // The same code point (crop_square, MaterialIconsRound-Regular.codepoints:492 and
    // MaterialIconsSharp-Regular.codepoints:492) is another drawing in the font of each
    // style: the corners of the square differ.
    function test_stylesAreDifferentDrawings() {
        const rounded = createIcon({
            name: "crop_square_rounded",
            size: 96
        });
        const sharp = createIcon({
            name: "crop_square_sharp",
            size: 96,
            x: 100
        });
        compare(glyphOf(rounded).text, glyphOf(sharp).text);
        const roundedImage = grabImage(rounded);
        const sharpImage = grabImage(sharp);
        verify(inkOf(roundedImage) > 100, "ink: " + inkOf(roundedImage));
        verify(inkOf(sharpImage) > 100, "ink: " + inkOf(sharpImage));
        verify(differenceOf(roundedImage, sharpImage, false) > 0, "the same picture");
    }

    function test_knownNameIsDrawn() {
        const icon = createIcon({
            name: "play_arrow",
            size: 48
        });
        const image = grabImage(icon);
        // the triangle covers a good part of the box: more than a stray pixel
        verify(inkOf(image) > image.width * image.height / 10, "ink: " + inkOf(image));
    }

    function test_everyStyleIsDrawn_data() {
        return [
            {
                tag: "outlined",
                name: "zoom_out_outlined"
            },
            {
                tag: "rounded",
                name: "zoom_out_rounded"
            },
            {
                tag: "sharp",
                name: "zoom_out_sharp"
            }
        ];
    }

    function test_everyStyleIsDrawn(data) {
        const icon = createIcon({
            name: data.name,
            size: 48
        });
        const image = grabImage(icon);
        verify(inkOf(image) > image.width * image.height / 20, "ink: " + inkOf(image));
    }

    function test_unknownNameDrawsNothingAndWarnsOnce() {
        ignoreWarning(/no icon named "tst_icon_unknown"/);
        const icon = createIcon({
            name: "tst_icon_unknown",
            size: 48
        });
        compare(icon.valid, false);
        compare(icon.width, 48);
        compare(icon.height, 48);
        compare(inkOf(grabImage(icon)), 0);

        // the same name again, on this item and on another one: no second warning
        failOnWarning(/no icon named/);
        icon.name = "";
        icon.name = "tst_icon_unknown";
        const second = createIcon({
            name: "tst_icon_unknown"
        });
        compare(second.valid, false);
    }

    function test_emptyNameDrawsNothingAndDoesNotWarn() {
        failOnWarning(/no icon named/);
        const icon = createIcon({
            size: 48
        });
        compare(inkOf(grabImage(icon)), 0);
    }

    function test_colorApplies() {
        const icon = createIcon({
            name: "square",
            size: 48,
            color: "#ff0000"
        });
        let image = grabImage(icon);
        // the middle of a filled square
        const x = Math.floor(image.width / 2);
        const y = Math.floor(image.height / 2);
        compare(image.red(x, y), 255);
        compare(image.green(x, y), 0);
        compare(image.blue(x, y), 0);

        icon.color = "#0000ff";
        image = grabImage(icon);
        compare(image.red(x, y), 0);
        compare(image.blue(x, y), 255);
    }

    function test_defaultColorFollowsTheBrightness() {
        const directed = createTemporaryObject(directedComponent, testCase) as Directed;
        directed.Theme.brightness = Theme.Light;
        // kDefaultIconDarkColor (constants.dart:69), by theme_data.dart:624
        verify(Qt.colorEqual(directed.icon.color, "#dd000000"), directed.icon.color);
        directed.Theme.brightness = Theme.Dark;
        // kDefaultIconLightColor (constants.dart:63), by theme_data.dart:623
        verify(Qt.colorEqual(directed.icon.color, "#ffffffff"), directed.icon.color);

        // a color that was set stays
        directed.icon.color = "#336699";
        directed.Theme.brightness = Theme.Light;
        verify(Qt.colorEqual(directed.icon.color, "#336699"), directed.icon.color);
    }

    function test_mirroring_data() {
        return [
            // matchTextDirection: true (icons.dart:2300-2304)
            {
                tag: "arrow_back",
                name: "arrow_back",
                mirrored: true
            },
            // icons.dart:19830: no matchTextDirection, and not symmetric either
            {
                tag: "play_arrow",
                name: "play_arrow",
                mirrored: false
            }
        ];
    }

    function test_mirroring(data) {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card: offscreen, the mirrored icon is not drawn");
        const directed = createDirected(data.name);
        const leftToRight = grabImage(directed.icon);
        // the test's own premise: the icon is not symmetric, a flip would be seen
        verify(differenceOf(leftToRight, leftToRight, true) > 0.02, "symmetric icon");

        // inherited from above, as an app sets it on its window
        directed.LayoutMirroring.childrenInherit = true;
        directed.LayoutMirroring.enabled = true;
        const rightToLeft = grabImage(directed.icon);
        compare(rightToLeft.width, leftToRight.width);
        if (data.mirrored) {
            verify(differenceOf(rightToLeft, leftToRight, true) < 0.005, "not the mirror image: " + differenceOf(rightToLeft, leftToRight, true));
            verify(differenceOf(rightToLeft, leftToRight, false) > 0.02, "not flipped");
        } else {
            compare(differenceOf(rightToLeft, leftToRight, false), 0);
        }

        // and back
        directed.LayoutMirroring.enabled = false;
        compare(differenceOf(grabImage(directed.icon), leftToRight, false), 0);
    }

    function test_mirroringSetOnTheIconItself() {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card: offscreen, the mirrored icon is not drawn");
        const icon = createIcon({
            name: "arrow_back",
            size: 48
        });
        const leftToRight = grabImage(icon);
        icon.LayoutMirroring.enabled = true;
        verify(differenceOf(grabImage(icon), leftToRight, true) < 0.005);
    }

    function test_mirroringFollowsTheName() {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card: offscreen, the mirrored icon is not drawn");
        const directed = createDirected("play_arrow");
        directed.LayoutMirroring.childrenInherit = true;
        directed.LayoutMirroring.enabled = true;
        const notMirrored = grabImage(directed.icon);

        // beside the other icon: an item is grabbed with what the window shows there
        const reference = createIcon({
            name: "arrow_back",
            size: 48,
            x: 100
        });
        const leftToRight = grabImage(reference);

        directed.icon.name = "arrow_back";
        const mirrored = grabImage(directed.icon);
        verify(differenceOf(mirrored, notMirrored, false) > 0.02);
        verify(differenceOf(mirrored, leftToRight, true) < 0.005);
    }

    name: "Icon"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Component {
        id: iconComponent

        Icon {}
    }

    Component {
        id: openComponent

        OpenWindow {}
    }

    Component {
        id: directedComponent

        Directed {}
    }
}
