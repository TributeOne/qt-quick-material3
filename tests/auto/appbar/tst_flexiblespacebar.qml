// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// FlexibleSpaceBar (flexible_space_bar.dart) by the extents of a bar that is 200 high and
// collapses to 56, and in a SliverAppBar. A line without a file name is one of
// flexible_space_bar.dart.
TestCase {
    id: testCase

    width: 400
    height: 600
    visible: true
    when: windowShown
    name: "FlexibleSpaceBar"

    component Space: FlexibleSpaceBar {
        id: space

        property alias picture: picture
        property alias extents: extents

        width: 360
        height: extents.currentExtent
        title: "Title"
        background: Rectangle {
            id: picture

            color: "red"
        }
        settings: FlexibleSpaceBarSettings {
            id: extents

            minExtent: 56
            maxExtent: 200
            currentExtent: 200
        }

        Theme.platform: Theme.Android
    }

    Component {
        id: spaceComponent

        Space {}
    }

    component Stage: Item {
        id: stage

        property alias list: list
        property alias bar: bar
        property alias space: space

        width: 360
        height: 500

        Theme.platform: Theme.Android

        Flickable {
            id: list

            anchors.fill: parent
            contentHeight: 2000
        }

        SliverAppBar {
            id: bar

            scrollTarget: list
            pinned: true
            expandedHeight: 200
            flexibleSpace: FlexibleSpaceBar {
                id: space

                title: "Title"
            }
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    function init() {
        failOnWarning(/Binding loop|TypeError|ReferenceError/);
    }

    function createSpace(properties: var): Space {
        const space = createTemporaryObject(spaceComponent, testCase, properties ?? {}) as Space;
        verify(space);
        return space;
    }

    function test_defaults() {
        const space = createSpace();
        compare(space.collapseMode, FlexibleSpaceBar.Parallax);
        compare(Array.from(space.stretchModes), [FlexibleSpaceBar.ZoomBackground]);
        compare(space.expandedTitleScale, 1.5);
        compare(space.centerTitle, false);
        compare(space.titleStartPadding, 72);
        compare(space.titleBottomPadding, 16);
        space.extents.hasLeading = false;
        compare(space.titleStartPadding, 0);
        space.extents.hasLeading = true;
        space.Theme.platform = Theme.IOS;
        compare(space.centerTitle, true);
        compare(space.titleStartPadding, 0);
        space.Theme.platform = Theme.MacOS;
        compare(space.centerTitle, true);
    }

    // :249-258: gone over the last 56 of the 144; :218-228: a quarter of the way up
    function test_background_data(): list<var> {
        return [
            {
                tag: "expanded",
                current: 200,
                opacity: 1,
                parallax: 0,
                pin: 0
            },
            {
                tag: "before it fades",
                current: 112,
                opacity: 1,
                parallax: -22,
                pin: -88
            },
            {
                tag: "half faded",
                current: 84,
                opacity: 0.5,
                parallax: -29,
                pin: -116
            },
            {
                tag: "collapsed",
                current: 56,
                opacity: 0,
                parallax: -36,
                pin: -144
            }
        ];
    }

    function test_background(data: var) {
        const space = createSpace();
        space.extents.currentExtent = data.current;
        const place = space.picture.parent;
        fuzzyCompare(place.opacity, data.opacity, 1e-9);
        fuzzyCompare(place.y, data.parallax, 1e-9);
        compare(space.picture.width, 360);
        compare(space.picture.height, 200);
        space.collapseMode = FlexibleSpaceBar.Pin;
        fuzzyCompare(place.y, data.pin, 1e-9);
        space.collapseMode = FlexibleSpaceBar.None;
        compare(place.y, 0);
        compare(space.clip, true);
    }

    // :261-265, 289-294
    function test_stretch() {
        const space = createSpace();
        space.height = 250;
        compare(space.picture.height, 250);
        compare(space.titleItem.opacity, 1);
        space.stretchModes = [FlexibleSpaceBar.FadeTitle];
        compare(space.picture.height, 200);
        fuzzyCompare(space.titleItem.opacity, 0.5, 1e-9);
        space.height = 320;
        compare(space.titleItem.opacity, 0);
    }

    // :323-359: titleLarge, 1.5 times as large, from the lower start corner
    function test_title() {
        const space = createSpace();
        const title = space.titleItem as Text;
        compare(title.font.pixelSize, 22);
        fuzzyCompare(title.scale, 1.5, 1e-9);
        let box = title.mapToItem(space, 0, 0, title.width, title.height);
        fuzzyCompare(box.x, 72, 1e-6);
        fuzzyCompare(box.y + box.height, 184, 1e-6);
        fuzzyCompare(box.height, 28 * 1.5, 1e-6);
        space.extents.currentExtent = 128;
        fuzzyCompare(title.scale, 1.25, 1e-9);
        space.extents.currentExtent = 56;
        fuzzyCompare(title.scale, 1, 1e-9);
        box = title.mapToItem(space, 0, 0, title.width, title.height);
        fuzzyCompare(box.x, 72, 1e-6);
        fuzzyCompare(box.y, 56 - 16 - 28, 1e-6);
        space.extents.toolbarOpacity = 0.5;
        fuzzyCompare(title.opacity, 0.5, 1e-9);

        space.centerTitle = true;
        space.extents.currentExtent = 200;
        box = title.mapToItem(space, 0, 0, title.width, title.height);
        fuzzyCompare(box.x + box.width / 2, 180, 1e-6);
        fuzzyCompare(box.y + box.height, 184, 1e-6);

        space.centerTitle = false;
        space.title = "";
        compare(space.titleItem, null);
    }

    // From right to left the title stands at the right and is scaled about its lower right corner
    // (:208-216, 330-335): its right edge stays while the bar collapses
    function test_mirroredTitle() {
        const space = createSpace();
        const title = space.titleItem as Text;
        const right = () => {
            const box = title.mapToItem(space, 0, 0, title.width, title.height);
            return box.x + box.width;
        };
        compare(title.transformOrigin, Item.BottomLeft);
        space.LayoutMirroring.enabled = true;
        compare(title.transformOrigin, Item.BottomRight);
        for (const extent of [200, 128, 56]) {
            space.extents.currentExtent = extent;
            fuzzyCompare(right(), 360 - 72, 1e-6);
        }
        space.centerTitle = true;
        compare(title.transformOrigin, Item.Bottom);
        fuzzyCompare(right(), 180 + title.width / 2, 1e-6);
    }

    // It follows the bar it is in, which may have it from further out
    function test_mirroredInABar() {
        const stage = createTemporaryObject(stageComponent, testCase) as Stage;
        const title = stage.space.titleItem as Text;
        const box = () => title.mapToItem(stage.bar, 0, 0, title.width, title.height);
        fuzzyCompare(box().x, 72, 1e-6);
        stage.LayoutMirroring.childrenInherit = true;
        stage.LayoutMirroring.enabled = true;
        verify(stage.bar.mirrored);
        fuzzyCompare(box().x + box().width, 360 - 72, 1e-6);
    }

    // The scaled title keeps within the paddings (:353-359)
    function test_longTitle() {
        const space = createSpace({
            title: "A title that is much longer than one line of the bar can hold in this size"
        });
        const title = space.titleItem as Text;
        fuzzyCompare(title.width * title.scale, 360 - 72, 1e-6);
        verify(title.lineCount > 1);
    }

    function test_sameExtents() {
        const space = createSpace();
        space.extents.maxExtent = 56;
        space.extents.currentExtent = 56;
        compare(space.picture.parent.opacity, 1);
        compare(space.picture.parent.y, 0);
        compare(space.titleItem.scale, 1);
    }

    // The bar hands on its extents (AB:1411-1417)
    function test_inABar() {
        const stage = createTemporaryObject(stageComponent, testCase) as Stage;
        verify(stage);
        const space = stage.space;
        compare(space.settings, stage.bar.settings);
        compare(space.minExtent, 56);
        compare(space.maxExtent, 200);
        compare(space.collapsedShare, 0);
        compare(space.width, 360);
        stage.list.contentY = -200 + 72;
        fuzzyCompare(space.collapsedShare, 0.5, 1e-9);
        compare(space.height, 128);
        stage.list.contentY = 100;
        compare(space.collapsedShare, 1);
        stage.bar.automaticallyImplyLeading = false;
        compare(space.titleStartPadding, 0);
    }

    // A background that an app takes away goes on with its own size, by its own binding
    function test_backgroundTakenOut() {
        const source = createTemporaryQmlObject("import QtQuick; Item { property real own: 33 }", testCase);
        const space = createTemporaryQmlObject("import Material3; FlexibleSpaceBar { width: 300; height: 200 }", testCase);
        const picture = createTemporaryQmlObject("import QtQuick; Rectangle { property Item source: null; width: source?.own ?? 0; height: 11 }", testCase);
        picture.source = source;
        space.background = picture;
        compare(picture.width, 300);
        compare(picture.height, 200);
        space.background = null;
        compare(picture.parent, null);
        compare(picture.width, 33);
        compare(picture.height, 11);
        source.own = 44;
        compare(picture.width, 44);
        const other = createTemporaryQmlObject("import Material3; FlexibleSpaceBar { width: 250; height: 100 }", testCase);
        space.background = picture;
        other.background = picture;
        space.background = null;
        compare(picture.parent.parent, other);
        compare(picture.width, 250);
        compare(picture.height, 100);
    }
}
