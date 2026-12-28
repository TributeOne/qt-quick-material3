// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// Card (card.dart, generated/card_defaults_m3.g.dart): the margins around the surface and in
// the implicit size, the padding in it, the colors in both themes, the radius, the shadow's
// values and the font; the three kinds with their colors, and the outline over the content
// (generated/filled_card_defaults_m3.g.dart, outlined_card_defaults_m3.g.dart).
// The presses and the pictures of the shadow: tst_cardsurface.cpp.
TestCase {
    id: testCase

    function createStage(): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.Window.contentItem) as Stage;
        verify(stage);
        stage.Theme.platform = Theme.IOS;
        stage.Theme.brightness = Theme.Light;
        return stage;
    }

    function rectOf(item: Item, inItem: Item): rect {
        const at = item.mapToItem(inItem, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    function closeTo(actual: color, expected: color): bool {
        return Math.abs(actual.r - expected.r) < 0.01 && Math.abs(actual.g - expected.g) < 0.01 && Math.abs(actual.b - expected.b) < 0.01;
    }

    function shadowOf(card: Card): ElevationShadow {
        return card.background.children[0] as ElevationShadow;
    }

    // EdgeInsets.all(4.0) (generated/card_defaults_m3.g.dart:12) around the child
    function test_margin() {
        const stage = createStage();
        const card = stage.card;
        compare(card.implicitWidth, 108);
        compare(card.implicitHeight, 78);
        compare(card.height, 78);
        compare(rectOf(card.background, card), Qt.rect(4, 4, 292, 70));
        compare(rectOf(stage.child, card), Qt.rect(4, 4, 292, 70));

        card.margin = 10;
        compare(card.height, 90);
        compare(rectOf(card.background, card), Qt.rect(10, 10, 280, 70));
        compare(rectOf(stage.child, card), Qt.rect(10, 10, 280, 70));
    }

    // EdgeInsets.symmetric and EdgeInsets.only of the source's margin
    function test_marginOfOneSide() {
        const stage = createStage();
        const card = stage.card;
        card.leftInset = 8;
        card.rightInset = 8;
        compare(card.implicitWidth, 116);
        compare(card.height, 78);
        compare(rectOf(card.background, card), Qt.rect(8, 4, 284, 70));
        compare(rectOf(stage.child, card), Qt.rect(8, 4, 284, 70));
        card.topInset = 0;
        compare(card.height, 74);
        compare(rectOf(stage.child, card), Qt.rect(8, 0, 284, 70));
        // the others still follow margin
        card.margin = 2;
        compare(card.height, 72);
        compare(rectOf(card.background, card), Qt.rect(8, 0, 284, 70));
    }

    // The content's, inside the surface
    function test_padding() {
        const stage = createStage();
        const card = stage.card;
        card.padding = 16;
        compare(card.height, 78 + 32);
        compare(rectOf(card.background, card), Qt.rect(4, 4, 292, 102));
        compare(rectOf(stage.child, card), Qt.rect(20, 20, 260, 70));
        card.verticalPadding = 0;
        compare(card.height, 78);
        compare(rectOf(stage.child, card), Qt.rect(20, 4, 260, 70));
    }

    // Both margins are in the size also without a child
    function test_empty() {
        const card = createTemporaryObject(emptyComponent, testCase.Window.contentItem) as Card;
        verify(card);
        compare(card.implicitWidth, 8);
        compare(card.implicitHeight, 8);
    }

    function test_colors_data(): var {
        return [
            {
                tag: "light",
                brightness: Theme.Light
            },
            {
                tag: "dark",
                brightness: Theme.Dark
            }
        ];
    }

    // surfaceContainerLow and shadow (generated/card_defaults_m3.g.dart:18, 21), radius 12
    // (:28), elevation 1 (:12)
    function test_colors(data: var) {
        const stage = createStage();
        const card = stage.card;
        stage.Theme.brightness = data.brightness;
        const colors = stage.Theme.colorScheme;
        verify(Qt.colorEqual(card.color, colors.surfaceContainerLow));
        const drawn = Pixels.at(grabImage(card), card, 150, 40);
        fuzzyCompare(drawn.r, colors.surfaceContainerLow.r, 0.01);
        fuzzyCompare(drawn.g, colors.surfaceContainerLow.g, 0.01);
        fuzzyCompare(drawn.b, colors.surfaceContainerLow.b, 0.01);
        const shadow = shadowOf(card);
        verify(shadow);
        compare(shadow.elevation, 1);
        compare(shadow.radius, 12);
        verify(Qt.colorEqual(shadow.color, colors.shadow));
        compare(rectOf(shadow, card), Qt.rect(4, 4, 292, 70));
        // behind the surface
        verify(shadow.z < 0);
        // the corner is round, and the margin shows what lies behind the card
        const behind = Pixels.at(grabImage(stage), stage, 5, 5);
        fuzzyCompare(behind.g, 1, 0.1);
    }

    function test_set() {
        const stage = createStage();
        const card = stage.card;
        card.color = "#ff0000";
        card.elevation = 3;
        card.radius = 0;
        const image = grabImage(card);
        verify(Qt.colorEqual(Pixels.at(image, card, 150, 40), "#ff0000"));
        verify(Qt.colorEqual(Pixels.at(image, card, 5, 5), "#ff0000"));
        compare(shadowOf(card).elevation, 3);
        compare(shadowOf(card).radius, 0);
        stage.Theme.brightness = Theme.Dark;
        verify(Qt.colorEqual(card.color, "#ff0000"));
    }

    // _CardVariant (card.dart:22): the elevated card is the default and has no outline
    function test_defaultVariant() {
        const card = createStage().card;
        compare(card.variant, Card.Elevated);
        compare(card.outlineItem, null);
    }

    function test_variants_data(): var {
        const rows = [];
        for (const level of [Theme.Material3, Theme.Material3Expressive]) {
            for (const brightness of [Theme.Light, Theme.Dark]) {
                const name = (level === Theme.Material3 ? "" : "expressive ") + (brightness === Theme.Light ? "light" : "dark");
                rows.push({
                    tag: "elevated " + name,
                    variant: Card.Elevated,
                    level: level,
                    brightness: brightness,
                    color: "surfaceContainerLow",
                    elevation: 1,
                    outlined: false
                }, {
                    tag: "filled " + name,
                    variant: Card.Filled,
                    level: level,
                    brightness: brightness,
                    color: "surfaceContainerHighest",
                    elevation: 0,
                    outlined: false
                }, {
                    tag: "outlined " + name,
                    variant: Card.Outlined,
                    level: level,
                    brightness: brightness,
                    color: "surface",
                    elevation: 0,
                    outlined: true
                });
            }
        }
        return rows;
    }

    // The defaults of the kinds (generated/card_defaults_m3.g.dart:12-28,
    // filled_card_defaults_m3.g.dart:12-28, outlined_card_defaults_m3.g.dart:12-29), the same
    // in both levels
    function test_variants(data: var) {
        const stage = createStage();
        const card = stage.card;
        stage.Theme.styleVariant = data.level;
        stage.Theme.brightness = data.brightness;
        card.variant = data.variant;
        const colors = stage.Theme.colorScheme;
        const surface = colors[data.color];
        verify(Qt.colorEqual(card.color, surface));
        compare(card.elevation, data.elevation);
        compare(shadowOf(card).elevation, data.elevation);
        compare(card.radius, 12);
        compare(rectOf(card.background, card), Qt.rect(4, 4, 292, 70));
        compare(rectOf(stage.child, card), Qt.rect(4, 4, 292, 70));
        compare(card.height, 78);
        const image = grabImage(card);
        verify(closeTo(Pixels.at(image, card, 150, 40), surface));
        // the upper edge of the surface: the outline is inside it, 1 wide
        verify(closeTo(Pixels.at(image, card, 150, 4), data.outlined ? colors.outlineVariant : surface));
        verify(closeTo(Pixels.at(image, card, 150, 6), surface));
        compare(card.outlineItem !== null, data.outlined);
    }

    // borderOnForeground (card.dart:109; material.dart:943-949): in front of the child, inside
    // the surface on all four sides
    function test_outlineOverTheContent() {
        const card = createTemporaryObject(coveredComponent, testCase.Window.contentItem) as Card;
        verify(card);
        const outline = card.Theme.colorScheme.outlineVariant;
        compare(rectOf(card.outlineItem, card), Qt.rect(4, 4, 192, 92));
        const image = grabImage(card);
        for (const at of [Qt.point(100, 4), Qt.point(100, 95), Qt.point(4, 50), Qt.point(195, 50)])
            verify(closeTo(Pixels.at(image, card, at.x, at.y), outline));
        for (const at of [Qt.point(100, 6), Qt.point(100, 93), Qt.point(6, 50), Qt.point(193, 50)])
            verify(closeTo(Pixels.at(image, card, at.x, at.y), "#ff0000"));
    }

    // The outline has the radius and the insets of the surface
    function test_outlineFollowsTheSurface() {
        const stage = createStage();
        const card = stage.card;
        card.variant = Card.Outlined;
        card.radius = 28;
        card.margin = 10;
        card.leftInset = 2;
        stage.child.implicitHeight = 100;
        compare(rectOf(card.outlineItem, card), rectOf(card.background, card));
        compare(rectOf(card.outlineItem, card), Qt.rect(2, 10, 288, 100));
        compare((card.outlineItem as Rectangle).radius, 28);
        card.radius = 0;
        compare((card.outlineItem as Rectangle).radius, 0);
    }

    // The line that is there takes the colors of another theme
    function test_outlineFollowsTheTheme() {
        const stage = createStage();
        stage.card.variant = Card.Outlined;
        const outline = stage.card.outlineItem as Rectangle;
        const light = stage.Theme.colorScheme.outlineVariant;
        verify(Qt.colorEqual(outline.border.color, light));
        stage.Theme.brightness = Theme.Dark;
        compare(stage.card.outlineItem, outline);
        verify(!Qt.colorEqual(stage.Theme.colorScheme.outlineVariant, light));
        verify(Qt.colorEqual(outline.border.color, stage.Theme.colorScheme.outlineVariant));
    }

    // What the app has set stays when the kind changes; the outline comes and goes with it
    function test_variantChanges() {
        const stage = createStage();
        const card = stage.card;
        card.elevation = 3;
        card.variant = Card.Outlined;
        verify(card.outlineItem);
        compare(card.elevation, 3);
        verify(Qt.colorEqual(card.color, stage.Theme.colorScheme.surface));
        card.variant = Card.Filled;
        compare(card.outlineItem, null);
        verify(Qt.colorEqual(card.color, stage.Theme.colorScheme.surfaceContainerHighest));
        card.variant = Card.Elevated;
        verify(Qt.colorEqual(card.color, stage.Theme.colorScheme.surfaceContainerLow));
    }

    // material.dart:471-472
    function test_font() {
        const stage = createStage();
        const style = stage.Theme.textTheme.bodyMedium;
        compare(stage.card.font.pixelSize, style.font.pixelSize);
        compare(stage.card.font.letterSpacing, style.font.letterSpacing);
    }

    // clipBehavior: Clip.none (generated/card_defaults_m3.g.dart:12)
    function test_nothingIsClipped() {
        const card = createStage().card;
        verify(!card.clip);
        verify(!card.contentItem.clip);
        verify(!card.background.clip);
    }

    // The card's height is that of its child at once, and the surface and the shadow's with it
    function test_followsTheChild() {
        const stage = createStage();
        const card = stage.card;
        const shadow = shadowOf(card);
        for (const height of [71.5, 300, 10000, 12]) {
            stage.child.implicitHeight = height;
            compare(card.height, height + 8);
            compare(card.background.height, height);
            compare(shadow.height, height);
            compare(shadowOf(card), shadow);
        }
    }

    component Stage: Rectangle {
        id: stage

        readonly property Card card: cardItem
        readonly property Item child: childItem

        width: 300
        height: 200
        color: "#ffffff"

        Card {
            id: cardItem

            width: 300

            Item {
                id: childItem

                width: parent.width
                implicitWidth: 100
                implicitHeight: 70
            }
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: emptyComponent

        Card {}
    }

    Component {
        id: coveredComponent

        Card {
            variant: Card.Outlined
            width: 200

            Rectangle {
                width: parent.width
                implicitHeight: 92
                color: "#ff0000"
            }
        }
    }

    name: "Card"
    when: windowShown
    visible: true
    width: 400
    height: 400
}
