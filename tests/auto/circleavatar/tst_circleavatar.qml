// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// CircleAvatar: its defaults, the radii, the text and the child in it, its images with what
// shows while one is missing, and its places in a FilterChip and a ListTile
// (circle_avatar.dart). Its motion is in tst_circleavatarmotion.cpp, the pixels of its images in
// tst_circleavatarpixels.cpp.
TestCase {
    id: testCase

    // Two pictures of four times four pixels, red and blue
    readonly property url red: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAQAAAAECAIAAAAmkwkpAAAAEElEQVR42mP4z8AARwzEcQCukw/xOF6MEQAAAABJRU5ErkJggg=="
    readonly property url blue: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAQAAAAECAIAAAAmkwkpAAAAEElEQVR42mNgYPiPhIjiAACOsw/xW6KAvAAAAABJRU5ErkJggg=="
    readonly property url missing: Qt.resolvedUrl("no-such-picture.png")

    component Alone: Item {
        property alias avatar: avatarItem

        width: 200
        height: 200

        CircleAvatar {
            id: avatarItem
        }
    }

    component WithIcon: Item {
        property alias avatar: avatarItem
        property alias icon: iconItem

        width: 200
        height: 200

        CircleAvatar {
            id: avatarItem

            text: "AH"

            Icon {
                id: iconItem

                name: "person"
            }
        }
    }

    component InChip: Item {
        property alias chip: chipItem
        property alias avatar: avatarItem

        width: 200
        height: 100

        FilterChip {
            id: chipItem

            text: "Ada"

            avatar: CircleAvatar {
                id: avatarItem

                width: parent?.width ?? 0
                height: width
                text: "A"
            }
        }
    }

    component InTile: Item {
        id: inTile
        property alias tile: tileItem
        property alias avatar: avatarItem
        property int clicks: 0

        width: 300
        height: 100
        // the density of the desktops makes the gap beside the avatar narrower
        Theme.platform: Theme.IOS

        ListTile {
            id: tileItem

            width: 300
            title: "Ada"
            onClicked: ++inTile.clicks

            leading: CircleAvatar {
                id: avatarItem

                text: "A"
            }
        }
    }

    function createAlone(): CircleAvatar {
        return (createTemporaryObject(aloneComponent, testCase.parent) as Alone).avatar;
    }

    function circleOf(avatar: CircleAvatar): rect {
        const item = avatar.background;
        return Qt.rect(item.x, item.y, item.width, item.height);
    }

    function colorOf(avatar: CircleAvatar): color {
        return (avatar.background as Rectangle).color;
    }

    function test_defaults() {
        const avatar = createAlone();
        compare(Qt.size(avatar.width, avatar.height), Qt.size(40, 40));
        compare(circleOf(avatar), Qt.rect(0, 0, 40, 40));
        compare((avatar.background as Rectangle).radius, 20);
        compare(avatar.labelItem, null);
        compare(avatar.backgroundImageItem, null);
        compare(avatar.foregroundImageItem, null);
        avatar.text = "AH";
        const label = avatar.labelItem as Text;
        compare(label.font.pixelSize, 16);
        compare(label.font.weight, Font.Medium);
        compare(label.height, 24);
        compare(label.y, 8);
        fuzzyCompare(label.x, (40 - label.width) / 2, 0.001);
        compare(label.Accessible.name, "AH");
        compare(label.Accessible.role, Accessible.StaticText);
    }

    // primaryContainer and onPrimaryContainer of the baseline scheme. With one color of an app's
    // the other stays what it is, whatever the brightness (circle_avatar.dart:211-229)
    function test_colors_data() {
        return [
            {
                tag: "light",
                brightness: Theme.Light,
                fill: "#eaddff",
                text: "#4f378b"
            },
            {
                tag: "dark",
                brightness: Theme.Dark,
                fill: "#4f378b",
                text: "#eaddff"
            }
        ];
    }

    function test_colors(data) {
        const holder = createTemporaryObject(aloneComponent, testCase.parent, {
            "Theme.brightness": data.brightness
        }) as Alone;
        const avatar = holder.avatar;
        avatar.text = "AH";
        const label = avatar.labelItem as Text;
        tryVerify(() => Qt.colorEqual(testCase.colorOf(avatar), data.fill));
        compare(label.color, data.text);

        avatar.backgroundColor = "#000000";
        tryVerify(() => Qt.colorEqual(testCase.colorOf(avatar), "#000000"));
        compare(label.color, data.text);
        avatar.backgroundColor = "#ffffff";
        compare(label.color, data.text);

        avatar.backgroundColor = Qt.binding(() => avatar.Theme.colorScheme.primaryContainer);
        avatar.foregroundColor = "#ffffff";
        compare(label.color, "#ffffff");
        tryVerify(() => Qt.colorEqual(testCase.colorOf(avatar), data.fill));
    }

    // In an unbounded room, as the implicit size is (circle_avatar.dart:193-205; flutter:
    // widgets/container.dart, rendering/shifted_box.dart:478-497)
    function test_radii_data() {
        return [
            {
                tag: "radius",
                radii: {
                    radius: 12
                },
                size: 24
            },
            {
                tag: "radius 0",
                radii: {
                    radius: 0
                },
                size: 0
            },
            {
                tag: "minRadius alone",
                radii: {
                    minRadius: 30
                },
                size: 60
            },
            {
                tag: "maxRadius alone",
                radii: {
                    maxRadius: 28
                },
                size: 56
            },
            {
                tag: "both",
                radii: {
                    minRadius: 10,
                    maxRadius: 15
                },
                size: 30
            },
            {
                tag: "radius wins",
                radii: {
                    radius: 8,
                    minRadius: 10,
                    maxRadius: 15
                },
                size: 16
            }
        ];
    }

    function test_radii(data) {
        const avatar = createTemporaryObject(avatarComponent, testCase.parent, data.radii) as CircleAvatar;
        compare(Qt.size(avatar.width, avatar.height), Qt.size(data.size, data.size));
        compare(circleOf(avatar).width, data.size);
    }

    // With minRadius alone it grows with what is in it, each side by itself
    function test_minRadiusGrows() {
        const avatar = createTemporaryObject(avatarComponent, testCase.parent, {
            minRadius: 5
        }) as CircleAvatar;
        compare(Qt.size(avatar.width, avatar.height), Qt.size(10, 10));
        avatar.text = "A long name";
        compare(avatar.height, 24);
        compare(avatar.width, (avatar.labelItem as Text).implicitWidth);
        verify(avatar.width > 60);
        compare((avatar.labelItem as Text).lineCount, 1);
        compare(circleOf(avatar), Qt.rect((avatar.width - 24) / 2, 0, 24, 24));
    }

    // A size that is set is the room the parent gives; the circle is as large as the shorter
    // side, in the middle
    function test_sizeOfTheApp() {
        const avatar = createAlone();
        avatar.radius = 10;
        avatar.width = 100;
        avatar.height = 60;
        compare(circleOf(avatar), Qt.rect(20, 0, 60, 60));
        avatar.width = 30;
        compare(circleOf(avatar), Qt.rect(0, 15, 30, 30));
    }

    function test_textStaysInTheBox() {
        const avatar = createAlone();
        avatar.text = "Ada Lovelace";
        const label = avatar.labelItem as Text;
        verify(label.lineCount > 1);
        compare(label.width, 40);
        compare(label.height, 40);
        compare(label.y, 0);
        verify(label.clip);
        avatar.text = "A";
        compare(label.height, 24);
        verify(!label.clip);
        // a circle less high than the line: from its top on, as the original places it
        avatar.width = 20;
        avatar.height = 20;
        compare(label.y, 0);
        compare(label.height, 20);
    }

    // MediaQuery.withNoTextScaling (circle_avatar.dart:264-266)
    function test_textDoesNotScale() {
        const holder = createTemporaryObject(aloneComponent, testCase.parent) as Alone;
        holder.avatar.text = "AH";
        const label = holder.avatar.labelItem as Text;
        const width = label.width;
        holder.Theme.textScale = 2;
        compare(holder.avatar.Theme.textScale, 2);
        compare(label.font.pixelSize, 16);
        compare(label.height, 24);
        compare(label.width, width);
        compare(holder.avatar.width, 40);
    }

    // The child wins over the text and has the icon theme (circle_avatar.dart:267-268)
    function test_icon() {
        failOnWarning(/.?/);
        const scene = createTemporaryObject(iconComponent, testCase.parent) as WithIcon;
        compare(scene.avatar.labelItem, null);
        compare(scene.icon.size, 24);
        compare(scene.icon.color, "#4f378b");
        compare(scene.icon.mapToItem(scene.avatar, 0, 0), Qt.point(8, 8));
        scene.avatar.foregroundColor = "#ff0000";
        compare(scene.icon.color, "#ff0000");
        scene.avatar.child = null;
        compare(scene.icon.parent, null);
        compare(scene.icon.color, "#dd000000");
        verify(scene.avatar.labelItem !== null);
        // back in the avatar, so that it is destroyed with it
        scene.avatar.child = scene.icon;
        compare(scene.icon.color, "#ff0000");
    }

    function imagesOf(item: Item): CircleAvatarImages {
        return item as CircleAvatarImages;
    }

    // The color, the background image, the text, the foreground image, from below
    // (circle_avatar.dart:240-272)
    function test_orderOfTheImages() {
        failOnWarning(/.?/);
        const avatar = createTemporaryObject(avatarComponent, testCase.parent, {
            text: "AH",
            backgroundImage: testCase.red,
            foregroundImage: testCase.blue
        }) as CircleAvatar;
        verify(avatar.backgroundImageItem !== null);
        verify(avatar.foregroundImageItem !== null);
        const place = item => {
            let own = item;
            while (own.parent !== avatar)
                own = own.parent;
            return Array.prototype.indexOf.call(avatar.children, own);
        };
        const places = [avatar.background, avatar.backgroundImageItem, avatar.labelItem, avatar.foregroundImageItem].map(place);
        compare(places.slice().sort(), places);
        tryCompare(imagesOf(avatar.foregroundImageItem), "drawn", true);
        tryCompare(imagesOf(avatar.backgroundImageItem), "drawn", true);
    }

    // One that cannot be loaded is not drawn, and what lies below it shows
    function test_missingImages() {
        ignoreWarning(/Cannot open.*no-such-picture/);
        const avatar = createTemporaryObject(avatarComponent, testCase.parent, {
            text: "AH",
            backgroundImage: testCase.red,
            foregroundImage: testCase.missing
        }) as CircleAvatar;
        foregroundErrors.target = avatar;
        backgroundErrors.target = avatar;
        foregroundErrors.clear();
        backgroundErrors.clear();
        foregroundErrors.wait();
        tryCompare(imagesOf(avatar.backgroundImageItem), "drawn", true);
        verify(!imagesOf(avatar.foregroundImageItem).drawn);
        compare(foregroundErrors.count, 1);
        compare(backgroundErrors.count, 0);

        ignoreWarning(/Cannot open.*no-such-picture/);
        avatar.backgroundImage = testCase.missing;
        backgroundErrors.wait();
        compare(backgroundErrors.count, 1);
        compare(foregroundErrors.count, 1);
        tryCompare(imagesOf(avatar.backgroundImageItem), "drawn", false);
        verify(avatar.labelItem !== null);
        compare(colorOf(avatar), "#eaddff");

        // and one that can be takes its place
        avatar.foregroundImage = testCase.blue;
        tryCompare(imagesOf(avatar.foregroundImageItem), "drawn", true);
        avatar.foregroundImage = "";
        compare(avatar.foregroundImageItem, null);
        avatar.backgroundImage = "";
        tryCompare(avatar, "backgroundImageItem", null);
    }

    // The source of the lowest image, from a helper's own type that the list of children hides
    function sourceIn(images): url {
        return images.children[0].image;
    }

    // A URL counts from the document it is written in, this one
    function test_relativeUrl_data() {
        return [
            {
                tag: "background",
                image: "backgroundImageItem"
            },
            {
                tag: "foreground",
                image: "foregroundImageItem"
            }
        ];
    }

    function test_relativeUrl(data) {
        failOnWarning(/.?/);
        const avatar = createTemporaryObject(relativeComponent, testCase.parent) as CircleAvatar;
        tryCompare(imagesOf(avatar[data.image]), "drawn", true);
    }

    // A child that is larger than the circle keeps its size, in the middle
    function test_largeChild() {
        const avatar = createTemporaryObject(largeChildComponent, testCase.parent) as CircleAvatar;
        compare(Qt.size(avatar.width, avatar.height), Qt.size(40, 40));
        compare(circleOf(avatar), Qt.rect(0, 0, 40, 40));
        compare(Qt.size(avatar.child.width, avatar.child.height), Qt.size(60, 50));
        compare(avatar.child.mapToItem(avatar, 0, 0), Qt.point(-10, -5));
    }

    // A delegate that a list takes for another row ends with that row's picture alone
    function test_reusedDelegate() {
        const list = createTemporaryObject(listComponent, testCase.parent) as ListView;
        tryVerify(() => list.itemAtIndex(0) !== null);
        for (const index of [60, 3, 91]) {
            list.positionViewAtIndex(index, ListView.Beginning);
            list.forceLayout();
            const avatar = list.itemAtIndex(index) as CircleAvatar;
            tryVerify(() => testCase.imagesOf(avatar.backgroundImageItem).count === 1);
            tryCompare(imagesOf(avatar.backgroundImageItem), "drawn", true);
            compare(sourceIn(avatar.backgroundImageItem), index % 2 ? testCase.red : testCase.blue);
        }
    }

    // In the slot of a chip's avatar, a square as high as the label's line
    function test_inAChip() {
        failOnWarning(/.?/);
        const scene = createTemporaryObject(chipComponent, testCase.parent) as InChip;
        compare(scene.chip.avatarItem, scene.avatar);
        compare(Qt.size(scene.avatar.width, scene.avatar.height), Qt.size(20, 20));
        compare(circleOf(scene.avatar), Qt.rect(0, 0, 20, 20));
        compare(colorOf(scene.avatar), "#eaddff");
        compare((scene.avatar.labelItem as Text).font.pixelSize, 16);
        const place = scene.avatar.mapToItem(scene.chip.background, 0, 0);
        const label = scene.chip.labelItem.mapToItem(scene.chip.background, 0, 0);
        compare(place.y, label.y);
        verify(place.x + 20 <= label.x);
        mouseClick(scene.avatar);
        verify(scene.chip.checked);
    }

    function test_inAListTile() {
        failOnWarning(/.?/);
        const scene = createTemporaryObject(tileComponent, testCase.parent) as InTile;
        compare(scene.tile.leadingItem, scene.avatar);
        compare(Qt.size(scene.avatar.width, scene.avatar.height), Qt.size(40, 40));
        compare(scene.avatar.mapToItem(scene.tile, 0, 0), Qt.point(16, (scene.tile.height - 40) / 2));
        compare(scene.tile.titleItem.mapToItem(scene.tile, 0, 0).x, 16 + 40 + 16);
        compare((scene.avatar.labelItem as Text).font.pixelSize, 16);
        mouseClick(scene.avatar);
        compare(scene.clicks, 1);
    }

    // Material 3 Expressive has no other avatar (docs/expressive.md)
    function test_expressiveIsTheSame() {
        const holder = createTemporaryObject(aloneComponent, testCase.parent) as Alone;
        holder.avatar.text = "AH";
        holder.Theme.styleVariant = Theme.Material3Expressive;
        compare(circleOf(holder.avatar), Qt.rect(0, 0, 40, 40));
        compare(colorOf(holder.avatar), "#eaddff");
        compare((holder.avatar.labelItem as Text).font.pixelSize, 16);
        compare((holder.avatar.labelItem as Text).font.weight, Font.Medium);
    }

    name: "CircleAvatar"
    when: windowShown
    width: 320
    height: 240

    SignalSpy {
        id: foregroundErrors

        signalName: "foregroundImageError"
    }

    SignalSpy {
        id: backgroundErrors

        signalName: "backgroundImageError"
    }

    Component {
        id: avatarComponent

        CircleAvatar {}
    }

    Component {
        id: relativeComponent

        CircleAvatar {
            backgroundImage: "red.png"
            foregroundImage: "red.png"
        }
    }

    Component {
        id: largeChildComponent

        CircleAvatar {
            Rectangle {
                width: 60
                height: 50
            }
        }
    }

    Component {
        id: listComponent

        ListView {
            width: 100
            height: 200
            reuseItems: true
            model: 100

            delegate: CircleAvatar {
                required property int index

                backgroundImage: index % 2 ? testCase.red : testCase.blue
            }
        }
    }

    Component {
        id: aloneComponent

        Alone {}
    }

    Component {
        id: iconComponent

        WithIcon {}
    }

    Component {
        id: chipComponent

        InChip {}
    }

    Component {
        id: tileComponent

        InTile {}
    }
}
