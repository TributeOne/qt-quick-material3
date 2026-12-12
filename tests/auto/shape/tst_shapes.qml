// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// Shapes as QML reads it, and that Shapes.full is a stadium on a Rectangle. The values
// themselves are tested one by one in tst_shapes.cpp.
TestCase {
    id: testCase

    component Pill: Rectangle {
        width: 60
        height: 24
        color: "black"
    }

    function test_values() {
        compare(Shapes.none, 0); // list_tile_defaults_m3.g.dart:16
        compare(Shapes.medium, 12); // card_defaults_m3.g.dart:28
        compare(Shapes.extraLarge, 28); // dialog_defaults_m3.g.dart:15
        compare(Shapes.extraLargeTop, 28); // bottom_sheet_defaults_m3.g.dart:16
        verify(Shapes.full > 10000);
    }

    // The source's StadiumBorder has a radius of half of the shorter side
    // (flutter: painting/stadium_border.dart:87). A Rectangle with the radius Shapes.full
    // has to draw the same as one with exactly that radius.
    function test_fullIsAStadium() {
        full.radius = Shapes.full;
        half.radius = half.height / 2;
        square.radius = Shapes.none;
        const fullImage = grabImage(full);
        verify(fullImage.equals(grabImage(half)));
        verify(!fullImage.equals(grabImage(square)));
        // the corner is cut away, the middle is filled
        verify(!Qt.colorEqual(Pixels.at(fullImage, full, 1, 1), "black"));
        verify(Qt.colorEqual(Pixels.at(fullImage, full, 30, 12), "black"));
    }

    name: "Shapes"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Column {
        spacing: 8

        Pill {
            id: full
        }

        Pill {
            id: half
        }

        Pill {
            id: square
        }
    }
}
