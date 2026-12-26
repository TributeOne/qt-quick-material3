// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// The pixels of SegmentedButton that tell its parts apart: the divider between two
// segments, the rounded end of the fill inside the outline, and the outline itself; the
// clip of the segments' content to the stadium inside the outline; and the icons of
// segments without a label, told apart by their glyphs. In a real window only; the offscreen
// platform draws no shaders (the outline is one), so this file skips there. Sizes and colors
// are tested offscreen in tst_segmentedbutton.qml.
TestCase {
    id: testCase

    // The two segments of 150.5 put the divider on the boundary at 150.5, so that the
    // line of 1 covers the pixel from 150 to 151 at every device pixel ratio
    component TestScene: Item {
        property alias button: sceneButton

        anchors.fill: parent
        Theme.platform: Theme.IOS
        Theme.brightness: Theme.Light

        Rectangle {
            anchors.fill: parent
            color: "white"
        }

        SegmentedButton {
            id: sceneButton

            x: 20
            y: 20
            width: 301
            selected: [0]

            ButtonSegment {
                label: "Day"
            }

            ButtonSegment {
                label: "Week"
            }
        }
    }

    // A label that wraps to two lines in a button of a given height that is lower than
    // them: at the text scale 19/17 the label's font is 16 with lines of 22, and the compact
    // density leaves no padding above and below it, so the two lines of 44 fill the whole
    // button while its outline runs from 4 to 40
    component OverflowScene: Item {
        property alias button: overflowButton

        anchors.fill: parent
        Theme.platform: Theme.IOS
        Theme.brightness: Theme.Light
        Theme.visualDensity: "compact"
        Theme.textScale: 19 / 17

        Rectangle {
            anchors.fill: parent
            color: "white"
        }

        SegmentedButton {
            id: overflowButton

            x: 1
            y: 20
            width: 398
            height: 44
            selected: [0]

            ButtonSegment {
                label: "On this device"
            }

            ButtonSegment {
                label: "Node"
            }

            ButtonSegment {
                label: "Both"
            }
        }
    }

    // Two segments without a label, the first selected: the check and its icon in the
    // first, the icon alone in the middle of the second. Below, the three glyphs by
    // themselves, to tell them apart by.
    component IconScene: Item {
        property alias button: iconButton
        property alias checkGlyph: checkGlyph
        property alias todayGlyph: todayGlyph
        property alias dateRangeGlyph: dateRangeGlyph

        anchors.fill: parent
        Theme.platform: Theme.IOS
        Theme.brightness: Theme.Light

        Rectangle {
            anchors.fill: parent
            color: "white"
        }

        SegmentedButton {
            id: iconButton

            x: 20
            y: 20
            width: 201
            selected: [0]

            ButtonSegment {
                iconName: "today"
            }

            ButtonSegment {
                iconName: "date_range"
            }
        }

        Icon {
            id: checkGlyph

            x: 20
            y: 100
            name: "check"
            size: 18
            color: iconButton.Theme.colorScheme.onSurface
        }

        Icon {
            id: todayGlyph

            x: 50
            y: 100
            name: "today"
            size: 18
            color: iconButton.Theme.colorScheme.onSurface
        }

        Icon {
            id: dateRangeGlyph

            x: 80
            y: 100
            name: "date_range"
            size: 18
            color: iconButton.Theme.colorScheme.onSurface
        }
    }

    // Qt Quick Test runs the test functions after a skip in initTestCase (Qt 6.11.3,
    // QtTest/TestCase.qml: only a failure there stops them), so init() skips each one too
    function initTestCase() {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card");
    }

    function init() {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card");
        mouseMove(testCase, 395, 395);
    }

    function closeTo(actual: color, expected: color, limit: real): bool {
        return Math.abs(actual.r - expected.r) <= limit && Math.abs(actual.g - expected.g) <= limit && Math.abs(actual.b - expected.b) <= limit;
    }

    function test_dividerAndEnds() {
        const scene = createTemporaryObject(sceneComponent, testCase) as TestScene;
        verify(scene);
        waitForRendering(scene);
        const button = scene.button;
        compare(button.height, 48);
        const scheme = button.Theme.colorScheme;
        const image = grabImage(button);
        const exact = 1.5 / 255;
        // the middle of the outline, 4 + 20 below the top
        const middle = 24.5;

        // the divider, in the outline's color, between the selected fill and nothing
        // (segmented_button.dart:1142-1150)
        verify(closeTo(Pixels.at(image, button, 150.5, middle), scheme.outline, exact), "divider " + Pixels.at(image, button, 150.5, middle));
        verify(closeTo(Pixels.at(image, button, 148.5, middle), scheme.secondaryContainer, exact), "selected fill " + Pixels.at(image, button, 148.5, middle));
        verify(closeTo(Pixels.at(image, button, 152.5, middle), "white", exact), "unselected segment " + Pixels.at(image, button, 152.5, middle));
        // from the outline's top to its bottom, not into the tap target's padding
        verify(closeTo(Pixels.at(image, button, 150.5, 4.5), scheme.outline, exact), "divider top");
        verify(closeTo(Pixels.at(image, button, 150.5, 43.5), scheme.outline, exact), "divider bottom");
        verify(closeTo(Pixels.at(image, button, 150.5, 3.5), "white", exact), "above the outline");
        verify(closeTo(Pixels.at(image, button, 150.5, 44.5), "white", exact), "below the outline");

        // the rounded left end: the fill inside the stroke, nothing in the corner outside
        // the stadium (segmented_button.dart:1090-1108)
        verify(closeTo(Pixels.at(image, button, 20.5, middle), scheme.secondaryContainer, exact), "fill at the end");
        verify(closeTo(Pixels.at(image, button, 2.5, 6.5), "white", exact), "corner " + Pixels.at(image, button, 2.5, 6.5));
        // the straight edges of the outline: the stroke in the outline's color, the fill
        // right below it
        verify(closeTo(Pixels.at(image, button, 75.5, 4.5), scheme.outline, exact), "top stroke " + Pixels.at(image, button, 75.5, 4.5));
        verify(closeTo(Pixels.at(image, button, 75.5, 5.5), scheme.secondaryContainer, exact), "fill below the stroke");
        verify(closeTo(Pixels.at(image, button, 225.5, 43.5), scheme.outline, exact), "bottom stroke");
        // the leftmost point of the stadium: nearly all stroke
        verify(closeTo(Pixels.at(image, button, 0.5, middle), scheme.outline, 8 / 255), "left end " + Pixels.at(image, button, 0.5, middle));
    }

    // The source paints every segment clipped to the stadium inside the whole outline
    // (segmented_button.dart:1087-1108: borderClipPath, the inner path of the outline's
    // StadiumBorder): a label taller than the outline is cut there, in the room of the tap
    // target above and below and at the rounded ends. Every device pixel outside the
    // outline (by more than one pixel, the antialiased edge) shows what is behind the
    // button, and the straight parts of the stroke keep the outline's color where the label
    // crosses them.
    function test_contentClippedToTheOutline() {
        const scene = createTemporaryObject(overflowComponent, testCase) as OverflowScene;
        verify(scene);
        waitForRendering(scene);
        const button = scene.button;
        compare(button.topInset, 4);
        compare(button.bottomInset, 4);
        // the label wraps and reaches out of the outline above and below
        const segment = button.itemAt(0) as SegmentedButtonSegment;
        const label = segment.labelItem as Text;
        verify(label.lineCount >= 2, "lines " + label.lineCount);
        const labelTop = label.mapToItem(button, 0, 0).y;
        verify(labelTop < 4, "label top " + labelTop);
        verify(labelTop + label.height > 40, "label bottom " + (labelTop + label.height));

        const scheme = button.Theme.colorScheme;
        const image = grabImage(button);
        const ratio = Pixels.ratio(image, button);
        const exact = 1.5 / 255;
        // the outline's box and the radius of its stadium
        const top = button.topInset;
        const bottom = button.height - button.bottomInset;
        const radius = (bottom - top) / 2;
        const middle = (top + bottom) / 2;
        const outside = [];
        const stroke = [];
        let labelPixels = 0;
        for (let py = 0; py < image.height; ++py) {
            const y = (py + 0.5) / ratio;
            for (let px = 0; px < image.width; ++px) {
                const x = (px + 0.5) / ratio;
                const cx = Math.max(radius, Math.min(x, button.width - radius));
                const distance = Math.hypot(x - cx, y - middle) - radius;
                const pixel = image.pixel(px, py);
                if (distance < -1 && x < button.width / 3 && pixel.r < 0.5)
                    ++labelPixels;
                if (distance > 1) {
                    if (!testCase.closeTo(pixel, "white", exact))
                        outside.push("(" + x + ", " + y + ") " + pixel);
                } else if (((y > top && y < top + 1) || (y > bottom - 1 && y < bottom)) && x > radius + 1 && x < button.width - radius - 1) {
                    if (!testCase.closeTo(pixel, scheme.outline, exact))
                        stroke.push("(" + x + ", " + y + ") " + pixel);
                }
            }
        }
        // the label itself is still drawn inside
        verify(labelPixels > 50, "label pixels " + labelPixels);
        compare(outside.length, 0, "outside the outline: " + outside.slice(0, 6).join(", "));
        compare(stroke.length, 0, "on the stroke: " + stroke.slice(0, 6).join(", "));
    }

    // The pixels of an icon in a box of the button: how many show the color, and how many
    // inside the area but outside the box are not the background
    function iconPixels(image: var, button: Item, icon: Item, color: color, background: color, area: rect): var {
        const ratio = Pixels.ratio(image, button);
        const place = icon.mapToItem(button, 0, 0);
        let inside = 0;
        const outside = [];
        for (let py = Math.floor(area.y * ratio); py < Math.ceil((area.y + area.height) * ratio); ++py) {
            const y = (py + 0.5) / ratio;
            for (let px = Math.floor(area.x * ratio); px < Math.ceil((area.x + area.width) * ratio); ++px) {
                const x = (px + 0.5) / ratio;
                const pixel = image.pixel(px, py);
                const inBox = x >= place.x && x < place.x + icon.width && y >= place.y && y < place.y + icon.height;
                if (inBox && testCase.closeTo(pixel, color, 0.1))
                    ++inside;
                else if (!inBox && !testCase.closeTo(pixel, background, 1.5 / 255))
                    outside.push("(" + x + ", " + y + ") " + pixel);
            }
        }
        return {
            inside: inside,
            outside: outside
        };
    }

    // How much of each device pixel of an icon's square the ink covers, from 0 (the
    // background) to 1 (the ink), row by row
    function coverage(image: var, scene: Item, icon: Item, ink: color, background: color): var {
        const ratio = Pixels.ratio(image, scene);
        const place = icon.mapToItem(scene, 0, 0);
        const left = Math.round(place.x * ratio);
        const top = Math.round(place.y * ratio);
        const side = Math.round(icon.width * ratio);
        const level = c => (c.r + c.g + c.b) / 3;
        const span = level(background) - level(ink);
        const values = [];
        for (let py = 0; py < side; ++py) {
            for (let px = 0; px < side; ++px)
                values.push(Math.max(0, Math.min(1, (level(background) - level(image.pixel(left + px, top + py))) / span)));
        }
        return values;
    }

    function difference(a: var, b: var): real {
        let sum = 0;
        for (let i = 0; i < a.length; ++i)
            sum += Math.abs(a[i] - b[i]);
        return sum;
    }

    // Whether the glyph drawn is the expected one: much nearer to it than to the other
    function isGlyph(drawn: var, expected: var, other: var, what: string) {
        const near = testCase.difference(drawn, expected);
        const far = testCase.difference(drawn, other);
        verify(near < far / 2, what + ": " + near + " from the expected glyph, " + far + " from the other");
    }

    // A segment without a label draws its icon in the middle and nothing else; selected,
    // the check before it, both in the foreground color (segmented_button.dart:580-627)
    function test_iconOnly() {
        const scene = createTemporaryObject(iconComponent, testCase) as IconScene;
        verify(scene);
        waitForRendering(scene);
        const button = scene.button;
        compare(button.height, 48);
        const scheme = button.Theme.colorScheme;
        const image = grabImage(button);
        const ratio = Pixels.ratio(image, button);
        const selected = button.itemAt(0) as SegmentedButtonSegment;
        const plain = button.itemAt(1) as SegmentedButtonSegment;

        // the unselected segment: inside the stroke, away from the divider at 100.5 and the
        // rounded end
        const plainArea = Qt.rect(102, 8, 78, 32);
        const alone = testCase.iconPixels(image, button, plain.labelItem, scheme.onSurface, "white", plainArea);
        verify(alone.inside >= 20 * ratio * ratio, "icon pixels " + alone.inside);
        compare(alone.outside.length, 0, "beside the icon: " + alone.outside.slice(0, 6).join(", "));
        const iconBox = plain.labelItem.mapToItem(button, 0, 0);
        fuzzyCompare(iconBox.x, 100.5 + (100.5 - 18) / 2, 0.001, "in the middle");

        // the selected one: the check and the icon in the fill, nothing else
        const fill = scheme.secondaryContainer;
        const selectedArea = Qt.rect(25, 8, 74, 32);
        const check = testCase.iconPixels(image, button, selected.iconItem, scheme.onSecondaryContainer, fill, selectedArea);
        verify(check.inside >= 10 * ratio * ratio, "check pixels " + check.inside);
        const own = testCase.iconPixels(image, button, selected.labelItem, scheme.onSecondaryContainer, fill, selectedArea);
        verify(own.inside >= 20 * ratio * ratio, "icon pixels " + own.inside);
        // what is outside one box is in the other
        const both = [];
        for (const point of own.outside) {
            if (check.outside.indexOf(point) >= 0)
                both.push(point);
        }
        compare(both.length, 0, "beside the icons: " + both.slice(0, 6).join(", "));

        // the glyphs: the check, then the segment's own icon, and the second segment's own
        const picture = grabImage(scene);
        const white = Qt.color("white");
        const glyph = icon => testCase.coverage(picture, scene, icon, scheme.onSurface, white);
        const checkShape = glyph(scene.checkGlyph);
        const todayShape = glyph(scene.todayGlyph);
        const dateRangeShape = glyph(scene.dateRangeGlyph);
        const drawn = (icon, ink, background) => testCase.coverage(picture, scene, icon, ink, background);
        testCase.isGlyph(drawn(selected.iconItem, scheme.onSecondaryContainer, fill), checkShape, todayShape, "check");
        testCase.isGlyph(drawn(selected.labelItem, scheme.onSecondaryContainer, fill), todayShape, checkShape, "own icon after the check");
        testCase.isGlyph(drawn(plain.labelItem, scheme.onSurface, white), dateRangeShape, todayShape, "own icon alone");
    }

    name: "SegmentedButtonPixels"
    when: windowShown
    width: 400
    height: 400
    visible: true

    Component {
        id: sceneComponent

        TestScene {}
    }

    Component {
        id: overflowComponent

        OverflowScene {}
    }

    Component {
        id: iconComponent

        IconScene {}
    }
}
