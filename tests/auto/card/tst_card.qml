// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// Card (card.dart, generated/card_defaults_m3.g.dart): the margins around the surface and in
// the implicit size, the padding in it, the colors in both themes, the radius, the shadow's
// values and the font. The presses and the pictures of the shadow: tst_cardsurface.cpp.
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

    name: "Card"
    when: windowShown
    visible: true
    width: 400
    height: 400
}
