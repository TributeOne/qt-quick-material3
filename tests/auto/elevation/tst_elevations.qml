// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtTest
import Material3

// Elevations as QML reads it. The values themselves are tested one by one in
// tst_elevations.cpp.
TestCase {
    function test_values() {
        compare(Elevations.level0, 0); // elevation_overlay.dart:164
        compare(Elevations.level1, 1); // elevation_overlay.dart:165
        compare(Elevations.level2, 3); // elevation_overlay.dart:166
        compare(Elevations.level3, 6); // elevation_overlay.dart:167
        compare(Elevations.level4, 8); // elevation_overlay.dart:168
        compare(Elevations.level5, 12); // elevation_overlay.dart:169
    }

    name: "Elevations"
}
