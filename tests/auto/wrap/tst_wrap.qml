// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// Wrap: where its children stand, which the source's formulas give (flutter:
// rendering/wrap.dart), and that it follows them
TestCase {
    id: testCase

    function create(component: Component): Item {
        const item = createTemporaryObject(component, testCase.parent) as Item;
        verify(item);
        return item;
    }

    function compareAt(item: Item, x: real, y: real) {
        compare(item.x, x);
        compare(item.y, y);
    }

    width: 400
    height: 400
    visible: true
    when: windowShown
    name: "Wrap"

    component Box: Item {
        implicitWidth: 40
        implicitHeight: 20
    }

    component Boxes: Wrap {
        id: boxes

        property int count: 0
        property alias first: one
        property alias second: two
        property alias third: three

        Box {
            id: one
        }
        Box {
            id: two

            implicitHeight: 30
        }
        Box {
            id: three
        }
        Repeater {
            model: boxes.count

            Box {}
        }
    }

    Component {
        id: boxesComponent

        Boxes {
            spacing: 10
            runSpacing: 4
        }
    }

    component Outside: Item {
        property alias boxes: inside

        visible: false

        Boxes {
            id: inside

            width: 90
        }
    }

    Component {
        id: outsideComponent

        Outside {}
    }

    function test_lines() {
        const wrap = create(boxesComponent) as Boxes;
        // without a width one line
        compare(wrap.width, 140);
        compare(wrap.height, 30);
        compareAt(wrap.third, 100, 0);

        // two and their spacing fit exactly; the line below follows the highest child
        wrap.width = 90;
        compare(wrap.height, 30 + 4 + 20);
        compareAt(wrap.second, 50, 0);
        compareAt(wrap.third, 0, 34);
        compare(wrap.implicitWidth, 140);

        // right to left
        wrap.LayoutMirroring.enabled = true;
        tryCompare(wrap.first, "x", 50);
        compareAt(wrap.second, 0, 0);
        compareAt(wrap.third, 50, 34);
        wrap.LayoutMirroring.enabled = false;

        // a child that is wider than the Wrap has a line for itself
        wrap.first.implicitWidth = 120;
        tryCompare(wrap.second, "y", 24);
        compareAt(wrap.first, 0, 0);
        compareAt(wrap.third, 50, 24);
    }

    function test_followsItsChildren() {
        const wrap = create(boxesComponent) as Boxes;
        wrap.width = 90;
        wrap.second.visible = false;
        tryCompare(wrap, "height", 20);
        compareAt(wrap.third, 50, 0);
        wrap.count = 2;
        tryCompare(wrap, "height", 20 + 4 + 20);
        wrap.count = 0;
        tryCompare(wrap, "height", 20);
        wrap.second.visible = true;
        tryCompare(wrap.third, "y", 34);
    }

    // In an item that is not shown, as a closed dialog's, every child says that it is not
    // visible, and counts all the same
    function test_hiddenWithItsParent() {
        const outside = create(outsideComponent) as Outside;
        const wrap = outside.boxes;
        compare(wrap.implicitHeight, 50);
        outside.visible = true;
        wrap.second.visible = false;
        tryCompare(wrap, "implicitHeight", 20);
        outside.visible = false;
        wrap.first.implicitHeight = 25;
        tryCompare(wrap, "implicitHeight", 25);
    }
}
